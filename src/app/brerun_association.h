/* SPDX-License-Identifier: ISC
 * Explicit local association to an existing ordinary BreRun hbmenu NRO.
 * No backend launch arguments, package processing or save access. */
#ifndef PLZ_BRERUN_ASSOCIATION_H
#define PLZ_BRERUN_ASSOCIATION_H
#include "launch.h"
#define PLZ_BR_SHORTCUT_PATH_CAP 96u
#define PLZ_BR_ASSOC_MAX 512u
#define PLZ_BR_ASSOC_FILE "plz-brerun-links.v1"
typedef struct {
 char path[PLZ_BR_SHORTCUT_PATH_CAP],id[33],revision[33],title_id[17],title[96],version[16];
 unsigned platform;uint8_t digest[32];
} PlzBreRunShortcut;
typedef enum {PLZ_BR_OK,PLZ_BR_UNLINKED,PLZ_BR_NOT_FRESH,PLZ_BR_INVALID_SOURCE,PLZ_BR_INVALID_SHORTCUT,PLZ_BR_CHANGED,PLZ_BR_CONFLICT,PLZ_BR_LIMIT,PLZ_BR_NO_MEMORY,PLZ_BR_CANCELLED} PlzBreRunResult;
typedef struct PlzBreRunAssociations PlzBreRunAssociations;
PlzBreRunAssociations*plz_brerun_associations_new(void);
void plz_brerun_associations_free(PlzBreRunAssociations*a);
/* Cheap selection-list filter only; a matching filename is not a trusted NRO. */
bool plz_brerun_shortcut_candidate(const PlzEntry*entry);
/* Explicit selection: fresh NRO header, bounded documented shortcut record,
 * matching filename ID, available flag, whole-file CRC and SHA-256. */
PlzBreRunResult plz_brerun_shortcut_inspect(PlzSession*s,const char*path,PlzBreRunShortcut*out);
/* UI may enumerate candidates from the existing library; no filesystem walk. */
const char *plz_brerun_result_text(PlzBreRunResult result);
size_t plz_brerun_candidate_count(PlzSession*s);
const PlzEntry*plz_brerun_candidate_at(PlzSession*s,size_t row);
/* The user must confirm the specific source and selected inspected shortcut.
 * Snapshot must still match on commit. No automatic association by name. */
PlzBreRunResult plz_brerun_association_set(PlzBreRunAssociations*a,PlzSession*s,const char*inventory,const PlzBreRunShortcut*selected,bool confirmed);
bool plz_brerun_association_remove(PlzBreRunAssociations*a,const char*inventory);
/* Metadata-only lookup for render UI. Not a launch-eligibility claim. */
const PlzBreRunShortcut*plz_brerun_association_lookup(const PlzBreRunAssociations*a,const char*inventory);
/* Explicit action only: validate current inventory row, its last observed
 * metadata and exact unchanged
 * previously selected shortcut. Changed/replaced shortcuts require rebind. */
PlzBreRunResult plz_brerun_association_check(const PlzBreRunAssociations*a,PlzSession*s,const char*inventory,PlzBreRunShortcut*out);
/* PLZ_BR_OK means validated association; actual loader result is separate. */
PlzBreRunResult plz_brerun_association_launch(const PlzBreRunAssociations*a,PlzSession*s,const char*inventory,const PlzLoader*loader,PlzLaunchResult*out);
PlzConfigResult plz_brerun_associations_save(const PlzBreRunAssociations*a,const char*config_dir);
PlzConfigResult plz_brerun_associations_load(PlzBreRunAssociations*a,const char*config_dir);
#endif
