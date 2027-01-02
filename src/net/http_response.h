/* SPDX-License-Identifier: ISC
 * Incremental, bounded HTTP/1.1 response parser. Pure logic, no I/O. */
#ifndef PLZ_HTTP_RESPONSE_H
#define PLZ_HTTP_RESPONSE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_HTTP_LINE_MAX 8192u
#define PLZ_HTTP_HEADERS_MAX 32768u
#define PLZ_HTTP_LOCATION_CAP 3072u
typedef enum {
 PLZ_HTTP_STATUS_LINE, PLZ_HTTP_FIELDS, PLZ_HTTP_BODY, PLZ_HTTP_CHUNK_SIZE,
 PLZ_HTTP_CHUNK_DATA, PLZ_HTTP_CHUNK_END, PLZ_HTTP_TRAILERS, PLZ_HTTP_COMPLETE,
 PLZ_HTTP_BAD
} PlzHttpState;
typedef struct {
 PlzHttpState state;
 int status;
 bool headers_done, has_length, chunked, encoded;
 uint64_t length, remaining;
 uint32_t retry_after; /* seconds, 0 when absent or given as a date */
 char content_type[96];
 char location[PLZ_HTTP_LOCATION_CAP];
 char line[PLZ_HTTP_LINE_MAX];
 size_t line_used, header_bytes;
} PlzHttpResponse;
/* Returns false to stop parsing; the caller records its own reason. */
typedef bool (*PlzHttpSink)(void *ctx, const unsigned char *data, size_t size);
void plz_http_response_init(PlzHttpResponse *r);
/* Consumes input and returns the number of bytes used. Parsing pauses once,
 * right after the final header block, so the caller can inspect status and
 * length before any body byte reaches the sink. Check state afterwards.
 * A response is valid only when state is PLZ_HTTP_COMPLETE: bodies without
 * explicit framing are rejected, because truncation would be undetectable. */
size_t plz_http_response_feed(PlzHttpResponse *r, const unsigned char *data, size_t size, PlzHttpSink sink, void *ctx);
bool plz_http_token(const char *s, size_t n);
bool plz_http_equal(const char *a, size_t n, const char *lower);
#endif
