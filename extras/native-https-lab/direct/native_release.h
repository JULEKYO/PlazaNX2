/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NATIVE_RELEASE_H
#define PLZ_NATIVE_RELEASE_H
#include "update_center.h"
typedef struct PlzNativeRelease PlzNativeRelease;
typedef enum {PLZ_NR_IDLE,PLZ_NR_SOCKET_INIT,PLZ_NR_SSL_INIT,PLZ_NR_DNS_SETUP,PLZ_NR_DNS,PLZ_NR_CONNECT,PLZ_NR_TLS_CONTEXT,PLZ_NR_TLS_CONFIG,PLZ_NR_TLS_HANDSHAKE,PLZ_NR_SEND,PLZ_NR_READ,PLZ_NR_HTTP,PLZ_NR_METADATA,PLZ_NR_CLEANUP,PLZ_NR_DONE} PlzNativeReleaseStage;
typedef enum {PLZ_NR_NOT_ATTEMPTED,PLZ_NR_OK,PLZ_NR_FAILED,PLZ_NR_CANCELLED} PlzNativeReleaseOutcome;
typedef struct {PlzNativeReleaseOutcome outcome;PlzNativeReleaseStage stage;} PlzNativeReleaseResult;
typedef struct {bool done,cancel_requested;PlzNativeReleaseStage stage,start_failure;unsigned component,completed;PlzNativeReleaseResult result[PLZ_UPDATE_COUNT];} PlzNativeReleaseReport;
/* Only atomics are read before terminal publication. Results are immutable
 * after acquire of done. No polling of native services from the UI. */
void plz_native_release_report(const PlzNativeRelease*,PlzNativeReleaseReport*);
const char*plz_native_release_stage_name(PlzNativeReleaseStage);
/* Explicit user action; caller must reserve exclusive network ownership until
 * terminal/free. Worker alone initializes and tears down socket/SSL services.
 * No disk, credentials, downloads or redirects. */
PlzNativeRelease *plz_native_release_start(bool approved,bool exclusive);
void plz_native_release_cancel(PlzNativeRelease*);
bool plz_native_release_tick(PlzNativeRelease*,PlzUpdateCenter*);
void plz_native_release_free(PlzNativeRelease*);
#endif
