/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SCAN_H
#define PLZ_SCAN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "library.h"
#include "nro_metadata.h"
typedef enum { PLZ_SCAN_SCOPE_FULL,PLZ_SCAN_SCOPE_QUICK,PLZ_SCAN_SCOPE_RECOVERY,PLZ_SCAN_SCOPE_BACKGROUND,PLZ_SCAN_SCOPE_SELECTED } PlzScanScope;
typedef enum { PLZ_SCAN_ACTIVE, PLZ_SCAN_DONE, PLZ_SCAN_PARTIAL, PLZ_SCAN_CAPPED, PLZ_SCAN_CANCELLED } PlzScanState;
typedef enum { PLZ_HEADER_RECOGNIZED, PLZ_HEADER_MALFORMED, PLZ_HEADER_UNSUPPORTED, PLZ_HEADER_UNREADABLE } PlzHeaderStatus;
typedef enum { PLZ_SCAN_REASON_ACCEPTED,PLZ_SCAN_REASON_NO_METADATA,PLZ_SCAN_REASON_HIDDEN,PLZ_SCAN_REASON_MALFORMED,PLZ_SCAN_REASON_UNSUPPORTED,PLZ_SCAN_REASON_UNREADABLE,PLZ_SCAN_REASON_PROTECTED,PLZ_SCAN_REASON_INVALID_PATH,PLZ_SCAN_REASON_LIBRARY_FULL,PLZ_SCAN_REASON_LONG_LOADER_PATH,PLZ_SCAN_REASON_RESOURCE_DEFERRED,PLZ_SCAN_REASON_NOT_SCANNED,PLZ_SCAN_REASON_NO_ARTWORK,PLZ_SCAN_REASON_INTERNAL_COMPONENT,PLZ_SCAN_REASON_COUNT } PlzScanReason;
typedef struct { const char *path; const char *display_name; PlzEntryKind kind; PlzHeaderStatus status; PlzScanReason reason; uint64_t bytes; const char *publisher,*version; bool icon_available,content_only,hbmenu_favourite,diagnostic_only; PlzGamePlatform platform; } PlzScanItem;
typedef struct { uint64_t visited, candidates, excluded, symlinks, errors, depth_skipped,metadata_cache_hits,directories_opened;uint64_t resource_deferred,directory_stamp_checks,irrelevant_regular_skipped;bool quick_scope,background_scope,checkpoint_skipped,checkpoint_index_complete; } PlzScanStats;
typedef struct PlzScan PlzScan;
typedef struct {uint64_t mtime,device,inode;} PlzScanDirectoryStamp;
typedef void (*PlzScanDirectoryFound)(const char*relative,PlzScanDirectoryStamp stamp,void*context);
/* Stat only: safe SD-relative ordinary directory (empty means root), no symlinks. */
bool plz_scan_directory_stamp(const char*root,const char*relative,PlzScanDirectoryStamp*out);
void plz_scan_set_directory_audit(PlzScan*,PlzScanDirectoryFound,void*context);
typedef void (*PlzScanFound)(const PlzScanItem *item,void *context);
/* Optional read-only metadata cache, consulted only after NRO header
 * recognition. Missing/untrusted result falls back to actual metadata read. */
typedef bool (*PlzScanMetadataLookup)(void*context,const char*canonical,PlzNroMetadata*out);
/* Optional audit channel for skipped paths, no traversal of protected subtree. */
void plz_scan_set_audit(PlzScan*,PlzScanFound,void*context);
void plz_scan_set_metadata_lookup(PlzScan*scan,PlzScanMetadataLookup lookup,void*context);
/* Host root maps to sdmc:/ for tests. Console adapter must use sdmc:/.
   Callback values are transient. No game data is loaded or executed. */
/* Quick: known roots and shallow root candidates, no permanent per-root discard. Background: remaining safe roots/ordinary resource-deferred paths, full: all safe roots. */
PlzScan *plz_scan_new_scope(const char*root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void*context,PlzScanScope scope);
/* Explicit one-file ordinary NRO refresh; no directories enumerated. */
PlzScanReason plz_scan_nro_selected_policy(const char*canonical);
PlzScan *plz_scan_new_selected(const char*root,const char*canonical,PlzScanFound found,void*context);
PlzScan *plz_scan_new_mode(const char*root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void*context,bool recovery);
PlzScan *plz_scan_new(const char *root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void *context);
PlzScanState plz_scan_step(PlzScan *scan,unsigned budget);
PlzScanStats plz_scan_stats(const PlzScan *scan);
/* Revalidate an ordinary NRO header immediately before handing to documented loader. */
bool plz_scan_hbmenu_favourite(const char*root,const char*canonical);
/* Path policy only; never opens a file. Accepted means candidate path, not a validated header. */
PlzScanReason plz_scan_nro_path_policy(const char*canonical);
const char*plz_scan_reason_name(PlzScanReason reason);
bool plz_scan_revalidate_nro(const char *root,const char *sd_path);
bool plz_scan_read_nup_icon(const char *root,const char *sd_path,unsigned char *icon,size_t cap,size_t *size);
bool plz_scan_read_nro_icon(const char *root,const char *sd_path,unsigned char *icon,size_t cap,size_t *size);
void plz_scan_cancel(PlzScan *scan);
void plz_scan_free(PlzScan *scan);
#endif
