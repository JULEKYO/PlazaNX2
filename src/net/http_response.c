/* SPDX-License-Identifier: ISC */
#include "http_response.h"
#include <string.h>

bool plz_http_token(const char *s, size_t n) {
 if (!n) return false;
 for (size_t i = 0; i < n; i++) {
  char c = s[i];
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) continue;
  if (!c || !strchr("!#$%&'*+-.^_`|~", c)) return false;
 }
 return true;
}

bool plz_http_equal(const char *a, size_t n, const char *lower) {
 if (strlen(lower) != n) return false;
 for (size_t i = 0; i < n; i++) {
  char c = a[i];
  if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  if (c != lower[i]) return false;
 }
 return true;
}

static bool number(const char *s, size_t n, unsigned base, uint64_t *out) {
 uint64_t v = 0;
 if (!n || n > 16) return false;
 for (size_t i = 0; i < n; i++) {
  unsigned d;
  char c = s[i];
  if (c >= '0' && c <= '9') d = (unsigned)(c - '0');
  else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a') + 10;
  else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A') + 10;
  else return false;
  if (d >= base || v > (UINT64_MAX - d) / base) return false;
  v = v * base + d;
 }
 *out = v;
 return true;
}

void plz_http_response_init(PlzHttpResponse *r) { memset(r, 0, sizeof *r); }

static bool status_line(PlzHttpResponse *r) {
 const char *s = r->line;
 size_t n = r->line_used;
 if (n < 12 || memcmp(s, "HTTP/1.1 ", 9) || (n > 12 && s[12] != ' ')) return false;
 uint64_t code;
 if (!number(s + 9, 3, 10, &code) || code < 100 || code > 599 || code == 101) return false;
 r->status = (int)code;
 r->state = PLZ_HTTP_FIELDS;
 return true;
}

static bool field(PlzHttpResponse *r) {
 const char *s = r->line, *colon = memchr(s, ':', r->line_used);
 if (!colon || !plz_http_token(s, (size_t)(colon - s))) return false;
 size_t name = (size_t)(colon - s);
 const char *v = colon + 1, *end = s + r->line_used;
 while (v < end && (*v == ' ' || *v == '\t')) v++;
 while (end > v && (end[-1] == ' ' || end[-1] == '\t')) end--;
 size_t n = (size_t)(end - v);
 for (size_t i = 0; i < n; i++) if (((unsigned char)v[i] < 32 && v[i] != '\t') || v[i] == 127) return false;
 if (plz_http_equal(s, name, "content-length")) {
  if (r->has_length || !number(v, n, 10, &r->length)) return false;
  r->has_length = true;
 } else if (plz_http_equal(s, name, "transfer-encoding")) {
  if (r->chunked || !plz_http_equal(v, n, "chunked")) return false;
  r->chunked = true;
 } else if (plz_http_equal(s, name, "content-encoding")) {
  if (!plz_http_equal(v, n, "identity")) r->encoded = true;
 } else if (plz_http_equal(s, name, "location")) {
  if (*r->location || !n || n >= sizeof r->location) return false;
  memcpy(r->location, v, n);
  r->location[n] = 0;
 } else if (plz_http_equal(s, name, "content-type")) {
  if (n >= sizeof r->content_type) n = sizeof r->content_type - 1;
  memcpy(r->content_type, v, n);
  r->content_type[n] = 0;
 } else if (plz_http_equal(s, name, "retry-after")) {
  uint64_t sec;
  if (number(v, n, 10, &sec)) r->retry_after = sec > UINT32_MAX ? UINT32_MAX : (uint32_t)sec;
 }
 return true;
}

static bool headers_end(PlzHttpResponse *r) {
 if (r->status < 200) { /* informational: the real response follows */
  size_t used = r->header_bytes;
  plz_http_response_init(r);
  r->header_bytes = used;
  return true;
 }
 r->headers_done = true;
 if (r->status == 204 || r->status == 304) { r->state = PLZ_HTTP_COMPLETE; return true; }
 if (r->has_length == r->chunked) return false;
 if (r->chunked) { r->state = PLZ_HTTP_CHUNK_SIZE; return !r->encoded; }
 r->remaining = r->length;
 r->state = r->length ? PLZ_HTTP_BODY : PLZ_HTTP_COMPLETE;
 return !r->encoded || !r->length;
}

static bool finish_line(PlzHttpResponse *r) {
 switch (r->state) {
 case PLZ_HTTP_STATUS_LINE: return status_line(r);
 case PLZ_HTTP_FIELDS: return r->line_used ? field(r) : headers_end(r);
 case PLZ_HTTP_CHUNK_SIZE: {
  size_t n = 0;
  while (n < r->line_used && r->line[n] != ';' && r->line[n] != ' ' && r->line[n] != '\t') n++;
  if (!number(r->line, n, 16, &r->remaining)) return false;
  r->state = r->remaining ? PLZ_HTTP_CHUNK_DATA : PLZ_HTTP_TRAILERS;
  return true;
 }
 case PLZ_HTTP_CHUNK_END:
  if (r->line_used) return false;
  r->state = PLZ_HTTP_CHUNK_SIZE;
  return true;
 case PLZ_HTTP_TRAILERS: /* ignored, but still counted against the limit */
  if (!r->line_used) r->state = PLZ_HTTP_COMPLETE;
  return true;
 default: return false;
 }
}

size_t plz_http_response_feed(PlzHttpResponse *r, const unsigned char *data, size_t size, PlzHttpSink sink, void *ctx) {
 size_t at = 0;
 while (at < size && r->state != PLZ_HTTP_COMPLETE && r->state != PLZ_HTTP_BAD) {
  if (r->state == PLZ_HTTP_BODY || r->state == PLZ_HTTP_CHUNK_DATA) {
   size_t n = size - at;
   if (n > r->remaining) n = (size_t)r->remaining;
   if (!sink(ctx, data + at, n)) { r->state = PLZ_HTTP_BAD; return at; }
   at += n;
   r->remaining -= n;
   if (!r->remaining) r->state = r->state == PLZ_HTTP_BODY ? PLZ_HTTP_COMPLETE : PLZ_HTTP_CHUNK_END;
   continue;
  }
  unsigned char c = data[at++];
  bool body_line = r->state == PLZ_HTTP_CHUNK_SIZE || r->state == PLZ_HTTP_CHUNK_END;
  if (!body_line && ++r->header_bytes > PLZ_HTTP_HEADERS_MAX) { r->state = PLZ_HTTP_BAD; return at; }
  if (c == '\n') {
   if (!r->line_used || r->line[r->line_used - 1] != '\r') { r->state = PLZ_HTTP_BAD; return at; }
   r->line_used--;
   bool before = r->headers_done;
   if (!finish_line(r)) { r->state = PLZ_HTTP_BAD; return at; }
   r->line_used = 0;
   if (!before && r->headers_done) return at;
   continue;
  }
  if (r->line_used == (body_line ? 256u : PLZ_HTTP_LINE_MAX) || !c || (r->line_used && r->line[r->line_used - 1] == '\r')) {
   r->state = PLZ_HTTP_BAD;
   return at;
  }
  r->line[r->line_used++] = (char)c;
 }
 return at;
}
