/* SPDX-License-Identifier: ISC */
#ifndef PLZ_MTP_POSIX_STORE_H
#define PLZ_MTP_POSIX_STORE_H
#include "mtp_responder.h"
#define PLZ_MTP_SHARE "switch/Plaza-NX2/transfer"
typedef struct PlzMtpPosix PlzMtpPosix;
/* Exact fixed share beneath a trusted, explicitly selected absolute SD root. */
PlzMtpPosix*plz_mtp_posix_open(const char*sd_root,bool confirmed);
PlzMtpStore plz_mtp_posix_provider(PlzMtpPosix*);
void plz_mtp_posix_close(PlzMtpPosix*);
#endif
