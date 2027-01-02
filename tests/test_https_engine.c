/* SPDX-License-Identifier: ISC
 * Real request engine and parser over a scripted transport; no network. */
#include "../src/net/https_engine.h"
#include "../src/net/http_response.h"
#include "../src/core/sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)
#define FILE_NAME "build-host/https_engine_test.tmp"

typedef struct {
 const char *reply[8]; size_t length[8];
 char host[8][64], sent[8][16384]; size_t sent_size[8];
 int opened, closed; size_t at, step;
 uint64_t now, per_read; int cancel_after, calls;
 PlzHttpsError open_error;
} Net;
static PlzHttpsError net_open(void *x, const char *h, uint32_t ms, void **c) {
 Net *n = x; CHECK(ms && n->opened < 8 && n->opened == n->closed);
 if (n->open_error) return n->open_error;
 strcpy(n->host[n->opened], h); n->at = 0; *c = &n->reply[n->opened++]; return PLZ_HTTPS_OK;
}
static PlzHttpsError net_write(void *x, void *c, const void *d, size_t s, uint32_t ms, size_t *done) {
 Net *n = x; int i = n->opened - 1; (void)c; CHECK(ms);
 if (s > 7) s = 7; /* partial writes */
 CHECK(n->sent_size[i] + s < sizeof n->sent[i]); memcpy(n->sent[i] + n->sent_size[i], d, s); n->sent_size[i] += s; *done = s; return PLZ_HTTPS_OK;
}
static PlzHttpsError net_read(void *x, void *c, void *d, size_t cap, uint32_t ms, size_t *got) {
 Net *n = x; int i = n->opened - 1; (void)c; CHECK(ms);
 size_t left = n->length[i] - n->at, s = n->step && n->step < left ? n->step : left; if (s > cap) s = cap;
 memcpy(d, n->reply[i] + n->at, s); n->at += s; *got = s; n->now += n->per_read; return PLZ_HTTPS_OK;
}
static void net_close(void *x, void *c) { (void)c; ((Net *)x)->closed++; }
static bool net_cancelled(void *x) { Net *n = x; return n->cancel_after && ++n->calls >= n->cancel_after; }
static uint64_t net_now(void *x) { return ((Net *)x)->now; }
static void net_progress(void *x, PlzHttpsStage s, uint64_t r, uint64_t t) { (void)x; (void)s; CHECK(!t || r <= t); }

static Net net;
static PlzHttpsResponse res;
static PlzHttpsRequest get(const char *url) { return (PlzHttpsRequest){.url = url, .max_response = 1 << 20}; }
static void reset(const char *a, const char *b) {
 size_t step = net.step; memset(&net, 0, sizeof net); net.step = step;
 net.reply[0] = a; net.length[0] = strlen(a); if (b) { net.reply[1] = b; net.length[1] = strlen(b); }
}
static PlzHttpsError run(const PlzHttpsRequest *r) {
 PlzHttpsTransport t = {&net, net_open, net_write, net_read, net_close, net_cancelled, net_now, net_progress};
 plz_https_response_clear(&res); plz_https_perform(&t, r, &res);
 CHECK(net.opened == net.closed); CHECK(!res.error || (!res.body && !res.body_size)); return res.error;
}
static bool exists(void) { FILE *f = fopen(FILE_NAME, "rb"); if (f) fclose(f); return f != NULL; }
#define U "https://api.example.com/v1?q=a"
#define H "HTTP/1.1 200 OK\r\n"

static void urls(void) {
 static const char *const bad[] = {NULL, "", "http://example.com/", "https://example.com", "https://localhost/", "https://127.0.0.1/", "https://[::1]/", "https://a.com:444/", "https://u@a.com/", "https://a..com/", "https://.a.com/", "https://a.com./", "https://a-.com/", "https://-a.com/", "https://a.com-/", "https://a.com/x y", "https://a.com/\r\nX: y", "https://a.com/#f", "https://a.com?x=1", "https://a_b.com/", "https://a.com\\@b.com/"};
 char host[PLZ_HTTPS_HOST_CAP]; const char *path;
 for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) CHECK(!plz_https_url(bad[i], host, &path));
 CHECK(plz_https_url("https://API.Example-1.com/a?b=%20", host, &path) && !strcmp(host, "api.example-1.com") && !strcmp(path, "/a?b=%20"));
 char longest[PLZ_HTTPS_URL_CAP + 1]; memset(longest, 'a', sizeof longest - 1); longest[sizeof longest - 1] = 0; memcpy(longest, "https://a.com/", 14);
 CHECK(!plz_https_url(longest, host, &path)); longest[sizeof longest - 2] = 0; CHECK(plz_https_url(longest, host, &path));
}
static void invalid_requests(void) {
 PlzHttpsHeader h = {"X-Test", "ok"}; PlzHttpsRequest r = get(U); r.headers = &h; r.header_count = 1; CHECK(plz_https_request_valid(&r));
 h.value = "a\r\nEvil: 1"; CHECK(!plz_https_request_valid(&r)); h.value = "ok";
 h.name = "Host"; CHECK(!plz_https_request_valid(&r)); h.name = "Content-Length"; CHECK(!plz_https_request_valid(&r)); h.name = "bad name"; CHECK(!plz_https_request_valid(&r)); h.name = "";  CHECK(!plz_https_request_valid(&r));
 r = get(U); r.max_response = 0; CHECK(!plz_https_request_valid(&r)); r.max_response = PLZ_HTTPS_MEMORY_MAX + 1u; CHECK(!plz_https_request_valid(&r)); r.download_path = FILE_NAME; CHECK(plz_https_request_valid(&r));
 r.method = PLZ_HTTPS_POST; CHECK(!plz_https_request_valid(&r));
 r = get(U); r.body = "x"; r.body_size = 1; CHECK(!plz_https_request_valid(&r)); r.method = PLZ_HTTPS_POST; CHECK(plz_https_request_valid(&r)); r.max_redirects = 1; CHECK(!plz_https_request_valid(&r));
 reset(H, NULL); r = get("http://a.com/"); CHECK(run(&r) == PLZ_HTTPS_INVALID && !net.opened);
}
static void bodies(void) {
 static const char chunked[] = H "Content-Type: application/json\r\nTransfer-Encoding: chunked\r\n\r\n4;x=y\r\nWiki\r\n5\r\npedia\r\n0\r\nT: v\r\n\r\n";
 static const char sized[] = "HTTP/1.1 100 Continue\r\n\r\n" H "content-length:  9 \r\n\r\nWikipedia";
 for (size_t step = 0; step < 6; step++) for (int k = 0; k < 2; k++) {
  net.step = step; reset(k ? chunked : sized, NULL); PlzHttpsRequest r = get(U);
  CHECK(run(&r) == PLZ_HTTPS_OK && res.status == 200 && res.body_size == 9 && res.received == 9 && !strcmp((char *)res.body, "Wikipedia"));
  if (k) CHECK(!strcmp(res.content_type, "application/json"));
 }
 CHECK(!strncmp(net.sent[0], "GET /v1?q=a HTTP/1.1\r\nHost: api.example.com\r\n", 45) && strstr(net.sent[0], "Connection: close\r\n"));
 /* Every truncation fails: a cut response is never reported as complete. */
 net.step = 0;
 for (int k = 0; k < 2; k++) { const char *s = k ? chunked : sized; for (size_t n = 0; n < strlen(s); n++) { reset(s, NULL); net.length[0] = n; PlzHttpsRequest r = get(U); CHECK(run(&r) == PLZ_HTTPS_NETWORK); } }
 reset("HTTP/1.1 204 No Content\r\n\r\n", NULL); PlzHttpsRequest r = get(U); CHECK(run(&r) == PLZ_HTTPS_OK && res.status == 204 && !res.body);
 reset("HTTP/1.1 429 Too Many\r\nRetry-After: 17\r\nContent-Length: 2\r\n\r\n{}", NULL); CHECK(run(&r) == PLZ_HTTPS_OK && res.status == 429 && res.retry_after == 17 && res.body_size == 2);
 static const char *const bad[] = {
  "HTTP/1.0 200 OK\r\nContent-Length: 0\r\n\r\n", "HTTP/1.1 200 OK\nContent-Length: 0\n\n", H "\r\nno framing", H "Content-Length: 1\r\nContent-Length: 1\r\n\r\na",
  H "Content-Length: 1\r\nTransfer-Encoding: chunked\r\n\r\n", H "Content-Length: -1\r\n\r\n", H "Content-Length: 1\r\nContent-Encoding: gzip\r\n\r\na", H "Transfer-Encoding: gzip, chunked\r\n\r\n",
  H "Transfer-Encoding: chunked\r\n\r\nzz\r\n", H "Transfer-Encoding: chunked\r\n\r\n1\r\nab\r\n", H " folded: x\r\n\r\n", H "Bad Name: x\r\n\r\n", "HTTP/1.1 101 Switch\r\n\r\n", "HTTP/1.1 20x OK\r\n\r\n", H "Transfer-Encoding: chunked\r\n\r\nFFFFFFFFFFFFFFFFF\r\n"};
 for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) { reset(bad[i], NULL); PlzHttpsRequest q = get(U); CHECK(run(&q) == PLZ_HTTPS_PROTOCOL); }
 char *huge = malloc(PLZ_HTTP_HEADERS_MAX + 4096); strcpy(huge, H); size_t at = strlen(huge); while (at < PLZ_HTTP_HEADERS_MAX + 2000) { memcpy(huge + at, "A: bbbbbbbbbbbb\r\n", 17); at += 17; } huge[at] = 0;
 reset(huge, NULL); CHECK(run(&r) == PLZ_HTTPS_PROTOCOL); free(huge);
}
static void limits(void) {
 PlzHttpsRequest r = get(U); r.max_response = 4;
 reset(H "Content-Length: 5\r\n\r\nabcde", NULL); CHECK(run(&r) == PLZ_HTTPS_TOO_LARGE);
 reset(H "Transfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n2\r\nde\r\n0\r\n\r\n", NULL); CHECK(run(&r) == PLZ_HTTPS_TOO_LARGE);
 reset(H "Content-Length: 4\r\n\r\nabcd", NULL); CHECK(run(&r) == PLZ_HTTPS_OK);
 /* A slow drip makes progress on every read, yet the total limit still ends it. */
 r = get(U); r.total_ms = 1000; net.step = 1; reset(H "Content-Length: 4\r\n\r\nabcd", NULL); net.per_read = 100; CHECK(run(&r) == PLZ_HTTPS_TIMEOUT);
 net.step = 0;
 for (int i = 1; i < 8; i++) { reset(H "Content-Length: 4\r\n\r\nabcd", NULL); net.cancel_after = i; r = get(U); CHECK(run(&r) == PLZ_HTTPS_CANCELLED); }
 reset(H, NULL); net.open_error = PLZ_HTTPS_TLS; CHECK(run(&r) == PLZ_HTTPS_TLS && !net.sent_size[0]);
}
static void sending(void) {
 PlzHttpsHeader h[] = {{"Authorization", "Bearer synthetic"}, {"Accept", "application/json"}};
 PlzHttpsRequest r = get(U); r.method = PLZ_HTTPS_POST; r.headers = h; r.header_count = 2; r.body = "a=1&b=2"; r.body_size = 7;
 reset("HTTP/1.1 201 Created\r\nContent-Length: 0\r\n\r\n", NULL); CHECK(run(&r) == PLZ_HTTPS_OK && res.status == 201);
 CHECK(strstr(net.sent[0], "Authorization: Bearer synthetic\r\n") && strstr(net.sent[0], "Content-Length: 7\r\n") && !strcmp(strstr(net.sent[0], "\r\n\r\n"), "\r\n\r\na=1&b=2"));
 r.method = PLZ_HTTPS_PUT; r.body = NULL; r.body_size = 0; reset("HTTP/1.1 204 N\r\n\r\n", NULL); CHECK(run(&r) == PLZ_HTTPS_OK && strstr(net.sent[0], "Content-Length: 0\r\n"));
}
static void redirects(void) {
 PlzHttpsHeader h[] = {{"Authorization", "Bearer synthetic"}, {"Accept", "text/plain"}};
 PlzHttpsRequest r = get(U); r.headers = h; r.header_count = 2;
 static const char ok[] = H "Content-Length: 2\r\n\r\nok";
 static const char cross[] = "HTTP/1.1 302 Found\r\nLocation: https://files.example.net/x?y\r\nContent-Length: 4\r\n\r\njunk";
 reset(cross, ok); CHECK(run(&r) == PLZ_HTTPS_OK && res.status == 302 && net.opened == 1);
 r.max_redirects = 1; reset(cross, ok); CHECK(run(&r) == PLZ_HTTPS_OK && res.status == 200 && !strcmp((char *)res.body, "ok") && !strcmp(net.host[1], "files.example.net"));
 CHECK(strstr(net.sent[0], "Authorization") && !strstr(net.sent[1], "Authorization") && strstr(net.sent[1], "Accept: text/plain") && !strncmp(net.sent[1], "GET /x?y ", 9));
 reset("HTTP/1.1 301 M\r\nLocation: /next\r\nContent-Length: 0\r\n\r\n", ok); CHECK(run(&r) == PLZ_HTTPS_OK && !strncmp(net.sent[1], "GET /next ", 10) && strstr(net.sent[1], "Authorization"));
 reset(cross, cross); CHECK(run(&r) == PLZ_HTTPS_REDIRECT && net.opened == 2);
 static const char *const bad[] = {"http://files.example.net/x", "//evil.example/x", "https://127.0.0.1/", "relative"};
 for (size_t i = 0; i < 4; i++) { char s[256]; snprintf(s, sizeof s, "HTTP/1.1 302 F\r\nLocation: %s\r\nContent-Length: 0\r\n\r\n", bad[i]); reset(s, ok); CHECK(run(&r) == PLZ_HTTPS_REDIRECT && net.opened == 1); }
 reset("HTTP/1.1 302 F\r\nContent-Length: 0\r\n\r\n", ok); CHECK(run(&r) == PLZ_HTTPS_REDIRECT);
}
static void downloads(void) {
 unsigned char sha[32]; PlzSha256 s; plz_sha256_init(&s); plz_sha256_update(&s, "payload", 7); plz_sha256_final(&s, sha);
 static const char ok[] = H "Content-Length: 7\r\n\r\npayload";
 remove(FILE_NAME); PlzHttpsRequest r = get(U); r.download_path = FILE_NAME; r.sha256 = sha; r.max_redirects = 1; net.step = 3;
 reset("HTTP/1.1 302 F\r\nLocation: https://b.example.com/f\r\nContent-Length: 3\r\n\r\nbad", ok); CHECK(run(&r) == PLZ_HTTPS_OK && !res.body && res.received == 7 && !memcmp(res.sha256, sha, 32));
 char b[16] = {0}; FILE *f = fopen(FILE_NAME, "rb"); CHECK(f && fread(b, 1, 15, f) == 7 && !strcmp(b, "payload")); fclose(f);
 /* An existing file is neither overwritten nor removed. */
 reset(ok, NULL); CHECK(run(&r) == PLZ_HTTPS_FILE && exists()); remove(FILE_NAME);
 sha[0] ^= 1; reset(ok, NULL); CHECK(run(&r) == PLZ_HTTPS_DIGEST && !exists()); sha[0] ^= 1;
 reset(ok, NULL); net.length[0]--; CHECK(run(&r) == PLZ_HTTPS_NETWORK && !exists());
 reset("HTTP/1.1 404 No\r\nContent-Length: 7\r\n\r\npayload", NULL); CHECK(run(&r) == PLZ_HTTPS_HTTP_STATUS && res.status == 404 && !exists());
 for (int i = 1; i < 40; i++) { reset(ok, NULL); net.cancel_after = i; if (run(&r) == PLZ_HTTPS_OK) { CHECK(exists()); remove(FILE_NAME); } else CHECK(res.error == PLZ_HTTPS_CANCELLED && !exists()); }
 r.sha256 = NULL; reset(H "Content-Length: 0\r\n\r\n", NULL); CHECK(run(&r) == PLZ_HTTPS_OK && exists()); remove(FILE_NAME);
}
int main(void) {
 urls(); invalid_requests(); bodies(); limits(); sending(); redirects(); downloads();
 for (int e = 0; e <= PLZ_HTTPS_CANCELLED; e++) CHECK(strcmp(plz_https_error_text((PlzHttpsError)e), "Unknown error"));
 plz_https_response_clear(&res); puts("https engine: ok"); return 0;
}
