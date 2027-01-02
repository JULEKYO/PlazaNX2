/* SPDX-License-Identifier: ISC
 * Asynchronous HTTPS for the UI thread (contract API-001). One request at a
 * time per client. start, poll, cancel and take never wait for the network. */
#ifndef PLZ_HTTPS_CLIENT_H
#define PLZ_HTTPS_CLIENT_H
#include "https_engine.h"
typedef struct PlzHttpsClient PlzHttpsClient;
typedef struct { PlzHttpsStage stage; uint64_t received, total; /* 0 = unknown */ } PlzHttpsStatus;
PlzHttpsClient *plz_https_client_new(void);
/* Copies the whole request. False when busy, when a finished response has not
 * been taken, or when the request is invalid. Sockets and SSL are opened for
 * the duration of one request, so no other Plaza network owner (FTP) may be
 * active at the same time: that case reports PLZ_HTTPS_SERVICE. */
bool plz_https_start(PlzHttpsClient *c, const PlzHttpsRequest *r);
PlzHttpsStatus plz_https_poll(const PlzHttpsClient *c);
void plz_https_cancel(PlzHttpsClient *c);
/* True once per request, after stage is PLZ_HTTPS_DONE. The caller owns the
 * result and releases it with plz_https_response_clear. */
bool plz_https_take(PlzHttpsClient *c, PlzHttpsResponse *out);
/* Cancels and joins the worker. May wait for an in-flight system call, so
 * cancel first and poll for DONE where a pause would be visible. */
void plz_https_client_free(PlzHttpsClient *c);
#endif
