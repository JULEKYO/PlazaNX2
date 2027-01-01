#ifndef PLZ_PLUGIN_STUB_KAIHEN
#define PLZ_PLUGIN_STUB_KAIHEN
#include "switch.h"
#define HEN_PROTOCOL_VERSION 15u
#define KAIHEN_RESULT_UNKNOWN_COMMAND 0x1ba0au
#define KAIHEN_RESULT_PLUGIN_BUSY 0x95cu
#define KAIHEN_RESULT_PLUGIN_UNKNOWN 0xb5cu
#define HEN_PLUGIN_NAME_SIZE 64u
typedef struct {char name[HEN_PLUGIN_NAME_SIZE];} HenPluginName;
typedef struct {u64 process_id;u32 protocol_version;Result initialization_result;} HenStatus;
typedef enum {HenPluginAction_Start=1,HenPluginAction_Stop=2,HenPluginAction_Restart=3,HenPluginAction_ForceStop=4,HenPluginAction_ForceRestart=5} HenPluginAction;
typedef enum {HenPluginActionPhase_None,HenPluginActionPhase_Waiting,HenPluginActionPhase_Running,HenPluginActionPhase_Finished} HenPluginActionPhase;
typedef enum {HenPluginOutcome_None,HenPluginOutcome_Stopped,HenPluginOutcome_Running,HenPluginOutcome_Published,HenPluginOutcome_NotReady,HenPluginOutcome_TooManyServices} HenPluginOutcome;
typedef struct {u32 phase,stage;Result result;u32 outcome;u64 process_id;} HenPluginActionStatus;
typedef enum {HenPluginState_Stopped,HenPluginState_Running,HenPluginState_Unknown,HenPluginState_Closing} HenPluginState;
typedef struct {u64 process_id;u32 state,reserved;} HenPluginProcess;
Result kaihenGetRoSession(Service*);
Result kaihenOpenHomebrewSession(Service*,Service*);
Result henGetStatus(Service*,HenStatus*);
Result henGetRunningPluginName(Service*,u32,HenPluginName*);
Result henGetPluginProcess(Service*,const HenPluginName*,HenPluginProcess*);
Result henRunPluginAction(Service*,const HenPluginName*,HenPluginAction);
Result henGetPluginActionStatus(Service*,HenPluginActionStatus*);
#endif
