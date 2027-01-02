/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ROM_SCREEN_SWITCH2_H
#define PLZ_ROM_SCREEN_SWITCH2_H
#include "rom_view.h"
#include "library.h"
typedef struct PlzRomScreen PlzRomScreen;
typedef enum {PLZ_ROM_SCREEN_STAY,PLZ_ROM_SCREEN_BACK,PLZ_ROM_SCREEN_LAUNCH} PlzRomScreenResult;
typedef enum {PLZ_ROM_SCREEN_UP,PLZ_ROM_SCREEN_DOWN,PLZ_ROM_SCREEN_LEFT,PLZ_ROM_SCREEN_RIGHT,
 PLZ_ROM_SCREEN_L,PLZ_ROM_SCREEN_R,PLZ_ROM_SCREEN_A,PLZ_ROM_SCREEN_B,PLZ_ROM_SCREEN_X,
 PLZ_ROM_SCREEN_Y,PLZ_ROM_SCREEN_ZR,PLZ_ROM_SCREEN_MINUS,PLZ_ROM_SCREEN_PLUS,PLZ_ROM_SCREEN_ZL,PLZ_ROM_SCREEN_STICK_R} PlzRomScreenCommand;
PlzRomScreen*plz_rom_screen_open(const char*sd_root,const char*config_dir,bool writable);
void plz_rom_screen_show_apps(PlzRomScreen*);
void plz_rom_screen_reopen(PlzRomScreen*,const char*identity);
/* Reconcile main-library authoritative virtual pins on main thread. */
bool plz_rom_screen_reconcile(PlzRomScreen*,PlzLibrary*);
void plz_rom_screen_close(PlzRomScreen*);
PlzRomScreenResult plz_rom_screen_tick(PlzRomScreen*,PlzRomLaunchPlan*);
PlzRomScreenResult plz_rom_screen_command(PlzRomScreen*,PlzRomScreenCommand);
PlzRomScreenResult plz_rom_screen_touch(PlzRomScreen*,int,int);
void plz_rom_screen_paint(const PlzRomScreen*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void plz_rom_screen_loader_failed(PlzRomScreen*);
#endif
