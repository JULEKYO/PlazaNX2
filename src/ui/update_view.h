/* SPDX-License-Identifier: ISC */
#ifndef PLZ_UPDATE_VIEW_H
#define PLZ_UPDATE_VIEW_H
#include "menu_view.h"
#include "update_center.h"
void plz_update_paint(const PlzUpdateCenter*c,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
enum { PLZ_SETTINGS_COUNT=10 };
typedef struct { char value[PLZ_SETTINGS_COUNT][64]; } PlzSettingsSummary;
const char *plz_settings_name(unsigned category);
bool plz_settings_can_reset(unsigned category);
void plz_settings_paint_summary(unsigned selected,const PlzSettingsSummary*summary,const char*notice,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
void plz_settings_reset_paint(unsigned category,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
void plz_settings_style_preview(const PlzPaint*p,PlzRect viewport,PlzStyle style,const PlzCustomColors*pal,const PlzLayoutSpec*spec,const PlzVisualEntry*entries,size_t count);
void plz_settings_paint(unsigned selected,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
#endif
