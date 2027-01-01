/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CONTROLLER_STATUS_VIEW_H
#define PLZ_CONTROLLER_STATUS_VIEW_H
#include "controller_status_switch2.h"
#include "menu_view.h"
#define PLZ_CONTROLLER_PAGES 3u
typedef enum {PLZ_CTRL_VIEW_NONE,PLZ_CTRL_VIEW_BACK,PLZ_CTRL_VIEW_REFRESH} PlzControllerViewAction;
typedef struct {unsigned page;} PlzControllerStatusView;
void plz_controller_view_page(PlzControllerStatusView*,int direction);
PlzControllerViewAction plz_controller_view_touch(PlzControllerStatusView*,int x,int y);
void plz_controller_view_paint(const PlzControllerStatusView*,const PlzControllerStatus*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
#endif
