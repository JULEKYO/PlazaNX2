/* Host-only recording double for the official public kaiHEN 1.0.0 surface. */
#ifndef STUB_KAIHEN_H
#define STUB_KAIHEN_H
#include "switch.h"
typedef struct {u32 session;} Service;
typedef struct {u64 process_id;u32 protocol_version;Result initialization_result;} HenStatus;
typedef enum {HenReloadPhase_None,HenReloadPhase_Waiting,HenReloadPhase_Running,HenReloadPhase_Failed,HenReloadPhase_Plugins,HenReloadPhase_Finished} HenReloadPhase;
typedef enum {HenReloadStage_None,HenReloadStage_CheckRo,HenReloadStage_StartProcess,HenReloadStage_HandOver,HenReloadStage_CheckIdle,HenReloadStage_LayeredFs,HenReloadStage_Plugins,HenReloadStage_SwitchRo,HenReloadStage_Finish,HenReloadStage_ReplaceRo} HenReloadStage;
typedef struct {u32 phase,stage;Result result;u32 reload_count,plugins_started,plugins_failed;} HenReloadStatus;
Result kaihenGetRoSession(Service*);
Result kaihenOpenHomebrewSession(Service*,Service*);
Result henGetStatus(Service*,HenStatus*);
Result henReloadFromApplication(Service*,Service*);
Result henGetReloadStatus(Service*,HenReloadStatus*);
Result henCancelReload(Service*);
bool serviceIsActive(Service*);
void serviceClose(Service*);
Result svcCloseHandle(u32);
#endif
