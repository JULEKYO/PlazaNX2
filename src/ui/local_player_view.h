/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_PLAYER_VIEW_H
#define PLZ_LOCAL_PLAYER_VIEW_H
#include "local_device.h"
#include "album_art.h"
#include "menu_view.h"
typedef struct {size_t selected;unsigned control;bool controls,pending_selection,standalone,keyboard,official_help,group_picker;unsigned group_choice;size_t key,import_selected;PlzLocalBrowse browse;size_t next_selection;uint64_t generation;} PlzLocalView;
typedef enum {PLZ_PLAYER_NONE,PLZ_PLAYER_COMMAND,PLZ_PLAYER_REFRESH,PLZ_PLAYER_VOLUME,PLZ_PLAYER_BACK} PlzPlayerActionKind;
typedef struct {PlzPlayerActionKind kind;PlzLocalCommand command;int volume_delta;} PlzPlayerAction;
void plz_local_view_open(PlzLocalView*);
size_t plz_local_view_page(const PlzLocalView*);
void plz_local_view_sync(PlzLocalView*,const PlzLocalDeviceSnapshot*);
PlzPlayerAction plz_local_view_command(PlzLocalView*,const PlzLocalDeviceSnapshot*,int dx,int dy,int page,bool open,bool back);
PlzPlayerAction plz_local_view_touch(PlzLocalView*,const PlzLocalDeviceSnapshot*,int x,int y);
void plz_local_view_paint_art(const PlzLocalView*,const PlzLocalDeviceSnapshot*,unsigned volume,const PlzPaint*,PlzStyle,const PlzCustomColors*,const PlzAlbumThumb*,PlzAlbumState);
void plz_local_view_paint(const PlzLocalView*,const PlzLocalDeviceSnapshot*,unsigned volume,const PlzPaint*,PlzStyle,const PlzCustomColors*);
#endif
