/* SPDX-License-Identifier: ISC */
#ifndef PLZ_RELEASE_CHECK_H
#define PLZ_RELEASE_CHECK_H
#include "update_center.h"
#include <stddef.h>
/* Parse only the necessary top-level official GitHub release fields.
 * This is not a general JSON API. Reject malformed, draft/prerelease,
 * unexpected URLs and oversized payloads. */
bool plz_release_parse(PlzUpdateCenter*c,PlzUpdateComponent i,const char*json,size_t n);
#endif
