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
#define PLZ_IMPORT_FILES 24u
#define PLZ_IMPORT_NAME 96u
#define PLZ_IMPORT_DIR "switch/Plaza-NX2/playlist-inbox"
typedef struct {size_t count;char name[PLZ_IMPORT_FILES][PLZ_IMPORT_NAME];} PlzImportFiles;
typedef enum {PLZ_IMPORT_OK,PLZ_IMPORT_EMPTY,PLZ_IMPORT_MISSING,PLZ_IMPORT_INVALID,PLZ_IMPORT_LIMIT,PLZ_IMPORT_IO,PLZ_IMPORT_CHANGED} PlzImportResult;
PlzImportResult plz_playlist_import_list(const char*sd,PlzImportFiles*);
PlzImportResult plz_playlist_import_preview(const char*sd,const char*file,const PlzLocalTrack*,size_t,PlzLocalPlaylist*);
static inline const char*plz_playlist_import_result(PlzImportResult r){
 static const char*names[]={"Valid local playlist","No playlist or tracks found","Track missing from indexed library","Invalid path, format or duplicate track","Import limit exceeded","Cannot read local playlist","Playlist changed; review again"};
 return (unsigned)r<sizeof names/sizeof *names?names[r]:"Unknown import result";
}
#endif
