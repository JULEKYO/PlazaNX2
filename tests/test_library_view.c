#include "library_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 PlzLibrary*l=plz_library_new(8);assert(l);
 const char*a="sdmc:/switch/z.nro",*b="sdmc:/switch/a.nro",*g="sdmc:/Games/game.nup";
 assert(plz_entry_discover(l,a,"Zed",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_discover(l,b,"Alpha",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_discover(l,g,"Game (inventory)",PLZ_NUP_INVENTORY)==PLZ_OK);
 uint32_t f;assert(plz_folder_create(l,"Retro",0,&f)==PLZ_OK);
 PlzLibraryView v;plz_library_view_init(&v);assert(plz_library_view_rebuild(&v,l)&&v.count==3);
 assert(!strcmp(plz_library_view_entry(&v,l,0)->path,b));
 assert(plz_library_view_choose(&v,2));assert(plz_library_view_toggle_favourite(&v,l)==PLZ_OK);
 assert(plz_library_view_sort(&v,l,PLZ_SORT_FAVOURITES));assert(v.selected==0&&!strcmp(plz_library_view_entry(&v,l,0)->path,a));
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FAVOURITES,0)&&v.count==1);
 assert(plz_library_view_move_to_folder(&v,l,f)==PLZ_OK);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDERS,0)&&v.count==1&&plz_library_view_folder(&v,l,0)->id==f);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDER,f)&&v.count==1);
 assert(plz_library_view_toggle_hidden(&v,l)==PLZ_OK&&v.count==0);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HIDDEN,0)&&v.count==1);
 assert(plz_library_view_toggle_hidden(&v,l)==PLZ_OK&&v.count==0);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_GAMES,0)&&v.count==1);
 assert(plz_library_view_entry(&v,l,0)->kind==PLZ_NUP_INVENTORY);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOMEBREW,0)&&v.count==2);
 assert(plz_folder_delete(l,f)==PLZ_OK&&!plz_library_view_select(&v,l,PLZ_VIEW_FOLDER,f));
 assert(!strcmp(plz_entry_find(l,a)->path,a)&&plz_entry_find(l,a)->folder==0&&plz_entry_find(l,a)->favourite);
 plz_library_free(l);puts("PASS unified library views, stable selection across sort, favourites, virtual membership, visibility, game inventory separate and paths unchanged");
}
