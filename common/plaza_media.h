/* SPDX-License-Identifier: ISC */
#ifndef PLAZA_MEDIA_H
#define PLAZA_MEDIA_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef enum { PLAZA_MEDIA_WALLPAPER, PLAZA_MEDIA_MUSIC, PLAZA_MEDIA_SFX, PLAZA_MEDIA_COUNT } PlazaMediaKind;
#define PLAZA_MEDIA_PATH_MAX 512
#define PLAZA_MEDIA_NAME_MAX 128
bool plazaMediaInit(const char *root);
bool plazaMediaRefresh(void);
bool plazaMediaCycle(PlazaMediaKind kind, int direction);
const char *plazaMediaName(PlazaMediaKind kind);
bool plazaMediaPath(PlazaMediaKind kind, char *out, size_t cap);
unsigned plazaMediaGeneration(PlazaMediaKind kind);
size_t plazaMediaCount(PlazaMediaKind kind);
/* Signed 16-bit stereo at 48 kHz; caller owns *pcm and must free it. */
bool plazaMediaReadClick(const char *path, int16_t **pcm, size_t *frames);
#endif
