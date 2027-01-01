/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SYSTEM_STATUS_H
#define PLZ_SYSTEM_STATUS_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef struct {bool known;unsigned year,month,day,hour,minute;} PlzClock;
typedef struct {bool known;unsigned percent;bool charge_known,charging;} PlzBattery;
typedef struct {bool known;uint64_t total,free;} PlzStorage;
typedef struct {PlzClock clock;PlzBattery battery;PlzStorage internal,sd;} PlzSystemStatus;
bool plz_status_clock(PlzSystemStatus*s,unsigned year,unsigned month,unsigned day,unsigned hour,unsigned minute);
bool plz_status_battery(PlzSystemStatus*s,unsigned percent,bool charge_known,bool charging);
bool plz_status_storage(PlzStorage*s,int64_t total,int64_t free);
void plz_status_time(const PlzSystemStatus*s,char*out,size_t cap);
void plz_status_date(const PlzSystemStatus*s,char*out,size_t cap);
void plz_status_battery_text(const PlzSystemStatus*s,char*out,size_t cap);
void plz_status_space(const PlzStorage*s,char*out,size_t cap);
#endif
