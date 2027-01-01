/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "home_placement.h"
#include "navigation_state.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int main(void){
 const char*id="rom:0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 char dir[]="/tmp/plz-rom-pins-XXXXXX";assert(mkdtemp(dir));
 PlzLibrary*l=plz_library_new(32);assert(l);
 assert(plz_rom_shortcut_identity(id)&&!plz_rom_shortcut_identity("rom:abc")&&!plz_rom_shortcut_identity(NULL));
 assert(plz_entry_discover(l,"sdmc:/roms/game.nes","Game",PLZ_ROM_SHORTCUT)==PLZ_INVALID);
 assert(plz_entry_discover(l,id,"ROM Test",PLZ_HOME_BREW)==PLZ_INVALID);
 assert(plz_entry_discover(l,"sdmc:/switch/a.nro","App",PLZ_HOME_BREW)==PLZ_OK);
 /* Legacy source-only snapshots retain original magic, not a gratuitous upgrade. */
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);
 char oldfile[128],magic[8];snprintf(oldfile,sizeof oldfile,"%s/plz-library.v1",dir);FILE*f=fopen(oldfile,"rb");assert(f&&fread(magic,1,8,f)==8&&!fclose(f)&&!memcmp(magic,"PLZLIB01",8));
 PlzLibrary*old=plz_library_new(32);assert(old&&plz_library_load(old,dir)==PLZ_CONFIG_OK&&plz_entry_count(old)==1&&plz_entry_find(old,"sdmc:/switch/a.nro")->kind==PLZ_HOME_BREW);
 plz_library_free(old);
 assert(plz_entry_discover(l,id,"ROM Test",PLZ_ROM_SHORTCUT)==PLZ_OK);
 assert(plz_entry_on_home(l,id,true)==PLZ_OK&&plz_entry_favourite(l,id,true)==PLZ_OK);
 assert(plz_entry_game_platform(l,id,PLZ_PLATFORM_SWITCH1)==PLZ_INVALID&&plz_entry_record_launch(l,id)==PLZ_INVALID);
 PlzLibraryView*v=calloc(1,sizeof *v);assert(v);plz_library_view_init(v);
 assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0)&&v->count==2);
 assert(!strcmp(plz_library_view_entry(v,l,0)->path,id));
 PlzHomePlacement*p=plz_home_placement_new();assert(p);
 assert(plz_home_placement_set_mode(p,PLZ_SWITCH_2,PLZ_HOME_MANUAL,v,l)==PLZ_OK);
 assert(plz_home_placement_move(p,PLZ_SWITCH_2,v,l,0,9)==PLZ_OK);
 size_t rows[PLZ_HOME_SLOT_MAX],n;bool changed;
 assert(plz_home_placement_build(p,PLZ_SWITCH_2,v,l,rows,&n,&changed)&&n==10&&rows[9]==0);
 uint32_t folder;assert(plz_folder_create(l,"Retro",0x334455,&folder)==PLZ_OK);
 const char*ids[]={id};assert(plz_entries_move_to_folder(l,ids,1,folder)==PLZ_OK);
 assert(plz_entry_find(l,id)->on_home&&plz_library_view_select(v,l,PLZ_VIEW_FOLDER,folder)&&v->count==1);
 PlzFolderSummary summary;assert(plz_folder_summary(l,folder,&summary)&&summary.visible_count==1);
 assert(plz_entry_on_home(l,id,false)==PLZ_OK&&plz_library_view_rebuild(v,l)&&v->count==0);
 assert(plz_folder_summary(l,folder,&summary)&&summary.visible_count==0);
 assert(plz_entry_find(l,id)->folder==folder&&plz_entry_find(l,id)->favourite);
 assert(plz_library_view_select(v,l,PLZ_VIEW_GAMES,0)&&v->count==0);
 assert(plz_library_view_select(v,l,PLZ_VIEW_UNKNOWN_GAMES,0)&&v->count==0);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK&&plz_home_placement_save(p,dir)==PLZ_CONFIG_OK);
 plz_library_free(l);l=plz_library_new(32);assert(plz_library_load(l,dir)==PLZ_CONFIG_OK);
 const PlzEntry*e=plz_entry_find(l,id);assert(e&&e->kind==PLZ_ROM_SHORTCUT&&!e->on_home&&e->folder==folder&&e->favourite&&!e->icon_available);
 assert(plz_entry_on_home(l,id,true)==PLZ_OK&&plz_entries_move_to_folder(l,ids,1,0)==PLZ_OK);
 assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0)&&v->count==3);
 plz_home_placement_free(p);p=plz_home_placement_new();assert(plz_home_placement_load(p,dir)==PLZ_CONFIG_OK);
 assert(plz_home_placement_build(p,PLZ_SWITCH_2,v,l,rows,&n,&changed)&&n>=10);
 assert(!strcmp(plz_library_view_entry(v,l,rows[9])->path,id));
 assert(plz_library_view_search(v,l,"ROM",PLZ_SEARCH_ALL)&&v->count==1);
 PlzNavigationState nav;assert(plz_navigation_capture(v,l,&nav)&&!strcmp(nav.identity,id)&&plz_navigation_valid(&nav));
 assert(plz_navigation_save(dir,&nav)==PLZ_NAV_OK);
 assert(plz_library_view_search(v,l,"ROM",PLZ_SEARCH_GAMES)&&v->count==0);
 assert(plz_folder_delete(l,folder)==PLZ_OK&&plz_entry_find(l,id)->on_home);
 assert(plz_entry_on_home(l,id,false)==PLZ_OK&&plz_library_view_select(v,l,PLZ_VIEW_HOME,0)&&v->count==1);
 plz_home_placement_free(p);plz_library_free(l);free(v);
 char path[128];const char*files[]={"plz-library.v1","home-placement.v1","navigation.v1"};
 for(unsigned i=0;i<3;i++){snprintf(path,sizeof path,"%s/%s",dir,files[i]);unlink(path);}
 snprintf(path,sizeof path,"%s/plz-library.v1.bak",dir);unlink(path);
 assert(!rmdir(dir));puts("ROM pins: stable identity, versioned codec, folder/hidden isolation, navigation, manual dormant slot PASS");
}
