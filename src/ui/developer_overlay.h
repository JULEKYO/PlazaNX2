/* SPDX-License-Identifier: ISC */
#ifndef PLZ_DEVELOPER_OVERLAY_H
#define PLZ_DEVELOPER_OVERLAY_H
#include "menu_view.h"
typedef enum {PLZ_OVERLAY_TOP_LEFT,PLZ_OVERLAY_TOP_RIGHT,PLZ_OVERLAY_BOTTOM_LEFT,PLZ_OVERLAY_BOTTOM_RIGHT,PLZ_OVERLAY_CUSTOM,PLZ_OVERLAY_POSITION_COUNT} PlzOverlayPosition;
typedef struct {bool enabled;PlzOverlayPosition position;unsigned scale,opacity,x,y;} PlzDeveloperOverlay;
typedef enum {PLZ_OVERLAY_OK,PLZ_OVERLAY_MISSING,PLZ_OVERLAY_INVALID,PLZ_OVERLAY_IO} PlzOverlayResult;
enum {PLZ_OVERLAY_FIELDS=6,PLZ_OVERLAY_LINES=7};
PlzDeveloperOverlay plz_overlay_defaults(void);
bool plz_overlay_valid(const PlzDeveloperOverlay*);
PlzOverlayResult plz_overlay_load(const char*,PlzDeveloperOverlay*);
PlzOverlayResult plz_overlay_save(const char*,const PlzDeveloperOverlay*);
bool plz_overlay_adjust(PlzDeveloperOverlay*,size_t,int);
const char*plz_overlay_field_name(size_t);
void plz_overlay_field_value(const PlzDeveloperOverlay*,size_t,char*,size_t);
PlzRect plz_overlay_bounds(const PlzDeveloperOverlay*);
PlzRect plz_overlay_line(const PlzDeveloperOverlay*,unsigned);
unsigned plz_overlay_text_size(const PlzDeveloperOverlay*,unsigned);
unsigned plz_overlay_alpha(const PlzDeveloperOverlay*);
void plz_overlay_editor_paint(const PlzDeveloperOverlay*,size_t,const PlzPaint*,PlzStyle,const PlzCustomColors*,const char*);
typedef enum {PLZ_OVERLAY_TOUCH_NONE,PLZ_OVERLAY_TOUCH_LEFT,PLZ_OVERLAY_TOUCH_RIGHT,PLZ_OVERLAY_TOUCH_SAVE,PLZ_OVERLAY_TOUCH_CANCEL,PLZ_OVERLAY_TOUCH_DEFAULTS} PlzOverlayTouch;
PlzOverlayTouch plz_overlay_editor_touch(int,int,size_t*);
#endif
