/* SPDX-License-Identifier: ISC */
#ifndef PLZ_PLUGINS_SWITCH2_H
#define PLZ_PLUGINS_SWITCH2_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_PLUGIN_NAME_CAP 64u
#define PLZ_PLUGIN_LIMIT 128u
typedef enum {PLZ_PLUGIN_UNKNOWN,PLZ_PLUGIN_STOPPED,PLZ_PLUGIN_RUNNING,PLZ_PLUGIN_CLOSING} PlzPluginState;
typedef enum {PLZ_PLUGIN_START=1,PLZ_PLUGIN_STOP=2,PLZ_PLUGIN_RESTART=3} PlzPluginAction;
typedef enum {PLZ_PLUGINS_IDLE,PLZ_PLUGINS_WORKING,PLZ_PLUGINS_READY,PLZ_PLUGINS_UNAVAILABLE,PLZ_PLUGINS_PARTIAL,PLZ_PLUGINS_DENIED,PLZ_PLUGINS_STALE,PLZ_PLUGINS_TIMEOUT,PLZ_PLUGINS_COMPLETE,PLZ_PLUGINS_WARNING,PLZ_PLUGINS_FAILED} PlzPluginsStatus;
typedef struct {char name[PLZ_PLUGIN_NAME_CAP];PlzPluginState state;bool installed,install_conflict;uint64_t process_id;} PlzPluginRow;
typedef struct {
 PlzPluginsStatus status;bool busy,verified,complete_list,action_accepted,action_unresolved;uint32_t result,phase,stage,outcome;
 uint64_t generation,hen_pid;size_t count;PlzPluginRow rows[PLZ_PLUGIN_LIMIT];
 char target[PLZ_PLUGIN_NAME_CAP];PlzPluginAction action;
} PlzPluginSnapshot;
typedef struct PlzPlugins PlzPlugins;
/* Creates manager without IPC. Root must be exact sdmc:/kaihen/plugins in native.
 * Host fixture root is configurable; no file content or writes. */
PlzPlugins*plz_plugins_new(const char*root);
bool plz_plugins_refresh(PlzPlugins*);
/* Only explicit confirmation should call this API. Generation, exact name and
 * desired action must match latest verified snapshot; native worker revalidates
 * HEN process ID, plugin state/PID and install path before the single request. */
bool plz_plugins_action(PlzPlugins*,uint64_t generation,const char*name,PlzPluginAction,bool confirmed);
bool plz_plugins_poll(PlzPlugins*,PlzPluginSnapshot*);
bool plz_plugins_action_allowed(const PlzPluginSnapshot*,const char*,PlzPluginAction);
/* No session spans operations. Invalidate before Hot Reload. False if a
 * worker may still be using IPC: caller must defer reload/close until idle.
 * A stuck operation is deliberately retained until process exit. */
bool plz_plugins_invalidate(PlzPlugins*);
bool plz_plugins_close(PlzPlugins*);
#endif
