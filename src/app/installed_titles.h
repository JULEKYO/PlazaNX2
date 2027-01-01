/* SPDX-License-Identifier: ISC */
#ifndef PLZ_INSTALLED_TITLES_H
#define PLZ_INSTALLED_TITLES_H
#include "library.h"
#define PLZ_INSTALLED_LIMIT 512
#define PLZ_INSTALLED_PAGE 16
typedef struct {char name[PLZ_NAME_CAP];char publisher[PLZ_NAME_CAP];char version[24];PlzGamePlatform platform;bool icon_available,play_age_known;uint32_t play_age_minutes;} PlzInstalledMetadata;
typedef struct {bool(*list)(void*,size_t,uint64_t*,size_t,size_t*);bool(*metadata)(void*,uint64_t,PlzInstalledMetadata*);bool(*launch)(void*,uint64_t);void*ctx;} PlzInstalledProvider;
typedef enum {PLZ_INSTALLED_ACTIVE,PLZ_INSTALLED_DONE,PLZ_INSTALLED_UNAVAILABLE,PLZ_INSTALLED_LIMIT_REACHED} PlzInstalledState;
typedef struct {PlzInstalledProvider provider;uint64_t ids[PLZ_INSTALLED_LIMIT],page[PLZ_INSTALLED_PAGE];size_t count,offset,page_count,page_index,revision;PlzInstalledState state;} PlzInstalledCatalog;
typedef enum {PLZ_SYSTEM_LAUNCH_REQUESTED,PLZ_SYSTEM_LAUNCH_NOT_FRESH,PLZ_SYSTEM_LAUNCH_UNAVAILABLE,PLZ_SYSTEM_LAUNCH_REJECTED} PlzSystemLaunchResult;
void plz_installed_init(PlzInstalledCatalog*c,const PlzInstalledProvider*p);
void plz_installed_tick(PlzInstalledCatalog*c,PlzLibrary*l);
bool plz_installed_id(const char*identity,uint64_t*out);
bool plz_installed_fresh(const PlzInstalledCatalog*c,const char*identity);
PlzSystemLaunchResult plz_installed_launch(PlzInstalledCatalog*c,const PlzLibrary*l,const char*identity);
/* Copy bounded display metadata from system-provided fixed fields. */
void plz_installed_display_text(char*out,size_t cap,const char*in,size_t input_cap);
#endif
