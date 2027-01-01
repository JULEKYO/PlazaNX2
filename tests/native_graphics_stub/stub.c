/* Host-only recording callbacks; real application/session/raster executes. */
#define _POSIX_C_SOURCE 200809L
#include "switch.h"
#include "kaihen.h"
#include <time.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static NWindow win;
static unsigned loops,begins,ends,loads,system_launches,storage_reads;
u32 __nx_applet_exit_mode;static unsigned reload_requests,old_polls,new_polls;static bool home_held,sleep_held;
static bool custom_icon_drawn,background_drawn,background_changed,icon_drawn,audio_started,audio_stopped,audio_nonzero;
static unsigned audio_submitted,audio_count;static AudioOutBuffer*audio_queue[3];
static int mode(const char*s){const char*p=getenv("PLZ_GRAPHICS_TEST");return p&&!strcmp(p,s);}
static bool hot_mode(void){return mode("hotok")||mode("hotpartial")||mode("hotfail")||mode("hotunsupported")||mode("hotcancel")||mode("hotstuck");}
Result kaihenGetRoSession(Service*s){assert(hot_mode());s->session=1;return 0;}
Result kaihenOpenHomebrewSession(Service*ro,Service*s){assert(ro->session==1);s->session=2;return 0;}
Result henGetStatus(Service*s,HenStatus*out){assert(s->session==2);*out=(HenStatus){1,mode("hotunsupported")?14:15,0};return 0;}
Result henReloadFromApplication(Service*s,Service*out){assert(s->session==2&&!mode("hotunsupported")&&!mode("hotcancel"));reload_requests++;out->session=3;return 0;}
Result henGetReloadStatus(Service*s,HenReloadStatus*out){
 if(s->session==2){if(mode("hotstuck")){svcSleepThread(2000000000);return 1;}old_polls++;if(mode("hotfail")){*out=(HenReloadStatus){.phase=HenReloadPhase_Failed,.stage=2,.result=123};return 0;}if(old_polls>1)return 1;*out=(HenReloadStatus){.phase=HenReloadPhase_Running,.stage=2};return 0;}
 assert(s->session==3);new_polls++;*out=(HenReloadStatus){.phase=mode("hotpartial")?HenReloadPhase_Failed:HenReloadPhase_Finished,.stage=8,.result=mode("hotpartial")?321:0,.plugins_started=4};return 0;
}
Result henCancelReload(Service*s){(void)s;assert(0);return 1;}
bool serviceIsActive(Service*s){return s&&s->session;}
void serviceClose(Service*s){assert(s->session==2);s->session=0;}
Result svcCloseHandle(u32 h){assert(h==2||h==3);return 0;}
Result appletBeginBlockingHomeButtonShortAndLongPressed(int64_t t){assert(t==0&&hot_mode());home_held=true;return 0;}
Result appletEndBlockingHomeButtonShortAndLongPressed(void){assert(home_held);home_held=false;return 0;}
Result appletSetAutoSleepDisabled(bool hold){assert(hot_mode());sleep_held=hold;return 0;}
NWindow*nwindowGetDefault(void){return mode("windowfail")?NULL:&win;}
Result framebufferCreate(Framebuffer*f,NWindow*w,u32 width,u32 height,u32 format,u32 n){
 assert(w==&win&&format==PIXEL_FORMAT_RGBA_8888&&n==2);
 if(mode("createfail"))return 1;
 f->width=width;f->height=height;f->stride=width*4+32;f->ready=true;return 0;
}
Result framebufferMakeLinear(Framebuffer*f){
 assert(f->ready);if(mode("linearfail"))return 1;
 f->pixels=malloc((size_t)f->stride*f->height);assert(f->pixels);f->linear=true;return 0;
}
void*framebufferBegin(Framebuffer*f,u32*s){
 assert(f->ready&&f->linear&&!f->in_frame);if(mode("beginfail"))return NULL;
 f->in_frame=true;memset(f->pixels,0x5a,(size_t)f->stride*f->height);
 *s=f->stride;begins++;return f->pixels;
}
void framebufferEnd(Framebuffer*f){
 assert(f->in_frame);f->in_frame=false;ends++;
 unsigned char*p=f->pixels;
 if(mode("icon")&&!icon_drawn){for(u32 yy=0;yy<f->height&&!icon_drawn;yy++)for(u32 xx=0;xx<f->width;xx++){unsigned char*q=p+(size_t)yy*f->stride+(size_t)xx*4;if(q[0]>220&&q[1]<115&&q[2]<100){icon_drawn=true;break;}}}
 if(mode("background")){unsigned char*q=p+(size_t)130*f->stride+640*4;if(ends==1){assert(q[2]>150&&q[2]>q[0]+50);background_drawn=true;}if(ends==2){assert(!(q[2]>150&&q[2]>q[0]+50));background_changed=true;}}
 if(mode("customicon")&&!custom_icon_drawn){for(u32 yy=0;yy<f->height&&!custom_icon_drawn;yy++)for(u32 xx=0;xx<f->width;xx++){unsigned char*q=p+(size_t)yy*f->stride+(size_t)xx*4;if(q[0]>245&&q[1]<10&&q[2]>245){custom_icon_drawn=true;break;}}}
 assert(p[3]==255);
 for(u32 y=0;y<f->height;y++)for(u32 x=f->width*4;x<f->stride;x++)assert(p[(size_t)y*f->stride+x]==0x5a);
}
void framebufferClose(Framebuffer*f){
 assert(f->ready&&!f->in_frame&&begins==ends);
 printf("HOST_GRAPHICS_CLOSE begins=%u ends=%u loads=%u system=%u\n",begins,ends,loads,system_launches);
 if(mode("system"))assert(storage_reads==4);
 if(mode("audio"))assert(audio_started&&audio_stopped&&audio_nonzero&&audio_submitted>=3);
 if(hot_mode()){
  assert(!home_held&&!sleep_held&&!loads);
  assert(reload_requests==(mode("hotcancel")||mode("hotunsupported")?0:1));
  assert(__nx_applet_exit_mode==(mode("hotok")||mode("hotpartial")||mode("hotstuck")?1u:0u));
  if(mode("hotok")||mode("hotpartial"))assert(old_polls>=2&&new_polls==1);
  printf("HOT_RELOAD requests=%u home_exit=%u\n",reload_requests,__nx_applet_exit_mode);
 }
 if(mode("icon"))assert(icon_drawn);
 if(mode("background"))assert(background_drawn&&background_changed);
 if(mode("customicon"))assert(custom_icon_drawn);
 free(f->pixels);f->ready=false;
}
void padConfigureInput(unsigned n,unsigned styles){assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtons(const PadState*p){return mode("recovery")&&p->frame==1?HidNpadButton_L|HidNpadButton_R:0;}
u64 padGetButtonsDown(PadState*p){
 if(hot_mode()){if(p->frame==1)return HidNpadButton_Plus;if(p->frame==2||p->frame==4||p->frame==5)return HidNpadButton_Down;if(p->frame==3||p->frame==6)return HidNpadButton_A;if(p->frame==8)return mode("hotcancel")?HidNpadButton_B:HidNpadButton_A;if(p->frame==22&&!mode("hotcancel"))return HidNpadButton_A;return 0;}
 if(mode("recovery"))return p->frame==9?HidNpadButton_Plus:0;
 if(mode("background"))return p->frame==2?HidNpadButton_R:0;
 if(mode("launch"))return p->frame==8?HidNpadButton_A:0;
 if(mode("mouse")||mode("touch")||mode("customicon"))return 0;
 if(mode("joymouse"))return p->frame==5||p->frame==7?HidNpadButton_L:0;
 if(mode("system")){if(p->frame==1)return HidNpadButton_Plus;if(p->frame>=2&&p->frame<=5)return HidNpadButton_Down;if(p->frame==6)return HidNpadButton_A;if(p->frame==7)return HidNpadButton_X;if(p->frame==8||p->frame==9)return HidNpadButton_B;if(p->frame==10)return HidNpadButton_Plus;if(p->frame==11)return HidNpadButton_Up;if(p->frame==12)return HidNpadButton_A;return 0;}
 if(mode("layout")){if(p->frame==1||p->frame==10)return HidNpadButton_Plus;if(p->frame==2||p->frame==3||p->frame==11)return HidNpadButton_Up;if(p->frame==4||p->frame==8||p->frame==12)return HidNpadButton_A;if(p->frame==5||p->frame==7)return HidNpadButton_Right;if(p->frame==6)return HidNpadButton_Down;return 0;}
 if(mode("audio")){if(p->frame==1||p->frame==10)return HidNpadButton_Plus;if(p->frame==2||p->frame==3||p->frame==5)return HidNpadButton_Down;if(p->frame==4||p->frame==7||p->frame==12)return HidNpadButton_A;if(p->frame==6)return HidNpadButton_Right;if(p->frame==8||p->frame==9)return HidNpadButton_B;if(p->frame==11)return HidNpadButton_Up;return 0;}
 if(mode("installed")){if(p->frame>=5&&p->frame<=7)return HidNpadButton_B;return p->frame==8?HidNpadButton_A:0;}
 if(mode("org")){
  if(p->frame==7)return HidNpadButton_Minus;
  if(p->frame==8||p->frame==9)return HidNpadButton_A;
  if(p->frame==10||p->frame==11)return HidNpadButton_Plus;
  if(p->frame==12)return HidNpadButton_Up;
  if(p->frame==13)return HidNpadButton_A;
  return 0;
 }
 if(p->frame==10)return HidNpadButton_Plus;
 if(p->frame==11)return HidNpadButton_Up;
 if(p->frame==12)return HidNpadButton_A;
 if(mode("updates")){
  if(p->frame==1)return HidNpadButton_Plus;
  if(p->frame==2||p->frame==4)return HidNpadButton_Down;
  if(p->frame==3)return HidNpadButton_A;
  if(p->frame==5)return HidNpadButton_X;
  if(p->frame==6||p->frame==7)return HidNpadButton_B;
  return 0;
 }
 if(mode("library")){
  if(p->frame==7||p->frame==9)return HidNpadButton_B;
  if(p->frame==8)return HidNpadButton_X;
  return 0;
 }
 if(p->frame==1)return HidNpadButton_R;
 if(p->frame==2)return HidNpadButton_Plus;
 if(p->frame==3)return HidNpadButton_A;
 if(p->frame==4)return HidNpadButton_Right;
 if(p->frame==5)return mode("cancel")?HidNpadButton_B:HidNpadButton_A;
 if(p->frame==6)return HidNpadButton_B;
 return 0;
}
bool appletMainLoop(void){if(mode("audio")||hot_mode())svcSleepThread(8000000);return ++loops<=(hot_mode()?30u:14u);}
bool envHasNextLoad(void){return mode("launch")||mode("mouse")||mode("joymouse")||mode("touch");}
Result envSetNextLoad(const char*p,const char*a){
 assert(mode("launch")||mode("mouse")||mode("joymouse")||mode("touch"));assert(!strcmp(p,"sdmc:/switch/test.nro"));
 assert(!strcmp(a,"\"sdmc:/switch/test.nro\""));loads++;return 0;
}

/* Recording OS metadata/launch API doubles; real code uses libounce. */
Result nsInitialize(void){assert(!mode("recovery"));return mode("installed")||mode("system")?0:1;}
void nsExit(void){assert(mode("installed")||mode("system"));}
Result nsListApplicationRecord(NsApplicationRecord*r,s32 cap,s32 offset,s32*out){
 assert((mode("installed")||mode("system"))&&cap==16&&offset>=0);*out=0;if(mode("system"))return 0;
 if(offset==0){r[0].application_id=0x111;r[1].application_id=0x222;*out=2;}
 return 0;
}
Result nsGetApplicationControlData(NsApplicationControlSource source,u64 id,NsApplicationControlData*d,size_t size,u64*actual){
 assert(mode("installed")&&source==NsApplicationControlSource_Storage&&size==sizeof*d);
 if(id==0x111){strcpy(d->nacp.lang_data.lang[0].name,"Alpha system game");strcpy(d->nacp.lang_data.lang[0].author,"Publisher");d->nacp.apparent_platform=0;}
 else if(id==0x222){d->nacp.titles_data_format=1;d->nacp.apparent_platform=1;}
 else return 1;
 strcpy(d->nacp.display_version,"1.0");d->icon[0]=255;d->icon[1]=216;d->icon[2]=255;*actual=sizeof(NacpStruct)+3;return 0;
}
Result nsGetApplicationDesiredLanguage(NacpStruct*n,NacpLanguageEntry**e){assert(n->titles_data_format==0);*e=&n->lang_data.lang[0];return 0;}
AppletType appletGetAppletType(void){return AppletType_Application;}
Result appletRequestLaunchApplication(u64 id,AppletStorage*s){assert(mode("installed")&&id==0x111&&!s);system_launches++;return 0;}

/* Synthetic system service readings used only to verify adapter paths. */
Result timeInitialize(void){return mode("system")?0:1;}void timeExit(void){assert(mode("system"));}
Result timeGetCurrentTime(TimeType t,u64*out){assert(mode("system")&&t==TimeType_UserSystemClock);*out=1234;return 0;}
Result timeToCalendarTimeWithMyRule(u64 stamp,TimeCalendarTime*c,TimeCalendarAdditionalInfo*i){assert(stamp==1234);(void)i;*c=(TimeCalendarTime){2027,1,1,19,15,0,0};return 0;}
Result psmInitialize(void){return mode("system")?0:1;}void psmExit(void){assert(mode("system"));}
Result psmGetBatteryChargePercentage(u32*out){*out=78;return 0;}
Result psmGetBatteryChargeInfoFields(PsmBatteryChargeInfoFields*out){out->battery_charging=true;return 0;}
Result nsGetStorageSize(NcmStorageId id,s64*total,s64*free){assert(mode("system"));storage_reads++;*total=id==NcmStorageId_BuiltInUser?1000:2000;*free=500;return 0;}
u64 armGetSystemTick(void){return loops*(mode("hotstuck")?UINT64_C(20000000000):mode("mouse")||mode("joymouse")||mode("touch")?UINT64_C(100000000):UINT64_C(1000000000));}u64 armTicksToNs(u64 t){return t;}

/* Real host worker threads and recording audio service doubles. */
static void*start_thread(void*ctx){Thread*t=ctx;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*entry)(void*),void*arg,void*stack,size_t size,int priority,int cpu){(void)stack;(void)size;(void)priority;(void)cpu;t->entry=entry;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start_thread,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t ns){if(ns>0){struct timespec t={ns/1000000000,ns%1000000000};nanosleep(&t,NULL);}}
Result audoutInitialize(void){assert(!mode("recovery"));return mode("audio")?0:1;}
void audoutExit(void){assert(audio_stopped);}
u32 audoutGetSampleRate(void){return 48000;}
u32 audoutGetChannelCount(void){return 2;}
PcmFormat audoutGetPcmFormat(void){return PcmFormat_Int16;}
Result audoutStartAudioOut(void){audio_started=true;return 0;}
Result audoutStopAudioOut(void){audio_stopped=true;return 0;}
Result audoutAppendAudioOutBuffer(AudioOutBuffer*b){assert(audio_started&&!audio_stopped&&audio_count<3&&!((uintptr_t)b->buffer%4096)&&b->buffer_size==4096&&b->data_size==4096);int16_t*p=b->buffer;for(unsigned i=0;i<2048;i++)if(p[i])audio_nonzero=true;audio_queue[audio_count++]=b;audio_submitted++;return 0;}
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer**b,u32*n){if(!audio_count){*b=NULL;*n=0;return 0;}*b=audio_queue[0];*n=1;memmove(audio_queue,audio_queue+1,(--audio_count)*sizeof audio_queue[0]);return 0;}
Result audoutFlushAudioOutBuffers(bool*flushed){audio_count=0;*flushed=true;return 0;}

/* Pointer API recording doubles; physical sensors are not claimed. */
Result padPointerInitialize(PadPointer*p,s32 w,s32 h){assert(!mode("recovery"));assert(w==1280&&h==720);memset(p,0,sizeof*p);return mode("joymouse")?0:1;}
void padPointerUpdate(PadPointer*p,const PadState*pad){assert(mode("joymouse"));p->engaged=p->active=pad->frame>=3;p->x=905;p->y=232;p->delta_x=pad->frame==3?1:0;p->buttons_old=p->buttons_cur;p->buttons_cur=(pad->frame==5||pad->frame==7)?1:0;}
u32 padPointerGetButtonsDown(const PadPointer*p){return p->buttons_cur&~p->buttons_old;}
void padPointerExit(PadPointer*p){(void)p;assert(mode("joymouse"));}
void hidInitializeMouse(void){assert(!mode("recovery"));}
size_t hidGetMouseStates(HidMouseState*m,size_t count){assert(count==1);if(!mode("mouse")||loops<3)return 0;memset(m,0,sizeof*m);m->attributes=HidMouseAttribute_IsConnected;m->sampling_number=loops;if(loops==3){m->delta_x=265;m->delta_y=-128;}if(loops==5||loops==7)m->buttons=1;return 1;}
Result hidSetTouchScreenOutputRanges(s32 w,s32 h){assert(w==1280&&h==720);return mode("touch")?0:1;}
void hidInitializeTouchScreen(void){assert(mode("touch"));}
size_t hidGetTouchScreenStates(HidTouchScreenState*t,size_t count){assert(count==1&&mode("touch"));memset(t,0,sizeof*t);t->sampling_number=loops;if(loops==4||loops==6){t->count=1;t->touches[0].x=905;t->touches[0].y=232;}return 1;}
