/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CONTROLS_H
#define PLZ_CONTROLS_H
#include "menu_view.h"
typedef enum {PLZ_BUTTON_A,PLZ_BUTTON_B,PLZ_BUTTON_X,PLZ_BUTTON_Y,PLZ_BUTTON_L,PLZ_BUTTON_R,PLZ_BUTTON_ZL,PLZ_BUTTON_ZR,PLZ_BUTTON_PLUS,PLZ_BUTTON_MINUS,PLZ_BUTTON_COUNT} PlzControlButton;
typedef enum {PLZ_CONTROL_OPEN,PLZ_CONTROL_BACK,PLZ_CONTROL_FAVOURITE,PLZ_CONTROL_OPTIONS,PLZ_CONTROL_PREVIOUS,PLZ_CONTROL_NEXT,PLZ_CONTROL_SETTINGS,PLZ_CONTROL_SEARCH,PLZ_CONTROL_ACTION_COUNT,PLZ_CONTROL_NONE=PLZ_CONTROL_ACTION_COUNT} PlzControlAction;
typedef enum {PLZ_CONTROL_PRESET_DEFAULT,PLZ_CONTROL_PRESET_ALTERNATE} PlzControlPreset;
typedef struct {PlzControlButton button[PLZ_CONTROL_ACTION_COUNT];} PlzControls;
typedef enum {PLZ_CONTROLS_OK,PLZ_CONTROLS_MISSING,PLZ_CONTROLS_INVALID,PLZ_CONTROLS_IO} PlzControlsResult;
PlzControls plz_controls_defaults(void);
bool plz_controls_valid(const PlzControls*p);
bool plz_controls_preset(PlzControls*p,PlzControlPreset preset);
bool plz_controls_assign(PlzControls*p,PlzControlAction action,PlzControlButton button);
bool plz_controls_swap(PlzControls*p,PlzControlAction a,PlzControlAction b);
bool plz_controls_cycle(PlzControls*p,PlzControlAction action,int direction);
const char*plz_controls_button_name(PlzControlButton b);
const char*plz_controls_action_name(PlzControlAction a);
const char*plz_controls_action_button_name(const PlzControls*p,PlzControlAction a);
/* Raw native masks are explicitly supplied by platform integration. Semantic
 * mask uses 1 << PlzControlButton. Directional input stays separate. */
uint32_t plz_controls_normalize(uint64_t raw,const uint64_t masks[PLZ_BUTTON_COUNT]);
PlzControlAction plz_controls_action(const PlzControls*p,uint32_t pressed);
/* For adapting existing modal handlers: exactly one mapped semantic action
 * may be converted back to its canonical default physical mask. */
uint32_t plz_controls_canonical_mask(PlzControlAction action);
PlzControlsResult plz_controls_load(const char*directory,PlzControls*out);
PlzControlsResult plz_controls_save(const char*directory,const PlzControls*p);
void plz_controls_paint(const PlzControls*p,size_t selected,const PlzPaint*paint,PlzStyle style,const PlzCustomColors*pal,const char*notice);
#endif
