/* SPDX-License-Identifier: ISC
 * libounce sockets and system SSL service. Derived from the reviewed worker in
 * extras/native-https-lab/direct. Certificate checks cannot be turned off. */
#define _POSIX_C_SOURCE 200809L
#include "https_client.h"
#include <switch.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define DNS_MS 8000u
#define WAIT_MS 100u
#define ADDRESSES 4u

typedef struct {
 SslContext ssl;
 SslConnection tls;
 bool have_ssl, have_tls;
 int fd, returned;
} Conn;

struct PlzHttpsClient {
 Thread worker;
 bool started; /* UI thread only */
 atomic_bool stop, done, watch_exit;
 atomic_uint stage, dns_handle;
 atomic_uint_fast64_t received, total, dns_deadline;
 PlzHttpsRequest request;
 PlzHttpsHeader headers[PLZ_HTTPS_HEADERS];
 unsigned char digest[32];
 char *copy; /* one block holding every string and the body */
 size_t copy_size;
 PlzHttpsResponse response;
};

static uint64_t clock_ms(void *ctx) { (void)ctx; return armTicksToNs(armGetSystemTick()) / 1000000u; }
static bool stopped(void *ctx) { return atomic_load_explicit(&((PlzHttpsClient *)ctx)->stop, memory_order_relaxed); }
static bool running(PlzHttpsClient *c, uint64_t end) { return !stopped(c) && clock_ms(c) < end; }
static PlzHttpsError ended(PlzHttpsClient *c) { return stopped(c) ? PLZ_HTTPS_CANCELLED : PLZ_HTTPS_TIMEOUT; }
/* Module 123, description 204 is PR_WOULD_BLOCK_ERROR. Anything else fails. */
static bool would_block(Result r) { return R_VALUE(r) == MAKERESULT(123, 204); }

static bool public_v4(const struct sockaddr_in *a) {
 uint32_t v = ntohl(a->sin_addr.s_addr);
 unsigned x = v >> 24, y = (v >> 16) & 255;
 return x && x != 10 && x != 127 && x < 224 && !(x == 169 && y == 254) && !(x == 172 && y >= 16 && y <= 31) && !(x == 192 && y == 168) && !(x == 100 && y >= 64 && y <= 127);
}

/* getaddrinfo blocks, so a second thread cancels it on request or timeout. */
static void dns_watch(void *arg) {
 PlzHttpsClient *c = arg;
 while (!atomic_load_explicit(&c->watch_exit, memory_order_acquire)) {
  unsigned h = atomic_load_explicit(&c->dns_handle, memory_order_acquire);
  if (h && !running(c, atomic_load_explicit(&c->dns_deadline, memory_order_relaxed))) (void)resolverCancel(h);
  svcSleepThread(50000000);
 }
}

static PlzHttpsError resolve(PlzHttpsClient *c, const char *host, uint64_t end, struct sockaddr_in *out, unsigned *count) {
 struct addrinfo hints = {0}, *list = NULL;
 hints.ai_family = AF_INET;
 hints.ai_socktype = SOCK_STREAM;
 uint64_t until = clock_ms(c) + DNS_MS;
 if (until > end) until = end;
 *count = 0;
 resolverSetEnableServiceDiscovery(false);
 unsigned handle = resolverGetCancelHandle();
 if (!handle) return PLZ_HTTPS_DNS;
 atomic_store_explicit(&c->dns_deadline, until, memory_order_relaxed);
 atomic_store_explicit(&c->dns_handle, handle, memory_order_release);
 int rc = running(c, until) ? getaddrinfo(host, "443", &hints, &list) : EAI_FAIL;
 atomic_store_explicit(&c->dns_handle, 0, memory_order_release);
 bool in_time = running(c, until);
 if (!rc && in_time) for (struct addrinfo *p = list; p && *count < ADDRESSES; p = p->ai_next) {
  if (p->ai_family != AF_INET || p->ai_addrlen < sizeof *out || !public_v4((const struct sockaddr_in *)p->ai_addr)) continue;
  memcpy(&out[*count], p->ai_addr, sizeof *out);
  out[(*count)++].sin_port = htons(443);
 }
 if (!rc && list) freeaddrinfo(list);
 return !in_time ? ended(c) : *count ? PLZ_HTTPS_OK : PLZ_HTTPS_DNS;
}

static int tcp_connect(PlzHttpsClient *c, const struct sockaddr_in *addr, uint64_t end) {
 int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
 if (fd < 0) return -1;
 if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0) goto bad;
 if (!connect(fd, (const struct sockaddr *)addr, sizeof *addr)) return fd;
 if (errno != EINPROGRESS && errno != EWOULDBLOCK) goto bad;
 while (running(c, end)) {
  struct pollfd p = {fd, POLLOUT, 0};
  int n = poll(&p, 1, WAIT_MS);
  if (n < 0 && errno != EINTR) goto bad;
  if (n <= 0) continue;
  int err = 0;
  socklen_t size = sizeof err;
  if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &size) || err || !(p.revents & POLLOUT)) goto bad;
  return fd;
 }
bad:
 close(fd);
 return -1;
}

static bool wait_tls(Conn *k, u32 wanted) {
 u32 events = 0;
 Result r = sslConnectionPoll(&k->tls, wanted | SslPollEvent_Except, &events, WAIT_MS);
 if (R_FAILED(r) && !would_block(r)) return false;
 if (events & SslPollEvent_Except) return false;
 svcSleepThread(1000000); /* readiness can stay asserted; do not spin */
 return true;
}

static void tls_close(void *ctx, void *conn) {
 Conn *k = conn;
 (void)ctx;
 if (!k) return;
 if (k->returned >= 0 && k->returned != k->fd) close(k->returned);
 if (k->have_tls) sslConnectionClose(&k->tls);
 if (k->have_ssl) sslContextClose(&k->ssl);
 if (k->fd >= 0) close(k->fd);
 free(k);
}

static bool tls_setup(Conn *k, const char *host) {
 const u32 verify = SslVerifyOption_PeerCa | SslVerifyOption_HostName | SslVerifyOption_DateCheck;
 u32 set = 0;
 if (R_FAILED(sslCreateContext(&k->ssl, SslVersion_TlsV12 | SslVersion_TlsV13))) return false;
 k->have_ssl = true;
 if (R_FAILED(sslContextCreateConnection(&k->ssl, &k->tls))) return false;
 k->have_tls = true;
 if (R_FAILED(sslConnectionSetOption(&k->tls, SslOptionType_DoNotCloseSocket, true))) return false;
 errno = 0;
 k->returned = socketSslConnectionSetSocketDescriptor(&k->tls, k->fd);
 if (k->returned < 0 && errno != ENOENT) return false;
 if (R_FAILED(sslConnectionSetHostName(&k->tls, host, (u32)strlen(host)))) return false;
 if (R_FAILED(sslConnectionSetVerifyOption(&k->tls, verify))) return false;
 if (R_FAILED(sslConnectionGetVerifyOption(&k->tls, &set)) || (set & verify) != verify) return false;
 return R_SUCCEEDED(sslConnectionSetIoMode(&k->tls, SslIoMode_NonBlocking));
}

static PlzHttpsError tls_open(void *ctx, const char *host, uint32_t ms, void **out) {
 PlzHttpsClient *c = ctx;
 uint64_t end = clock_ms(c) + ms;
 struct sockaddr_in addr[ADDRESSES];
 unsigned count;
 PlzHttpsError e = resolve(c, host, end, addr, &count);
 if (e) return e;
 Conn *k = calloc(1, sizeof *k);
 if (!k) return PLZ_HTTPS_MEMORY;
 k->fd = k->returned = -1;
 for (unsigned i = 0; i < count && k->fd < 0 && running(c, end); i++) {
  uint64_t now = clock_ms(c);
  k->fd = tcp_connect(c, &addr[i], now + (end - now) / (count - i)); /* leave time for the rest */
 }
 if (k->fd < 0) { e = running(c, end) ? PLZ_HTTPS_CONNECT : ended(c); goto fail; }
 e = PLZ_HTTPS_TLS;
 if (!tls_setup(k, host)) goto fail;
 for (;;) {
  if (!running(c, end)) { e = ended(c); goto fail; }
  Result r = sslConnectionDoHandshake(&k->tls, NULL, NULL, NULL, 0);
  if (R_SUCCEEDED(r)) break;
  if (!would_block(r) || !wait_tls(k, SslPollEvent_Read | SslPollEvent_Write)) goto fail;
 }
 *out = k;
 return PLZ_HTTPS_OK;
fail:
 tls_close(c, k);
 return e;
}

static PlzHttpsError tls_write(void *ctx, void *conn, const void *data, size_t size, uint32_t ms, size_t *done) {
 PlzHttpsClient *c = ctx;
 Conn *k = conn;
 uint64_t end = clock_ms(c) + ms;
 if (size > 16384) size = 16384;
 while (running(c, end)) {
  u32 n = 0;
  Result r = sslConnectionWrite(&k->tls, data, (u32)size, &n);
  if (R_SUCCEEDED(r)) { *done = n; return n && n <= size ? PLZ_HTTPS_OK : PLZ_HTTPS_NETWORK; }
  if (!would_block(r) || !wait_tls(k, SslPollEvent_Write)) return PLZ_HTTPS_NETWORK;
 }
 return ended(c);
}

static PlzHttpsError tls_read(void *ctx, void *conn, void *data, size_t cap, uint32_t ms, size_t *got) {
 PlzHttpsClient *c = ctx;
 Conn *k = conn;
 uint64_t end = clock_ms(c) + ms;
 while (running(c, end)) {
  u32 n = 0;
  Result r = sslConnectionRead(&k->tls, data, (u32)cap, &n);
  if (R_SUCCEEDED(r)) { *got = n; return n <= cap ? PLZ_HTTPS_OK : PLZ_HTTPS_NETWORK; }
  if (!would_block(r) || !wait_tls(k, SslPollEvent_Read)) return PLZ_HTTPS_NETWORK;
 }
 return ended(c);
}

static void progress(void *ctx, PlzHttpsStage stage, uint64_t received, uint64_t total) {
 PlzHttpsClient *c = ctx;
 atomic_store_explicit(&c->received, received, memory_order_relaxed);
 atomic_store_explicit(&c->total, total, memory_order_relaxed);
 atomic_store_explicit(&c->stage, (unsigned)stage, memory_order_relaxed);
}

static void work(void *arg) {
 PlzHttpsClient *c = arg;
 const PlzHttpsTransport t = {c, tls_open, tls_write, tls_read, tls_close, stopped, clock_ms, progress};
 Thread watcher;
 c->response.error = PLZ_HTTPS_SERVICE;
 if (stopped(c)) c->response.error = PLZ_HTTPS_CANCELLED;
 else if (R_SUCCEEDED(socketInitializeDefault())) {
  if (R_SUCCEEDED(sslInitialize(1))) {
   if (R_SUCCEEDED(threadCreate(&watcher, dns_watch, c, NULL, 0x8000, 0x2d, -2))) {
    if (R_SUCCEEDED(threadStart(&watcher))) {
     plz_https_perform(&t, &c->request, &c->response);
     atomic_store_explicit(&c->watch_exit, true, memory_order_release);
     (void)threadWaitForExit(&watcher);
    }
    (void)threadClose(&watcher);
   }
   sslExit();
  }
  socketExit();
 }
 /* Published only after every owned service is released. */
 atomic_store_explicit(&c->done, true, memory_order_release);
}

static void drop_copy(PlzHttpsClient *c) {
 if (c->copy) plz_https_wipe(c->copy, c->copy_size);
 free(c->copy);
 c->copy = NULL;
 memset(&c->request, 0, sizeof c->request);
 memset(c->headers, 0, sizeof c->headers);
}

static char *put(char **at, const void *s, size_t n) {
 char *p = *at;
 if (n) memcpy(p, s, n);
 *at += n;
 return p;
}

static bool copy_request(PlzHttpsClient *c, const PlzHttpsRequest *r) {
 size_t n = strlen(r->url) + 1 + r->body_size + (r->download_path ? strlen(r->download_path) + 1 : 0);
 for (size_t i = 0; i < r->header_count; i++) n += strlen(r->headers[i].name) + strlen(r->headers[i].value) + 2;
 char *at = c->copy = malloc(n);
 if (!at) return false;
 c->copy_size = n;
 c->request = *r;
 c->request.url = put(&at, r->url, strlen(r->url) + 1);
 if (r->download_path) c->request.download_path = put(&at, r->download_path, strlen(r->download_path) + 1);
 for (size_t i = 0; i < r->header_count; i++) {
  c->headers[i].name = put(&at, r->headers[i].name, strlen(r->headers[i].name) + 1);
  c->headers[i].value = put(&at, r->headers[i].value, strlen(r->headers[i].value) + 1);
 }
 c->request.headers = c->headers;
 c->request.body = put(&at, r->body, r->body_size);
 if (r->sha256) { memcpy(c->digest, r->sha256, sizeof c->digest); c->request.sha256 = c->digest; }
 return true;
}

PlzHttpsClient *plz_https_client_new(void) {
 PlzHttpsClient *c = calloc(1, sizeof *c);
 if (!c) return NULL;
 atomic_init(&c->stop, false);
 atomic_init(&c->done, false);
 atomic_init(&c->watch_exit, false);
 atomic_init(&c->stage, PLZ_HTTPS_IDLE);
 atomic_init(&c->dns_handle, 0);
 atomic_init(&c->received, 0);
 atomic_init(&c->total, 0);
 atomic_init(&c->dns_deadline, 0);
 return c;
}

bool plz_https_start(PlzHttpsClient *c, const PlzHttpsRequest *r) {
 if (!c || c->started || !plz_https_request_valid(r) || !copy_request(c, r)) return false;
 atomic_store(&c->stop, false);
 atomic_store(&c->done, false);
 atomic_store(&c->watch_exit, false);
 progress(c, PLZ_HTTPS_STARTING, 0, 0);
 if (R_SUCCEEDED(threadCreate(&c->worker, work, c, NULL, 0x20000, 0x2d, -2))) {
  if (R_SUCCEEDED(threadStart(&c->worker))) return c->started = true;
  (void)threadClose(&c->worker);
 }
 progress(c, PLZ_HTTPS_IDLE, 0, 0);
 drop_copy(c);
 return false;
}

PlzHttpsStatus plz_https_poll(const PlzHttpsClient *c) {
 PlzHttpsStatus s = {PLZ_HTTPS_IDLE, 0, 0};
 if (!c || !c->started) return s;
 bool done = atomic_load_explicit(&c->done, memory_order_acquire);
 s.stage = done ? PLZ_HTTPS_DONE : (PlzHttpsStage)atomic_load_explicit(&c->stage, memory_order_relaxed);
 s.received = atomic_load_explicit(&c->received, memory_order_relaxed);
 s.total = atomic_load_explicit(&c->total, memory_order_relaxed);
 return s;
}

void plz_https_cancel(PlzHttpsClient *c) { if (c) atomic_store_explicit(&c->stop, true, memory_order_relaxed); }

bool plz_https_take(PlzHttpsClient *c, PlzHttpsResponse *out) {
 if (!c || !out || !c->started || !atomic_load_explicit(&c->done, memory_order_acquire)) return false;
 (void)threadWaitForExit(&c->worker); /* already past its last statement */
 (void)threadClose(&c->worker);
 c->started = false;
 *out = c->response;
 memset(&c->response, 0, sizeof c->response);
 drop_copy(c);
 return true;
}

void plz_https_client_free(PlzHttpsClient *c) {
 if (!c) return;
 if (c->started) {
  plz_https_cancel(c);
  (void)threadWaitForExit(&c->worker);
  (void)threadClose(&c->worker);
  plz_https_response_clear(&c->response);
  drop_copy(c);
 }
 free(c);
}
