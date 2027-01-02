/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SEARCH_VIEW_H
#define PLZ_SEARCH_VIEW_H
#include "library_view.h"
#include "menu_view.h"
#define PLZ_SEARCH_PAGE_ROWS 7u
typedef enum {PLZ_SEARCH_FOCUS_KEYBOARD,PLZ_SEARCH_FOCUS_RESULTS,PLZ_SEARCH_FOCUS_JUMP} PlzSearchFocus;
typedef enum {PLZ_SEARCH_STAY,PLZ_SEARCH_CANCELLED,PLZ_SEARCH_OPEN_SELECTED} PlzSearchAction;
typedef enum {PLZ_SEARCH_ACCEPT,PLZ_SEARCH_CANCEL,PLZ_SEARCH_BACKSPACE,PLZ_SEARCH_CLEAR,PLZ_SEARCH_FOCUS_NEXT,PLZ_SEARCH_FILTER_PREV,PLZ_SEARCH_FILTER_NEXT,PLZ_SEARCH_PAGE_PREV,PLZ_SEARCH_PAGE_NEXT} PlzSearchCommand;
typedef struct {bool active;PlzSearchFocus focus;size_t key,jump;char text[PLZ_SEARCH_QUERY_CAP];PlzSearchFilter filter;PlzLibraryView prior;} PlzSearchPanel;
bool plz_search_panel_open(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l);
void plz_search_panel_move(PlzSearchPanel*p,PlzLibraryView*v,int dx,int dy);
PlzSearchAction plz_search_panel_command(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l,PlzSearchCommand command);
/* A tap selects/types only. Launch/open remains an explicit accept. */
bool plz_search_panel_touch(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l,int x,int y);
/* Explicit pointer controls; selecting a result is never itself an open. */
typedef enum {PLZ_SEARCH_POINTER_NONE,PLZ_SEARCH_POINTER_OPEN,PLZ_SEARCH_POINTER_BACK,PLZ_SEARCH_POINTER_PREV,PLZ_SEARCH_POINTER_NEXT} PlzSearchPointerAction;
PlzSearchPointerAction plz_search_panel_pointer_action(const PlzSearchPanel*,const PlzLibraryView*,int x,int y);
void plz_search_panel_paint(const PlzSearchPanel*p,const PlzLibraryView*v,const PlzLibrary*l,const PlzPaint*paint,PlzStyle style,const PlzCustomColors*pal);
#endif
