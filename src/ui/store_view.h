/* SPDX-License-Identifier: ISC */
#ifndef PLZ_STORE_VIEW_H
#define PLZ_STORE_VIEW_H
#include "store_worker.h"
#include "menu_view.h"
typedef enum { PLZ_STORE_INDEPENDENT,PLZ_STORE_INBOX,PLZ_STORE_INSTALLED,PLZ_STORE_CATALOG } PlzStoreTab;
typedef enum { PLZ_STORE_CMD_NONE,PLZ_STORE_CMD_UP,PLZ_STORE_CMD_DOWN,PLZ_STORE_CMD_LEFT,PLZ_STORE_CMD_RIGHT,PLZ_STORE_CMD_PREV,PLZ_STORE_CMD_NEXT,PLZ_STORE_CMD_PAGE_PREV,PLZ_STORE_CMD_PAGE_NEXT,PLZ_STORE_CMD_ACCEPT,PLZ_STORE_CMD_BACK,PLZ_STORE_CMD_REFRESH,PLZ_STORE_CMD_Y,PLZ_STORE_CMD_PLUS,PLZ_STORE_CMD_MINUS } PlzStoreCommand;
typedef enum {PLZ_COMPAT_ALL,PLZ_COMPAT_SWITCH1_LISTED,PLZ_COMPAT_SWITCH2_LISTED,PLZ_COMPAT_SWITCH2_VERIFIED,PLZ_COMPAT_SWITCH2_UNKNOWN,PLZ_COMPAT_COUNT} PlzStoreCompat;
typedef struct {
 PlzStoreCompat compat;
 bool active,busy,keyboard,confirm,catalog_only,addons_only,catalog_detail;PlzStoreTab tab;size_t selected,key;unsigned category,category_count;char categories[33][64];size_t category_sizes[33];
 PlzStoreWorker *worker;PlzStoreSnapshot *snapshot;PlzStoreReply *preview;PlzStoreRequest pending;
 char query[80],notice[144],handoff[PLZ_STORE_PATH_CAP];PlzStoreHandoffStamp handoff_stamp;
 size_t filtered[PLZ_HPAK_CAP],count;
} PlzStoreView;
/* Local data-only packages. Installed/Inbox tabs, no online catalog or handoff. */
bool plz_store_view_open_addons(PlzStoreView*,const char*,const char*,const char*);
bool plz_store_view_open_catalog(PlzStoreView*,const char*,const char*,const char*);
bool plz_store_view_open(PlzStoreView*v,const char*config,const char*addons,const char*sd);
void plz_store_view_close(PlzStoreView*v);
/* Poll is nonblocking; handoff is populated only after explicit, pinned verification. */
void plz_store_view_tick(PlzStoreView*v);
void plz_store_view_command(PlzStoreView*v,PlzStoreCommand cmd);
void plz_store_view_touch(PlzStoreView*v,int x,int y);
void plz_store_view_paint(const PlzStoreView*v,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal);
#endif
