/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_DEVICE_H
#define PLZ_LOCAL_DEVICE_H
#include "local_catalog.h"
#define PLZ_LOCAL_PAGE 6u
typedef enum {PLZ_LOCAL_CMD_PLAY,PLZ_LOCAL_CMD_PAUSE,PLZ_LOCAL_CMD_NEXT,PLZ_LOCAL_CMD_PREVIOUS,
 PLZ_LOCAL_CMD_SEEK_BACK,PLZ_LOCAL_CMD_SEEK_FORWARD,PLZ_LOCAL_CMD_REPEAT,PLZ_LOCAL_CMD_SHUFFLE,
 PLZ_LOCAL_CMD_STOP} PlzLocalCommandKind;
typedef struct {PlzLocalCommandKind kind;size_t index;uint64_t catalog_generation;} PlzLocalCommand;
typedef struct {
 PlzCatalogStatus catalog;uint64_t generation;
 bool active,paused,shuffle,available,busy;PlzLocalRepeat repeat;PlzLocalResult result;
 size_t current;uint64_t position,duration;
 char title[128],artist[128],album[128];size_t first,count;PlzLocalTrack row[PLZ_LOCAL_PAGE];
} PlzLocalDeviceSnapshot;
#endif
