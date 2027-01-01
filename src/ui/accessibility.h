/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ACCESSIBILITY_H
#define PLZ_ACCESSIBILITY_H
#include "menu_view.h"
typedef enum {PLZ_ACCENT_THEME,PLZ_ACCENT_BLUE,PLZ_ACCENT_AMBER,PLZ_ACCENT_PURPLE,PLZ_ACCENT_COUNT} PlzAccessibleAccent;
typedef struct {
 unsigned text_scale,ui_scale,icon_scale;
 bool high_contrast,strong_outlines;
 PlzAccessibleAccent accent;
 bool reduced_motion,background_animations;
 unsigned animation_speed,repeat_ms;
 bool navigation_sfx;
 unsigned touch_scale;
 bool show_hints,simplified_navigation;
} PlzAccessibility;
typedef enum {PLZ_ACCESS_OK,PLZ_ACCESS_MISSING,PLZ_ACCESS_INVALID,PLZ_ACCESS_IO} PlzAccessResult;
PlzAccessibility plz_accessibility_defaults(void);
bool plz_accessibility_valid(const PlzAccessibility*p);
PlzAccessResult plz_accessibility_load(const char*directory,PlzAccessibility*out);
PlzAccessResult plz_accessibility_save(const char*directory,const PlzAccessibility*p);
size_t plz_accessibility_field_count(void);
const char*plz_accessibility_field_name(size_t field);
void plz_accessibility_field_value_text(const PlzAccessibility*p,size_t field,char*out,size_t cap);
bool plz_accessibility_adjust(PlzAccessibility*p,size_t field,int direction);
size_t plz_accessibility_move(size_t selected,int direction);
void plz_accessibility_effective_palette(PlzStyle style,const PlzCustomColors*original,const PlzAccessibility*p,PlzCustomColors*out);
unsigned plz_accessibility_text_px(const PlzAccessibility*p,unsigned base_px,unsigned max_px);
unsigned plz_accessibility_animation_ms(const PlzAccessibility*p,unsigned base_ms);
unsigned plz_accessibility_repeat_delay_ms(const PlzAccessibility*p);
bool plz_accessibility_background_enabled(const PlzAccessibility*p);
void plz_accessibility_paint(const PlzAccessibility*p,size_t selected,const PlzPaint*paint,PlzStyle style,const PlzCustomColors*palette,const char*notice);
#endif
