/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ROM_CATALOG_H
#define PLZ_ROM_CATALOG_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_ROM_PATH_CAP 1024
#define PLZ_ROM_TITLE_CAP 160
#define PLZ_ROM_ID_CAP 65
#define PLZ_ROM_MAX_ROOTS 16
#define PLZ_ROM_MAX_DEPTH 64
#define PLZ_ROM_NEXT_CAP 512
#define PLZ_ROM_ARGV_CAP 2048
typedef enum {
    PLZ_ROM_UNKNOWN, PLZ_ROM_NES, PLZ_ROM_SNES, PLZ_ROM_N64,
    PLZ_ROM_GB, PLZ_ROM_GBC, PLZ_ROM_GBA, PLZ_ROM_NDS, PLZ_ROM_3DS,
    PLZ_ROM_GENESIS, PLZ_ROM_SMS, PLZ_ROM_GG, PLZ_ROM_ATARI2600,
    PLZ_ROM_PS1, PLZ_ROM_PS2, PLZ_ROM_PSP, PLZ_ROM_GAMECUBE, PLZ_ROM_WII,
    PLZ_ROM_SYSTEM_COUNT
} PlzRomSystem;
typedef enum { PLZ_ROM_RECOGNIZED, PLZ_ROM_AMBIGUOUS, PLZ_ROM_MALFORMED, PLZ_ROM_UNREADABLE } PlzRomStatus;
typedef enum { PLZ_ROMSCAN_ACTIVE, PLZ_ROMSCAN_DONE, PLZ_ROMSCAN_PARTIAL, PLZ_ROMSCAN_CANCELLED } PlzRomScanState;
typedef enum { PLZ_ROM_CONTAINER_NONE, PLZ_ROM_CONTAINER_ZIP, PLZ_ROM_CONTAINER_PLAYLIST, PLZ_ROM_CONTAINER_CUE } PlzRomContainer;
typedef struct {
    char path[PLZ_ROM_PATH_CAP], title[PLZ_ROM_TITLE_CAP], id[PLZ_ROM_ID_CAP];
    PlzRomSystem system;
    PlzRomStatus status;
    uint64_t bytes;
    int64_t mtime;
    PlzRomContainer container;
    unsigned member_count;
} PlzRomEntry;
typedef struct {
    uint64_t visited, candidates, recognized, ambiguous, malformed, unreadable,
             excluded, duplicates, depth_skipped, errors, capacity_skipped;
} PlzRomStats;
typedef struct PlzRomCatalog PlzRomCatalog;
/* Defaults to sdmc:/roms when roots empty; explicit sdmc:/ explores ordinary
 * accessible SD paths recursively, excluding private/system/save directories.
 * Caller owns root and path strings only until this function returns.
 * Each step visits at most budget directory entries. No read/writes to saves,
 * no extraction, no launch. Exceeding capacity yields explicit PARTIAL. */
PlzRomCatalog *plz_rom_catalog_new(const char *mounted_root,
    const char *const *roots, size_t root_count, size_t entry_capacity);
PlzRomScanState plz_rom_catalog_step(PlzRomCatalog*, unsigned budget);
void plz_rom_catalog_cancel(PlzRomCatalog*);
void plz_rom_catalog_free(PlzRomCatalog*);
size_t plz_rom_catalog_count(const PlzRomCatalog*);
const PlzRomEntry *plz_rom_catalog_at(const PlzRomCatalog*,size_t);
const PlzRomEntry *plz_rom_catalog_find(const PlzRomCatalog*,const char *id);
PlzRomStats plz_rom_catalog_stats(const PlzRomCatalog*);
const char *plz_rom_system_name(PlzRomSystem);
/* Single-file, read-only format identification. false = not a supported
 * candidate or unsafe path. Ambiguous/malformed candidates retained. */
bool plz_rom_probe(const char *mounted_root,const char *canonical,PlzRomEntry*);
/* Native emulator provider pinned release. "Release tested" means upstream
 * reports a hardware test; Plaza itself has not completed device tests. */
typedef enum { PLZ_BACKEND_RELEASE_TESTED, PLZ_BACKEND_RELEASE_BUILT, PLZ_BACKEND_EXPERIMENTAL } PlzRomBackendEvidence;
typedef enum {PLZ_ROM_ROUTE_POSITIONAL,PLZ_ROM_ROUTE_GAME_FLAG} PlzRomRoute;
typedef struct {
   const char *id,*label,*release_url,*filename,*sha256;
   const char *primary_dir,*alternate_dir;
   uint64_t system_mask;
   PlzRomBackendEvidence evidence;
   PlzRomRoute route;bool requires_full_application;
} PlzRomBackend;
size_t plz_rom_backend_count(void);
const PlzRomBackend *plz_rom_backend_at(size_t);
const PlzRomBackend *plz_rom_backend_find(const char *id);
bool plz_rom_backend_default_path(const PlzRomBackend*,bool alternate,char*,size_t);
bool plz_rom_backend_compatible(const PlzRomBackend*,const PlzRomEntry*);
/* Reason shown when a recognized entry has no compatible direct backend. */
const char *plz_rom_unavailable_reason(const PlzRomEntry*);
typedef enum {
   PLZ_ROM_PLAN_OK_EXPERIMENTAL, PLZ_ROM_PLAN_INVALID, PLZ_ROM_PLAN_CONTENT_CHANGED,
   PLZ_ROM_PLAN_UNSUPPORTED, PLZ_ROM_PLAN_BACKEND_MISSING, PLZ_ROM_PLAN_BACKEND_CHANGED,
   PLZ_ROM_PLAN_ARG_TOO_LONG, PLZ_ROM_PLAN_CANCELLED
} PlzRomPlanResult;
const char *plz_rom_plan_result_text(PlzRomPlanResult);
typedef struct {
   char nro[PLZ_ROM_NEXT_CAP], argv[PLZ_ROM_ARGV_CAP];
   bool requires_full_application;
} PlzRomLaunchPlan;
/* Explicit association with a known backend ID and actual canonical installed
 * backend NRO. Verifies official SHA256, re-probes the content, and produces
 * ordinary hbloader argv only. Must run in a worker (hashing). Does NOT call
 * envSetNextLoad; dispatch is a separate caller-confirmed action. */
typedef bool (*PlzRomPlanCancel)(void*);
PlzRomPlanResult plz_rom_launch_plan_cancelable(const char *mounted_root,const PlzRomEntry*,
                                      const char *backend_id,const char *backend_path,
                                      PlzRomLaunchPlan*,PlzRomPlanCancel,void*);
PlzRomPlanResult plz_rom_launch_plan(const char *mounted_root,const PlzRomEntry*,
                                      const char *backend_id,const char *backend_path,
                                      PlzRomLaunchPlan*);
/* Local stable-ID preferences, separate from discovery and backend execution.
 * No files move. Missing ROMs retain preferences for next refresh.
 * Backend selection is explicit intent only; launch still requires fresh
 * plz_rom_launch_plan() verification. */
#define PLZ_ROM_PREFS_MAX 4096
typedef struct {
    char id[PLZ_ROM_ID_CAP],backend_id[48],backend_path[PLZ_ROM_PATH_CAP];
    bool favourite,pinned;
} PlzRomPreference;
typedef struct PlzRomPreferences PlzRomPreferences;
typedef enum { PLZ_ROM_PREF_OK, PLZ_ROM_PREF_BACKUP, PLZ_ROM_PREF_MISSING,
               PLZ_ROM_PREF_INVALID, PLZ_ROM_PREF_IO, PLZ_ROM_PREF_LIMIT,
               PLZ_ROM_PREF_MEMORY, PLZ_ROM_PREF_CANCELLED } PlzRomPrefResult;
PlzRomPreferences *plz_rom_preferences_new(void);
PlzRomPreferences *plz_rom_preferences_clone(const PlzRomPreferences*);
void plz_rom_preferences_free(PlzRomPreferences*);
const PlzRomPreference *plz_rom_preference(const PlzRomPreferences*,const char *id);
/* Remembered console is UI-only; UNKNOWN means no remembered console. */
PlzRomSystem plz_rom_preference_console(const PlzRomPreferences*);
PlzRomPrefResult plz_rom_preference_remember_console(PlzRomPreferences*,PlzRomSystem);
/* Multiple console-library pins are independent of individual ROM pins. */
bool plz_rom_preference_console_pinned(const PlzRomPreferences*,PlzRomSystem);
PlzRomPrefResult plz_rom_preference_pin_console(PlzRomPreferences*,PlzRomSystem,bool);
PlzRomPrefResult plz_rom_preference_favourite(PlzRomPreferences*,const char *id,bool value);
PlzRomPrefResult plz_rom_preference_pin(PlzRomPreferences*,const char *id,bool value);
PlzRomPrefResult plz_rom_preference_associate(PlzRomPreferences*,const PlzRomEntry*,
                      const char *backend_id,const char *backend_path,bool confirmed);
PlzRomPrefResult plz_rom_preference_unlink(PlzRomPreferences*,const char *id,bool confirmed);
PlzRomPrefResult plz_rom_preferences_save(const PlzRomPreferences*,const char *config_dir);
PlzRomPrefResult plz_rom_preferences_load(PlzRomPreferences*,const char *config_dir);
#endif
