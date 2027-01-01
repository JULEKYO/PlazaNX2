/* SPDX-License-Identifier: ISC */
#ifndef PLZ_HOT_RELOAD_SWITCH2_H
#define PLZ_HOT_RELOAD_SWITCH2_H
#include <stdbool.h>
#include <stdint.h>
typedef enum {PLZ_HOT_IDLE,PLZ_HOT_RUNNING,PLZ_HOT_UNAVAILABLE,PLZ_HOT_SAFE_FAILURE,PLZ_HOT_COMPLETE,PLZ_HOT_RESTART_REQUIRED} PlzHotReloadState;
typedef struct {PlzHotReloadState state;uint32_t stage,result,plugins_started,plugins_failed;bool new_hen;} PlzHotReloadStatus;
typedef struct PlzHotReload PlzHotReload;
/* Only UI confirmation may call start. No boot files, privileges or saves are changed by Plaza. */
PlzHotReload*plz_hot_reload_start(void);
PlzHotReloadStatus plz_hot_reload_poll(PlzHotReload*r);
bool plz_hot_reload_must_exit(PlzHotReloadStatus status);
/* A stuck IPC thread is deliberately left alive until process exit, never freed. */
void plz_hot_reload_close(PlzHotReload*r);
#endif
