/* SPDX-License-Identifier: ISC */
#ifndef PLZ_RELEASE_TRANSPORT_H
#define PLZ_RELEASE_TRANSPORT_H
#include "update_center.h"
typedef struct PlzReleaseTransport PlzReleaseTransport;
/* Begin only after explicit user action. No tokens or device information,
 * fixed public sources, TLS verification, bounded asynchronous transfer.
 * Caller owns platform networking initialization; NULL means unavailable. */
PlzReleaseTransport *plz_release_transport_start(void);
bool plz_release_transport_tick(PlzReleaseTransport*t,PlzUpdateCenter*c);
void plz_release_transport_free(PlzReleaseTransport*t);
#endif
