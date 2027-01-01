/* SPDX-License-Identifier: ISC */
#ifndef PLZ_FILE_OPS_H
#define PLZ_FILE_OPS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_FILEOPS_PATH_CAP 1024u
#define PLZ_FILEOPS_TRASH_LIMIT 1024u
#define PLZ_FILEOPS_MAX_BYTES (UINT64_C(4)*1024*1024*1024)
typedef enum {PLZ_FILE_COPY,PLZ_FILE_MOVE,PLZ_FILE_RENAME,PLZ_FILE_TRASH,PLZ_FILE_RESTORE} PlzFileOpKind;
typedef enum {PLZ_FILE_OK,PLZ_FILE_INVALID,PLZ_FILE_PROTECTED,PLZ_FILE_NOT_FOUND,PLZ_FILE_EXISTS,PLZ_FILE_CHANGED,PLZ_FILE_IO,PLZ_FILE_LIMIT,PLZ_FILE_BUSY,PLZ_FILE_CANCELLED} PlzFileOpResult;
typedef enum {PLZ_FILE_IDLE,PLZ_FILE_PLANNED,PLZ_FILE_HASHING,PLZ_FILE_COPYING,PLZ_FILE_VERIFYING,PLZ_FILE_COMMITTING,PLZ_FILE_FINISHED,PLZ_FILE_FAILED,PLZ_FILE_CANCELED} PlzFileOpStage;
typedef struct {uint64_t token,bytes;PlzFileOpKind kind;char source[PLZ_FILEOPS_PATH_CAP],destination[PLZ_FILEOPS_PATH_CAP];unsigned trash_id;} PlzFilePlan;
typedef struct {PlzFileOpStage stage;PlzFileOpResult result;uint64_t processed,total;unsigned trash_id;bool staged_retained;} PlzFileOpProgress;
typedef struct PlzFileOps PlzFileOps;
/* Single owner, explicit UI confirmation. Native root must be sdmc:/.
 * Only ordinary allowlisted user data files, never system/backup/executables. */
PlzFileOps*plz_fileops_new(const char*root);
void plz_fileops_free(PlzFileOps*);
bool plz_fileops_user_path(const char*canonical);
PlzFileOpResult plz_fileops_plan(PlzFileOps*,PlzFileOpKind,const char*source,const char*destination,PlzFilePlan*);
PlzFileOpResult plz_fileops_plan_restore(PlzFileOps*,unsigned trash_id,PlzFilePlan*);
PlzFileOpResult plz_fileops_confirm(PlzFileOps*,uint64_t token,bool confirmed);
/* One bounded 64 KiB chunk or metadata/commit phase per tick; worker owner
 * should call this outside render loop. Cancel never removes source. */
PlzFileOpProgress plz_fileops_step(PlzFileOps*);
PlzFileOpProgress plz_fileops_progress(const PlzFileOps*);
void plz_fileops_cancel(PlzFileOps*);
/* Read-only trash information. Existing manifest+payload are verified at
 * plan/restore; missing payload means already restored or no completed trash. */
bool plz_fileops_trash_info(PlzFileOps*,unsigned id,PlzFilePlan*);
#endif
