/* SPDX-License-Identifier: ISC */
#ifndef PLZ_BACKGROUND_H
#define PLZ_BACKGROUND_H
#include "menu_view.h"
typedef struct {uint8_t *rgba;unsigned w,h;} PlzBackground;
void plz_background_free(PlzBackground*b);
/* Read local JPEG/PNG only; cap source bytes and dimensions, pre-fit to
 * actual viewport so menu-frame rendering need not repeatedly downscale. */
bool plz_background_load(PlzBackground*b,const char*path,unsigned target_w,unsigned target_h);
/* Fixed user-owned inbox names. 0 = standard theme wallpaper, 1..6 = local slot. */
#define PLZ_WALLPAPER_SLOTS 6u
const char *plz_wallpaper_slot_name(unsigned);
bool plz_background_load_inbox(PlzBackground*,const char*root,unsigned slot,unsigned w,unsigned h);
#endif
