/* SPDX-License-Identifier: ISC */
#include "system_status.h"
#include <stdio.h>
#include <inttypes.h>
bool plz_status_clock(PlzSystemStatus*s,unsigned y,unsigned m,unsigned d,unsigned h,unsigned min){
 if(!s)return false;
 s->clock.known=false;
 if(y<1970||y>9999||m<1||m>12||d<1||h>23||min>59)return false;
 unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 if((y%4==0&&y%100!=0)||y%400==0)days[1]=29;
 if(d>days[m-1])return false;
 s->clock=(PlzClock){true,y,m,d,h,min};return true;
}
bool plz_status_battery(PlzSystemStatus*s,unsigned pct,bool ck,bool ch){
 if(!s)return false;
 s->battery.known=false;s->battery.charge_known=false;
 if(pct>100)return false;
 s->battery=(PlzBattery){true,pct,ck,ck&&ch};return true;
}
bool plz_status_storage(PlzStorage*s,int64_t total,int64_t free){
 if(!s)return false;
 s->known=false;
 if(total<=0||free<0||free>total)return false;
 *s=(PlzStorage){true,(uint64_t)total,(uint64_t)free};return true;
}
bool plz_status_temperature(PlzSystemStatus*s,PlzTemperatureSensor sensor,int32_t milli){
 if(!s||(unsigned)sensor>=PLZ_TEMP_COUNT)return false;
 PlzTemperature*t=&s->temperature[sensor];t->known=false;
 static const int32_t minimum[]={-30000,-30000,-30000,-20000},maximum[]={130000,110000,100000,85000};
 if(milli<minimum[sensor]||milli>maximum[sensor])return false;
 *t=(PlzTemperature){true,milli};return true;
}
const char*plz_status_temperature_label(PlzTemperatureSensor sensor){static const char*names[]={"SoC sensor","PCB sensor","Skin","Battery"};return(unsigned)sensor<PLZ_TEMP_COUNT?names[sensor]:"Temperature";}
void plz_status_temperature_text(const PlzTemperature*t,char*out,size_t cap){
 if(!out||!cap)return;
 if(!t||!t->known){snprintf(out,cap,"N/A");return;}
 int64_t value=t->milli_celsius;uint64_t tenth=(uint64_t)(value<0?-value:value);tenth=(tenth+50u)/100u;
 snprintf(out,cap,"%s%" PRIu64 ".%" PRIu64 " C",value<0&&tenth?"-":"",tenth/10,tenth%10);
}
void plz_status_time(const PlzSystemStatus*s,char*out,size_t cap){if(!out||!cap)return;if(!s||!s->clock.known)snprintf(out,cap,"--:--");else snprintf(out,cap,"%02u:%02u",s->clock.hour,s->clock.minute);}
void plz_status_date(const PlzSystemStatus*s,char*out,size_t cap){if(!out||!cap)return;if(!s||!s->clock.known)snprintf(out,cap,"DATE N/A");else snprintf(out,cap,"%04u-%02u-%02u",s->clock.year,s->clock.month,s->clock.day);}
void plz_status_battery_text(const PlzSystemStatus*s,char*out,size_t cap){if(!out||!cap)return;if(!s||!s->battery.known)snprintf(out,cap,"BATTERY N/A");else snprintf(out,cap,"%u%%%s",s->battery.percent,s->battery.charge_known?(s->battery.charging?" CHARGING":""):" (charge unknown)");}
static void gib(uint64_t n,char*out,size_t cap){const uint64_t unit=UINT64_C(1073741824);uint64_t tenth=(n%unit)*10/unit;snprintf(out,cap,"%" PRIu64 ".%" PRIu64 " GiB",n/unit,tenth);}
void plz_status_space(const PlzStorage*s,char*out,size_t cap){if(!out||!cap)return;if(!s||!s->known){snprintf(out,cap,"Unavailable");return;}char a[40],b[40];gib(s->free,a,sizeof a);gib(s->total,b,sizeof b);snprintf(out,cap,"%s free / %s total",a,b);}
