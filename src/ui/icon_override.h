/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ICON_OVERRIDE_H
#define PLZ_ICON_OVERRIDE_H
#include "library.h"
#define PLZ_ICON_KEY_CAP 65
/* ASCII case-folded stable entry identity, not display name or path basename. */
bool plz_icon_key(const char*identity,char out[PLZ_ICON_KEY_CAP]);
/* Fixed local asset root; per-identity hash override takes priority over
 * an eligible catalog cover. Never writes or follows a direct symlink. */
bool plz_icon_override_read(const char*root,const PlzEntry*entry,unsigned char*out,size_t cap,size_t*n);
#endif
