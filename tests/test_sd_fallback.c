/* Exercise the actual Switch2 status adapter with host-only FS API doubles. */
#include "system_switch2.h"
#include <switch.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned scenario,opened,closed,initialized,exited;
static FsFileSystem mounted={1};
Result timeInitialize(void){return 1;}void timeExit(void){assert(0);}
Result timeGetCurrentTime(TimeType t,u64*out){(void)t;(void)out;return 1;}
Result timeToCalendarTimeWithMyRule(u64 t,TimeCalendarTime*c,TimeCalendarAdditionalInfo*i){(void)t;(void)c;(void)i;return 1;}
Result psmInitialize(void){return 1;}void psmExit(void){assert(0);}
Result tsInitialize(void){return 1;}void tsExit(void){assert(0);}
Result tsOpenSession(TsSession*s,u32 code){(void)s;(void)code;return 1;}Result tsSessionGetTemperature(TsSession*s,float*v){(void)s;(void)v;return 1;}void tsSessionClose(TsSession*s){(void)s;assert(0);}
Result tcInitialize(void){return 1;}void tcExit(void){assert(0);}Result tcGetSkinTemperatureMilliC(s32*v){(void)v;return 1;}
Result psmGetBatteryChargePercentage(u32*p){(void)p;return 1;}Result psmGetBatteryChargeInfoFields(PsmBatteryChargeInfoFields*f){(void)f;return 1;}
u64 armGetSystemTick(void){return 0;}u64 armTicksToNs(u64 t){return t;}
Result nsInitialize(void){return scenario==2?1:0;}void nsExit(void){assert(scenario!=2);}
Result nsGetStorageSize(NcmStorageId id,s64*t,s64*f){if(id==NcmStorageId_BuiltInUser){*t=5000;*f=1000;return 0;}if(scenario==0){*t=100;*f=20;return 0;}if(scenario==5){*t=100;*f=200;return 0;}return 1;}
FsFileSystem*fsdevGetDeviceFileSystem(const char*n){assert(!strcmp(n,"sdmc"));return scenario==1||scenario==2||scenario==4?&mounted:NULL;}
Result fsInitialize(void){initialized++;return scenario==4?1:0;}void fsExit(void){exited++;}
Result fsOpenSdCardFileSystem(FsFileSystem*fs){opened++;if(scenario==6)return 1;fs->open=1;return 0;}
void fsFsClose(FsFileSystem*fs){assert(fs!=&mounted&&fs->open);closed++;fs->open=0;}
Result fsFsGetTotalSpace(FsFileSystem*fs,const char*p,s64*v){assert(fs->open&&!strcmp(p,"/"));if(scenario==4)return 1;*v=UINT64_C(128)*1024*1024*1024;return 0;}
Result fsFsGetFreeSpace(FsFileSystem*fs,const char*p,s64*v){assert(fs->open&&!strcmp(p,"/"));*v=UINT64_C(80)*1024*1024*1024;return scenario==7?1:0;}
int main(void){
 for(scenario=0;scenario<8;scenario++){
  PlzSystemDevice d;PlzSystemStatus s={0};opened=closed=initialized=exited=0;plz_system_open(&d);plz_system_storage(&d,&s);
  assert(s.internal.known==(scenario!=2));
  if(!scenario){assert(s.sd.known&&s.sd.total==100&&s.sd.free==20&&!opened&&!initialized);}
  else if(scenario==1||scenario==2){assert(s.sd.known&&s.sd.total==UINT64_C(128)*1024*1024*1024&&s.sd.free==UINT64_C(80)*1024*1024*1024&&!opened&&!closed&&!initialized);}
  else if(scenario==3||scenario==5){assert(s.sd.known&&opened==1&&closed==1&&initialized==1&&exited==1);}
  else if(scenario==4){assert(!s.sd.known&&!opened&&!closed&&initialized==1&&!exited);}
  else if(scenario==6){assert(!s.sd.known&&opened==1&&!closed&&initialized==1&&exited==1);}
  else {assert(!s.sd.known&&opened==1&&closed==1&&initialized==1&&exited==1);}
  plz_system_close(&d);assert(mounted.open);
 }
 puts("PASS SD NS success/denial/invalid counts, mounted FS, direct fallback, unavailable, close ownership and 64-bit capacities");
}
