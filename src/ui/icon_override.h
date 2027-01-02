/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ICON_OVERRIDE_H
#define PLZ_ICON_OVERRIDE_H
#include "library.h"
#define PLZ_ICON_KEY_CAP 65
#define PLZ_ICON_FILENAME_CAP 80
typedef enum {PLZ_ARTWORK_UNKNOWN,PLZ_ARTWORK_CHECKING,PLZ_ARTWORK_MISSING,PLZ_ARTWORK_REJECTED,PLZ_ARTWORK_BYTES,PLZ_ARTWORK_DECODED,PLZ_ARTWORK_CORRUPT} PlzArtworkState;
typedef struct {PlzArtworkState state;bool catalog;char filename[PLZ_ICON_FILENAME_CAP],rejected[PLZ_ICON_FILENAME_CAP];size_t bytes;unsigned width,height;} PlzArtworkReport;
/* Same candidate ordering as display loader. Captures selected or first rejected
 * leaf, no arbitrary path, no decode or writes. Call on worker only. */
bool plz_icon_override_read_report(const char*,const PlzEntry*,unsigned char*,size_t,size_t*,PlzArtworkReport*);
/* ASCII case-folded stable entry identity, not display name or path basename. */
bool plz_icon_key(const char*identity,char out[PLZ_ICON_KEY_CAP]);
/* Fixed local asset root; per-identity hash override takes priority over
 * an eligible catalog cover. Never writes or follows a direct symlink. */
bool plz_icon_override_read(const char*root,const PlzEntry*entry,unsigned char*out,size_t cap,size_t*n);
#endif
