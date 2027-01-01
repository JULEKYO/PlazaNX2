/* SPDX-License-Identifier: ISC */
#include "system_switch2.h"
#include <switch.h>
#include <string.h>
void plz_system_open(PlzSystemDevice*d){if(!d)return;memset(d,0,sizeof*d);d->clock=R_SUCCEEDED(timeInitialize());d->battery=R_SUCCEEDED(psmInitialize());d->storage=R_SUCCEEDED(nsInitialize());}
void plz_system_tick(PlzSystemDevice*d,PlzSystemStatus*s){
 if(!d||!s)return;
 uint64_t now=armTicksToNs(armGetSystemTick());if(d->polled&&now>=d->last_ns&&now-d->last_ns<UINT64_C(1000000000))return;d->polled=true;d->last_ns=now;
 s->clock.known=false;s->battery.known=false;s->battery.charge_known=false;
 if(d->clock){u64 stamp=0;TimeCalendarTime cal={0};TimeCalendarAdditionalInfo more={0};if(R_SUCCEEDED(timeGetCurrentTime(TimeType_UserSystemClock,&stamp))&&R_SUCCEEDED(timeToCalendarTimeWithMyRule(stamp,&cal,&more)))plz_status_clock(s,cal.year,cal.month,cal.day,cal.hour,cal.minute);}
 if(d->battery){u32 pct=0;PsmBatteryChargeInfoFields info={0};if(R_SUCCEEDED(psmGetBatteryChargePercentage(&pct))){bool known=R_SUCCEEDED(psmGetBatteryChargeInfoFields(&info));plz_status_battery(s,pct,known,known&&info.battery_charging);}}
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
void plz_system_close(PlzSystemDevice*d){if(!d)return;if(d->storage)nsExit();if(d->battery)psmExit();if(d->clock)timeExit();memset(d,0,sizeof*d);}
