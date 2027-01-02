/* SPDX-License-Identifier: ISC
 * First-party virtual app identity namespace: never a filesystem path. */
#ifndef PLZ_VIRTUAL_APPS_H
#define PLZ_VIRTUAL_APPS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "library.h"
#define PLZ_VAPP_COUNT 6u
#define PLZ_VAPP_HOME_ALL 63u
typedef uint32_t PlzVirtualAppId;
enum {
 PLZ_VAPP_MUSIC=0x504c0001u,
 PLZ_VAPP_HISTORY=0x504c0002u,
 PLZ_VAPP_FILES=0x504c0003u,
 PLZ_VAPP_THEMES=0x504c0004u,
 PLZ_VAPP_MONITOR=0x504c0005u,
 PLZ_VAPP_UPDATES=0x504c0006u,
 PLZ_VAPP_STORE=0x504c0007u
};
typedef enum {
 PLZ_VAPP_ROUTE_PLAYER,PLZ_VAPP_ROUTE_HISTORY,PLZ_VAPP_ROUTE_FILE_BROWSER,
 PLZ_VAPP_ROUTE_THEME_ASSETS,PLZ_VAPP_ROUTE_DIAGNOSTICS,PLZ_VAPP_ROUTE_UPDATE_INFO,PLZ_VAPP_ROUTE_STORE_CATALOG
} PlzVirtualAppRoute;
typedef struct {PlzVirtualAppId id;const char*key,*title,*summary;PlzVirtualAppRoute route;} PlzVirtualApp;
/* Immutable registry, allocation-free. The route callback is only invoked on
 * explicit activation. Its result is authoritative; a registered item is not
 * evidence of hardware or service availability. */
typedef bool (*PlzVirtualAppOpen)(void*context,PlzVirtualAppRoute route);
size_t plz_virtual_app_count(void);
unsigned plz_virtual_app_home_bit(PlzVirtualAppId id);
PlzConfigResult plz_virtual_home_load(const char*directory,unsigned*mask);
PlzConfigResult plz_virtual_home_save(const char*directory,unsigned mask);
const PlzVirtualApp*plz_virtual_app_at(size_t index);
const PlzVirtualApp*plz_virtual_app_find(PlzVirtualAppId id);
bool plz_virtual_app_activate(PlzVirtualAppId id,bool recovery,PlzVirtualAppOpen open,void*context);
#endif
