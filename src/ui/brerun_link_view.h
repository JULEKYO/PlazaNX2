/* SPDX-License-Identifier: ISC */
#ifndef PLZ_BRERUN_LINK_VIEW_H
#define PLZ_BRERUN_LINK_VIEW_H
#include "brerun_association.h"
#include "menu_view.h"
#define PLZ_BR_PICK_PAGE 6u
typedef enum {PLZ_BR_VIEW_CLOSED,PLZ_BR_VIEW_PICK,PLZ_BR_VIEW_CONFIRM,PLZ_BR_VIEW_REMOVE} PlzBreRunLinkStage;
typedef enum {PLZ_BR_VIEW_STAY,PLZ_BR_VIEW_DONE,PLZ_BR_VIEW_CHANGED} PlzBreRunLinkOutcome;
typedef struct {PlzBreRunLinkStage stage;size_t selected;char inventory[PLZ_PATH_CAP],title[PLZ_NAME_CAP],raw_name[PLZ_NAME_CAP],publisher[PLZ_NAME_CAP],version[24];PlzEntryKind kind;PlzGamePlatform platform;PlzBreRunShortcut shortcut;PlzBreRunResult result;bool error;} PlzBreRunLinkView;
bool plz_brerun_link_view_open(PlzBreRunLinkView*v,PlzSession*s,const PlzBreRunAssociations*a,const char*inventory,bool remove);
void plz_brerun_link_view_move(PlzBreRunLinkView*v,PlzSession*s,int direction,bool page);
PlzBreRunLinkOutcome plz_brerun_link_view_accept(PlzBreRunLinkView*v,PlzSession*s,PlzBreRunAssociations*a);
PlzBreRunLinkOutcome plz_brerun_link_view_cancel(PlzBreRunLinkView*v);
PlzBreRunLinkOutcome plz_brerun_link_view_touch(PlzBreRunLinkView*v,PlzSession*s,PlzBreRunAssociations*a,int x,int y);
void plz_brerun_link_view_paint(const PlzBreRunLinkView*v,PlzSession*s,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal);
#endif
