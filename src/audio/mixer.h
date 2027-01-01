#ifndef PLAZA_AUDIO_MIXER_H
#define PLAZA_AUDIO_MIXER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAZA_AUDIO_RATE 48000u
#define PLAZA_AUDIO_MAX_FRAMES 4096u
#define PLAZA_AUDIO_SFX_VOICES 4u
#define PLAZA_AUDIO_MAX_FADE_MS 10000u

typedef enum {
    PLAZA_AUDIO_OK,
    PLAZA_AUDIO_INVALID_ARGUMENT,
    PLAZA_AUDIO_IO_ERROR,
    PLAZA_AUDIO_MALFORMED_WAV,
    PLAZA_AUDIO_UNSUPPORTED_WAV,
    PLAZA_AUDIO_BUSY
} PlazaAudioResult;

typedef struct {
    uint64_t rendered_frames;
    uint64_t clipped_samples;
    uint64_t stream_errors;
    unsigned sfx_active;
    bool music_active;
    unsigned music_gain_percent;
    unsigned sfx_gain_percent;
} PlazaAudioStats;

typedef struct PlazaAudioMixer PlazaAudioMixer;

/* Portable, single-thread-owned streaming mixer. Native device must serialize
 * commands with rendering; do not call into this object concurrently.
 * Read-only user-provided local WAV (RIFF PCM16, mono/stereo, 48k or 44.1k).
 */
bool plazaAudioOpusAvailable(void); /* true only in linked opusfile build */
PlazaAudioMixer *plazaAudioCreate(void);
void plazaAudioDestroy(PlazaAudioMixer *m);
/* Open/validate new track before replacing old. Invalid file leaves old track
 * untouched. Valid replacements crossfade; fade_ms=0 changes immediately. */
PlazaAudioResult plazaAudioPlayMusic(PlazaAudioMixer *m,const char *path,unsigned fade_ms);
/* Optional one-shot transport; used by playlist player, legacy menu still loops.
 * Position and duration in 48k rendered frames (not device buffer release time). */
typedef struct { uint64_t position,duration; bool active,paused; } PlazaAudioTransport;
PlazaAudioResult plazaAudioPlayMusicMode(PlazaAudioMixer *,const char *,unsigned fade_ms,bool loop);
PlazaAudioResult plazaAudioPauseMusic(PlazaAudioMixer *,bool paused);
PlazaAudioTransport plazaAudioTransport(const PlazaAudioMixer *);
PlazaAudioResult plazaAudioSeekMusic(PlazaAudioMixer *,uint64_t output_frame);
typedef struct { uint64_t duration; char title[128],artist[128],album[128]; } PlazaAudioMusicInfo;
PlazaAudioResult plazaAudioProbeInfo(const char *,PlazaAudioMusicInfo *);
PlazaAudioResult plazaAudioProbeMusic(const char *,uint64_t *duration);
PlazaAudioResult plazaAudioStopMusic(PlazaAudioMixer *m,unsigned fade_ms);
PlazaAudioResult plazaAudioPlaySfx(PlazaAudioMixer *m,const char *path);
void plazaAudioStopSfx(PlazaAudioMixer *m);
void plazaAudioClearSfxCache(PlazaAudioMixer *m);
PlazaAudioResult plazaAudioSetGains(PlazaAudioMixer *m,unsigned music_pct,unsigned sfx_pct);
/* Writes exactly 'frames' interleaved stereo PCM16 frames including silence.
 * frames must be <= PLAZA_AUDIO_MAX_FRAMES. Zero frames is a no-op. */
PlazaAudioResult plazaAudioRender(PlazaAudioMixer *m,int16_t *out,size_t frames);
PlazaAudioStats plazaAudioStats(const PlazaAudioMixer *m);

#ifdef __cplusplus
}
#endif
#endif
