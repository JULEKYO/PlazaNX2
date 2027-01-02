/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_UPDATE_H
#define PLZ_LOCAL_UPDATE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_LU_NRO_MAX (8u*1024u*1024u)
#define PLZ_LU_RELATIVE "switch/Plaza-NX2/Plaza-NX2.nro"
#define PLZ_LU_INBOX "sdmc:/switch/Plaza-NX2/update-inbox"
typedef enum {
 PLZ_LU_OK, PLZ_LU_MISSING, PLZ_LU_INVALID, PLZ_LU_IO,
 PLZ_LU_CONFIRM_REQUIRED, PLZ_LU_CHANGED, PLZ_LU_CONFLICT,
 PLZ_LU_OFFLINE_REQUIRED, PLZ_LU_RECOVERY_REQUIRED, PLZ_LU_SAME_VERSION
} PlzLuResult;
typedef enum { PLZ_LU_NONE, PLZ_LU_PENDING, PLZ_LU_APPLIED, PLZ_LU_ROLLED_BACK, PLZ_LU_NEEDS_RECOVERY, PLZ_LU_UNRESOLVED } PlzLuPhase;
typedef struct {char sha256[65],name[32],publisher[32],version[17];uint64_t size;} PlzLuImage;
typedef struct {PlzLuImage current,candidate;char commit[41];} PlzLuProbe;
typedef struct {char old_sha[65],new_sha[65],commit[41];uint64_t old_bytes,new_bytes;PlzLuPhase phase;bool have_previous;} PlzLuStatus;
/* Probe only. The package is an already-extracted, user-supplied CI artifact.
 * SHA256SUMS.txt must name exactly the ordinary separate app NRO,
 * BUILD-COMMIT.txt exactly a 40-character lower-case commit hash.
 * These are metadata, not signatures: user must trust the exact digest. */
PlzLuResult plz_lu_probe(const char*sd_root,const char*package_root,PlzLuProbe*out);
/* Report only the verified ordinary Plaza package on SD. This is not a
 * running-version probe; an absent or different path stays unknown. */
PlzLuResult plz_lu_current_image(const char*sd_root,PlzLuImage*out);
/* Explicit confirmation includes both old/new SHA and source commit observed in probe.
 * Stage writes only under switch/Plaza-NX2/.plaza-update/<new_sha>.
 * Never replaces a running executable, regardless of platform. */
PlzLuResult plz_lu_stage(const char*sd_root,const char*package_root,const PlzLuProbe*approved,bool confirmed);
PlzLuResult plz_lu_status(const char*sd_root,const char*new_sha,PlzLuStatus*out);
/* Offline host only, with the console not using the SD card. These functions
 * return OFFLINE_REQUIRED in native Switch builds. No automatic apply. */
PlzLuResult plz_lu_apply(const char*sd_root,const char*new_sha,bool confirmed_offline);
PlzLuResult plz_lu_rollback(const char*sd_root,const char*new_sha,bool confirmed_offline);
PlzLuResult plz_lu_recover(const char*sd_root,const char*new_sha,bool confirmed_offline);
const char*plz_lu_result_name(PlzLuResult);
const char*plz_lu_phase_name(PlzLuPhase);
#endif
