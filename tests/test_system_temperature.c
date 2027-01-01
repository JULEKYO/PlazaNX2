/* SPDX-License-Identifier: ISC
 * Actual native status adapter against recording sensor API doubles. */
#include "system_switch2.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static uint64_t now;
static bool service_allowed,read_failed,battery_failed;
static float soc=47.2f,pcb=39.1f;
static s32 skin=32200;
static u32 battery=33500;
static unsigned ts_init,tc_init,ts_exit,tc_exit,opens,closes,reads,skin_reads,psm_reads;
u64 armGetSystemTick(void){return now;}u64 armTicksToNs(u64 t){return t;}
Result tsInitialize(void){ts_init++;return service_allowed?0:1;}void tsExit(void){ts_exit++;}
Result tsOpenSession(TsSession*s,u32 code){assert(service_allowed&&(code==TsDeviceCode_LocationExternal||code==TsDeviceCode_LocationInternal));opens++;s->code=code;return 0;}
Result tsSessionGetTemperature(TsSession*s,float*out){assert(s->code);reads++;if(read_failed)return 1;*out=s->code==TsDeviceCode_LocationExternal?soc:pcb;return 0;}
void tsSessionClose(TsSession*s){assert(s->code);s->code=0;closes++;}
Result tcInitialize(void){tc_init++;return service_allowed?0:1;}void tcExit(void){tc_exit++;}
Result tcGetSkinTemperatureMilliC(s32*out){skin_reads++;if(read_failed)return 1;*out=skin;return 0;}
Result timeInitialize(void){return 1;}void timeExit(void){assert(0);}
Result timeGetCurrentTime(TimeType t,u64*out){(void)t;(void)out;return 1;}
Result timeToCalendarTimeWithMyRule(u64 t,TimeCalendarTime*c,TimeCalendarAdditionalInfo*i){(void)t;(void)c;(void)i;return 1;}
Result psmInitialize(void){return 0;}void psmExit(void){}
Result psmGetBatteryChargePercentage(u32*p){*p=78;return 0;}
Result psmGetBatteryChargeInfoFields(PsmBatteryChargeInfoFields*f){psm_reads++;if(battery_failed)return 1;f->temperature_celcius=battery;f->battery_charging=false;return 0;}
Result nsInitialize(void){return 1;}void nsExit(void){assert(0);}
Result nsGetStorageSize(NcmStorageId id,s64*t,s64*f){(void)id;(void)t;(void)f;return 1;}
FsFileSystem*fsdevGetDeviceFileSystem(const char*n){(void)n;return NULL;}
Result fsInitialize(void){return 1;}void fsExit(void){assert(0);}
Result fsOpenSdCardFileSystem(FsFileSystem*fs){(void)fs;return 1;}void fsFsClose(FsFileSystem*fs){(void)fs;assert(0);}
Result fsFsGetTotalSpace(FsFileSystem*fs,const char*p,s64*v){(void)fs;(void)p;(void)v;return 1;}
Result fsFsGetFreeSpace(FsFileSystem*fs,const char*p,s64*v){(void)fs;(void)p;(void)v;return 1;}
static void at(PlzSystemDevice*d,PlzSystemStatus*s,unsigned seconds){now=(uint64_t)seconds*UINT64_C(1000000000);plz_system_temperature_tick(d,s);}
static void missing(const PlzSystemStatus*s){for(unsigned i=PLZ_TEMP_SOC;i<=PLZ_TEMP_SKIN;i++)assert(!s->temperature[i].known);}
int main(void){
 PlzSystemDevice d;PlzSystemStatus s={0};plz_system_open(&d);assert(!ts_init&&!tc_init);plz_system_tick(&d,&s);assert(psm_reads==1&&s.temperature[PLZ_TEMP_BATTERY].known&&s.temperature[PLZ_TEMP_BATTERY].milli_celsius==33500);
 at(&d,&s,0);missing(&s);assert(ts_init==1&&tc_init==1&&!reads&&!skin_reads);at(&d,&s,1);at(&d,&s,3);at(&d,&s,12);assert(ts_init==1&&tc_init==1);
 service_allowed=true;at(&d,&s,15);assert(ts_init==2&&tc_init==2&&opens==2&&reads==2&&skin_reads==1);
 assert(s.temperature[PLZ_TEMP_SOC].known&&s.temperature[PLZ_TEMP_SOC].milli_celsius==47200&&s.temperature[PLZ_TEMP_PCB].milli_celsius==39100&&s.temperature[PLZ_TEMP_SKIN].milli_celsius==32200);
 char text[64];plz_status_temperature_text(&s.temperature[PLZ_TEMP_SOC],text,sizeof text);assert(!strcmp(text,"47.2 C")&&!strcmp(plz_status_temperature_label(PLZ_TEMP_SOC),"SoC sensor"));
 at(&d,&s,16);assert(reads==2&&skin_reads==1);soc=NAN;pcb=500.0f;skin=200000;at(&d,&s,18);missing(&s);assert(reads==4&&skin_reads==2);plz_status_temperature_text(&s.temperature[PLZ_TEMP_SOC],text,sizeof text);assert(!strcmp(text,"N/A"));
 soc=51.25f;pcb=40.0f;skin=34200;at(&d,&s,21);assert(s.temperature[PLZ_TEMP_SOC].known&&s.temperature[PLZ_TEMP_SOC].milli_celsius==51250);
 read_failed=true;at(&d,&s,24);missing(&s);assert(!closes&&!tc_exit);at(&d,&s,27);missing(&s);assert(closes==2&&tc_exit==1);read_failed=false;at(&d,&s,30);assert(opens==4&&tc_init==3&&s.temperature[PLZ_TEMP_SOC].known&&s.temperature[PLZ_TEMP_SKIN].known);
 battery=UINT32_MAX;now=UINT64_C(31000000000);plz_system_tick(&d,&s);assert(!s.temperature[PLZ_TEMP_BATTERY].known);battery=34500;now=UINT64_C(32000000000);plz_system_tick(&d,&s);assert(s.temperature[PLZ_TEMP_BATTERY].known);battery_failed=true;now=UINT64_C(33000000000);plz_system_tick(&d,&s);assert(!s.temperature[PLZ_TEMP_BATTERY].known);
 assert(plz_status_temperature(&s,PLZ_TEMP_PCB,-1250));plz_status_temperature_text(&s.temperature[PLZ_TEMP_PCB],text,sizeof text);assert(!strcmp(text,"-1.3 C"));assert(!plz_status_temperature(&s,PLZ_TEMP_SKIN,101000)&&!s.temperature[PLZ_TEMP_SKIN].known);
 plz_system_close(&d);assert(closes==4&&tc_exit==2&&ts_exit==1);puts("PASS lazy 3s thermal polling, 15s denied-service retry, actual named TS/TC/PSM units, invalid/NaN rejection, failure/recovery and balanced read-only lifecycle");
}
