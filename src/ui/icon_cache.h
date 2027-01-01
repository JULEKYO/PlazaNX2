/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ICON_CACHE_H
#define PLZ_ICON_CACHE_H
#include "icon_decode.h"
#include "menu_view.h"
#include "library.h"
#define PLZ_ICON_CACHE_SLOTS 40
typedef struct PlzIconCache PlzIconCache;
typedef struct {PlzEntry entry;uint64_t generation;} PlzIconJob;
typedef bool(*PlzIconRead)(void*,const PlzEntry*,unsigned char*,size_t,size_t*);
PlzIconCache*plz_icon_cache_new(void);
void plz_icon_cache_clear(PlzIconCache*c);
void plz_icon_cache_free(PlzIconCache*c);
/* Render-thread-only cache; jobs are immutable copies, decoded elsewhere.
 * Publishing a stale generation after rescan is harmless and ignored. */
bool plz_icon_cache_request(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,bool overrides,PlzIconJob*out);
void plz_icon_cache_publish(PlzIconCache*c,const PlzIconJob*job,const PlzIcon*icon);
void plz_icon_cache_bind(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n);
/* Synchronous compatibility path for host tests and minimal builds. */
void plz_icon_cache_page_with_override(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *entry,PlzVisualEntry*visual,size_t n,PlzIconRead read,PlzIconRead override,void*context);
void plz_icon_cache_page(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *entry,PlzVisualEntry*visual,size_t n,PlzIconRead read,void*context);
#endif
