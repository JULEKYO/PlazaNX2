/* SPDX-License-Identifier: ISC — explicitly imported local desktop metadata only. */
#ifndef PLZ_STEAM_LIBRARY_VIEW_H
#define PLZ_STEAM_LIBRARY_VIEW_H
#include "menu_view.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_STEAM_MAX_RECORDS 512u
#define PLZ_STEAM_TITLE_BYTES 1024u
#define PLZ_STEAM_MAX_BYTES (600u*1024u)
#define PLZ_STEAM_FILENAME "switch/Plaza-NX2/steam-library.tsv"
typedef enum {PLZ_STEAM_IDLE,PLZ_STEAM_READING,PLZ_STEAM_READY,PLZ_STEAM_MISSING,PLZ_STEAM_INVALID,PLZ_STEAM_IO} PlzSteamResult;
typedef struct {uint32_t appid;char title[PLZ_STEAM_TITLE_BYTES+1];} PlzSteamRecord;
typedef struct {size_t count;char exported_utc[21];PlzSteamRecord record[PLZ_STEAM_MAX_RECORDS];} PlzSteamSnapshot;
bool plz_steam_snapshot_parse(const unsigned char*,size_t,PlzSteamSnapshot*);
PlzSteamResult plz_steam_snapshot_load(const char*,PlzSteamSnapshot*);
typedef struct PlzSteamArt PlzSteamArt;
typedef struct PlzSteamWorker PlzSteamWorker;
typedef struct {
 PlzSteamArt*art;bool art_unavailable;
 bool active,keyboard,detail,cancelled,official_help;
 char root[1024],query[80];
 PlzSteamResult result;PlzSteamWorker*worker;PlzSteamSnapshot*snapshot;
 unsigned category,key;size_t selected,count,filtered[PLZ_STEAM_MAX_RECORDS];
} PlzSteamView;
typedef enum {PLZ_STEAM_NONE,PLZ_STEAM_UP,PLZ_STEAM_DOWN,PLZ_STEAM_LEFT,PLZ_STEAM_RIGHT,PLZ_STEAM_PREV,PLZ_STEAM_NEXT,PLZ_STEAM_ACCEPT,PLZ_STEAM_BACK,PLZ_STEAM_REFRESH,PLZ_STEAM_SEARCH,PLZ_STEAM_CATEGORY,PLZ_STEAM_LINK_HELP} PlzSteamCommand;
bool plz_steam_view_open(PlzSteamView*,const char*);
void plz_steam_view_close(PlzSteamView*);
void plz_steam_view_tick(PlzSteamView*);
void plz_steam_view_command(PlzSteamView*,PlzSteamCommand);
void plz_steam_view_touch(PlzSteamView*,int,int);
void plz_steam_view_paint(const PlzSteamView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
#endif
