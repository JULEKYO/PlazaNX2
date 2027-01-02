/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NAVIGATION_STATE_H
#define PLZ_NAVIGATION_STATE_H
#include "library_view.h"
typedef struct {
 PlzViewKind kind;
 PlzSortMode sort,restore_sort;
 uint32_t folder,selected_folder,selected_virtual,fallback;
 bool generated_folder,home_origin;
 PlzSearchFilter filter;
 char identity[PLZ_PATH_CAP],query[PLZ_SEARCH_QUERY_CAP];
} PlzNavigationState;
typedef enum {PLZ_NAV_OK,PLZ_NAV_MISSING,PLZ_NAV_INVALID,PLZ_NAV_IO} PlzNavigationResult;
typedef enum {PLZ_NAV_EXACT,PLZ_NAV_ROW_FALLBACK,PLZ_NAV_HOME_FALLBACK} PlzNavigationRestore;
bool plz_navigation_capture(const PlzLibraryView*view,const PlzLibrary*library,PlzNavigationState*out);
bool plz_navigation_valid(const PlzNavigationState*state);
PlzNavigationRestore plz_navigation_restore(const PlzNavigationState*state,const PlzLibrary*library,PlzLibraryView*view);
PlzNavigationRestore plz_navigation_restore_virtual(const PlzNavigationState*,const PlzLibrary*,PlzLibraryView*,bool enabled,unsigned home_mask);
PlzNavigationRestore plz_navigation_restore_organization(const PlzNavigationState*,const PlzLibrary*,PlzLibraryView*,bool enabled,const PlzVirtualOrganization*);
PlzNavigationResult plz_navigation_load(const char*directory,PlzNavigationState*out);
PlzNavigationResult plz_navigation_save(const char*directory,const PlzNavigationState*state);
#endif
