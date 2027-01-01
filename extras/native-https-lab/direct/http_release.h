/* SPDX-License-Identifier: ISC */
#ifndef PLZ_HTTP_RELEASE_H
#define PLZ_HTTP_RELEASE_H
#include <stdbool.h>
#include <stddef.h>
#define PLZ_HTTP_BODY_MAX (256u*1024u)
#define PLZ_HTTP_RAW_MAX (320u*1024u)
#define PLZ_HTTP_HEADER_MAX (16u*1024u)
/* Strict complete HTTP/1.1 response, status 200, explicit length or chunked.
 * No redirects, encodings, close-delimited body, ambiguous framing.
 * Transport MUST authenticate server before calling. */
bool plz_http_release_body(const unsigned char *raw,size_t size,unsigned char *body,size_t cap,size_t *used);
#endif
