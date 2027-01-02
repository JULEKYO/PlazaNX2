/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_PLAYER_H
#define PLZ_LOCAL_PLAYER_H
#include "mixer.h"
#define PLZ_LOCAL_TRACK_LIMIT 256u
#define PLZ_LOCAL_PATH_LIMIT 512u
typedef enum {PLZ_LOCAL_REPEAT_NONE,PLZ_LOCAL_REPEAT_ALL,PLZ_LOCAL_REPEAT_ONE} PlzLocalRepeat;
typedef enum {PLZ_LOCAL_OK,PLZ_LOCAL_INVALID,PLZ_LOCAL_IO,PLZ_LOCAL_FULL,PLZ_LOCAL_UNSUPPORTED,PLZ_LOCAL_END} PlzLocalResult;
typedef struct {char relative[PLZ_LOCAL_PATH_LIMIT];char title[128],artist[128],album[128];uint64_t duration;} PlzLocalTrack;
typedef struct PlzLocalPlayer PlzLocalPlayer;
/* Explicit user-chosen directory, only regular local files underneath it.
 * Owns playlist, not mixer; all calls must be on the mixer owner's worker. */
PlzLocalPlayer *plz_local_create(PlazaAudioMixer *,const char *root);
void plz_local_destroy(PlzLocalPlayer *);
PlzLocalResult plz_local_add(PlzLocalPlayer *,const char *relative);
/* Transfer decoder-probed immutable tracks from discovery worker. No file I/O.
 * Only while stopped; source paths are revalidated when actually played. */
PlzLocalResult plz_local_adopt(PlzLocalPlayer*,const PlzLocalTrack*,size_t);
size_t plz_local_count(const PlzLocalPlayer *);
const PlzLocalTrack *plz_local_track(const PlzLocalPlayer *,size_t);
PlzLocalResult plz_local_play(PlzLocalPlayer *,size_t);
PlzLocalResult plz_local_next(PlzLocalPlayer *);
PlzLocalResult plz_local_previous(PlzLocalPlayer *);
void plz_local_repeat(PlzLocalPlayer *,PlzLocalRepeat);
void plz_local_shuffle(PlzLocalPlayer *,bool enabled,uint32_t seed);
PlzLocalResult plz_local_pause(PlzLocalPlayer *,bool);
PlzLocalResult plz_local_seek(PlzLocalPlayer *,uint64_t frame);
PlzLocalResult plz_local_render(PlzLocalPlayer *,int16_t *,size_t);
PlzLocalResult plz_local_stop(PlzLocalPlayer *);
size_t plz_local_current(const PlzLocalPlayer *); /* SIZE_MAX stopped */
PlzLocalResult plz_local_status(const PlzLocalPlayer *);
/* M3U simple UTF-8 relative paths; existing list retained on failure. # lines ignored.
 * Every track is probed, no URLs, data URIs, absolute/parent paths. */
/* Shared bounded parser. No mutation; caller validates each data-only path.
 * relative file and entries use the same safe, root-relative convention. */
typedef PlzLocalResult (*PlzM3uVisit)(void*,const char*);
/* Recheck an indexed track through the existing safe path/decoder probe. */
PlzLocalResult plz_local_probe_identity(const char*root,const char*relative);
PlzLocalResult plz_local_m3u_read(const char*root,const char*relative,PlzM3uVisit,void*);
PlzLocalResult plz_local_import(PlzLocalPlayer *,const char *m3u_relative);
#endif
