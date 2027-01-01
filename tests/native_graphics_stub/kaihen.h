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
#define HEN_PROTOCOL_VERSION 15u
#define KAIHEN_RESULT_UNKNOWN_COMMAND 0x1ba0au
#define KAIHEN_RESULT_PLUGIN_BUSY 0x95cu
#define KAIHEN_RESULT_PLUGIN_UNKNOWN 0xb5cu
#define HEN_PLUGIN_NAME_SIZE 64u
typedef struct {char name[HEN_PLUGIN_NAME_SIZE];} HenPluginName;
typedef enum {HenPluginAction_Start=1,HenPluginAction_Stop=2,HenPluginAction_Restart=3,HenPluginAction_ForceStop=4,HenPluginAction_ForceRestart=5} HenPluginAction;
typedef enum {HenPluginActionPhase_None,HenPluginActionPhase_Waiting,HenPluginActionPhase_Running,HenPluginActionPhase_Finished} HenPluginActionPhase;
typedef enum {HenPluginOutcome_None,HenPluginOutcome_Stopped,HenPluginOutcome_Running,HenPluginOutcome_Published,HenPluginOutcome_NotReady,HenPluginOutcome_TooManyServices} HenPluginOutcome;
typedef struct {u32 phase,stage;Result result;u32 outcome;u64 process_id;} HenPluginActionStatus;
typedef enum {HenPluginState_Stopped,HenPluginState_Running,HenPluginState_Unknown,HenPluginState_Closing} HenPluginState;
typedef struct {u64 process_id;u32 state,reserved;} HenPluginProcess;
Result henGetRunningPluginName(Service*,u32,HenPluginName*);
Result henGetPluginProcess(Service*,const HenPluginName*,HenPluginProcess*);
Result henRunPluginAction(Service*,const HenPluginName*,HenPluginAction);
Result henGetPluginActionStatus(Service*,HenPluginActionStatus*);
#endif
