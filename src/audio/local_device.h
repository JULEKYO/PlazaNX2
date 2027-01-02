/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_DEVICE_H
#define PLZ_LOCAL_DEVICE_H
#include "local_catalog.h"
#include "local_playlist.h"
#define PLZ_LOCAL_PAGE 6u
#define PLZ_LOCAL_QUERY_CAP 80u
/* View-owned cached mapping. Never modifies the worker playlist/queue. */
typedef struct {char query[PLZ_LOCAL_QUERY_CAP],cached[PLZ_LOCAL_QUERY_CAP];uint64_t generation,anchor_generation;size_t count,index[PLZ_LOCAL_TRACK_LIMIT],anchor_row;PlzLocalSort sort,cached_sort;bool valid,anchor_pending;} PlzLocalBrowse;
typedef enum {PLZ_LOCAL_CMD_PLAY,PLZ_LOCAL_CMD_PAUSE,PLZ_LOCAL_CMD_NEXT,PLZ_LOCAL_CMD_PREVIOUS,
 PLZ_LOCAL_CMD_SEEK_BACK,PLZ_LOCAL_CMD_SEEK_FORWARD,PLZ_LOCAL_CMD_REPEAT,PLZ_LOCAL_CMD_SHUFFLE,
 PLZ_LOCAL_CMD_STOP,PLZ_LOCAL_CMD_PLAYLIST_SOURCE,PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE,PLZ_LOCAL_CMD_PLAYLIST_UP,PLZ_LOCAL_CMD_PLAYLIST_DOWN} PlzLocalCommandKind;
typedef struct {PlzLocalCommandKind kind;size_t index;uint64_t catalog_generation;} PlzLocalCommand;
typedef struct {
 PlzCatalogStatus catalog;uint64_t generation;
 bool active,paused,shuffle,available,busy;
 bool playlist_selected,playlist_ready,playlist_writable,playlist_busy;size_t catalog_total,playlist_count,playlist_missing;PlzPlaylistResult playlist_result;
 bool filtered,sorted,selection_hint;size_t selection_position,row_index[PLZ_LOCAL_PAGE];bool row_missing[PLZ_LOCAL_PAGE],row_member[PLZ_LOCAL_PAGE];PlzLocalRepeat repeat;PlzLocalResult result;
 size_t current;uint64_t position,duration;
 char title[128],artist[128],album[128],current_relative[PLZ_LOCAL_PATH_LIMIT];size_t first,count;PlzLocalTrack row[PLZ_LOCAL_PAGE];
} PlzLocalDeviceSnapshot;
#endif
