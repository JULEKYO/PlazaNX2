/* SPDX-License-Identifier: ISC
 * Local port metadata and review gate. Not a PC emulator or game installer. */
#ifndef PLZ_PC_RUNTIME_H
#define PLZ_PC_RUNTIME_H
#include "launch.h"
#define PLZ_RUNTIME_PATH_CAP 512u
#define PLZ_RUNTIME_MAX_NRO (128u*1024u*1024u)
typedef enum {PLZ_RUNTIME_BUTTERSCOTCH,PLZ_RUNTIME_XASH3D,PLZ_RUNTIME_TERRARIA,PLZ_RUNTIME_SOURCE1,PLZ_RUNTIME_PORTAL,PLZ_RUNTIME_PORTAL2,PLZ_RUNTIME_MEGABONK,PLZ_RUNTIME_CRAB_CHAMPIONS,PLZ_RUNTIME_DOOM,PLZ_RUNTIME_USER_PORT,PLZ_RUNTIME_COUNT} PlzRuntimeKind;
typedef enum {PLZ_RT_UPSTREAM_ARTIFACT,PLZ_RT_PORT_CANDIDATE,PLZ_RT_UNAVAILABLE,PLZ_RT_USER_REVIEW} PlzRuntimeEvidence;
typedef struct {PlzRuntimeKind kind;PlzRuntimeEvidence evidence;const char*label,*upstream,*native_nro,*required_marker,*note,*expected_sha256;} PlzRuntimeDescriptor;
const PlzRuntimeDescriptor*plz_runtime_descriptor(PlzRuntimeKind kind);
typedef enum {PLZ_RT_OK,PLZ_RT_NOT_SUPPORTED,PLZ_RT_INVALID_PATH,PLZ_RT_NRO_MISSING_OR_STALE,PLZ_RT_MARKER_MISSING,PLZ_RT_INVALID_MARKER,PLZ_RT_NRO_TOO_LARGE,PLZ_RT_IO,PLZ_RT_CHANGED,PLZ_RT_CONFIRM_REQUIRED,PLZ_RT_CANCELLED,PLZ_RT_NRO_HASH_MISMATCH,PLZ_RT_AUX_MISSING,PLZ_RT_INVALID_WAD} PlzRuntimeResult;
typedef struct {PlzRuntimeKind kind;char nro[PLZ_RUNTIME_PATH_CAP],marker[PLZ_RUNTIME_PATH_CAP];uint64_t nro_size,marker_size;int64_t marker_mtime;uint8_t nro_digest[32],marker_metadata_digest[32];uint64_t aux_size[2];int64_t aux_mtime[2];} PlzRuntimeReview;
/* Only explicit review. For known runtime profiles use NULL paths to select its
 * documented directory; user-port requires both exact local paths. Result
 * verifies observed local file properties, not provenance or game ownership. */
/* Worker-only I/O path: does not touch the mutable Plaza session/library. */
typedef bool (*PlzRuntimeCancel)(void*context);
PlzRuntimeResult plz_runtime_review_root(const char*sd_root,PlzRuntimeKind kind,const char*nro,const char*marker,PlzRuntimeCancel cancel,void*context,PlzRuntimeReview*out);
bool plz_runtime_review_matches(const PlzRuntimeReview*a,const PlzRuntimeReview*b);
PlzRuntimeResult plz_runtime_review(PlzSession*s,PlzRuntimeKind kind,const char*nro,const char*marker,PlzRuntimeReview*out);
/* Explicit second action. Recheck exact selected ordinary NRO and asset
 * presence/size/timestamp; no shell, path overrides, env changes, download,
 * gameplay asset loading, game arguments or game save access. */
PlzRuntimeResult plz_runtime_launch(PlzSession*s,const PlzRuntimeReview*review,bool confirmed,const PlzLoader*loader,PlzLaunchResult*out);
const char*plz_runtime_result_text(PlzRuntimeResult r);
#endif
