/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SYSTEM_SWITCH2_H
#define PLZ_SYSTEM_SWITCH2_H
#include "system_status.h"
#include <switch.h>
typedef struct {bool clock,battery,storage;uint64_t last_ns;bool polled;
 bool thermal_ts,thermal_tc,soc_open,pcb_open,thermal_polled,thermal_attempted;
 TsSession soc,pcb;uint64_t thermal_ns,thermal_retry_ns;unsigned soc_fail,pcb_fail,skin_fail;
} PlzSystemDevice;
void plz_system_open(PlzSystemDevice*d);
void plz_system_tick(PlzSystemDevice*d,PlzSystemStatus*s);
/* Lazy read-only thermal polling, at most once per 3 s. */
void plz_system_temperature_tick(PlzSystemDevice*d,PlzSystemStatus*s);
void plz_system_storage(PlzSystemDevice*d,PlzSystemStatus*s);
void plz_system_close(PlzSystemDevice*d);
#endif
