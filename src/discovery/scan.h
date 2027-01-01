/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SCAN_H
#define PLZ_SCAN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "library.h"
#include "nro_metadata.h"
typedef enum { PLZ_SCAN_SCOPE_FULL,PLZ_SCAN_SCOPE_QUICK,PLZ_SCAN_SCOPE_RECOVERY } PlzScanScope;
typedef enum { PLZ_SCAN_ACTIVE, PLZ_SCAN_DONE, PLZ_SCAN_PARTIAL, PLZ_SCAN_CAPPED, PLZ_SCAN_CANCELLED } PlzScanState;
typedef enum { PLZ_HEADER_RECOGNIZED, PLZ_HEADER_MALFORMED, PLZ_HEADER_UNSUPPORTED, PLZ_HEADER_UNREADABLE } PlzHeaderStatus;
typedef struct { const char *path; const char *display_name; PlzEntryKind kind; PlzHeaderStatus status; uint64_t bytes; const char *publisher,*version; bool icon_available,content_only,hbmenu_favourite; PlzGamePlatform platform; } PlzScanItem;
typedef struct { uint64_t visited, candidates, excluded, symlinks, errors, depth_skipped,metadata_cache_hits,directories_opened;bool quick_scope; } PlzScanStats;
typedef struct PlzScan PlzScan;
typedef void (*PlzScanFound)(const PlzScanItem *item,void *context);
/* Optional read-only metadata cache, consulted only after NRO header
 * recognition. Missing/untrusted result falls back to actual metadata read. */
typedef bool (*PlzScanMetadataLookup)(void*context,const char*canonical,PlzNroMetadata*out);
void plz_scan_set_metadata_lookup(PlzScan*scan,PlzScanMetadataLookup lookup,void*context);
/* Host root maps to sdmc:/ for tests. Console adapter must use sdmc:/.
   Callback values are transient. No game data is loaded or executed. */
/* Quick startup checks only ordinary /switch, documented game roots and
   a bounded shallow root pass; full refresh retains exhaustive SD DFS. */
PlzScan *plz_scan_new_scope(const char*root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void*context,PlzScanScope scope);
PlzScan *plz_scan_new_mode(const char*root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void*context,bool recovery);
PlzScan *plz_scan_new(const char *root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void *context);
PlzScanState plz_scan_step(PlzScan *scan,unsigned budget);
PlzScanStats plz_scan_stats(const PlzScan *scan);
/* Revalidate an ordinary NRO header immediately before handing to documented loader. */
bool plz_scan_hbmenu_favourite(const char*root,const char*canonical);
bool plz_scan_revalidate_nro(const char *root,const char *sd_path);
bool plz_scan_read_nup_icon(const char *root,const char *sd_path,unsigned char *icon,size_t cap,size_t *size);
bool plz_scan_read_nro_icon(const char *root,const char *sd_path,unsigned char *icon,size_t cap,size_t *size);
void plz_scan_cancel(PlzScan *scan);
void plz_scan_free(PlzScan *scan);
#endif
