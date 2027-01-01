/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ICON_CACHE_H
#define PLZ_ICON_CACHE_H
#include "icon_decode.h"
#include "menu_view.h"
#include "library.h"
#define PLZ_ICON_CACHE_SLOTS 40
typedef struct PlzIconCache PlzIconCache;
/* Render-thread slot lifecycle: forget before mutation, publish after copy. */
typedef void(*PlzIconObserver)(void*,const PlzIcon*,bool published);
void plz_icon_cache_observe(PlzIconCache*,PlzIconObserver,void*);
typedef struct {PlzEntry entry;uint64_t generation,token;bool preload,force_refresh;} PlzIconJob;
typedef enum {PLZ_ICON_NOT_REQUESTED,PLZ_ICON_QUEUED,PLZ_ICON_LOADING,PLZ_ICON_READY,PLZ_ICON_FAILED} PlzIconState;
typedef struct {size_t ready,queued,loading,failed,not_requested;} PlzIconProgress;
typedef bool(*PlzIconRead)(void*,const PlzEntry*,unsigned char*,size_t,size_t*);
PlzIconCache*plz_icon_cache_new(void);
void plz_icon_cache_clear(PlzIconCache*c);
void plz_icon_cache_free(PlzIconCache*c);
/* Render-thread-only cache; jobs are immutable copies, decoded elsewhere.
 * Publishing a stale generation after rescan is harmless and ignored. */
bool plz_icon_cache_request(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,bool overrides,PlzIconJob*out);
/* Visible and selected first, then bounded neighboring page strips. */
bool plz_icon_cache_request_preload(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,bool overrides,PlzIconJob*out);
/* Render-thread-only. Returned pixels stay valid until the next publish,
 * clear or free. Lookup marks the slot recently used, never reads a source. */
const PlzIcon*plz_icon_cache_lookup(PlzIconCache*c,const PlzEntry*entry);
/* Call only after visible priority scheduling. One immutable outstanding job
 * is allowed; cached, failed and already queued entries return false. */
bool plz_icon_cache_request_entry(PlzIconCache*c,const PlzEntry*entry,bool overrides,PlzIconJob*out);
void plz_icon_cache_publish(PlzIconCache*c,const PlzIconJob*job,const PlzIcon*icon);
void plz_icon_cache_publish_result(PlzIconCache*c,const PlzIconJob*job,const PlzIcon*icon,bool retryable);
void plz_icon_cache_clock(PlzIconCache*c,uint64_t milliseconds);
void plz_icon_cache_mark_loading(PlzIconCache*c,const PlzIconJob*job);
PlzIconState plz_icon_cache_state(PlzIconCache*c,const PlzEntry*entry);
void plz_icon_cache_progress(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,size_t n,PlzIconProgress*out);
bool plz_icon_cache_reload_entry(PlzIconCache*c,const PlzEntry*entry);
void plz_icon_cache_bind(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n);
/* Synchronous compatibility path for host tests and minimal builds. */
void plz_icon_cache_page_with_override(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *entry,PlzVisualEntry*visual,size_t n,PlzIconRead read,PlzIconRead override,void*context);
void plz_icon_cache_page(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *entry,PlzVisualEntry*visual,size_t n,PlzIconRead read,void*context);
#endif
