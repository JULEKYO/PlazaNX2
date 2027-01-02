/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "virtual_apps.h"
#include "library_view.h"
#include "home_placement.h"
#include "navigation_state.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
typedef struct {unsigned calls;PlzVirtualAppRoute route;bool available;} Capture;
static bool open_route(void*ctx,PlzVirtualAppRoute route){Capture*c=ctx;c->calls++;c->route=route;return c->available;}
static size_t app_row(const PlzLibraryView*v,PlzVirtualAppId id){for(size_t i=0;i<v->count;i++){const PlzVirtualApp*a=plz_library_view_virtual(v,i);if(a&&a->id==id)return i;}return SIZE_MAX;}
static void rmfile(const char*d,const char*n){char p[512];snprintf(p,sizeof p,"%s/%s",d,n);(void)unlink(p);}
int main(void){
 static const PlzVirtualAppId ids[]={0x504c0001u,0x504c0002u,0x504c0003u,0x504c0005u,0x504c0007u,0x504c0004u,0x504c0008u,0x504c0006u,0x504c0009u,0x504c000au,0x504c000bu};
 Capture c={0};assert(plz_virtual_app_count()==11&&!plz_virtual_app_at(11)&&plz_virtual_app_find(PLZ_VAPP_UPDATES));
 for(size_t i=0;i<11;i++){
  const PlzVirtualApp*a=plz_virtual_app_at(i);assert(a&&a->id==ids[i]&&plz_virtual_app_find(a->id)==a&&plz_virtual_app_home_bit(a->id)==(1u<<i));
  assert(a->key[0]&&a->title[0]&&!strchr(a->key,'/')&&!strchr(a->key,':'));
 }
 assert(c.calls==0&&!plz_virtual_app_activate(0,false,open_route,&c)&&!plz_virtual_app_activate(ids[0],true,open_route,&c)&&c.calls==0);
 for(size_t i=0;i<11;i++){c.available=false;assert(!plz_virtual_app_activate(ids[i],false,open_route,&c)&&c.calls==2*i+1);c.available=true;assert(plz_virtual_app_activate(ids[i],false,open_route,&c)&&c.calls==2*i+2);}
 char d[]="/tmp/plz-virtual-XXXXXX";assert(mkdtemp(d));
 unsigned mask=0;assert(plz_virtual_home_load(d,&mask)==PLZ_CONFIG_MISSING&&mask==0);
 assert(plz_virtual_home_save(d,3)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==3);
 assert(plz_virtual_home_save(d,2048)==PLZ_CONFIG_INVALID&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==3);
 assert(plz_virtual_home_save(d,15)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==15);
 assert(plz_virtual_home_save(d,63)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==63);
 assert(plz_virtual_home_save(d,127)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==127);
 assert(plz_virtual_home_save(d,64)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==64);
 assert(plz_virtual_home_save(d,255)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==255);
 assert(plz_virtual_home_save(d,511)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==511);
 assert(plz_virtual_home_save(d,1023)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==1023);
 assert(plz_virtual_home_save(d,2047)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==2047);
 assert(plz_virtual_home_save(d,1024)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==1024);
 assert(plz_virtual_home_save(d,512)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==512);
 assert(plz_virtual_home_save(d,256)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==256);
 assert(plz_virtual_home_save(d,128)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==128);
 assert(plz_virtual_home_save(d,3)==PLZ_CONFIG_OK&&plz_virtual_home_load(d,&mask)==PLZ_CONFIG_OK&&mask==3);
 PlzLibrary*l=plz_library_new(32);assert(l&&plz_entry_discover(l,"sdmc:/switch/real.nro","Physical",PLZ_HOME_BREW)==PLZ_OK);
 PlzLibraryView v;plz_library_view_init(&v);v.virtual_enabled=true;
 assert(plz_library_view_select(&v,l,PLZ_VIEW_ALL,0)&&v.count==12);
 size_t row=app_row(&v,PLZ_VAPP_MUSIC);assert(row!=SIZE_MAX&&!plz_library_view_entry(&v,l,row)&&!plz_library_view_folder(&v,l,row));
 assert(plz_library_view_search(&v,l,"time capsule",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_HISTORY)==0);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&v.count==1&&app_row(&v,PLZ_VAPP_MUSIC)==SIZE_MAX);
 v.virtual_home=mask;v.home_emulators=true;assert(plz_library_view_rebuild(&v,l)&&v.count==4&&plz_entry_count(l)==1&&plz_folder_count(l)==0);
 assert(plz_library_view_search(&v,l,"file manager",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_FILES)==0);
 assert(plz_library_view_search(&v,l,"system monitor",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_MONITOR)==0);
 assert(plz_library_view_search(&v,l,"homebrew store",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_STORE)==0);
 assert(plz_library_view_search(&v,l,"theme studio",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_THEMES)==0);
 assert(plz_library_view_search(&v,l,"controller manager",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_CONTROLLER)==0);
 assert(plz_virtual_app_home_bit(PLZ_VAPP_CONTROLLER)==64&&plz_virtual_app_find(PLZ_VAPP_CONTROLLER)->route==PLZ_VAPP_ROUTE_CONTROLLER);
 assert(plz_library_view_search(&v,l,"update center",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_UPDATES)==0);
 assert(plz_library_view_search(&v,l,"add-on manager",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_ADDONS)==0);
 assert(plz_library_view_search(&v,l,"pc gaming center",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_PC_CENTER)==0);
 assert(plz_library_view_search(&v,l,"steam library",PLZ_SEARCH_ALL)&&v.count==1&&app_row(&v,PLZ_VAPP_STEAM_LIBRARY)==0);
 assert(plz_virtual_app_home_bit(PLZ_VAPP_STEAM_LIBRARY)==1024&&plz_virtual_app_find(PLZ_VAPP_STEAM_LIBRARY)->route==PLZ_VAPP_ROUTE_STEAM_LIBRARY);
 assert(plz_virtual_app_home_bit(PLZ_VAPP_PC_CENTER)==512&&plz_virtual_app_find(PLZ_VAPP_PC_CENTER)->route==PLZ_VAPP_ROUTE_PC_CENTER);
 assert(plz_virtual_app_home_bit(PLZ_VAPP_ADDONS)==256&&plz_virtual_app_find(PLZ_VAPP_ADDONS)->route==PLZ_VAPP_ROUTE_ADDONS);
 assert(plz_virtual_app_home_bit(PLZ_VAPP_UPDATES)==128&&plz_virtual_app_find(PLZ_VAPP_UPDATES)->route==PLZ_VAPP_ROUTE_UPDATE_INFO);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));
 row=app_row(&v,PLZ_VAPP_MUSIC);assert(row!=SIZE_MAX&&plz_library_view_choose(&v,row));
 PlzNavigationState nav={0},loaded={0};assert(plz_navigation_capture(&v,l,&nav)&&nav.selected_virtual==PLZ_VAPP_MUSIC&&!nav.selected_folder&&!nav.identity[0]);
 assert(plz_navigation_save(d,&nav)==PLZ_NAV_OK&&plz_navigation_load(d,&loaded)==PLZ_NAV_OK&&loaded.selected_virtual==PLZ_VAPP_MUSIC);
 PlzLibraryView restored;assert(plz_navigation_restore_virtual(&loaded,l,&restored,true,mask)==PLZ_NAV_EXACT&&plz_library_view_virtual(&restored,restored.selected)->id==PLZ_VAPP_MUSIC);
 PlzHomePlacement*p=plz_home_placement_new(),*q=plz_home_placement_new();assert(p&&q);
 assert(plz_home_placement_move_direct(p,PLZ_SWITCH_2,&v,l,row,5)==PLZ_OK);
 assert(plz_home_placement_save(p,d)==PLZ_CONFIG_OK&&plz_home_placement_load(q,d)==PLZ_CONFIG_OK);
 size_t slots[PLZ_HOME_SLOT_MAX],count=0;bool changed=false;
 assert(plz_home_placement_build(q,PLZ_SWITCH_2,&v,l,slots,&count,&changed)&&count>=6&&slots[5]!=SIZE_MAX&&plz_library_view_virtual(&v,slots[5])->id==PLZ_VAPP_MUSIC);
 assert(plz_home_placement_undo(p,PLZ_SWITCH_2)&&plz_home_placement_mode(p,PLZ_SWITCH_2)==PLZ_HOME_AUTOMATIC);
 assert(plz_entry_count(l)==1&&plz_folder_count(l)==0&&!plz_entry_find(l,"virtual:music"));
 /* New modules keep typed stable identity in the same versioned placement/navigation format. */
 v.virtual_home=15;assert(plz_library_view_rebuild(&v,l));row=app_row(&v,PLZ_VAPP_MONITOR);assert(row!=SIZE_MAX&&plz_library_view_choose(&v,row));
 assert(plz_navigation_capture(&v,l,&nav)&&nav.selected_virtual==PLZ_VAPP_MONITOR&&!nav.identity[0]);
 assert(plz_navigation_save(d,&nav)==PLZ_NAV_OK&&plz_navigation_load(d,&loaded)==PLZ_NAV_OK&&loaded.selected_virtual==PLZ_VAPP_MONITOR);
 assert(plz_navigation_restore_virtual(&loaded,l,&restored,true,15)==PLZ_NAV_EXACT&&plz_library_view_virtual(&restored,restored.selected)->id==PLZ_VAPP_MONITOR);
 assert(plz_home_placement_move_direct(p,PLZ_SWITCH_2,&v,l,row,8)==PLZ_OK&&plz_home_placement_save(p,d)==PLZ_CONFIG_OK&&plz_home_placement_load(q,d)==PLZ_CONFIG_OK);
 assert(plz_home_placement_build(q,PLZ_SWITCH_2,&v,l,slots,&count,&changed)&&count>=9&&slots[8]!=SIZE_MAX&&plz_library_view_virtual(&v,slots[8])->id==PLZ_VAPP_MONITOR);
 /* Typed organization uses one ordinary folder ID shared with physical entries. */
 uint32_t folder=0;assert(plz_folder_create(l,"Mixed tools",0x597c9b,&folder)==PLZ_OK);
 assert(plz_entry_folder(l,"sdmc:/switch/real.nro",folder)==PLZ_OK);
 assert(plz_library_view_virtual_action(&v,l,PLZ_VAPP_MUSIC,PLZ_VIRTUAL_FAVOURITE,0)==PLZ_OK);
 assert(plz_library_view_virtual_action(&v,l,PLZ_VAPP_MUSIC,PLZ_VIRTUAL_MOVE,folder)==PLZ_OK&&app_row(&v,PLZ_VAPP_MUSIC)==SIZE_MAX);
 PlzVirtualOrganization org=plz_library_view_virtual_state(&v),loaded_org={0};
 assert(plz_virtual_org_folder(&org,PLZ_VAPP_MUSIC)==folder&&plz_virtual_org_favourite(&org,PLZ_VAPP_MUSIC)&&plz_virtual_org_folder_count(&org,folder)==1&&!(org.home&1));
 assert(plz_virtual_org_save(d,&org)==PLZ_CONFIG_OK&&plz_virtual_org_load(d,&loaded_org)==PLZ_CONFIG_OK&&loaded_org.home==org.home&&loaded_org.favourites==org.favourites&&plz_virtual_org_folder(&loaded_org,PLZ_VAPP_MUSIC)==folder);
 assert(plz_virtual_home_save(d,org.home)==PLZ_CONFIG_OK&&plz_virtual_org_load(d,&loaded_org)==PLZ_CONFIG_OK&&plz_virtual_org_folder(&loaded_org,PLZ_VAPP_MUSIC)==folder&&plz_virtual_org_favourite(&loaded_org,PLZ_VAPP_MUSIC));
 assert(plz_virtual_home_save(d,org.home|1)==PLZ_CONFIG_INVALID);
 assert(plz_library_view_open_folder(&v,l,folder)&&v.count==2&&app_row(&v,PLZ_VAPP_MUSIC)!=SIZE_MAX);
 assert(plz_library_view_choose(&v,app_row(&v,PLZ_VAPP_MUSIC))&&plz_navigation_capture(&v,l,&nav)&&nav.kind==PLZ_VIEW_FOLDER&&nav.folder==folder&&nav.selected_virtual==PLZ_VAPP_MUSIC&&!nav.identity[0]);
 assert(plz_navigation_save(d,&nav)==PLZ_NAV_OK&&plz_navigation_load(d,&loaded)==PLZ_NAV_OK&&plz_navigation_restore_organization(&loaded,l,&restored,true,&loaded_org)==PLZ_NAV_EXACT&&plz_library_view_virtual(&restored,restored.selected)->id==PLZ_VAPP_MUSIC);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_ALL,0)&&app_row(&v,PLZ_VAPP_MUSIC)!=SIZE_MAX);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FAVOURITES,0)&&app_row(&v,PLZ_VAPP_MUSIC)!=SIZE_MAX);
 assert(plz_library_view_search(&v,l,"music",PLZ_SEARCH_FAVOURITES)&&v.count==1&&app_row(&v,PLZ_VAPP_MUSIC)==0);
 assert(plz_folder_delete(l,folder)==PLZ_OK&&plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&app_row(&v,PLZ_VAPP_MUSIC)==0); /* orphan safely visible */
 assert(plz_virtual_org_folder_deleted(&org,folder)&&plz_virtual_org_folder(&org,PLZ_VAPP_MUSIC)==0&&(org.home&1));
 assert(plz_virtual_org_save(d,&org)==PLZ_CONFIG_OK&&plz_virtual_org_load(d,&loaded_org)==PLZ_CONFIG_OK&&plz_virtual_org_favourite(&loaded_org,PLZ_VAPP_MUSIC));
 assert(!plz_virtual_org_move(&org,PLZ_VAPP_MUSIC,l,PLZ_FOLDER_AUTO_EMULATORS)&&!plz_virtual_org_move(&org,PLZ_VAPP_MUSIC,l,folder));
 assert(plz_entry_count(l)==1&&!plz_entry_find(l,"virtual:music"));
 /* A corrupted primary v4 recovers the exact typed backup without deleting it. */
 char pinpath[512];snprintf(pinpath,sizeof pinpath,"%s/virtual-apps.v1",d);FILE*damaged=fopen(pinpath,"r+b");assert(damaged&&fputc('X',damaged)!=EOF&&!fclose(damaged));
 assert(plz_virtual_org_load(d,&loaded_org)==PLZ_CONFIG_BACKUP&&plz_virtual_org_favourite(&loaded_org,PLZ_VAPP_MUSIC)&&plz_virtual_org_folder(&loaded_org,PLZ_VAPP_MUSIC)==folder);
 assert(plz_virtual_org_save(d,&org)==PLZ_CONFIG_OK&&plz_virtual_org_load(d,&loaded_org)==PLZ_CONFIG_OK&&!plz_virtual_org_folder(&loaded_org,PLZ_VAPP_MUSIC));
 plz_home_placement_free(p);plz_home_placement_free(q);plz_library_free(l);
 rmfile(d,"virtual-apps.v1");rmfile(d,"virtual-apps.v1.bak");rmfile(d,"virtual-apps.v1.corrupt");rmfile(d,"navigation.v1");rmfile(d,"navigation.v1.bak");rmfile(d,"home-placement.v1");rmfile(d,"home-placement.v1.bak");assert(!rmdir(d));
 puts("PASS typed virtual app IDs, real local projection/search, pin CRC and exact persistence, v2 navigation/placement, no physical entries, lazy callback");
}
