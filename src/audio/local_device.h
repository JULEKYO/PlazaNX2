/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_DEVICE_H
#define PLZ_LOCAL_DEVICE_H
#include "local_catalog.h"
#include "local_playlist.h"
#include <string.h>
#define PLZ_LOCAL_PAGE 6u
#define PLZ_LOCAL_QUERY_CAP 80u
/* Exact decoded tag grouping; album name is scoped to the exact artist tag.
 * Missing tags do not synthesize groups or include missing playlist identities. */
typedef enum {PLZ_GROUP_NONE,PLZ_GROUP_ARTIST,PLZ_GROUP_ALBUM} PlzLocalGroup;
static inline bool plz_local_group_match(const PlzLocalTrack*t,PlzLocalGroup g,const char*artist,const char*album){
 if(g==PLZ_GROUP_NONE)return true;
 if(!t)return false;
 if(g==PLZ_GROUP_ARTIST)return *artist&&*t->artist&&!strcmp(t->artist,artist);
 if(g==PLZ_GROUP_ALBUM)return *album&&*t->album&&!strcmp(t->album,album)&&!strcmp(t->artist,artist);
 return false;
}
/* View-owned cached mapping. Never modifies the worker playlist/queue. */
typedef struct {char query[PLZ_LOCAL_QUERY_CAP],cached[PLZ_LOCAL_QUERY_CAP];uint64_t generation,anchor_generation;size_t count,index[PLZ_LOCAL_TRACK_LIMIT],anchor_row,import_first;PlzLocalSort sort,cached_sort;PlzLocalGroup group,cached_group;char group_artist[128],group_album[128],cached_artist[128],cached_album[128];bool valid,anchor_pending;} PlzLocalBrowse;
typedef enum {PLZ_LOCAL_CMD_PLAY,PLZ_LOCAL_CMD_PAUSE,PLZ_LOCAL_CMD_NEXT,PLZ_LOCAL_CMD_PREVIOUS,
 PLZ_LOCAL_CMD_SEEK_BACK,PLZ_LOCAL_CMD_SEEK_FORWARD,PLZ_LOCAL_CMD_REPEAT,PLZ_LOCAL_CMD_SHUFFLE,
 PLZ_LOCAL_CMD_STOP,PLZ_LOCAL_CMD_PLAYLIST_SOURCE,PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE,PLZ_LOCAL_CMD_PLAYLIST_UP,PLZ_LOCAL_CMD_PLAYLIST_DOWN,PLZ_LOCAL_CMD_IMPORT_LIST,PLZ_LOCAL_CMD_IMPORT_PREVIEW,PLZ_LOCAL_CMD_IMPORT_APPLY,PLZ_LOCAL_CMD_IMPORT_CANCEL} PlzLocalCommandKind;
typedef enum {PLZ_IMPORT_CLOSED,PLZ_IMPORT_LISTING,PLZ_IMPORT_FILES_READY,PLZ_IMPORT_PREVIEWING,PLZ_IMPORT_REVIEW,PLZ_IMPORT_APPLYING,PLZ_IMPORT_RESULT} PlzImportStage;
typedef struct {PlzImportStage stage;PlzImportResult result;PlzImportFiles files;size_t count,first,rows;char file[PLZ_IMPORT_NAME],row[PLZ_LOCAL_PAGE][PLZ_LOCAL_PATH_LIMIT];} PlzImportSnapshot;
typedef struct {PlzLocalCommandKind kind;size_t index;uint64_t catalog_generation;} PlzLocalCommand;
typedef struct {
 PlzCatalogStatus catalog;uint64_t generation;
 bool active,paused,shuffle,available,busy;
 bool playlist_selected,playlist_ready,playlist_writable,playlist_busy;size_t catalog_total,playlist_count,playlist_missing;PlzPlaylistResult playlist_result;
 bool filtered,sorted,selection_hint;size_t selection_position,row_index[PLZ_LOCAL_PAGE];bool row_missing[PLZ_LOCAL_PAGE],row_member[PLZ_LOCAL_PAGE];PlzLocalRepeat repeat;PlzLocalResult result;
 size_t current;uint64_t position,duration;
 PlzImportSnapshot importing;
 char title[128],artist[128],album[128],current_relative[PLZ_LOCAL_PATH_LIMIT];size_t first,count;PlzLocalTrack row[PLZ_LOCAL_PAGE];
} PlzLocalDeviceSnapshot;
#endif
