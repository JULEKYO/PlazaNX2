/* SPDX-License-Identifier: ISC */
#ifndef PLZ_UPDATE_VIEW_H
#define PLZ_UPDATE_VIEW_H
#include "menu_view.h"
#include "update_center.h"
void plz_update_paint(const PlzUpdateCenter*c,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
enum { PLZ_SETTINGS_KAIHEN=10, PLZ_SETTINGS_TOOLBAR=11, PLZ_SETTINGS_DIAGNOSTICS=12, PLZ_SETTINGS_COUNT=13 };
typedef struct { char value[PLZ_SETTINGS_COUNT][64]; } PlzSettingsSummary;
unsigned plz_settings_row(unsigned category);
unsigned plz_settings_move(unsigned category,int direction);
const char *plz_settings_name(unsigned category);
bool plz_settings_can_reset(unsigned category);
#define PLZ_SETTINGS_PANEL_MAX 132
#define PLZ_SETTINGS_PANEL_PAGE 8
typedef struct {char name[80],value[72],detail[112];bool adjustable;} PlzSettingsRow;
typedef struct {unsigned category;bool active,preview;size_t count,selected;PlzSettingsRow row[PLZ_SETTINGS_PANEL_MAX];char notice[128],hint_a[44],hint_x[44],hint_y[44],hint_b[44];} PlzSettingsPanel;
typedef enum {PLZ_SETTINGS_HIT_NONE,PLZ_SETTINGS_HIT_CATEGORY,PLZ_SETTINGS_HIT_ROW,PLZ_SETTINGS_HIT_DECREASE,PLZ_SETTINGS_HIT_INCREASE,PLZ_SETTINGS_HIT_A,PLZ_SETTINGS_HIT_X,PLZ_SETTINGS_HIT_Y,PLZ_SETTINGS_HIT_B} PlzSettingsHitKind;
typedef struct {PlzSettingsHitKind kind;size_t index;} PlzSettingsHit;
void plz_settings_split_paint(const PlzSettingsPanel*panel,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal);
PlzSettingsHit plz_settings_split_hit(const PlzSettingsPanel*panel,int x,int y);
void plz_settings_paint_summary(unsigned selected,const PlzSettingsSummary*summary,const char*notice,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
void plz_settings_reset_paint(unsigned category,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
void plz_settings_style_preview(const PlzPaint*p,PlzRect viewport,PlzStyle style,const PlzCustomColors*pal,const PlzLayoutSpec*spec,const PlzVisualEntry*entries,size_t count);
void plz_settings_paint(unsigned selected,const PlzPaint*p,PlzStyle style,const PlzCustomColors*palette);
#endif
