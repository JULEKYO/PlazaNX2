/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_PLAYLIST_H
#define PLZ_LOCAL_PLAYLIST_H
#include "local_player.h"
/* Exact catalog identities only. No media open, move or delete. A missing
 * track retains its identity/order until the user removes it. */
typedef struct {bool selected;size_t count;char identity[PLZ_LOCAL_TRACK_LIMIT][PLZ_LOCAL_PATH_LIMIT];} PlzLocalPlaylist;
typedef enum {PLZ_PLAYLIST_OK,PLZ_PLAYLIST_MISSING,PLZ_PLAYLIST_BACKUP,PLZ_PLAYLIST_INVALID,PLZ_PLAYLIST_IO,PLZ_PLAYLIST_FULL,PLZ_PLAYLIST_DUPLICATE} PlzPlaylistResult;
bool plz_playlist_identity_valid(const char*);
size_t plz_playlist_find(const PlzLocalPlaylist*,const char*);
PlzPlaylistResult plz_playlist_add(PlzLocalPlaylist*,const PlzLocalTrack*,size_t,size_t);
PlzPlaylistResult plz_playlist_remove(PlzLocalPlaylist*,size_t);
PlzPlaylistResult plz_playlist_move(PlzLocalPlaylist*,size_t,int);
PlzPlaylistResult plz_playlist_load(PlzLocalPlaylist*,const char*config);
PlzPlaylistResult plz_playlist_save(const PlzLocalPlaylist*,const char*config);
/* Build one immutable transport queue + display-to-queue mapping. Missing
 * rows map to SIZE_MAX, never reach decoder; queue-to-display is inverse. */
size_t plz_playlist_project(const PlzLocalPlaylist*,const PlzLocalTrack*,size_t,PlzLocalTrack*,size_t*,size_t*,size_t*);
#endif
