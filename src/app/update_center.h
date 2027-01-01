/* SPDX-License-Identifier: ISC */
#ifndef PLZ_UPDATE_CENTER_H
#define PLZ_UPDATE_CENTER_H
#include <stdbool.h>
#include <stddef.h>
typedef enum { PLZ_UPDATE_PLAZA, PLZ_UPDATE_BRERUN, PLZ_UPDATE_KAIHEN, PLZ_UPDATE_COUNT } PlzUpdateComponent;
typedef enum { PLZ_UPDATE_UNCHECKED, PLZ_UPDATE_CHECKING, PLZ_UPDATE_CURRENT, PLZ_UPDATE_AVAILABLE, PLZ_UPDATE_UNKNOWN_INSTALLED, PLZ_UPDATE_UNCOMPARABLE, PLZ_UPDATE_ERROR } PlzUpdateStatus;
typedef struct { char installed[48],latest[48];PlzUpdateStatus status; } PlzUpdateRecord;
typedef struct { PlzUpdateRecord row[PLZ_UPDATE_COUNT];size_t selected; } PlzUpdateCenter;
void plz_update_init(PlzUpdateCenter *c);
const char *plz_update_name(PlzUpdateComponent i);
const char *plz_update_url(PlzUpdateComponent i);
const char *plz_update_api(PlzUpdateComponent i);
/* Existing ordinary official app; this only requests standard NRO handoff. */
const char *plz_update_handoff_path(PlzUpdateComponent i);
const char *plz_update_status(PlzUpdateStatus s);
/* Installed version must come from local evidence. Release tag must originate
 * from the fixed official API provider. No network, writes or install here. */
bool plz_update_installed(PlzUpdateCenter*c,PlzUpdateComponent i,const char*version);
bool plz_update_release(PlzUpdateCenter*c,PlzUpdateComponent i,const char*tag);
void plz_update_error(PlzUpdateCenter*c,PlzUpdateComponent i);
void plz_update_move(PlzUpdateCenter*c,int direction);
#endif
