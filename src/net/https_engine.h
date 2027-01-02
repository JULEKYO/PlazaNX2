/* SPDX-License-Identifier: ISC
 * HTTPS request logic over an authenticated transport. Blocking: call it only
 * from a worker thread. UI code uses https_client.h instead. */
#ifndef PLZ_HTTPS_ENGINE_H
#define PLZ_HTTPS_ENGINE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_HTTPS_URL_CAP 3072u
#define PLZ_HTTPS_HOST_CAP 254u
#define PLZ_HTTPS_HEADERS 16u
#define PLZ_HTTPS_HEADER_VALUE_MAX 4096u
#define PLZ_HTTPS_SEND_MAX (64u * 1024u)
#define PLZ_HTTPS_MEMORY_MAX (4u * 1024u * 1024u)
#define PLZ_HTTPS_REDIRECTS_MAX 5u
typedef enum { PLZ_HTTPS_GET, PLZ_HTTPS_POST, PLZ_HTTPS_PUT, PLZ_HTTPS_DELETE } PlzHttpsMethod;
typedef enum {
 PLZ_HTTPS_OK, PLZ_HTTPS_INVALID, PLZ_HTTPS_MEMORY, PLZ_HTTPS_SERVICE,
 PLZ_HTTPS_DNS, PLZ_HTTPS_CONNECT, PLZ_HTTPS_TLS, PLZ_HTTPS_TIMEOUT,
 PLZ_HTTPS_NETWORK, PLZ_HTTPS_PROTOCOL, PLZ_HTTPS_TOO_LARGE,
 PLZ_HTTPS_REDIRECT, PLZ_HTTPS_HTTP_STATUS, PLZ_HTTPS_FILE,
 PLZ_HTTPS_DIGEST, PLZ_HTTPS_CANCELLED
} PlzHttpsError;
typedef enum {
 PLZ_HTTPS_IDLE, PLZ_HTTPS_STARTING, PLZ_HTTPS_CONNECTING, PLZ_HTTPS_SENDING,
 PLZ_HTTPS_WAITING, PLZ_HTTPS_RECEIVING, PLZ_HTTPS_DONE
} PlzHttpsStage;
typedef struct { const char *name, *value; } PlzHttpsHeader;
typedef struct {
 PlzHttpsMethod method;
 const char *url; /* https:// on the default port only */
 const PlzHttpsHeader *headers;
 size_t header_count;
 const void *body; /* POST and PUT only */
 size_t body_size;
 uint64_t max_response; /* required; at most PLZ_HTTPS_MEMORY_MAX without a file */
 uint32_t idle_ms;  /* longest wait without progress, 0 = 15 s */
 uint32_t total_ms; /* whole request, 0 = no limit */
 unsigned max_redirects; /* GET only; 0 returns the 3xx response itself */
 /* Optional download. The file must not exist yet: pass a temporary name and
  * rename it after success. Only status 200 is written. On any failure the
  * new file is removed. An existing file is never opened or removed. */
 const char *download_path;
 const unsigned char *sha256; /* optional 32 bytes, checked before success */
} PlzHttpsRequest;
typedef struct {
 PlzHttpsError error;
 int status; /* any HTTP status is a successful exchange, except for downloads */
 uint32_t retry_after;
 char content_type[96];
 unsigned char *body; /* NUL-terminated for convenience; NULL for downloads */
 size_t body_size;
 uint64_t received;
 unsigned char sha256[32];
} PlzHttpsResponse;
typedef struct {
 void *ctx;
 /* Every call returns within about timeout_ms or when cancelled. open must
  * finish certificate and host name verification before it succeeds. */
 PlzHttpsError (*open)(void *ctx, const char *host, uint32_t timeout_ms, void **conn);
 PlzHttpsError (*write)(void *ctx, void *conn, const void *data, size_t size, uint32_t timeout_ms, size_t *done);
 PlzHttpsError (*read)(void *ctx, void *conn, void *data, size_t cap, uint32_t timeout_ms, size_t *got); /* 0 = end */
 void (*close)(void *ctx, void *conn);
 bool (*cancelled)(void *ctx);
 uint64_t (*now_ms)(void *ctx);
 void (*progress)(void *ctx, PlzHttpsStage stage, uint64_t received, uint64_t total); /* total 0 = unknown */
} PlzHttpsTransport;
bool plz_https_request_valid(const PlzHttpsRequest *r);
/* Splits a strict https URL. path includes the query. */
bool plz_https_url(const char *url, char host[PLZ_HTTPS_HOST_CAP], const char **path);
void plz_https_perform(const PlzHttpsTransport *t, const PlzHttpsRequest *r, PlzHttpsResponse *out);
void plz_https_response_clear(PlzHttpsResponse *r);
/* Short text, safe to show and to log: never contains URLs or server data. */
const char *plz_https_error_text(PlzHttpsError e);
void plz_https_wipe(void *p, size_t n);
#endif
