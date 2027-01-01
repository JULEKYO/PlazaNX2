/* SPDX-License-Identifier: ISC */
#ifndef PLZ_AUDIO_PREFS_H
#define PLZ_AUDIO_PREFS_H
#include "device.h"
typedef enum {PLZ_AUDIO_PREF_OK,PLZ_AUDIO_PREF_MISSING,PLZ_AUDIO_PREF_INVALID,PLZ_AUDIO_PREF_IO} PlzAudioPrefResult;
PlzAudioPreferences plz_audio_pref_defaults(void);
PlzAudioPrefResult plz_audio_pref_load(const char*directory,PlzAudioPreferences*out);
PlzAudioPrefResult plz_audio_pref_save(const char*directory,PlzAudioPreferences p);
#endif
