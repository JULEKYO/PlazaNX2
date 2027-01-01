/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NATIVE_FTP_WORKER_H
#define PLZ_NATIVE_FTP_WORKER_H
#include "plaza_ftp.h"
typedef struct PlzNativeFtpWorker PlzNativeFtpWorker;
typedef enum {PLZ_TRANSFER_STARTING,PLZ_TRANSFER_ACTIVE,PLZ_TRANSFER_STOPPING,PLZ_TRANSFER_STOPPED,PLZ_TRANSFER_ROOT_UNAVAILABLE,PLZ_TRANSFER_NETWORK_UNAVAILABLE,PLZ_TRANSFER_LISTENER_UNAVAILABLE} PlzNativeTransferState;
typedef struct {PlzNativeTransferState state;PlzFtpProgress progress;char ipv4[16],password[PLZ_FTP_PASSWORD_CAP];bool finished;} PlzNativeTransferSnapshot;
/* UI local explicit plaintext confirmation AND exclusive network ownership.
 * All native init/SD/network operations happen on worker, no automatic start. */
PlzNativeFtpWorker*plz_native_ftp_start(bool approved,bool exclusive_network_owner);
PlzNativeTransferSnapshot plz_native_ftp_snapshot(PlzNativeFtpWorker*,bool reveal_password);
void plz_native_ftp_stop(PlzNativeFtpWorker*);
/* Cancel and join for cleanup. Never frees a server while worker owns it. */
void plz_native_ftp_free(PlzNativeFtpWorker*);
#endif
