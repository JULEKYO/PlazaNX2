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
typedef struct { uint8_t layout, columns, palette, names, volume, wallpaper; } PlazaPrefs;
extern PlazaPrefs plazaPrefs;
void plazaDefaults(PlazaPrefs *p);
bool plazaLoad(const char *path, PlazaPrefs *p);
bool plazaSave(const char *path, const PlazaPrefs *p);
void plazaChange(PlazaPrefs *p, unsigned row, int direction);
typedef struct { int x,y,w,h; } PlazaRect;
int plazaCapacity(const PlazaPrefs *p);
int plazaPageStart(const PlazaPrefs *p,int selected,int count);
int plazaMove(const PlazaPrefs *p,int selected,int count,int dx,int dy,int page);
PlazaRect plazaTile(const PlazaPrefs *p,int slot);
int plazaHit(const PlazaPrefs *p,int selected,int count,int x,int y);
#ifdef __cplusplus
}
#endif
#endif
