/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SYSTEM_STATUS_H
#define PLZ_SYSTEM_STATUS_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef struct {bool known;unsigned year,month,day,hour,minute;} PlzClock;
typedef struct {bool known;unsigned percent;bool charge_known,charging;} PlzBattery;
typedef struct {bool known;uint64_t total,free;} PlzStorage;
typedef enum {PLZ_TEMP_SOC,PLZ_TEMP_PCB,PLZ_TEMP_SKIN,PLZ_TEMP_BATTERY,PLZ_TEMP_COUNT} PlzTemperatureSensor;
typedef struct {bool known;int32_t milli_celsius;} PlzTemperature;
typedef struct {PlzClock clock;PlzBattery battery;PlzStorage internal,sd;PlzTemperature temperature[PLZ_TEMP_COUNT];} PlzSystemStatus;
bool plz_status_clock(PlzSystemStatus*s,unsigned year,unsigned month,unsigned day,unsigned hour,unsigned minute);
bool plz_status_battery(PlzSystemStatus*s,unsigned percent,bool charge_known,bool charging);
bool plz_status_storage(PlzStorage*s,int64_t total,int64_t free);
/* Real sample in milli-C. Reject invalid or implausible input; no estimates. */
bool plz_status_temperature(PlzSystemStatus*s,PlzTemperatureSensor sensor,int32_t milli_celsius);
const char*plz_status_temperature_label(PlzTemperatureSensor sensor);
void plz_status_temperature_text(const PlzTemperature*t,char*out,size_t cap);
void plz_status_time(const PlzSystemStatus*s,char*out,size_t cap);
void plz_status_date(const PlzSystemStatus*s,char*out,size_t cap);
void plz_status_battery_text(const PlzSystemStatus*s,char*out,size_t cap);
void plz_status_space(const PlzStorage*s,char*out,size_t cap);
#endif
