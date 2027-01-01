/* SPDX-License-Identifier: ISC */
#include "system_switch2.h"
#include <switch.h>
#include <limits.h>
#include <string.h>
void plz_system_open(PlzSystemDevice*d){if(!d)return;memset(d,0,sizeof*d);d->clock=R_SUCCEEDED(timeInitialize());d->battery=R_SUCCEEDED(psmInitialize());d->storage=R_SUCCEEDED(nsInitialize());}
void plz_system_tick(PlzSystemDevice*d,PlzSystemStatus*s){
 if(!d||!s)return;
 uint64_t now=armTicksToNs(armGetSystemTick());if(d->polled&&now>=d->last_ns&&now-d->last_ns<UINT64_C(1000000000))return;d->polled=true;d->last_ns=now;
 s->clock.known=false;s->battery.known=false;s->battery.charge_known=false;s->temperature[PLZ_TEMP_BATTERY].known=false;
 if(d->clock){u64 stamp=0;TimeCalendarTime cal={0};TimeCalendarAdditionalInfo more={0};if(R_SUCCEEDED(timeGetCurrentTime(TimeType_UserSystemClock,&stamp))&&R_SUCCEEDED(timeToCalendarTimeWithMyRule(stamp,&cal,&more)))plz_status_clock(s,cal.year,cal.month,cal.day,cal.hour,cal.minute);}
 if(d->battery){u32 pct=0;PsmBatteryChargeInfoFields info={0};if(R_SUCCEEDED(psmGetBatteryChargePercentage(&pct))){bool known=R_SUCCEEDED(psmGetBatteryChargeInfoFields(&info));plz_status_battery(s,pct,known,known&&info.battery_charging);if(known&&info.temperature_celcius<=INT32_MAX)(void)plz_status_temperature(s,PLZ_TEMP_BATTERY,(int32_t)info.temperature_celcius);}}
}
/* Official libounce TS modern sessions and TC skin sensor. Never use fan
   control, overclock, private IPC, or guess a CPU/GPU temperature. Query only
   when called by the visible diagnostic UI; slow retry for denied services. */
#define TEMP_POLL_NS UINT64_C(3000000000)
#define TEMP_RETRY_NS UINT64_C(15000000000)
static bool interval(uint64_t now,uint64_t last,uint64_t period){return now<last||now-last>=period;}
static void thermal_open(PlzSystemDevice*d,uint64_t now){
 if(d->thermal_attempted&&!interval(now,d->thermal_retry_ns,TEMP_RETRY_NS))return;
 d->thermal_attempted=true;d->thermal_retry_ns=now;
 if(!d->thermal_tc)d->thermal_tc=R_SUCCEEDED(tcInitialize());
 if(!d->thermal_ts)d->thermal_ts=R_SUCCEEDED(tsInitialize());
 if(d->thermal_ts){
  if(!d->soc_open){d->soc_open=R_SUCCEEDED(tsOpenSession(&d->soc,TsDeviceCode_LocationExternal));d->soc_fail=0;}
  if(!d->pcb_open){d->pcb_open=R_SUCCEEDED(tsOpenSession(&d->pcb,TsDeviceCode_LocationInternal));d->pcb_fail=0;}
 }
}
static void read_ts(TsSession*session,bool*opened,unsigned*fail,PlzSystemStatus*s,PlzTemperatureSensor sensor){
 if(!*opened)return;
 float c=0.0f;
 if(R_SUCCEEDED(tsSessionGetTemperature(session,&c))){*fail=0;
  /* Comparisons reject NaN/Inf before conversion, as well as range errors. */
  if(c>=-30.0f&&c<=130.0f){int32_t milli=(int32_t)(c*1000.0f+(c<0?-0.5f:0.5f));(void)plz_status_temperature(s,sensor,milli);}
 }else if(++*fail>=2){tsSessionClose(session);memset(session,0,sizeof*session);*opened=false;*fail=0;}
}
void plz_system_temperature_tick(PlzSystemDevice*d,PlzSystemStatus*s){
 if(!d||!s)return;
 uint64_t now=armTicksToNs(armGetSystemTick());if(d->thermal_polled&&!interval(now,d->thermal_ns,TEMP_POLL_NS))return;d->thermal_polled=true;d->thermal_ns=now;
 s->temperature[PLZ_TEMP_SOC].known=false;s->temperature[PLZ_TEMP_PCB].known=false;s->temperature[PLZ_TEMP_SKIN].known=false;
 if(!d->thermal_tc||!d->thermal_ts||!d->soc_open||!d->pcb_open)thermal_open(d,now);
 read_ts(&d->soc,&d->soc_open,&d->soc_fail,s,PLZ_TEMP_SOC);read_ts(&d->pcb,&d->pcb_open,&d->pcb_fail,s,PLZ_TEMP_PCB);
 if(d->thermal_tc){s32 milli=0;if(R_SUCCEEDED(tcGetSkinTemperatureMilliC(&milli))){d->skin_fail=0;(void)plz_status_temperature(s,PLZ_TEMP_SKIN,milli);}else if(++d->skin_fail>=2){tcExit();d->thermal_tc=false;d->skin_fail=0;}}
}
/* Read-only fallback to the actual mounted SD filesystem. NS may deny
   storage statistics even when this application can read its SD card. */
static bool read_sd_space(FsFileSystem*fs,PlzStorage*s){
 s64 total=0,free=0;
 return R_SUCCEEDED(fsFsGetTotalSpace(fs,"/",&total))&&R_SUCCEEDED(fsFsGetFreeSpace(fs,"/",&free))&&plz_status_storage(s,total,free);
}
static void sd_storage(PlzStorage*s){
 /* Prefer the existing fsdev mount; borrowed handle must never be closed. */
 FsFileSystem*mounted=fsdevGetDeviceFileSystem("sdmc");
 if(mounted&&read_sd_space(mounted,s))return;
 if(R_FAILED(fsInitialize()))return;
 FsFileSystem fs={0};
 if(R_SUCCEEDED(fsOpenSdCardFileSystem(&fs))){
  (void)read_sd_space(&fs,s);
  fsFsClose(&fs);
 }
 fsExit();
}
void plz_system_storage(PlzSystemDevice*d,PlzSystemStatus*s){
 if(!d||!s)return;
 s->internal.known=false;s->sd.known=false;
 if(d->storage){s64 total=0,free=0;if(R_SUCCEEDED(nsGetStorageSize(NcmStorageId_BuiltInUser,&total,&free)))plz_status_storage(&s->internal,total,free);total=free=0;if(R_SUCCEEDED(nsGetStorageSize(NcmStorageId_SdCard,&total,&free)))plz_status_storage(&s->sd,total,free);}
 if(!s->sd.known)sd_storage(&s->sd);
}
void plz_system_close(PlzSystemDevice*d){if(!d)return;if(d->soc_open)tsSessionClose(&d->soc);if(d->pcb_open)tsSessionClose(&d->pcb);if(d->thermal_ts)tsExit();if(d->thermal_tc)tcExit();if(d->storage)nsExit();if(d->battery)psmExit();if(d->clock)timeExit();memset(d,0,sizeof*d);}
