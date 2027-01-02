/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "https_engine.h"
#include "http_response.h"
#include "../core/sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DEFAULT_IDLE_MS 15000u
#define AGENT "Plaza-NX2"

void plz_https_wipe(void *p, size_t n) {
 volatile unsigned char *v = p;
 while (n--) *v++ = 0;
}

void plz_https_response_clear(PlzHttpsResponse *r) {
 if (!r) return;
 if (r->body) plz_https_wipe(r->body, r->body_size);
 free(r->body);
 memset(r, 0, sizeof *r);
}

bool plz_https_url(const char *url, char host[PLZ_HTTPS_HOST_CAP], const char **path) {
 if (!url || strncmp(url, "https://", 8)) return false;
 const char *s = url + 8;
 size_t n = 0, label = 0;
 bool dot = false, letter = false; /* letter: in the last label, so no IP literals */
 for (; s[n] && s[n] != '/' && s[n] != '?'; n++) {
  char c = s[n];
  if (n + 1 >= PLZ_HTTPS_HOST_CAP) return false;
  if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  if (c == '.') {
   if (!label || s[n - 1] == '-') return false;
   dot = true; letter = false; label = 0;
  } else {
   bool alpha = c >= 'a' && c <= 'z';
   if (!alpha && !(c >= '0' && c <= '9') && !(c == '-' && label)) return false;
   if (alpha) letter = true;
   if (++label > 63) return false;
  }
  host[n] = c;
 }
 host[n] = 0;
 if (!dot || !label || !letter || s[n - 1] == '-' || s[n] != '/') return false;
 for (const char *p = s + n; *p; p++) if ((unsigned char)*p <= 32 || (unsigned char)*p >= 127 || *p == '#') return false;
 if (strlen(url) >= PLZ_HTTPS_URL_CAP) return false;
 *path = s + n;
 return true;
}

static bool reserved(const char *name, size_t n) {
 static const char *const names[] = {"host", "content-length", "transfer-encoding", "connection", "accept-encoding", "user-agent", "upgrade", "expect", "te", "trailer"};
 for (size_t i = 0; i < sizeof names / sizeof *names; i++) if (plz_http_equal(name, n, names[i])) return true;
 return false;
}

bool plz_https_request_valid(const PlzHttpsRequest *r) {
 char host[PLZ_HTTPS_HOST_CAP];
 const char *path;
 if (!r || (unsigned)r->method > PLZ_HTTPS_DELETE || !plz_https_url(r->url, host, &path)) return false;
 if (r->header_count > PLZ_HTTPS_HEADERS || (r->header_count && !r->headers)) return false;
 for (size_t i = 0; i < r->header_count; i++) {
  const char *name = r->headers[i].name, *v = r->headers[i].value;
  if (!name || !v) return false;
  size_t n = strlen(name);
  if (n > 64 || !plz_http_token(name, n) || reserved(name, n) || strlen(v) > PLZ_HTTPS_HEADER_VALUE_MAX) return false;
  for (; *v; v++) if ((unsigned char)*v < 32 || (unsigned char)*v >= 127) return false;
 }
 bool sends = r->method == PLZ_HTTPS_POST || r->method == PLZ_HTTPS_PUT;
 if (r->body_size > PLZ_HTTPS_SEND_MAX || (r->body_size && (!r->body || !sends))) return false;
 if (!r->max_response || (!r->download_path && r->max_response > PLZ_HTTPS_MEMORY_MAX)) return false;
 if (r->max_redirects > PLZ_HTTPS_REDIRECTS_MAX || (r->max_redirects && r->method != PLZ_HTTPS_GET)) return false;
 return !r->download_path || (*r->download_path && r->method == PLZ_HTTPS_GET);
}

typedef struct {
 const PlzHttpsTransport *t;
 const PlzHttpsRequest *r;
 PlzHttpsResponse *out;
 PlzHttpResponse parser;
 PlzSha256 sha;
 FILE *file;
 bool created, discard;
 size_t cap;
 uint64_t start;
 PlzHttpsError error;
 unsigned char buffer[16384];
} Job;

static uint32_t op_timeout(Job *j) { /* 0 = the total limit has passed */
 uint32_t idle = j->r->idle_ms ? j->r->idle_ms : DEFAULT_IDLE_MS;
 if (!j->r->total_ms) return idle;
 uint64_t spent = j->t->now_ms(j->t->ctx) - j->start;
 if (spent >= j->r->total_ms) return 0;
 uint64_t left = j->r->total_ms - spent;
 return left < idle ? (uint32_t)left : idle;
}

static bool ready(Job *j, uint32_t *ms) {
 if (j->t->cancelled(j->t->ctx)) j->error = PLZ_HTTPS_CANCELLED;
 else if (!(*ms = op_timeout(j))) j->error = PLZ_HTTPS_TIMEOUT;
 return j->error == PLZ_HTTPS_OK;
}

static void report(Job *j, PlzHttpsStage stage) {
 j->t->progress(j->t->ctx, stage, j->out->received, j->parser.has_length && !j->discard ? j->parser.length : 0);
}

static bool open_file(Job *j) {
 if (j->file) return true;
 j->file = fopen(j->r->download_path, "wbx");
 if (!j->file) { j->error = PLZ_HTTPS_FILE; return false; }
 j->created = true;
 return true;
}

static bool body_sink(void *ctx, const unsigned char *data, size_t size) {
 Job *j = ctx;
 if (size > j->r->max_response - j->out->received) { j->error = PLZ_HTTPS_TOO_LARGE; return false; }
 j->out->received += size;
 if (j->discard) return true;
 plz_sha256_update(&j->sha, data, size);
 if (j->r->download_path) {
  if (!open_file(j)) return false;
  if (fwrite(data, 1, size, j->file) == size) return true;
  j->error = PLZ_HTTPS_FILE;
  return false;
 }
 size_t need = j->out->body_size + size + 1;
 if (need > j->cap) {
  size_t cap = j->cap ? j->cap : 4096;
  while (cap < need) cap *= 2;
  unsigned char *grown = malloc(cap); /* not realloc: old copies must be wiped */
  if (!grown) { j->error = PLZ_HTTPS_MEMORY; return false; }
  if (j->out->body) {
   memcpy(grown, j->out->body, j->out->body_size);
   plz_https_wipe(j->out->body, j->out->body_size);
   free(j->out->body);
  }
  j->out->body = grown;
  j->cap = cap;
 }
 memcpy(j->out->body + j->out->body_size, data, size);
 j->out->body_size += size;
 j->out->body[j->out->body_size] = 0;
 return true;
}

static bool send_all(Job *j, void *conn, const void *data, size_t size) {
 const unsigned char *p = data;
 while (size) {
  uint32_t ms;
  size_t done = 0;
  if (!ready(j, &ms)) return false;
  j->error = j->t->write(j->t->ctx, conn, p, size, ms, &done);
  if (j->error) return false;
  if (!done || done > size) { j->error = PLZ_HTTPS_NETWORK; return false; }
  p += done;
  size -= done;
 }
 return true;
}

static bool append(char *out, size_t cap, size_t *at, const char *s) {
 size_t n = strlen(s);
 if (n >= cap - *at) return false;
 memcpy(out + *at, s, n + 1);
 *at += n;
 return true;
}

static bool send_request(Job *j, void *conn, const char *host, const char *path, bool original_host) {
 static const char *const verbs[] = {"GET ", "POST ", "PUT ", "DELETE "};
 const PlzHttpsRequest *r = j->r;
 size_t cap = 512 + strlen(path) + strlen(host), at = 0;
 for (size_t i = 0; i < r->header_count; i++) cap += strlen(r->headers[i].name) + strlen(r->headers[i].value) + 4;
 char *text = malloc(cap);
 if (!text) { j->error = PLZ_HTTPS_MEMORY; return false; }
 *text = 0;
 bool ok = append(text, cap, &at, verbs[r->method]) && append(text, cap, &at, path) && append(text, cap, &at, " HTTP/1.1\r\nHost: ") && append(text, cap, &at, host) &&
  append(text, cap, &at, "\r\nUser-Agent: " AGENT "\r\nAccept-Encoding: identity\r\nConnection: close\r\n");
 for (size_t i = 0; ok && i < r->header_count; i++) {
  /* After a redirect to another host, tokens and other caller data stay behind. */
  if (!original_host && !plz_http_equal(r->headers[i].name, strlen(r->headers[i].name), "accept")) continue;
  ok = append(text, cap, &at, r->headers[i].name) && append(text, cap, &at, ": ") && append(text, cap, &at, r->headers[i].value) && append(text, cap, &at, "\r\n");
 }
 if (ok && (r->method == PLZ_HTTPS_POST || r->method == PLZ_HTTPS_PUT)) {
  char length[48];
  snprintf(length, sizeof length, "Content-Length: %lu\r\n", (unsigned long)r->body_size);
  ok = append(text, cap, &at, length);
 }
 ok = ok && append(text, cap, &at, "\r\n");
 if (!ok) j->error = PLZ_HTTPS_INVALID;
 ok = ok && send_all(j, conn, text, at) && send_all(j, conn, r->body, r->body_size);
 plz_https_wipe(text, cap);
 free(text);
 return ok;
}

static bool redirect_status(int s) { return s == 301 || s == 302 || s == 303 || s == 307 || s == 308; }

/* One exchange. Sets *follow when the response is a redirect to be followed. */
static bool exchange(Job *j, const char *url, const char *first_host, bool *follow) {
 char host[PLZ_HTTPS_HOST_CAP];
 const char *path;
 uint32_t ms;
 void *conn = NULL;
 *follow = false;
 j->discard = false;
 j->out->received = 0;
 plz_http_response_init(&j->parser);
 if (!plz_https_url(url, host, &path)) { j->error = PLZ_HTTPS_REDIRECT; return false; }
 report(j, PLZ_HTTPS_CONNECTING);
 if (!ready(j, &ms)) return false;
 j->error = j->t->open(j->t->ctx, host, ms, &conn);
 if (j->error) return false;
 report(j, PLZ_HTTPS_SENDING);
 if (!send_request(j, conn, host, path, !strcmp(host, first_host))) goto end;
 report(j, PLZ_HTTPS_WAITING);
 while (j->parser.state != PLZ_HTTP_COMPLETE) {
  size_t got = 0, at = 0;
  if (!ready(j, &ms)) goto end;
  j->error = j->t->read(j->t->ctx, conn, j->buffer, sizeof j->buffer, ms, &got);
  if (j->error) goto end;
  if (!got || got > sizeof j->buffer) { j->error = PLZ_HTTPS_NETWORK; goto end; } /* ended too early */
  while (at < got && j->parser.state != PLZ_HTTP_COMPLETE) {
   bool had = j->parser.headers_done;
   at += plz_http_response_feed(&j->parser, j->buffer + at, got - at, body_sink, j);
   if (j->parser.state == PLZ_HTTP_BAD) { if (!j->error) j->error = PLZ_HTTPS_PROTOCOL; goto end; }
   if (!had && j->parser.headers_done) {
    if (j->r->max_redirects && redirect_status(j->parser.status)) { *follow = true; goto end; }
    if (j->r->download_path && j->parser.status != 200) { j->error = PLZ_HTTPS_HTTP_STATUS; goto end; }
    if (j->parser.has_length && j->parser.length > j->r->max_response) { j->error = PLZ_HTTPS_TOO_LARGE; goto end; }
   }
  }
  report(j, PLZ_HTTPS_RECEIVING);
 }
end:
 j->t->close(j->t->ctx, conn);
 j->out->status = j->parser.status;
 return j->error == PLZ_HTTPS_OK;
}

static bool next_url(char url[PLZ_HTTPS_URL_CAP], const char *location) {
 char host[PLZ_HTTPS_HOST_CAP], next[PLZ_HTTPS_URL_CAP];
 const char *path;
 int n;
 if (*location == '/' && location[1] != '/') {
  if (!plz_https_url(url, host, &path)) return false;
  n = snprintf(next, sizeof next, "https://%s%s", host, location);
 } else n = snprintf(next, sizeof next, "%s", location);
 if (n <= 0 || (size_t)n >= sizeof next || !plz_https_url(next, host, &path)) return false;
 memcpy(url, next, (size_t)n + 1);
 return true;
}

static void finish(Job *j) {
 if (!j->error && j->r->download_path && !open_file(j)) return; /* empty 200 body */
 if (j->file) {
  bool bad = fflush(j->file) != 0;
  if (fclose(j->file)) bad = true;
  j->file = NULL;
  if (bad && !j->error) j->error = PLZ_HTTPS_FILE;
 }
 if (j->error) return;
 plz_sha256_final(&j->sha, j->out->sha256);
 if (j->r->sha256 && memcmp(j->r->sha256, j->out->sha256, 32)) j->error = PLZ_HTTPS_DIGEST;
}

void plz_https_perform(const PlzHttpsTransport *t, const PlzHttpsRequest *r, PlzHttpsResponse *out) {
 memset(out, 0, sizeof *out);
 if (!plz_https_request_valid(r)) { out->error = PLZ_HTTPS_INVALID; return; }
 Job *j = calloc(1, sizeof *j);
 char *url = malloc(PLZ_HTTPS_URL_CAP);
 if (!j || !url) { free(j); free(url); out->error = PLZ_HTTPS_MEMORY; return; }
 char first[PLZ_HTTPS_HOST_CAP];
 const char *path;
 j->t = t; j->r = r; j->out = out;
 j->start = t->now_ms(t->ctx);
 plz_sha256_init(&j->sha);
 strcpy(url, r->url);
 (void)plz_https_url(url, first, &path);
 for (unsigned hop = 0;; hop++) {
  bool follow;
  if (!exchange(j, url, first, &follow) || !follow) break;
  if (hop >= r->max_redirects || !next_url(url, j->parser.location)) { j->error = PLZ_HTTPS_REDIRECT; break; }
 }
 finish(j);
 if (!j->error && t->cancelled(t->ctx)) j->error = PLZ_HTTPS_CANCELLED;
 if (j->error) {
  if (j->file) fclose(j->file);
  if (j->created) remove(r->download_path);
  if (out->body) plz_https_wipe(out->body, out->body_size);
  free(out->body);
  out->body = NULL;
  out->body_size = 0;
 }
 out->error = j->error;
 out->retry_after = j->parser.retry_after;
 memcpy(out->content_type, j->parser.content_type, sizeof out->content_type);
 plz_https_wipe(j, sizeof *j);
 plz_https_wipe(url, PLZ_HTTPS_URL_CAP);
 free(url);
 free(j);
}

const char *plz_https_error_text(PlzHttpsError e) {
 switch (e) {
 case PLZ_HTTPS_OK: return "No error";
 case PLZ_HTTPS_INVALID: return "Invalid request";
 case PLZ_HTTPS_MEMORY: return "Not enough memory";
 case PLZ_HTTPS_SERVICE: return "Network service unavailable";
 case PLZ_HTTPS_DNS: return "Server name not found";
 case PLZ_HTTPS_CONNECT: return "Could not connect";
 case PLZ_HTTPS_TLS: return "Secure connection failed";
 case PLZ_HTTPS_TIMEOUT: return "Connection timed out";
 case PLZ_HTTPS_NETWORK: return "Connection interrupted";
 case PLZ_HTTPS_PROTOCOL: return "Unexpected server response";
 case PLZ_HTTPS_TOO_LARGE: return "Response too large";
 case PLZ_HTTPS_REDIRECT: return "Redirect rejected";
 case PLZ_HTTPS_HTTP_STATUS: return "Server refused the download";
 case PLZ_HTTPS_FILE: return "Could not write the file";
 case PLZ_HTTPS_DIGEST: return "Downloaded file failed verification";
 case PLZ_HTTPS_CANCELLED: return "Cancelled";
 }
 return "Unknown error";
}
