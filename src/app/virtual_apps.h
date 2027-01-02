/* SPDX-License-Identifier: ISC
 * First-party virtual app identity namespace: never a filesystem path. */
#ifndef PLZ_VIRTUAL_APPS_H
#define PLZ_VIRTUAL_APPS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "library.h"
#define PLZ_VAPP_COUNT 15u
#define PLZ_VAPP_HOME_ALL ((1u << PLZ_VAPP_COUNT) - 1u)
typedef uint32_t PlzVirtualAppId;
enum {
 /* Legacy music tile ID migrates to the dedicated Spotify frontend. */
 PLZ_VAPP_SPOTIFY=0x504c0001u, PLZ_VAPP_MUSIC=PLZ_VAPP_SPOTIFY,
 PLZ_VAPP_HISTORY=0x504c0002u,
 PLZ_VAPP_FILES=0x504c0003u,
 PLZ_VAPP_THEMES=0x504c0004u,
 PLZ_VAPP_MONITOR=0x504c0005u,
 PLZ_VAPP_UPDATES=0x504c0006u,
 PLZ_VAPP_STORE=0x504c0007u,
 PLZ_VAPP_CONTROLLER=0x504c0008u,
 PLZ_VAPP_ADDONS=0x504c0009u,
 PLZ_VAPP_PC_CENTER=0x504c000au,
 PLZ_VAPP_STEAM_LIBRARY=0x504c000bu,
 PLZ_VAPP_DISCORD=0x504c000cu, PLZ_VAPP_MOONLIGHT=0x504c000du, PLZ_VAPP_TRANSFER=0x504c000eu, PLZ_VAPP_RUNTIME=0x504c000fu
};
typedef enum {
 PLZ_VAPP_ROUTE_PLAYER,PLZ_VAPP_ROUTE_HISTORY,PLZ_VAPP_ROUTE_FILE_BROWSER,
 PLZ_VAPP_ROUTE_THEME_ASSETS,PLZ_VAPP_ROUTE_DIAGNOSTICS,PLZ_VAPP_ROUTE_UPDATE_INFO,PLZ_VAPP_ROUTE_STORE_CATALOG,PLZ_VAPP_ROUTE_CONTROLLER,PLZ_VAPP_ROUTE_ADDONS,PLZ_VAPP_ROUTE_PC_CENTER,PLZ_VAPP_ROUTE_STEAM_LIBRARY,PLZ_VAPP_ROUTE_SPOTIFY,PLZ_VAPP_ROUTE_DISCORD,PLZ_VAPP_ROUTE_MOONLIGHT,PLZ_VAPP_ROUTE_TRANSFER,PLZ_VAPP_ROUTE_RUNTIME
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
/* Separate typed organization metadata, never a fake library entry/path.
 * Existing pin-only saves remain readable. Membership is exclusive of Home pin. */
typedef struct {unsigned home,favourites;uint32_t folder[PLZ_VAPP_COUNT];} PlzVirtualOrganization;
/* New installs and pre-catalog saves default to visible Home tiles. */
PlzVirtualOrganization plz_virtual_org_defaults(void);
PlzConfigResult plz_virtual_org_load(const char*,PlzVirtualOrganization*);
PlzConfigResult plz_virtual_org_save(const char*,const PlzVirtualOrganization*);
bool plz_virtual_org_favourite(const PlzVirtualOrganization*,PlzVirtualAppId);
uint32_t plz_virtual_org_folder(const PlzVirtualOrganization*,PlzVirtualAppId);
bool plz_virtual_org_toggle_favourite(PlzVirtualOrganization*,PlzVirtualAppId);
bool plz_virtual_org_pin(PlzVirtualOrganization*,PlzVirtualAppId,bool);
bool plz_virtual_org_move(PlzVirtualOrganization*,PlzVirtualAppId,const PlzLibrary*,uint32_t);
bool plz_virtual_org_folder_deleted(PlzVirtualOrganization*,uint32_t);
size_t plz_virtual_org_folder_count(const PlzVirtualOrganization*,uint32_t);
const PlzVirtualApp*plz_virtual_app_at(size_t index);
const PlzVirtualApp*plz_virtual_app_find(PlzVirtualAppId id);
bool plz_virtual_app_activate(PlzVirtualAppId id,bool recovery,PlzVirtualAppOpen open,void*context);
#endif
