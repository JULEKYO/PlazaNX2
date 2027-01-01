/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LIBRARY_VIEW_H
#define PLZ_LIBRARY_VIEW_H
#include "session.h"
typedef enum { PLZ_VIEW_ALL,PLZ_VIEW_HOMEBREW,PLZ_VIEW_GAMES,PLZ_VIEW_FAVOURITES,PLZ_VIEW_HIDDEN,PLZ_VIEW_FOLDER,PLZ_VIEW_FOLDERS,PLZ_VIEW_SWITCH1,PLZ_VIEW_SWITCH2,PLZ_VIEW_UNKNOWN_GAMES,PLZ_VIEW_COUNT } PlzViewKind;
typedef enum { PLZ_SORT_DISCOVERY,PLZ_SORT_NAME_ASC,PLZ_SORT_NAME_DESC,PLZ_SORT_FAVOURITES } PlzSortMode;
typedef struct {PlzViewKind kind;PlzSortMode sort;uint32_t folder;size_t selected;size_t count;size_t index[PLZ_LIBRARY_MAX];} PlzLibraryView;
void plz_library_view_init(PlzLibraryView *view);
bool plz_library_view_rebuild(PlzLibraryView *view,const PlzLibrary *library);
bool plz_library_view_select(PlzLibraryView *view,const PlzLibrary *library,PlzViewKind kind,uint32_t folder);
bool plz_library_view_sort(PlzLibraryView *view,const PlzLibrary *library,PlzSortMode mode);
const PlzEntry *plz_library_view_entry(const PlzLibraryView *view,const PlzLibrary *library,size_t row);
const PlzFolder *plz_library_view_folder(const PlzLibraryView *view,const PlzLibrary *library,size_t row);
bool plz_library_view_choose(PlzLibraryView *view,size_t row);
PlzResult plz_library_view_toggle_favourite(PlzLibraryView *view,PlzLibrary *library);
PlzResult plz_library_view_toggle_hidden(PlzLibraryView *view,PlzLibrary *library);
PlzResult plz_library_view_move_to_folder(PlzLibraryView *view,PlzLibrary *library,uint32_t folder);
#endif
