/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ORGANIZATION_VIEW_H
#define PLZ_ORGANIZATION_VIEW_H
#include "organization.h"
#include "menu_view.h"
#include "icon_override.h"
void plz_org_paint_artwork(const PlzOrganization*,const PlzLibrary*,const PlzPaint*,PlzStyle,const PlzCustomColors*,const PlzArtworkReport*,const char*cache_status,bool reload);
bool plz_org_artwork_reload_touch(int x,int y);
typedef enum {PLZ_ORG_PTR_NONE,PLZ_ORG_PTR_ACCEPT,PLZ_ORG_PTR_BACK,PLZ_ORG_PTR_BACKSPACE,PLZ_ORG_PTR_SAVE} PlzOrgPointerAction;
PlzOrgPointerAction plz_org_pointer(PlzOrganization*,const PlzLibrary*,int x,int y);
void plz_org_paint(const PlzOrganization*o,const PlzLibrary*l,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal);
/* Local, read-only failure report; no backend operation. */
void plz_org_inventory_notice_paint(const PlzPaint*,PlzStyle,const PlzCustomColors*,const char*reason);
bool plz_org_inventory_dismiss_touch(int x,int y);
#endif
