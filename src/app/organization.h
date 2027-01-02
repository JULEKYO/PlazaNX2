/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ORGANIZATION_H
#define PLZ_ORGANIZATION_H
#include "library_view.h"
typedef enum {PLZ_ORG_CLOSED,PLZ_ORG_ACTIONS,PLZ_ORG_NAME,PLZ_ORG_FOLDER_PICK,PLZ_ORG_CONFIRM,PLZ_ORG_COLOR,PLZ_ORG_INFO,PLZ_ORG_ICONS,PLZ_ORG_FOLDER_STYLE_PICK} PlzOrgStage;
typedef enum {PLZ_ORG_CREATE,PLZ_ORG_RENAME_FOLDER,PLZ_ORG_DELETE_FOLDER,PLZ_ORG_MOVE,PLZ_ORG_REMOVE,PLZ_ORG_HIDE,PLZ_ORG_FAVOURITE,PLZ_ORG_SORT_ASC,PLZ_ORG_SORT_DESC,PLZ_ORG_SORT_FAV,PLZ_ORG_SORT_DISCOVERY,PLZ_ORG_ALIAS,PLZ_ORG_CLEAR_ALIAS,PLZ_ORG_FOLDER_COLOR,PLZ_ORG_SORT_CATEGORY,PLZ_ORG_SORT_RECENT,PLZ_ORG_EARLIER,PLZ_ORG_LATER,PLZ_ORG_SHOW_INFO,PLZ_ORG_IMPORT_STARS,PLZ_ORG_FOLDER_ICON,PLZ_ORG_FOLDER_STYLE,PLZ_ORG_PIN_HOME,PLZ_ORG_UNPIN_HOME,PLZ_ORG_HIDE_FOLDER,PLZ_ORG_UNHIDE_FOLDER,PLZ_ORG_FOLDER_EARLIER,PLZ_ORG_FOLDER_LATER,PLZ_ORG_MULTI_SELECT,PLZ_ORG_RELOAD_ARTWORK,PLZ_ORG_PLACEMENT,PLZ_ORG_LINK_BRERUN,PLZ_ORG_UNLINK_BRERUN} PlzOrgAction;
typedef struct {PlzOrgStage stage;PlzOrgAction actions[33],pending;size_t count,selected;uint32_t folder;PlzVirtualAppId virtual_id;char identity[PLZ_PATH_CAP],name[PLZ_NAME_CAP];PlzResult result;} PlzOrganization;
typedef enum {PLZ_ORG_CANCEL,PLZ_ORG_STAY,PLZ_ORG_CHANGED,PLZ_ORG_VIEW_CHANGED,PLZ_ORG_IMPORT_REQUESTED,PLZ_ORG_MULTI_REQUESTED,PLZ_ORG_RELOAD_ARTWORK_REQUESTED,PLZ_ORG_PLACEMENT_REQUESTED,PLZ_ORG_BRERUN_LINK_REQUESTED,PLZ_ORG_BRERUN_UNLINK_REQUESTED,PLZ_ORG_VIRTUAL_CHANGED} PlzOrgOutcome;
void plz_org_brerun_remove_option(PlzOrganization*o,bool linked);
void plz_org_open(PlzOrganization*o,const PlzLibraryView*v,const PlzLibrary*l);
const char *plz_org_action_name(PlzOrgAction a);
const char *plz_org_folder_symbol(unsigned i);
const char *plz_org_folder_icon_name(unsigned i);
size_t plz_org_color_count(void);
uint32_t plz_org_color(size_t i);
const char *plz_org_color_name(size_t i);
const char *plz_org_key(size_t i);
size_t plz_org_key_count(void);
void plz_org_move(PlzOrganization*o,const PlzLibrary*l,int dx,int dy);
void plz_org_backspace(PlzOrganization*o);
PlzOrgOutcome plz_org_accept(PlzOrganization*o,PlzLibraryView*v,PlzLibrary*l);
PlzOrgOutcome plz_org_finish_name(PlzOrganization*o,PlzLibraryView*v,PlzLibrary*l);
PlzOrgOutcome plz_org_cancel(PlzOrganization*o);
#endif
