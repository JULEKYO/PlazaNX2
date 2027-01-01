/* SPDX-License-Identifier: ISC */
#ifndef PLZ_AUDIO_MUSIC_SOURCE_H
#define PLZ_AUDIO_MUSIC_SOURCE_H
#include "mixer.h"
#include <stdbool.h>

typedef enum {
    PLZ_MUSIC_NOT_CHECKED, PLZ_MUSIC_OFF, PLZ_MUSIC_LOADED,
    PLZ_MUSIC_MISSING, PLZ_MUSIC_BAD_FILE, PLZ_MUSIC_NO_OPUS_DECODER,
    PLZ_MUSIC_IO_ERROR, PLZ_MUSIC_ORIGINAL
} PlzMusicState;
typedef struct {
    PlzMusicState state;
    char path[192];
} PlzMusicResult;
/* Read-only candidate lookup, theme first. Failed replacement preserves
 * previously playing track. The caller reports state separately from active. */
PlzMusicResult plz_music_load(PlazaAudioMixer *,const char *root,const char *legacy,
                              const char *theme,bool enabled);
PlzMusicResult plz_music_load_hbc(PlazaAudioMixer *,const char *root,const char *legacy,bool enabled);
#endif
