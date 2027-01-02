/* SPDX-License-Identifier: ISC */
#ifndef PLZ_STORE_WORKER_H
#define PLZ_STORE_WORKER_H
#include "addon_package.h"
#include "hpak_catalog.h"
#define PLZ_STORE_PATH_CAP 768
#define PLZ_STORE_INBOX_CAP 128
#define PLZ_STORE_INSTALLED_CAP 64
typedef enum { PLZ_STORE_REFRESH,PLZ_STORE_INSPECT,PLZ_STORE_INSTALL,PLZ_STORE_ENABLE,PLZ_STORE_DISABLE,PLZ_STORE_REMOVE,PLZ_STORE_ROLLBACK,PLZ_STORE_HPAK } PlzStoreOp;
typedef enum { PLZ_STORE_SOURCE_MISSING,PLZ_STORE_SOURCE_READY,PLZ_STORE_SOURCE_INVALID } PlzStoreSource;
typedef struct {char filename[128];uint64_t size;} PlzStoreInbox;
typedef struct {
 PlzHpakCatalog catalog;
 PlzStoreSource source[2];
 PlzAddonResult installed_result,inbox_result;
 PlzAddonListing installed[PLZ_STORE_INSTALLED_CAP];size_t installed_count;
 PlzStoreInbox inbox[PLZ_STORE_INBOX_CAP];size_t inbox_count;
} PlzStoreSnapshot;
typedef struct {
 PlzStoreOp op;bool confirmed;
 char filename[128],id[PLZ_ADDON_ID_CAP],sha[65];
 PlzAddonState expected;bool expected_absent;
} PlzStoreRequest;
typedef struct {uint64_t device,inode,bytes;int64_t modified,changed;} PlzStoreStamp;
typedef struct {PlzStoreStamp loader,main,dir,run;} PlzStoreHandoffStamp;
typedef struct {
 PlzStoreOp op;PlzAddonResult status;
 PlzStoreSnapshot *snapshot;PlzAddonInfo *preview;
 uint64_t package_bytes;PlzAddonState preview_state;bool preview_absent;char handoff[PLZ_STORE_PATH_CAP],notice[144];PlzStoreHandoffStamp handoff_stamp;
} PlzStoreReply;
typedef struct PlzStoreWorker PlzStoreWorker;
/* Root paths supplied by trusted launcher; worker owns no external data. */
PlzStoreWorker *plz_store_worker_new(const char *config_root,const char *addon_root,const char *sdroot);
/* Data-only manager: no catalog reads or handoff capability. */
PlzStoreWorker *plz_store_worker_new_addons(const char *config_root,const char *addon_root,const char *sdroot);
bool plz_store_worker_request(PlzStoreWorker*w,const PlzStoreRequest*r);
bool plz_store_worker_busy(PlzStoreWorker*w);
/* Transfer ownership once; no I/O. */
PlzStoreReply *plz_store_worker_take(PlzStoreWorker*w);
void plz_store_reply_free(PlzStoreReply*r);
void plz_store_worker_close(PlzStoreWorker*w);
/* Fast final stamp/path check after suspension, not atomic against external writers. */
bool plz_store_handoff_fresh(const char*sd,const char*path,const PlzStoreHandoffStamp*stamp);
#ifdef PLZ_STORE_TEST
PlzAddonResult plz_store_test_hpak(const char*sd,const char*ldr,const char*main,char path[PLZ_STORE_PATH_CAP],PlzStoreHandoffStamp*stamp);
#endif
#endif
