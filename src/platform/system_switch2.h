/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SYSTEM_SWITCH2_H
#define PLZ_SYSTEM_SWITCH2_H
#include "system_status.h"
typedef struct {bool clock,battery,storage;uint64_t last_ns;bool polled;} PlzSystemDevice;
void plz_system_open(PlzSystemDevice*d);
void plz_system_tick(PlzSystemDevice*d,PlzSystemStatus*s);
void plz_system_storage(PlzSystemDevice*d,PlzSystemStatus*s);
void plz_system_close(PlzSystemDevice*d);
#endif
