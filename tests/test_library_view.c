#define _POSIX_C_SOURCE 200809L
#include "library_view.h"
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void automatic_folders(void){
 PlzLibrary*l=plz_library_new(32);assert(l);const char*first="title:0000000000000001",*second="title:0000000000000002",*third="title:0000000000000003",*fourth="title:0000000000000004",*fifth="title:0000000000000005",*sixth="title:0000000000000006";
 assert(plz_entry_discover_installed(l,1,"Older",PLZ_PLATFORM_SWITCH1)==PLZ_OK);
 assert(plz_entry_discover_installed(l,2,"Recent",PLZ_PLATFORM_SWITCH1)==PLZ_OK);
 assert(plz_entry_discover_installed(l,3,"Last requested",PLZ_PLATFORM_SWITCH1)==PLZ_OK);
 assert(plz_entry_discover_installed(l,4,"S2 game",PLZ_PLATFORM_SWITCH2)==PLZ_OK);
 assert(plz_entry_discover_installed(l,5,"Unknown",PLZ_PLATFORM_UNKNOWN)==PLZ_OK);
 assert(plz_entry_discover_installed(l,6,"Hidden game",PLZ_PLATFORM_SWITCH2)==PLZ_OK);assert(plz_entry_hidden(l,sixth,true)==PLZ_OK);
 assert(plz_entry_play_age(l,first,true,100)==PLZ_OK&&plz_entry_play_age(l,second,true,1)==PLZ_OK);
 assert(plz_entry_record_launch(l,third)==PLZ_OK&&plz_entry_record_launch(l,first)==PLZ_OK);
 assert(plz_entry_play_age(l,fourth,true,0)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/switch/a.nro","Alpha",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_discover(l,"sdmc:/switch/z.nro","Zulu",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_favourite(l,"sdmc:/switch/z.nro",true)==PLZ_OK);
 uint32_t f;assert(plz_folder_create(l,"My folder",0,&f)==PLZ_OK);
 PlzLibraryView v;plz_library_view_init(&v);assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDERS,0)&&v.count==3&&plz_folder_count(l)==1);
 const PlzFolder*auto1=plz_library_view_folder(&v,l,0);const PlzFolder*auto2=plz_library_view_folder(&v,l,1);
 assert(!strcmp(auto1->name,"Switch games")&&!strcmp(auto2->name,"Switch 2 games")&&plz_library_view_is_auto_folder(auto1->id)&&plz_library_view_is_auto_folder(auto2->id));
 assert(plz_folder_delete(l,auto1->id)==PLZ_NOT_FOUND&&plz_folder_rename(l,auto1->id,"No")==PLZ_NOT_FOUND&&plz_entry_folder(l,first,auto1->id)==PLZ_NOT_FOUND);
 assert(plz_library_view_open_folder(&v,l,auto1->id)&&v.generated_folder&&v.kind==PLZ_VIEW_SWITCH1&&v.sort==PLZ_SORT_RECENT&&v.count==3);
 assert(!strcmp(plz_library_view_entry(&v,l,0)->path,second)&&!strcmp(plz_library_view_entry(&v,l,1)->path,first)&&!strcmp(plz_library_view_entry(&v,l,2)->path,third));
 assert(plz_library_view_open_folder(&v,l,auto2->id)&&v.count==1&&!strcmp(plz_library_view_entry(&v,l,0)->path,fourth));
 assert(plz_library_view_select(&v,l,PLZ_VIEW_UNKNOWN_GAMES,0)&&v.count==1&&!strcmp(plz_library_view_entry(&v,l,0)->path,fifth)&&!v.generated_folder&&v.sort==PLZ_SORT_RECENT);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOMEBREW,0)&&v.sort==PLZ_SORT_FAVOURITES&&!strcmp(plz_library_view_entry(&v,l,0)->path,"sdmc:/switch/z.nro"));
 assert(plz_library_view_sort(&v,l,PLZ_SORT_NAME_ASC)&&plz_library_view_select(&v,l,PLZ_VIEW_ALL,0)&&plz_library_view_select(&v,l,PLZ_VIEW_HOMEBREW,0)&&v.sort==PLZ_SORT_NAME_ASC);
 char dir[]="/tmp/plz-autofolder-XXXXXX";assert(mkdtemp(dir));assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);plz_library_free(l);
 l=plz_library_new(32);assert(l&&plz_library_load(l,dir)==PLZ_CONFIG_OK&&plz_folder_count(l)==1&&!plz_entry_find(l,first)->play_age_known&&!plz_entry_find(l,second)->play_age_known);
 assert(plz_entry_find(l,first)->last_used!=0&&plz_entry_find(l,third)->last_used!=0);plz_library_free(l);
 char file[1024];snprintf(file,sizeof file,"%s/plz-library.v1",dir);assert(!unlink(file)&&!rmdir(dir));
}
static void cached_internal_components(void){
 PlzLibrary*l=plz_library_new(16);assert(l);const char*core="sdmc:/switch/RetroArch/cores/example.nro";
 assert(plz_entry_discover(l,core,"Old core",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/switch/Tool/cores/real.nro","Real",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_favourite(l,core,true)==PLZ_OK);
 PlzLibraryView v;plz_library_view_init(&v);assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&v.count==1);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FAVOURITES,0)&&v.count==0);
 assert(plz_entry_count(l)==2&&plz_entry_find(l,core)->favourite);
 plz_library_free(l);
}
int main(void){
 cached_internal_components();
 automatic_folders();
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
 assert(plz_library_view_select(&v,l,PLZ_VIEW_ALL,0));assert(plz_library_view_sort(&v,l,PLZ_SORT_DISCOVERY));
 assert(!strcmp(plz_library_view_entry(&v,l,0)->path,a));assert(plz_library_view_choose(&v,0));
 assert(plz_library_view_reorder(&v,l,-1)==PLZ_INVALID);
 assert(plz_library_view_reorder(&v,l,1)==PLZ_OK&&v.selected==1&&!strcmp(plz_library_view_entry(&v,l,0)->path,b));
 assert(plz_entry_record_launch(l,g)==PLZ_INVALID);
 assert(plz_entry_record_launch(l,b)==PLZ_OK&&plz_entry_record_launch(l,a)==PLZ_OK);
 assert(plz_library_view_sort(&v,l,PLZ_SORT_RECENT)&&!strcmp(plz_library_view_entry(&v,l,0)->path,a)&&v.selected==0);
 assert(plz_library_view_sort(&v,l,PLZ_SORT_CATEGORY)&&plz_library_view_entry(&v,l,2)->kind==PLZ_NUP_INVENTORY);
 uint32_t f2,f3;assert(plz_folder_create(l,"First",0,&f2)==PLZ_OK&&plz_folder_create(l,"Second",0,&f3)==PLZ_OK);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDERS,0)&&plz_library_view_sort(&v,l,PLZ_SORT_DISCOVERY));
 assert(plz_library_view_choose(&v,1)&&plz_library_view_reorder(&v,l,-1)==PLZ_OK&&v.selected==0&&plz_library_view_folder(&v,l,0)->id==f3);
 /* Legacy saved internal archives are retained but must not be visible in
    any view, including favourites, folders or Hidden. */
 const char*internal="sdmc:/kaiHEN/bin/hen/reload.nsp",*exefs="sdmc:/Games/EXEFS.NSP";
 assert(plz_entry_discover(l,internal,"Reload",PLZ_ARCHIVE_INVENTORY)==PLZ_OK);
 assert(plz_entry_favourite(l,internal,true)==PLZ_OK&&plz_entry_folder(l,internal,f2)==PLZ_OK);
 assert(plz_entry_discover(l,exefs,"ExeFS",PLZ_ARCHIVE_INVENTORY)==PLZ_OK&&plz_entry_hidden(l,exefs,true)==PLZ_OK);
 assert(plz_entry_count(l)==5&&plz_entry_find(l,internal)->favourite&&plz_entry_find(l,exefs)->hidden);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_ALL,0)&&v.count==3);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_GAMES,0)&&v.count==1);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FAVOURITES,0)&&v.count==1);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDER,f2)&&v.count==0);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HIDDEN,0)&&v.count==0);
 plz_library_free(l);puts("PASS unified library views, stable selection across sort, favourites, virtual membership, visibility, game inventory separate and paths unchanged");
}
