/* Host-only recording callbacks; real application/session/raster executes. */
#include "switch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static NWindow win;
static unsigned loops,begins,ends,loads,system_launches,storage_reads;
static bool icon_drawn;
static int mode(const char*s){const char*p=getenv("PLZ_GRAPHICS_TEST");return p&&!strcmp(p,s);}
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
 assert(p[3]==255);
 for(u32 y=0;y<f->height;y++)for(u32 x=f->width*4;x<f->stride;x++)assert(p[(size_t)y*f->stride+x]==0x5a);
}
void framebufferClose(Framebuffer*f){
 assert(f->ready&&!f->in_frame&&begins==ends);
 printf("HOST_GRAPHICS_CLOSE begins=%u ends=%u loads=%u system=%u\n",begins,ends,loads,system_launches);
 if(mode("system"))assert(storage_reads==4);
 if(mode("icon"))assert(icon_drawn);
 free(f->pixels);f->ready=false;
}
void padConfigureInput(unsigned n,unsigned styles){assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtonsDown(PadState*p){
 if(mode("launch"))return p->frame==8?HidNpadButton_A:0;
 if(mode("system")){if(p->frame==1)return HidNpadButton_Plus;if(p->frame>=2&&p->frame<=4)return HidNpadButton_Down;if(p->frame==5)return HidNpadButton_A;if(p->frame==6)return HidNpadButton_X;if(p->frame==7||p->frame==8)return HidNpadButton_B;if(p->frame==10)return HidNpadButton_Plus;if(p->frame==11)return HidNpadButton_Up;if(p->frame==12)return HidNpadButton_A;return 0;}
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
bool appletMainLoop(void){return ++loops<=14;}
bool envHasNextLoad(void){return mode("launch");}
Result envSetNextLoad(const char*p,const char*a){
 assert(mode("launch"));assert(!strcmp(p,"sdmc:/switch/test.nro"));
 assert(!strcmp(a,"\"sdmc:/switch/test.nro\""));loads++;return 0;
}

/* Recording OS metadata/launch API doubles; real code uses libounce. */
Result nsInitialize(void){return mode("installed")||mode("system")?0:1;}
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
u64 armGetSystemTick(void){return loops*UINT64_C(1000000000);}u64 armTicksToNs(u64 t){return t;}
