/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SESSION_H
#define PLZ_SESSION_H
#include "library.h"
#include "scan.h"
typedef struct PlzSession PlzSession;
#define PLZ_SCAN_DIAGNOSTIC_RECENT 128u
typedef struct {uint64_t id,bytes;PlzEntryKind kind;PlzScanReason reason;char name[PLZ_NAME_CAP];} PlzScanDiagnostic;
typedef struct {uint64_t reasons[PLZ_SCAN_REASON_COUNT],total;size_t recent;} PlzScanDiagnosticSummary;
/* Aggregate and redacted recent reasons; `show_name` is explicit local UI only,
 * never used by default diagnostic exports. No filesystem calls. */
PlzScanDiagnosticSummary plz_session_scan_diagnostics(const PlzSession*);
bool plz_session_scan_diagnostic_at(const PlzSession*,size_t newest_index,bool show_name,PlzScanDiagnostic*out);
PlzScanReason plz_session_scan_reason(const PlzSession*,const char*canonical);
/* Only the dedicated config directory is used; startup never writes. */
PlzSession *plz_session_new_mode(const char*sd_root,const char*config_dir,size_t capacity,bool recovery);
PlzSession *plz_session_new(const char *sd_root,const char *config_dir,size_t capacity);
/* Native ordinary sessions consume bounded immutable scanner results only.
 * Recovery and portable builds retain the synchronous read-only path. */
void plz_session_tick(PlzSession *session,unsigned budget);
PlzLibrary *plz_session_library(PlzSession *session);
/* Borrowed immutable root for the exact same session used by NRO validation. */
const char *plz_session_sd_root(const PlzSession *session);
PlzScanState plz_session_scan_state(const PlzSession *session);
PlzScanScope plz_session_scan_scope(const PlzSession*session);
/* True only after the original quick discovery has drained and completed.
 * A cancelled/replaced/partial/capped startup scan never reports success. */
bool plz_session_startup_quick_complete(const PlzSession*);
PlzScanStats plz_session_scan_stats(const PlzSession *session);
PlzConfigResult plz_session_load_status(const PlzSession *session);
bool plz_session_index_fresh(const PlzSession*s,size_t index);
bool plz_session_index_metadata_fresh(const PlzSession*s,size_t index);
size_t plz_session_import_hbmenu_favourites(PlzSession*session);
PlzConfigResult plz_session_save(PlzSession *session);
/* New/renamed discoveries not yet checkpointed into own library config. */
bool plz_session_discovery_dirty(const PlzSession*session);
/* Return a fresh recognized ordinary homebrew path only, not a launch.
   Platform code must revalidate before a documented loader call. */
bool plz_session_homebrew_path(PlzSession *session,const char *selected,char *out,size_t cap);
/* Native rescan invalidates queued generation without waiting on SD I/O. */
bool plz_session_rescan(PlzSession *session);
/* Explicit one-file refresh while idle. Retains library and organization. */
bool plz_session_refresh_selected_nro(PlzSession*,const char*canonical);
const char*plz_session_selected_nro_path(const PlzSession*);
/* Bounded known-root refresh, used for startup/resume rather than full SD. */
bool plz_session_quick_refresh(PlzSession*session);
/* Begin nonstandard discovery only after a completed quick scan. Native worker
 * checks a persisted, complete-background freshness marker without UI I/O.
 * Manual Full Refresh always bypasses the marker. Returns false if already
 * attempted during this session or recovery/active scan. */
bool plz_session_background_refresh(PlzSession*session);
/* Cancel and join worker; call before loader handoff / Hot Reload / exit. */
void plz_session_stop_scan(PlzSession *session);
/* Cleanup never implicitly saves or changes discovered files. */
void plz_session_free(PlzSession *session);
#endif
