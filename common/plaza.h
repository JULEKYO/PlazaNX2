/* SPDX-License-Identifier: ISC */
#ifndef PLAZA_H
#define PLAZA_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define PLAZA_PREFS_PATH "sdmc:/config/plazanx2/preferences.bin"
#define PLAZA_MUSIC_PATH "sdmc:/config/plazanx2/menu.opus"
#define PLAZA_WALLPAPER_PATH "sdmc:/config/plazanx2/wallpaper.jpg"
typedef enum { PLAZA_WIIU, PLAZA_SWITCH, PLAZA_SWITCH2, PLAZA_3DS, PLAZA_WII, PLAZA_DS, PLAZA_STYLE_COUNT } PlazaStyle;
typedef struct { uint8_t layout, columns, palette, names, volume, wallpaper, style, rows, spacing, dark, gloss; } PlazaPrefs;
enum { PLAZA_APPEARANCE_ROWS=27, PLAZA_APPEARANCE_VISIBLE=8 };
const char *plazaStyleName(unsigned style);
int plazaRows(const PlazaPrefs *p);
int plazaColumns(const PlazaPrefs *p);
int plazaSettingsFirst(unsigned row);
extern PlazaPrefs plazaPrefs;
void plazaDefaults(PlazaPrefs *p);
bool plazaLoad(const char *path, PlazaPrefs *p);
bool plazaSave(const char *path, const PlazaPrefs *p);
void plazaChange(PlazaPrefs *p, unsigned row, int direction);
typedef struct { int x,y,w,h; } PlazaRect;
typedef enum { PLAZA_ACTION_SETTINGS, PLAZA_ACTION_LIBRARY, PLAZA_ACTION_CREATE, PLAZA_ACTION_REVEAL, PLAZA_ACTION_HIDE, PLAZA_ACTION_BACK, PLAZA_ACTION_OPEN, PLAZA_ACTION_COUNT } PlazaAction;
PlazaRect plazaActionRect(const PlazaPrefs *p, PlazaAction action);
int plazaActionHit(const PlazaPrefs *p,int x,int y);
PlazaRect plazaTray(const PlazaPrefs *p);
void plazaStylePreset(PlazaPrefs *p,unsigned style);
int plazaCapacity(const PlazaPrefs *p);
int plazaPageStart(const PlazaPrefs *p,int selected,int count);
int plazaMove(const PlazaPrefs *p,int selected,int count,int dx,int dy,int page);
PlazaRect plazaTile(const PlazaPrefs *p,int slot);
PlazaRect plazaIcon(const PlazaPrefs *p, PlazaRect tile);
int plazaHit(const PlazaPrefs *p,int selected,int count,int x,int y);
#ifdef __cplusplus
}
#endif
#endif
