/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LIBRARY_VIEW_H
#define PLZ_LIBRARY_VIEW_H
#include "session.h"
#include "virtual_apps.h"
typedef enum { PLZ_VIEW_ALL,PLZ_VIEW_HOMEBREW,PLZ_VIEW_GAMES,PLZ_VIEW_FAVOURITES,PLZ_VIEW_HIDDEN,PLZ_VIEW_FOLDER,PLZ_VIEW_FOLDERS,PLZ_VIEW_SWITCH1,PLZ_VIEW_SWITCH2,PLZ_VIEW_UNKNOWN_GAMES,PLZ_VIEW_HOME,PLZ_VIEW_SEARCH,PLZ_VIEW_COUNT } PlzViewKind;
#define PLZ_SEARCH_QUERY_CAP PLZ_NAME_CAP
typedef enum {PLZ_SEARCH_ALL,PLZ_SEARCH_HOMEBREW,PLZ_SEARCH_GAMES,PLZ_SEARCH_FAVOURITES,PLZ_SEARCH_RECENT,PLZ_SEARCH_ADDED,PLZ_SEARCH_FOLDERS,PLZ_SEARCH_HIDDEN,PLZ_SEARCH_FILTER_COUNT} PlzSearchFilter;
#define PLZ_VIEW_MAX (PLZ_LIBRARY_MAX+PLZ_FOLDER_MAX+4u+PLZ_VAPP_COUNT)
typedef struct {PlzViewKind kind;PlzSortMode sort;uint32_t folder;size_t selected;size_t count;size_t index[PLZ_VIEW_MAX];bool generated_folder,scoped_sort,homebrew_sort_known,home_origin,home_emulators,virtual_enabled;unsigned virtual_home,virtual_favourites;uint32_t virtual_folders[PLZ_VAPP_COUNT];PlzSortMode restore_sort,homebrew_sort;char query[PLZ_SEARCH_QUERY_CAP];PlzSearchFilter search_filter;size_t search_total,search_apps,search_folders;} PlzLibraryView;
void plz_library_view_init(PlzLibraryView *view);
bool plz_library_view_rebuild(PlzLibraryView *view,const PlzLibrary *library);
bool plz_library_view_select(PlzLibraryView *view,const PlzLibrary *library,PlzViewKind kind,uint32_t folder);
bool plz_library_view_is_auto_folder(uint32_t id);
bool plz_library_view_is_emulator_folder(const PlzFolder*);
bool plz_library_view_open_folder(PlzLibraryView *view,const PlzLibrary *library,uint32_t id);
bool plz_library_view_sort(PlzLibraryView *view,const PlzLibrary *library,PlzSortMode mode);
const PlzEntry *plz_library_view_entry(const PlzLibraryView *view,const PlzLibrary *library,size_t row);
const PlzVirtualApp *plz_library_view_virtual(const PlzLibraryView*,size_t row);
void plz_library_view_virtual_org(PlzLibraryView*,const PlzVirtualOrganization*);
PlzVirtualOrganization plz_library_view_virtual_state(const PlzLibraryView*);
bool plz_library_view_virtual_favourite(const PlzLibraryView*,PlzVirtualAppId);
uint32_t plz_library_view_virtual_folder_id(const PlzLibraryView*,PlzVirtualAppId);
bool plz_library_view_virtual_on_home(const PlzLibraryView*,const PlzLibrary*,PlzVirtualAppId);
PlzResult plz_library_view_virtual_action(PlzLibraryView*,const PlzLibrary*,PlzVirtualAppId,unsigned action,uint32_t folder);
enum { PLZ_VIRTUAL_PIN,PLZ_VIRTUAL_UNPIN,PLZ_VIRTUAL_FAVOURITE,PLZ_VIRTUAL_MOVE };
const PlzFolder *plz_library_view_folder(const PlzLibraryView *view,const PlzLibrary *library,size_t row);
bool plz_library_view_search(PlzLibraryView*v,const PlzLibrary*l,const char*query,PlzSearchFilter filter);
bool plz_library_view_jump(PlzLibraryView*v,const PlzLibrary*l,char letter);
const char*plz_search_filter_name(PlzSearchFilter filter);
bool plz_search_matches(const char*name,const char*query);
bool plz_library_view_choose(PlzLibraryView *view,size_t row);
PlzResult plz_library_view_reorder(PlzLibraryView*v,PlzLibrary*l,int direction);
PlzResult plz_library_view_toggle_favourite(PlzLibraryView *view,PlzLibrary *library);
PlzResult plz_library_view_toggle_hidden(PlzLibraryView *view,PlzLibrary *library);
PlzResult plz_library_view_move_to_folder(PlzLibraryView *view,PlzLibrary *library,uint32_t folder);
#endif
