/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CONTROLLER_STATUS_VIEW_H
#define PLZ_CONTROLLER_STATUS_VIEW_H
#include "controller_status_switch2.h"
#include "menu_view.h"
#define PLZ_CONTROLLER_PAGES 3u
typedef enum {PLZ_CTRL_VIEW_NONE,PLZ_CTRL_VIEW_BACK,PLZ_CTRL_VIEW_REFRESH,PLZ_CTRL_VIEW_TEST,PLZ_CTRL_VIEW_TEST_EXIT} PlzControllerViewAction;
typedef struct {unsigned page,row;bool testing;PlzControllerInput input;} PlzControllerStatusView;
void plz_controller_view_move(PlzControllerStatusView*,int direction);
void plz_controller_view_test(PlzControllerStatusView*,bool enabled);
void plz_controller_view_sample(PlzControllerStatusView*);
void plz_controller_view_page(PlzControllerStatusView*,int direction);
PlzControllerViewAction plz_controller_view_touch(PlzControllerStatusView*,int x,int y);
void plz_controller_view_paint(const PlzControllerStatusView*,const PlzControllerStatus*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
#endif
