/* SPDX-License-Identifier: ISC */
#ifndef PLZ_AUDIO_DEVICE_H
#define PLZ_AUDIO_DEVICE_H
#include "menu_view.h"
#include <stdbool.h>
#include "music_source.h"
#include "local_device.h"
typedef enum {PLZ_AUDIO_SELECT,PLZ_AUDIO_CONFIRM,PLZ_AUDIO_BACK,PLZ_AUDIO_FOLDER_OPEN,PLZ_AUDIO_FOLDER_CLOSE,PLZ_AUDIO_PAGE,PLZ_AUDIO_LAUNCH,PLZ_AUDIO_ERROR,PLZ_AUDIO_STARTUP,PLZ_AUDIO_EVENT_COUNT} PlzAudioEvent;
typedef enum {PLZ_DEVICE_STARTING,PLZ_DEVICE_READY,PLZ_DEVICE_UNAVAILABLE,PLZ_DEVICE_ERROR} PlzAudioDeviceState;
typedef struct {unsigned music,sfx;bool enabled;bool homebrew_channel;} PlzAudioPreferences;
typedef enum {PLZ_AUDIO_FAIL_NONE,PLZ_AUDIO_FAIL_ALLOC,PLZ_AUDIO_FAIL_INIT,PLZ_AUDIO_FAIL_FORMAT,PLZ_AUDIO_FAIL_START,PLZ_AUDIO_FAIL_QUEUE,PLZ_AUDIO_FAIL_RELEASE,PLZ_AUDIO_FAIL_STALLED} PlzAudioFailure;
typedef struct {
 PlzAudioDeviceState state;bool music_active;unsigned stream_errors;
 PlzMusicResult music;PlzAudioFailure failure;uint32_t native_result;
} PlzAudioDeviceStatus;
typedef struct PlzAudioDevice PlzAudioDevice;
PlzAudioDevice*plz_audio_device_open(PlzStyle style,PlzAudioPreferences p);
void plz_audio_device_music(PlzAudioDevice*d,PlzStyle style,PlzAudioPreferences p);
void plz_audio_device_gains(PlzAudioDevice*d,PlzStyle style,PlzAudioPreferences p);
void plz_audio_device_event(PlzAudioDevice*d,PlzStyle style,PlzAudioEvent e);
PlzAudioDeviceStatus plz_audio_device_status(PlzAudioDevice*d);
/* Explicit refresh starts a separate discovery worker, never rendering thread I/O.
   Commands are bounded and nonblocking. Player uses same audio service/mixer. */
bool plz_audio_device_local_refresh(PlzAudioDevice*);
bool plz_audio_device_local_command(PlzAudioDevice*,PlzLocalCommand);
void plz_audio_device_local_snapshot(PlzAudioDevice*,size_t first,PlzLocalDeviceSnapshot*);
/* Search projection computed only on query/generation changes, with original row identities. */
void plz_audio_device_local_browse(PlzAudioDevice*,PlzLocalBrowse*,size_t first,PlzLocalDeviceSnapshot*);
void plz_audio_device_close(PlzAudioDevice*d);
#endif
