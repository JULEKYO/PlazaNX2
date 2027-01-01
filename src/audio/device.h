/* SPDX-License-Identifier: ISC */
#ifndef PLZ_AUDIO_DEVICE_H
#define PLZ_AUDIO_DEVICE_H
#include "menu_view.h"
#include <stdbool.h>
typedef enum {PLZ_AUDIO_SELECT,PLZ_AUDIO_CONFIRM,PLZ_AUDIO_BACK,PLZ_AUDIO_FOLDER_OPEN,PLZ_AUDIO_FOLDER_CLOSE,PLZ_AUDIO_PAGE,PLZ_AUDIO_LAUNCH,PLZ_AUDIO_ERROR,PLZ_AUDIO_STARTUP,PLZ_AUDIO_EVENT_COUNT} PlzAudioEvent;
typedef enum {PLZ_DEVICE_STARTING,PLZ_DEVICE_READY,PLZ_DEVICE_UNAVAILABLE,PLZ_DEVICE_ERROR} PlzAudioDeviceState;
typedef struct {unsigned music,sfx;bool enabled;} PlzAudioPreferences;
typedef struct {PlzAudioDeviceState state;bool music_active;unsigned stream_errors;} PlzAudioDeviceStatus;
typedef struct PlzAudioDevice PlzAudioDevice;
PlzAudioDevice*plz_audio_device_open(PlzStyle style,PlzAudioPreferences p);
void plz_audio_device_music(PlzAudioDevice*d,PlzStyle style,PlzAudioPreferences p);
void plz_audio_device_gains(PlzAudioDevice*d,PlzStyle style,PlzAudioPreferences p);
void plz_audio_device_event(PlzAudioDevice*d,PlzStyle style,PlzAudioEvent e);
PlzAudioDeviceStatus plz_audio_device_status(PlzAudioDevice*d);
void plz_audio_device_close(PlzAudioDevice*d);
#endif
