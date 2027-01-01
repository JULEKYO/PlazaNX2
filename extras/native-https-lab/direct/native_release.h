/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NATIVE_RELEASE_H
#define PLZ_NATIVE_RELEASE_H
#include "update_center.h"
typedef struct PlzNativeRelease PlzNativeRelease;
/* Explicit user action; caller must reserve exclusive network ownership until
 * terminal/free. Worker alone initializes and tears down socket/SSL services.
 * No disk, credentials, downloads or redirects. */
PlzNativeRelease *plz_native_release_start(bool approved,bool exclusive);
void plz_native_release_cancel(PlzNativeRelease*);
bool plz_native_release_tick(PlzNativeRelease*,PlzUpdateCenter*);
void plz_native_release_free(PlzNativeRelease*);
#endif
