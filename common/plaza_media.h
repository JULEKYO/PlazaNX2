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
/* An independent bounded streaming PCM16 WAV reader. Output: 48kHz
 * stereo, duplicating mono. Looping fills at most the requested frames
 * and stops on a read/seek failure. No whole-track allocation. */
typedef struct PlazaWavStream PlazaWavStream;
PlazaWavStream *plazaWavOpen(const char *path);
size_t plazaWavReadLoop(PlazaWavStream *wav, int16_t *stereo, size_t frames);
void plazaWavClose(PlazaWavStream *wav);
/* Legacy user-provided Opus fallback for the Default slot. */
bool plazaMediaLegacyMusicPath(char *out, size_t cap);
#endif
