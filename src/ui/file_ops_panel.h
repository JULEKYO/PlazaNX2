/* SPDX-License-Identifier: ISC */
#ifndef PLZ_FILE_OPS_PANEL_H
#define PLZ_FILE_OPS_PANEL_H
#include "file_ops.h"
#include "file_browser.h"
#include "menu_view.h"
typedef enum {PLZ_FOP_CLOSED,PLZ_FOP_MENU,PLZ_FOP_DESTINATION,PLZ_FOP_RENAME,PLZ_FOP_CONFIRM,PLZ_FOP_WORKING,PLZ_FOP_RESULT,PLZ_FOP_TRASH} PlzFileOpsPanelStage;
typedef enum {PLZ_FOP_NONE,PLZ_FOP_UP,PLZ_FOP_DOWN,PLZ_FOP_LEFT,PLZ_FOP_RIGHT,PLZ_FOP_ACCEPT,PLZ_FOP_BACK,PLZ_FOP_EXTRA,PLZ_FOP_FINISH,PLZ_FOP_PREV_PAGE,PLZ_FOP_NEXT_PAGE} PlzFileOpsCommand;
typedef struct PlzFileOpsPanel PlzFileOpsPanel;
PlzFileOpsPanel*plz_fileops_panel_new(const char*root);
/* False while worker active; requests cancellation but does not free live state. */
bool plz_fileops_panel_free(PlzFileOpsPanel*);
PlzFileOpsPanelStage plz_fileops_panel_stage(const PlzFileOpsPanel*);
bool plz_fileops_panel_open(PlzFileOpsPanel*,const PlzFileBrowser*);
bool plz_fileops_panel_open_trash(PlzFileOpsPanel*);
void plz_fileops_panel_tick(PlzFileOpsPanel*);
void plz_fileops_panel_command(PlzFileOpsPanel*,PlzFileOpsCommand);
void plz_fileops_panel_touch(PlzFileOpsPanel*,int logical_x,int logical_y);
void plz_fileops_panel_paint(const PlzFileOpsPanel*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
PlzFileOpProgress plz_fileops_panel_progress(PlzFileOpsPanel*);
#endif
