/* SPDX-License-Identifier: ISC */
#include "search_view.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raster.h"
static const char*const hb="sdmc:/switch/a.nro",*alias="sdmc:/switch/b.nro",*hidden="sdmc:/switch/secret.nro",*game="title:0000000000001234",*old="title:0000000000001235",*unknown="sdmc:/Games/example.nup";
static void add(PlzLibrary*l,const char*path,const char*name,PlzEntryKind kind){assert(plz_entry_discover(l,path,name,kind)==PLZ_OK);}
static void result(const PlzLibraryView*v,const PlzLibrary*l,const char*path){const PlzEntry*e=plz_library_view_entry(v,l,v->selected);assert(e&&!strcmp(e->path,path));}
static void paint(const PlzSearchPanel*s,const PlzLibraryView*v,const PlzLibrary*l){
 size_t n=1280*720*4;unsigned char*pix=malloc(n+16);assert(pix);memset(pix,0xa5,n+16);PlzRaster r;assert(plz_raster_init(&r,pix,1280*4,1280,720));PlzPaint p=plz_raster_paint(&r);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){plz_search_panel_paint(s,v,l,&p,(PlzStyle)st,NULL);for(size_t i=n;i<n+16;i++)assert(pix[i]==0xa5);}
 free(pix);
}
int main(void){
 assert(plz_search_matches("Łódź narzędzie","LODZ")&&plz_search_matches("Żółć","zolc")&&plz_search_matches("Árkáda","ARKA")&&plz_search_matches("Something","thing")&&!plz_search_matches("Something","missing"));
 PlzLibrary*l=plz_library_new(32);assert(l);add(l,hb,"Łódź tool",PLZ_HOME_BREW);add(l,alias,"Original utility",PLZ_HOME_BREW);assert(plz_entry_alias(l,alias,"Żółć emulator")==PLZ_OK);
 add(l,hidden,"Secret app",PLZ_HOME_BREW);assert(plz_entry_hidden(l,hidden,true)==PLZ_OK);
 assert(plz_entry_discover_installed(l,0x1234,"Zelda Game",PLZ_PLATFORM_SWITCH2)==PLZ_OK&&plz_entry_play_age(l,game,true,2)==PLZ_OK);
 assert(plz_entry_discover_installed(l,0x1235,"Alpha Game",PLZ_PLATFORM_SWITCH1)==PLZ_OK&&plz_entry_play_age(l,old,true,200)==PLZ_OK);
 assert(plz_entry_record_launch(l,hb)==PLZ_OK);assert(plz_entry_favourite(l,alias,true)==PLZ_OK);
 add(l,unknown,"Unverified game",PLZ_NUP_INVENTORY);add(l,"sdmc:/kaihen/bin/reload.nsp","Reload tool",PLZ_ARCHIVE_INVENTORY);
 uint32_t f;assert(plz_folder_create(l,"Żółć folder",0,&f)==PLZ_OK&&plz_entry_folder(l,alias,f)==PLZ_OK);
 PlzLibraryView*v=calloc(1,sizeof*v);PlzSearchPanel*p=calloc(1,sizeof*p);assert(v&&p);plz_library_view_init(v);
 assert(plz_library_view_search(v,l,"zolc",PLZ_SEARCH_ALL)&&v->count==2&&v->search_apps==1&&v->search_folders==1);
 assert(plz_library_view_search(v,l,"original",PLZ_SEARCH_ALL)&&v->count==1);result(v,l,alias);
 assert(plz_library_view_search(v,l,"LOD",PLZ_SEARCH_HOMEBREW)&&v->count==1);result(v,l,hb);
 assert(plz_library_view_search(v,l,"Secret",PLZ_SEARCH_ALL)&&v->count==0);
 assert(plz_library_view_search(v,l,"secret",PLZ_SEARCH_HIDDEN)&&v->count==1);result(v,l,hidden);
 assert(plz_library_view_search(v,l,"reload",PLZ_SEARCH_ALL)&&v->count==0);
 assert(plz_library_view_search(v,l,"Switch 2",PLZ_SEARCH_FOLDERS)&&v->count==1&&!strcmp(plz_library_view_folder(v,l,0)->name,"Switch 2 games"));
 assert(plz_library_view_search(v,l,"",PLZ_SEARCH_FAVOURITES)&&v->count==1);result(v,l,alias);
 assert(plz_library_view_search(v,l,"",PLZ_SEARCH_RECENT)&&v->count==3);result(v,l,game);assert(plz_library_view_choose(v,1));result(v,l,old);assert(plz_library_view_choose(v,2));result(v,l,hb);
 assert(plz_library_view_search(v,l,"",PLZ_SEARCH_ADDED)&&v->count==5);result(v,l,unknown);
 assert(plz_entry_swap_order(l,hb,alias)==PLZ_OK&&plz_library_view_rebuild(v,l));result(v,l,unknown);
 assert(plz_library_view_search(v,l,"",PLZ_SEARCH_ALL)&&plz_library_view_jump(v,l,'L'));result(v,l,hb);
 assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0));size_t prior=v->count;
 assert(plz_search_panel_open(p,v,l)&&v->kind==PLZ_VIEW_SEARCH&&p->active);paint(p,v,l);
 /* QWERTY-independent alphabetical keys, touch and explicit confirmation. */
 p->key=11;assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_ACCEPT)==PLZ_SEARCH_STAY&&!strcmp(p->text,"L"));
 p->key=14;assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_ACCEPT)==PLZ_SEARCH_STAY&&!strcmp(p->text,"LO"));
 p->key=3;assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_ACCEPT)==PLZ_SEARCH_STAY&&v->count==1);result(v,l,hb);
 assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_BACKSPACE)==PLZ_SEARCH_STAY&&!strcmp(p->text,"LO"));
 assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_CLEAR)==PLZ_SEARCH_STAY&&!p->text[0]);
 assert(plz_search_panel_touch(p,v,l,44,175)&&!strcmp(p->text,"A"));
 assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_CLEAR)==PLZ_SEARCH_STAY);
 assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_FOCUS_NEXT)==PLZ_SEARCH_STAY&&p->focus==PLZ_SEARCH_FOCUS_RESULTS);
 assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_FOCUS_NEXT)==PLZ_SEARCH_STAY&&p->focus==PLZ_SEARCH_FOCUS_JUMP);
 p->jump=12;assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_ACCEPT)==PLZ_SEARCH_STAY&&p->focus==PLZ_SEARCH_FOCUS_RESULTS);result(v,l,hb);
 paint(p,v,l);assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_CANCEL)==PLZ_SEARCH_CANCELLED&&!p->active&&v->kind==PLZ_VIEW_HOME&&v->count==prior);
 assert(plz_search_panel_open(p,v,l));strcpy(p->text,"no match xxxx");assert(plz_library_view_search(v,l,p->text,p->filter)&&v->count==0);paint(p,v,l);
 assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_CLEAR)==PLZ_SEARCH_STAY&&v->count>0);assert(plz_search_panel_touch(p,v,l,660,180)&&p->focus==PLZ_SEARCH_FOCUS_RESULTS);assert(plz_search_panel_pointer_action(p,v,1100,600)==PLZ_SEARCH_POINTER_OPEN&&p->active);assert(plz_search_panel_pointer_action(p,v,690,600)==PLZ_SEARCH_POINTER_BACK);
 assert(plz_search_panel_command(p,v,l,PLZ_SEARCH_ACCEPT)==PLZ_SEARCH_OPEN_SELECTED&&!p->active&&v->kind==PLZ_VIEW_SEARCH);
 /* Protected/private paths and internal emulator resources must stay
    excluded from every filter, even with aliases, favorites and recency. */
 plz_library_free(l);l=plz_library_new(32);assert(l);plz_library_view_init(v);
 const char*blocked[]={"sdmc:/switch/retroarch/cores/fixture_libretro.nro","sdmc:/switch/Tools/save/fixture.nro","sdmc:/kaihen/bin/reload.nsp"};
 for(size_t i=0;i<sizeof blocked/sizeof*blocked;i++){
  add(l,blocked[i],"Protected fixture",i==2?PLZ_ARCHIVE_INVENTORY:PLZ_HOME_BREW);
  assert(plz_entry_alias(l,blocked[i],"Private alias")==PLZ_OK);
  assert(plz_entry_favourite(l,blocked[i],true)==PLZ_OK);
  if(i<2)assert(plz_entry_record_launch(l,blocked[i])==PLZ_OK);
  for(unsigned hide=0;hide<2;hide++){
   assert(plz_entry_hidden(l,blocked[i],hide!=0)==PLZ_OK);
   for(unsigned f=0;f<PLZ_SEARCH_FILTER_COUNT;f++){
    assert(plz_library_view_search(v,l,"Protected fixture",(PlzSearchFilter)f)&&v->count==0);
    assert(plz_library_view_search(v,l,"Private alias",(PlzSearchFilter)f)&&v->count==0);
    assert(plz_library_view_search(v,l,"",(PlzSearchFilter)f)&&v->count==0&&v->search_total==0);
   }
  }
 }
 assert(plz_entry_discover(l,"sdmc:/switch/../invalid.nro","Invalid fixture",PLZ_HOME_BREW)==PLZ_INVALID);
 assert(plz_entry_discover(l,"sdmc:/switch/invalid.exe","Invalid fixture",PLZ_HOME_BREW)==PLZ_INVALID);
 const char*allowed="sdmc:/switch/Tools/cores/standalone.nro";add(l,allowed,"Orig 日本語",PLZ_HOME_BREW);
 assert(plz_entry_alias(l,allowed,"Żółć renamed")==PLZ_OK);
 assert(plz_library_view_search(v,l,"日本",PLZ_SEARCH_ALL)&&v->count==1);result(v,l,allowed);
 assert(plz_library_view_search(v,l,"zolc",PLZ_SEARCH_HOMEBREW)&&v->count==1);result(v,l,allowed);
 assert(plz_entry_hidden(l,allowed,true)==PLZ_OK);
 assert(plz_library_view_search(v,l,"renamed",PLZ_SEARCH_ALL)&&v->count==0);
 assert(plz_library_view_search(v,l,"renamed",PLZ_SEARCH_HIDDEN)&&v->count==1);result(v,l,allowed);
 free(p);free(v);plz_library_free(l);puts("PASS universal Latin/Polish alias/name/folder search, filters/counts, OS/local recency, append order, keyboard/touch/jump, protected-path admission and all six theme paints");
}
