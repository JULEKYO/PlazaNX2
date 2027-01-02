/* SPDX-License-Identifier: ISC
 * The real console worker compiled against a recording SDK stub. This proves
 * ordering, cleanup and cancellation, not that networking works on a console. */
#include "../src/net/https_client.h"
#include <switch.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <errno.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#undef CHECK
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)
#define BLOCK MAKERESULT(123, 204)
enum { NONE, NO_SOCKET, NO_SSL, NO_DNS, PRIVATE, NO_CONNECT, BAD_VERIFY, BAD_CERT, BLOCKED_DNS, BLOCKED_HANDSHAKE, BLOCKED_READ, FIRST_ADDRESS };
static int fault;
static atomic_int sockets, services, contexts, tls, fds, threads, lists, dns_cancel, connects;
static atomic_bool handshaken;
static char request[1024]; static size_t written, offset; static int stall;
static const char *reply;

u64 armGetSystemTick(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u64)t.tv_sec * 1000000000u + (u64)t.tv_nsec; }
u64 armTicksToNs(u64 t) { return t; }
void svcSleepThread(int64_t ns) { struct timespec t = {0, (long)(ns > 1000000 ? 1000000 : ns)}; nanosleep(&t, NULL); }
static void *enter(void *p) { Thread *t = p; t->entry(t->arg); return NULL; }
Result threadCreate(Thread *t, void (*f)(void *), void *a, void *m, size_t s, int p, int c) { (void)m; (void)p; CHECK(s >= 0x8000 && c == -2); t->entry = f; t->arg = a; threads++; return 0; }
Result threadStart(Thread *t) { return pthread_create(&t->id, NULL, enter, t) ? 1 : 0; }
Result threadWaitForExit(Thread *t) { CHECK(!pthread_join(t->id, NULL)); return 0; }
Result threadClose(Thread *t) { (void)t; threads--; return 0; }
Result socketInitializeDefault(void) { if (fault == NO_SOCKET) return 1; sockets++; return 0; }
void socketExit(void) { CHECK(!services && !fds); sockets--; }
Result sslInitialize(u32 n) { CHECK(n == 1 && sockets == 1); if (fault == NO_SSL) return 1; services++; return 0; }
void sslExit(void) { CHECK(!contexts && !tls && threads == 1); services--; }
void resolverSetEnableServiceDiscovery(bool on) { CHECK(!on); }
u32 resolverGetCancelHandle(void) { return 9; }
Result resolverCancel(u32 h) { CHECK(h == 9); dns_cancel++; return 0; }
static struct sockaddr_in addr[2]; static struct addrinfo info[2];
int stub_getaddrinfo(const char *h, const char *p, const struct addrinfo *hint, struct addrinfo **out) {
 CHECK(!strcmp(h, "api.example.com") && !strcmp(p, "443") && hint->ai_family == AF_INET);
 if (fault == NO_DNS) return 1;
 if (fault == BLOCKED_DNS) { while (!dns_cancel) svcSleepThread(1000000); return 1; }
 for (int i = 0; i < 2; i++) { addr[i].sin_family = AF_INET; addr[i].sin_addr.s_addr = ntohl(fault == PRIVATE ? 0xC0A80001u + (unsigned)i : 0x08080808u + (unsigned)i); info[i] = (struct addrinfo){.ai_family = AF_INET, .ai_addrlen = sizeof addr[i], .ai_addr = (struct sockaddr *)&addr[i], .ai_next = i ? NULL : &info[1]}; }
 lists++; *out = info; return 0;
}
void stub_freeaddrinfo(struct addrinfo *p) { CHECK(p == info); lists--; }
int stub_socket(int a, int b, int c) { CHECK(a == AF_INET && b == SOCK_STREAM && c == IPPROTO_TCP); fds++; return 1000; }
int stub_fcntl(int f, int c, int v) { (void)c; CHECK(f == 1000 && v); return 0; }
int stub_connect(int f, const struct sockaddr *a, socklen_t n) { const struct sockaddr_in *v = (const void *)a; CHECK(f == 1000 && n == sizeof *v && v->sin_port == htons(443)); connects++; if (fault == NO_CONNECT || (fault == FIRST_ADDRESS && connects == 1)) { errno = ECONNREFUSED; return -1; } errno = EINPROGRESS; return -1; }
int stub_poll(struct pollfd *p, unsigned n, int ms) { CHECK(n == 1 && ms <= 100); p->revents = POLLOUT; return 1; }
int stub_getsockopt(int f, int l, int o, void *v, socklen_t *n) { (void)f; (void)l; (void)o; (void)n; *(int *)v = 0; return 0; }
int stub_close(int f) { CHECK(f == 1000 && !tls); fds--; return 0; }
Result sslCreateContext(SslContext *c, u32 v) { (void)c; CHECK(v == (SslVersion_TlsV12 | SslVersion_TlsV13)); contexts++; return 0; }
void sslContextClose(SslContext *c) { (void)c; CHECK(!tls); contexts--; }
Result sslContextCreateConnection(SslContext *c, SslConnection *k) { (void)c; memset(k, 0, sizeof *k); tls++; handshaken = false; return 0; }
void sslConnectionClose(SslConnection *k) { (void)k; tls--; }
Result sslConnectionSetOption(SslConnection *k, int o, bool v) { k->bound = o == SslOptionType_DoNotCloseSocket && v; return 0; }
int socketSslConnectionSetSocketDescriptor(SslConnection *k, int f) { CHECK(k->bound && f == 1000); errno = ENOENT; return -1; }
Result sslConnectionSetHostName(SslConnection *k, const char *h, u32 n) { (void)k; CHECK(n == 15 && !memcmp(h, "api.example.com", 15)); return 0; }
Result sslConnectionSetVerifyOption(SslConnection *k, u32 v) { CHECK(v == 7); k->verify = fault == BAD_VERIFY ? 3 : v; return 0; }
Result sslConnectionGetVerifyOption(SslConnection *k, u32 *v) { *v = k->verify; return 0; }
Result sslConnectionSetIoMode(SslConnection *k, int m) { (void)k; CHECK(m == SslIoMode_NonBlocking); return 0; }
Result sslConnectionDoHandshake(SslConnection *k, u32 *a, u32 *b, void *c, u32 d) { (void)a; (void)b; (void)c; (void)d; CHECK(k->verify == 7); if (fault == BAD_CERT) return 5; if (fault == BLOCKED_HANDSHAKE || stall++ < 2) return BLOCK; handshaken = true; return 0; }
Result sslConnectionPoll(SslConnection *k, u32 e, u32 *out, u32 ms) { (void)k; CHECK(ms <= 100); *out = e & ~(u32)SslPollEvent_Except; return 0; }
Result sslConnectionWrite(SslConnection *k, const void *d, u32 n, u32 *done) { (void)k; CHECK(handshaken); if (stall++ % 2) return BLOCK; if (n > 20) n = 20; CHECK(written + n < sizeof request); memcpy(request + written, d, n); written += n; *done = n; return 0; }
Result sslConnectionRead(SslConnection *k, void *d, u32 cap, u32 *got) { (void)k; CHECK(handshaken); if (fault == BLOCKED_READ || stall++ % 2) return BLOCK; size_t n = strlen(reply) - offset; if (n > 9) n = 9; if (n > cap) n = cap; memcpy(d, reply + offset, n); offset += n; *got = (u32)n; return 0; }

static void clean(void) { CHECK(!sockets && !services && !contexts && !tls && !fds && !threads && !lists); }
static PlzHttpsResponse go(int f, uint32_t idle, bool cancel) {
 fault = f; written = offset = 0; stall = 0; dns_cancel = connects = 0; memset(request, 0, sizeof request);
 reply = "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello";
 PlzHttpsClient *c = plz_https_client_new(); CHECK(c && plz_https_poll(c).stage == PLZ_HTTPS_IDLE);
 char url[] = "https://api.example.com/a", value[] = "Bearer synthetic"; PlzHttpsHeader h = {"Authorization", value};
 PlzHttpsRequest r = {.url = url, .headers = &h, .header_count = 1, .max_response = 100, .idle_ms = idle};
 PlzHttpsResponse out;
 CHECK(!plz_https_take(c, &out) && plz_https_start(c, &r)); memset(url, 'x', sizeof url - 1); memset(value, 'x', sizeof value - 1); r.url = "https://api.example.com/b";
 CHECK(!plz_https_start(c, &r)); /* busy */
 if (cancel) { for (int i = 0; i < 20; i++) svcSleepThread(1000000); plz_https_cancel(c); }
 while (plz_https_poll(c).stage != PLZ_HTTPS_DONE) svcSleepThread(1000000);
 CHECK(!sockets && !services && !fds); /* released before DONE is visible */
 CHECK(plz_https_take(c, &out) && !plz_https_take(c, &out)); clean();
 plz_https_client_free(c); return out;
}
static void expect(int f, uint32_t idle, bool cancel, PlzHttpsError e) { PlzHttpsResponse r = go(f, idle, cancel); if (r.error != e) fprintf(stderr, "fault %d: got %s\n", f, plz_https_error_text(r.error)); CHECK(r.error == e && !r.body); plz_https_response_clear(&r); }
int main(void) {
 PlzHttpsResponse r = go(NONE, 0, false); CHECK(!r.error && r.status == 200 && r.body_size == 5 && !memcmp(r.body, "hello", 5)); plz_https_response_clear(&r);
 CHECK(!strncmp(request, "GET /a HTTP/1.1\r\n", 17) && strstr(request, "Authorization: Bearer synthetic\r\n"));
 r = go(FIRST_ADDRESS, 0, false); CHECK(!r.error && connects == 2); plz_https_response_clear(&r);
 expect(NO_SOCKET, 0, false, PLZ_HTTPS_SERVICE); expect(NO_SSL, 0, false, PLZ_HTTPS_SERVICE);
 expect(NO_DNS, 0, false, PLZ_HTTPS_DNS); expect(PRIVATE, 0, false, PLZ_HTTPS_DNS); CHECK(!connects);
 expect(NO_CONNECT, 0, false, PLZ_HTTPS_CONNECT); CHECK(connects == 2);
 expect(BAD_VERIFY, 0, false, PLZ_HTTPS_TLS); CHECK(!written);
 expect(BAD_CERT, 0, false, PLZ_HTTPS_TLS); CHECK(!written);
 expect(BLOCKED_DNS, 100, false, PLZ_HTTPS_TIMEOUT); CHECK(dns_cancel);
 expect(BLOCKED_HANDSHAKE, 100, false, PLZ_HTTPS_TIMEOUT); CHECK(!written); expect(BLOCKED_READ, 100, false, PLZ_HTTPS_TIMEOUT);
 expect(BLOCKED_DNS, 0, true, PLZ_HTTPS_CANCELLED); expect(BLOCKED_HANDSHAKE, 0, true, PLZ_HTTPS_CANCELLED); expect(BLOCKED_READ, 0, true, PLZ_HTTPS_CANCELLED);
 /* Free while a request is running. */
 fault = BLOCKED_READ; PlzHttpsClient *c = plz_https_client_new(); PlzHttpsRequest q = {.url = "https://api.example.com/a", .max_response = 9}; CHECK(plz_https_start(c, &q)); plz_https_client_free(c); clean();
 puts("https client: ok"); return 0;
}
