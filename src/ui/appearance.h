/* SPDX-License-Identifier: ISC */
#ifndef PLZ_APPEARANCE_H
#define PLZ_APPEARANCE_H
#include "menu_view.h"
typedef struct { PlzStyle style; PlzCustomColors palettes[PLZ_STYLE_COUNT]; } PlzAppearance;
typedef struct { PlzColorSlot slot; unsigned channel; } PlzColorEditor;
typedef enum { PLZ_APPEAR_OK,PLZ_APPEAR_BACKUP,PLZ_APPEAR_MISSING,PLZ_APPEAR_INVALID,PLZ_APPEAR_IO } PlzAppearanceResult;
void plz_appearance_defaults(PlzAppearance *appearance);
bool plz_appearance_style(PlzAppearance *appearance,PlzStyle style);
void plz_color_editor_start(PlzColorEditor *editor);
void plz_color_editor_slot(PlzColorEditor *editor,int direction);
void plz_color_editor_channel(PlzColorEditor *editor,int direction);
bool plz_color_editor_adjust(PlzAppearance *appearance,const PlzColorEditor *editor,int delta);
void plz_color_editor_reset(PlzAppearance *appearance,const PlzColorEditor *editor);
void plz_color_editor_paint(const PlzAppearance *appearance,const PlzColorEditor *editor,const PlzPaint *paint);
PlzAppearanceResult plz_appearance_load(PlzAppearance *appearance,const char *config_dir);
PlzAppearanceResult plz_appearance_save(const PlzAppearance *appearance,const char *config_dir);
#endif
