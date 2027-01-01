/* SPDX-License-Identifier: ISC */
#ifndef PLZ_UPDATE_VIEW_H
#define PLZ_UPDATE_VIEW_H
#include "menu_view.h"
#include "update_center.h"
void plz_update_paint(const PlzUpdateCenter*c,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
void plz_settings_paint(unsigned selected,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
#endif
