/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {uint8_t *pixels; int w,h;} PlazaThemeImage;
bool plazaThemeImageLoad(const char *path, PlazaThemeImage *out, unsigned maxside, unsigned maxpixels);
