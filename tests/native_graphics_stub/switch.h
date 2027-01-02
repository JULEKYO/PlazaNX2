/* Host-only method signatures for lifecycle testing, not native hardware. */
#ifndef PLZ_GRAPHICS_STUB_H
#define PLZ_GRAPHICS_STUB_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <pthread.h>
typedef uint32_t Result;
typedef int32_t s32;
typedef int64_t s64;
typedef uint32_t u32;
typedef uint64_t u64;
#define R_FAILED(x) ((x)!=0)
#define R_SUCCEEDED(x) ((x)==0)
typedef struct {int unused;} NWindow;
typedef struct {bool ready,linear,in_frame;u32 stride,width,height;void*pixels;} Framebuffer;
/* Exact narrow controller-status host doubles; native signatures from libounce 20261127. */
typedef enum {HidNpadIdType_No1=0,HidNpadIdType_No2,HidNpadIdType_No3,HidNpadIdType_No4,HidNpadIdType_No5,HidNpadIdType_No6,HidNpadIdType_No7,HidNpadIdType_No8,HidNpadIdType_Handheld=0x20} HidNpadIdType;
enum {HidNpadStyleTag_NpadFullKey=1u<<0,HidNpadStyleTag_NpadHandheld=1u<<1,HidNpadStyleTag_NpadJoyDual=1u<<2,HidNpadStyleTag_NpadJoyLeft=1u<<3,HidNpadStyleTag_NpadJoyRight=1u<<4,HidNpadStyleTag_NpadGc=1u<<5,HidNpadStyleTag_NpadSystemExt=1u<<29,HidNpadStyleTag_NpadSystem=1u<<30};
enum {HidNpadAttribute_IsConnected=1u<<0,HidNpadAttribute_IsWired=1u<<1,HidNpadAttribute_IsLeftConnected=1u<<2,HidNpadAttribute_IsLeftWired=1u<<3,HidNpadAttribute_IsRightConnected=1u<<4,HidNpadAttribute_IsRightWired=1u<<5};
typedef struct {s32 x,y;} HidAnalogStickState;
typedef struct {u64 sampling_number,buttons;HidAnalogStickState analog_stick_l,analog_stick_r;u32 attributes;} HidNpadCommonState;
typedef struct {u64 sampling_number,buttons;HidAnalogStickState analog_stick_l,analog_stick_r;u32 attributes;} HidNpadGcState;
typedef struct {bool is_powered,is_charging;uint8_t reserved[6];u32 battery_level;} HidPowerInfo;
void*hidGetSharedmemAddr(void);u32 hidGetNpadStyleSet(HidNpadIdType);
size_t hidGetNpadStatesFullKey(HidNpadIdType,HidNpadCommonState*,size_t);
size_t hidGetNpadStatesHandheld(HidNpadIdType,HidNpadCommonState*,size_t);
size_t hidGetNpadStatesJoyDual(HidNpadIdType,HidNpadCommonState*,size_t);
size_t hidGetNpadStatesJoyLeft(HidNpadIdType,HidNpadCommonState*,size_t);
size_t hidGetNpadStatesJoyRight(HidNpadIdType,HidNpadCommonState*,size_t);
size_t hidGetNpadStatesSystemExt(HidNpadIdType,HidNpadCommonState*,size_t);
size_t hidGetNpadStatesSystem(HidNpadIdType,HidNpadCommonState*,size_t);
size_t hidGetNpadStatesGc(HidNpadIdType,HidNpadGcState*,size_t);
void hidGetNpadPowerInfoSingle(HidNpadIdType,HidPowerInfo*);
void hidGetNpadPowerInfoSplit(HidNpadIdType,HidPowerInfo*,HidPowerInfo*);
typedef struct {unsigned frame;} PadState;
enum { PIXEL_FORMAT_RGBA_8888=1, HidNpadStyleSet_NpadStandard=1 };
#define HidNpadButton_A (UINT64_C(1)<<0)
#define HidNpadButton_B (UINT64_C(1)<<1)
#define HidNpadButton_X (UINT64_C(1)<<2)
#define HidNpadButton_Y (UINT64_C(1)<<3)
#define HidNpadButton_StickL (UINT64_C(1)<<4)
#define HidNpadButton_StickR (UINT64_C(1)<<5)
#define HidNpadButton_L (UINT64_C(1)<<6)
#define HidNpadButton_R (UINT64_C(1)<<7)
#define HidNpadButton_ZL (UINT64_C(1)<<8)
#define HidNpadButton_ZR (UINT64_C(1)<<9)
#define HidNpadButton_Plus (UINT64_C(1)<<10)
#define HidNpadButton_Minus (UINT64_C(1)<<11)
#define HidNpadButton_Left (UINT64_C(1)<<12)
#define HidNpadButton_Up (UINT64_C(1)<<13)
#define HidNpadButton_Right (UINT64_C(1)<<14)
#define HidNpadButton_Down (UINT64_C(1)<<15)
/* Distinct synthetic stick bits exercise SDK Any* normalization, not D-pad aliases. */
#define HidNpadButton_StickLLeft (UINT64_C(1)<<16)
#define HidNpadButton_StickLUp (UINT64_C(1)<<17)
#define HidNpadButton_StickLRight (UINT64_C(1)<<18)
#define HidNpadButton_StickLDown (UINT64_C(1)<<19)
#define HidNpadButton_AnyLeft (HidNpadButton_Left|HidNpadButton_StickLLeft)
#define HidNpadButton_AnyRight (HidNpadButton_Right|HidNpadButton_StickLRight)
#define HidNpadButton_AnyUp (HidNpadButton_Up|HidNpadButton_StickLUp)
#define HidNpadButton_AnyDown (HidNpadButton_Down|HidNpadButton_StickLDown)
NWindow*nwindowGetDefault(void);
Result framebufferCreate(Framebuffer*,NWindow*,u32,u32,u32,u32);
Result framebufferMakeLinear(Framebuffer*);
void*framebufferBegin(Framebuffer*,u32*);
void framebufferEnd(Framebuffer*);
void framebufferClose(Framebuffer*);
void padConfigureInput(unsigned,unsigned);
void padInitializeDefault(PadState*);
void padUpdate(PadState*);
u64 padGetButtonsDown(PadState*);
u64 padGetButtons(const PadState*);
bool appletMainLoop(void);
bool envHasNextLoad(void);
Result envSetNextLoad(const char*,const char*);
typedef struct {u64 application_id; uint8_t last_event,attributes,reserved[6];u64 last_updated;} NsApplicationRecord;
typedef struct {char name[0x200],author[0x100];} NacpLanguageEntry;
typedef struct {union {NacpLanguageEntry lang[16];struct {uint16_t buffer_size;uint8_t buffer[0x2ffe];} compressed_data;} lang_data;char display_version[16];uint8_t titles_data_format,apparent_platform;} NacpStruct;
typedef struct {NacpStruct nacp;uint8_t icon[0x20000];} NsApplicationControlData;
typedef enum {NsApplicationControlSource_Storage=1,NsApplicationControlSource_StorageOnly=2} NsApplicationControlSource;
typedef enum {AppletType_Application=0,AppletType_SystemApplet=1,AppletType_LibraryApplet=2,AppletType_OverlayApplet=3,AppletType_SystemApplication=4} AppletType;
typedef struct {int unused;} AppletStorage;
Result nsInitialize(void);
void nsExit(void);
Result nsListApplicationRecord(NsApplicationRecord*,s32,s32,s32*);
Result nsGetApplicationControlData(NsApplicationControlSource,u64,NsApplicationControlData*,size_t,u64*);
Result nsGetApplicationControlData2(NsApplicationControlSource,u64,NsApplicationControlData*,size_t,uint8_t,uint8_t,u64*,u32*);
Result nsGetApplicationDesiredLanguage(NacpStruct*,NacpLanguageEntry**);
typedef struct {u64 application_id;u32 timestamp_user,timestamp_network,last_played_minutes;uint8_t flag,pad[3];} PdmLastPlayTime;
Result pdmqryInitialize(void);void pdmqryExit(void);
Result pdmqryQueryLastPlayTime(bool,PdmLastPlayTime*,const u64*,s32,s32*);
AppletType appletGetAppletType(void);
Result appletRequestLaunchApplication(u64,AppletStorage*);
typedef enum {TimeType_UserSystemClock} TimeType;
typedef struct {uint16_t year;uint8_t month,day,hour,minute,second,pad;} TimeCalendarTime;
typedef struct {uint32_t wday,yday;char timezoneName[8];uint32_t DST;int32_t offset;} TimeCalendarAdditionalInfo;
typedef struct {bool battery_charging;u32 temperature_celcius;} PsmBatteryChargeInfoFields;
typedef struct {unsigned code;} TsSession;
enum {TsDeviceCode_LocationInternal=0x41000001u,TsDeviceCode_LocationExternal=0x41000002u};
Result tsInitialize(void);void tsExit(void);
Result tsOpenSession(TsSession*,u32);Result tsSessionGetTemperature(TsSession*,float*);void tsSessionClose(TsSession*);
Result tcInitialize(void);void tcExit(void);Result tcGetSkinTemperatureMilliC(s32*);
typedef enum {NcmStorageId_GameCard=2,NcmStorageId_BuiltInUser=4,NcmStorageId_SdCard=5} NcmStorageId;
Result timeInitialize(void);void timeExit(void);
Result timeGetCurrentTime(TimeType,u64*);
Result timeToCalendarTimeWithMyRule(u64,TimeCalendarTime*,TimeCalendarAdditionalInfo*);
Result psmInitialize(void);void psmExit(void);
Result psmGetBatteryChargePercentage(u32*);
Result psmGetBatteryChargeInfoFields(PsmBatteryChargeInfoFields*);
Result nsGetStorageSize(NcmStorageId,s64*,s64*);
enum {NcmContentMetaType_Application=0x80,NcmContentMetaType_Patch=0x81};
typedef struct {uint8_t meta_type,storageID,rights_check,reserved;u32 version;u64 application_id;} NsApplicationContentMetaStatus;
Result nsIsGameCardInserted(bool*);
Result nsListApplicationIdOnGameCard(u64*,s32,s32*);
Result nsCountApplicationContentMeta(u64,s32*);
Result nsListApplicationContentMetaStatus(u64,s32,NsApplicationContentMetaStatus*,s32,s32*);
typedef struct {int open;} FsFileSystem;
FsFileSystem*fsdevGetDeviceFileSystem(const char*);
Result fsInitialize(void);void fsExit(void);
Result fsOpenSdCardFileSystem(FsFileSystem*);void fsFsClose(FsFileSystem*);
Result fsFsGetTotalSpace(FsFileSystem*,const char*,s64*);Result fsFsGetFreeSpace(FsFileSystem*,const char*,s64*);
u64 armGetSystemTick(void);u64 armTicksToNs(u64);
typedef struct {pthread_t id;void(*entry)(void*);void*arg;unsigned benchmark_worker;} Thread;
typedef pthread_mutex_t Mutex;
typedef pthread_cond_t CondVar;
void condvarInit(CondVar*);
Result condvarWaitTimeout(CondVar*,Mutex*,u64);
Result condvarWakeOne(CondVar*);
Result threadCreate(Thread*,void(*)(void*),void*,void*,size_t,int,int);
Result threadStart(Thread*);Result threadWaitForExit(Thread*);Result threadClose(Thread*);
void mutexInit(Mutex*);void mutexLock(Mutex*);void mutexUnlock(Mutex*);
void svcSleepThread(int64_t);
void armDCacheFlush(void*,size_t);
Result appletBeginBlockingHomeButtonShortAndLongPressed(int64_t);
Result appletEndBlockingHomeButtonShortAndLongPressed(void);
Result appletSetAutoSleepDisabled(bool);
typedef enum {PcmFormat_Int16=2} PcmFormat;
typedef struct AudioOutBuffer AudioOutBuffer;
struct AudioOutBuffer {AudioOutBuffer*next;void*buffer;u64 buffer_size,data_size,data_offset;};
Result audoutInitialize(void);void audoutExit(void);
u32 audoutGetSampleRate(void);u32 audoutGetChannelCount(void);PcmFormat audoutGetPcmFormat(void);
Result audoutStartAudioOut(void);Result audoutStopAudioOut(void);
Result audoutAppendAudioOutBuffer(AudioOutBuffer*);
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer**,u32*);
Result audoutFlushAudioOutBuffers(bool*);
typedef struct {bool active,engaged;int32_t x,y,delta_x,delta_y,wheel_delta_y;u32 buttons_cur,buttons_old;} PadPointer;
typedef struct {u64 sampling_number;int32_t x,y,delta_x,delta_y,wheel_delta_x,wheel_delta_y;u32 buttons,attributes;} HidMouseState;
typedef struct {u32 x,y;} HidTouchState;
typedef struct {u64 sampling_number;s32 count;HidTouchState touches[16];} HidTouchScreenState;
enum {HidMouseButton_Left=1,HidMouseButton_Right=2,HidMouseAttribute_IsConnected=2};
Result padPointerInitialize(PadPointer*,s32,s32);
void padPointerUpdate(PadPointer*,const PadState*);
u32 padPointerGetButtonsDown(const PadPointer*);
void padPointerExit(PadPointer*);
void hidInitializeMouse(void);size_t hidGetMouseStates(HidMouseState*,size_t);
Result hidSetTouchScreenOutputRanges(s32,s32);
void hidInitializeTouchScreen(void);size_t hidGetTouchScreenStates(HidTouchScreenState*,size_t);
#define Module_Libnx 345u
#define LibnxError_NotFound 1u
#define MAKERESULT(m,d) ((Result)((m)|((d)<<9)))
#define R_VALUE(x) ((x)&0x3fffffu)
#endif
