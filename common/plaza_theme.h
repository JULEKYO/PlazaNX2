/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
#include <stddef.h>
enum { PLAZA_THEME_BG, PLAZA_THEME_FOLDER, PLAZA_THEME_EMPTY, PLAZA_THEME_TILE,
       PLAZA_THEME_SELECTED, PLAZA_THEME_SETTINGS, PLAZA_THEME_LIBRARY,
       PLAZA_THEME_CREATE, PLAZA_THEME_REVEAL, PLAZA_THEME_HIDE, PLAZA_THEME_SLOTS };
#define PLAZA_THEME_PATH_MAX 512
bool plazaThemeInit(const char *root);
bool plazaThemeRefresh(void);
bool plazaThemeCycle(int direction);
bool plazaThemeCreate(const char *name);
bool plazaThemeSlotCycle(unsigned slot,int direction);
const char *plazaThemeName(void);
const char *plazaThemeSlotName(unsigned slot);
bool plazaThemePath(unsigned slot,char *out,size_t cap);
unsigned plazaThemeGeneration(void);
