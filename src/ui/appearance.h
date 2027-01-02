/* SPDX-License-Identifier: ISC */
#ifndef PLZ_APPEARANCE_H
#define PLZ_APPEARANCE_H
#include "menu_view.h"
typedef struct { PlzStyle style; PlzCustomColors palettes[PLZ_STYLE_COUNT]; } PlzAppearance;
typedef struct { PlzColorSlot slot; unsigned channel; } PlzColorEditor;
typedef enum { PLZ_APPEAR_OK,PLZ_APPEAR_BACKUP,PLZ_APPEAR_MISSING,PLZ_APPEAR_INVALID,PLZ_APPEAR_IO,PLZ_APPEAR_EXISTS } PlzAppearanceResult;
void plz_appearance_defaults(PlzAppearance *appearance);
bool plz_appearance_style(PlzAppearance *appearance,PlzStyle style);
/* Preview-only copy of active-style palette. Zero is current, 1 light,
 * 2 dark, 3 restores style defaults; no I/O and no mutation of source. */
bool plz_appearance_palette_preview(const PlzAppearance*,unsigned choice,PlzAppearance*);
void plz_color_editor_start(PlzColorEditor *editor);
void plz_color_editor_slot(PlzColorEditor *editor,int direction);
void plz_color_editor_channel(PlzColorEditor *editor,int direction);
bool plz_color_editor_adjust(PlzAppearance *appearance,const PlzColorEditor *editor,int delta);
void plz_color_editor_reset(PlzAppearance *appearance,const PlzColorEditor *editor);
typedef enum {PLZ_COLOR_POINTER_NONE,PLZ_COLOR_POINTER_EDIT,PLZ_COLOR_POINTER_SAVE,PLZ_COLOR_POINTER_CANCEL,PLZ_COLOR_POINTER_RESET} PlzColorPointerAction;
/* Pointer edits only the draft; save/cancel/reset remain explicit commands. */
PlzColorPointerAction plz_color_editor_pointer(PlzAppearance*,PlzColorEditor*,int x,int y);
void plz_color_editor_paint(const PlzAppearance *appearance,const PlzColorEditor *editor,const PlzPaint *paint);
PlzAppearanceResult plz_appearance_load(PlzAppearance *appearance,const char *config_dir);
PlzAppearanceResult plz_appearance_save(const PlzAppearance *appearance,const char *config_dir);
/* One immutable local palette snapshot per menu style. No asset paths or overwrite. */
PlzAppearanceResult plz_palette_preset_read(const char*,PlzStyle,PlzCustomColors*);
PlzAppearanceResult plz_palette_preset_save(const char*,const PlzAppearance*);
typedef struct {unsigned char slots[PLZ_STYLE_COUNT];} PlzWallpaperChoices;
PlzAppearanceResult plz_wallpaper_choices_load(const char*,PlzWallpaperChoices*);
PlzAppearanceResult plz_wallpaper_choices_save(const char*,const PlzWallpaperChoices*);
#endif
