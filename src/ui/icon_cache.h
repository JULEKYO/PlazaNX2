/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ICON_CACHE_H
#define PLZ_ICON_CACHE_H
#include "icon_decode.h"
#include "menu_view.h"
#include "library.h"
#define PLZ_ICON_CACHE_SLOTS 24
typedef struct PlzIconCache PlzIconCache;
typedef bool(*PlzIconRead)(void*,const PlzEntry*,unsigned char*,size_t,size_t*);
PlzIconCache*plz_icon_cache_new(void);
void plz_icon_cache_clear(PlzIconCache*c);
void plz_icon_cache_free(PlzIconCache*c);
/* Only visible tiles; decode at most one new icon per call. */
void plz_icon_cache_page_with_override(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *entry,PlzVisualEntry*visual,size_t n,PlzIconRead read,PlzIconRead override,void*context);
void plz_icon_cache_page(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *entry,PlzVisualEntry*visual,size_t n,PlzIconRead read,void*context);
#endif
