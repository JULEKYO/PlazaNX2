/* SPDX-License-Identifier: ISC
 * Search UI input-to-paint benchmark, synthetic data only. */
#define _POSIX_C_SOURCE 200809L
#include "search_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint64_t now(void){struct timespec t;assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);return ((uint64_t)t.tv_sec)*1000000000u+t.tv_nsec;}
static uint64_t hash_bytes(uint64_t h,const void*p,size_t n){const unsigned char*b=p;while(n--)h=(h^*b++)*UINT64_C(1099511628211);return h;}
static const char* labels[]={"Łódź narzędzie","Żółć","Árkáda","Archive Browser","Clock","Retro Library","System Tools","日本語","Controller Center","Plaza Utility","Media Player","Game Gallery"};
static PlzLibrary* make_fixture(size_t n){
 PlzLibrary*l=plz_library_new(n);assert(l);uint32_t folder,hidden;assert(plz_folder_create(l,"Żółć folder",0,&folder)==PLZ_OK);assert(plz_folder_create(l,"Hidden folder",0,&hidden)==PLZ_OK);assert(plz_folder_hidden(l,hidden,true)==PLZ_OK);
 for(size_t i=0;i<n;i++){
  char path[PLZ_PATH_CAP],name[PLZ_NAME_CAP];snprintf(name,sizeof name,"%s %04zu",labels[i%12u],i);
  if(i%11==0){snprintf(path,sizeof path,"title:%016llx",(unsigned long long)(i+1));assert(plz_entry_discover_installed(l,i+1,name,i%2?PLZ_PLATFORM_SWITCH1:PLZ_PLATFORM_SWITCH2)==PLZ_OK);}
  else{PlzEntryKind kind=i%5==0?PLZ_NUP_INVENTORY:PLZ_HOME_BREW;snprintf(path,sizeof path,i%37==0&&kind==PLZ_HOME_BREW?"sdmc:/switch/retroarch/cores/fixture_%zu_libretro.nro":kind==PLZ_HOME_BREW?"sdmc:/switch/fixture_%zu/apps/fixture_%zu.nro":"sdmc:/roms/fixture_%zu/fixture_%zu.nup",i,i);assert(plz_entry_discover(l,path,name,kind)==PLZ_OK);}
  if(i%17==0)assert(plz_entry_alias(l,path,"Renamed fixture")==PLZ_OK);
  if(i%13==0)assert(plz_entry_favourite(l,path,true)==PLZ_OK);
  if(i%19==0)assert(plz_entry_hidden(l,path,true)==PLZ_OK);
  if(i%23==0&&(i%11==0||i%5!=0))assert(plz_entry_record_launch(l,path)==PLZ_OK);
  if(i%31==0)assert(plz_entry_folder(l,path,hidden)==PLZ_OK);
  else if(i%29==0)assert(plz_entry_folder(l,path,folder)==PLZ_OK);
 }
 return l;
}
int main(void){
 static const char*const queries[]={"","A","Archive","ŻÓŁĆ","LODZ","日本","Renamed fixture","No such result","Switch 2","004","folder","retro"};
 const size_t bytes=1920u*1080u*4u;unsigned char*pix=malloc(bytes);PlzLibraryView*v=calloc(1,sizeof*v);PlzSearchPanel*s=calloc(1,sizeof*s);assert(v&&s&&pix);
 PlzRaster r;assert(plz_raster_init(&r,pix,1920u*4u,1920,1080));PlzPaint paint=plz_raster_paint(&r);
 for(unsigned mode=0;mode<2;mode++){
  PlzLibrary*l=make_fixture(mode?4096:500);plz_library_view_init(v);v->virtual_enabled=true;assert(plz_search_panel_open(s,v,l));unsigned runs=2;uint64_t cost=0,paint_cost=0,hash=UINT64_C(1469598103934665603),visual=hash;size_t events=0;
  for(unsigned rep=0;rep<runs;rep++)for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)for(unsigned filter=0;filter<PLZ_SEARCH_FILTER_COUNT;filter++)for(unsigned q=0;q<sizeof queries/sizeof*queries;q++){
   uint64_t start=now();assert(plz_library_view_search(v,l,queries[q],(PlzSearchFilter)filter));uint64_t finish=now();cost+=finish-start;events++;
   hash=hash_bytes(hash,&v->count,sizeof v->count);hash=hash_bytes(hash,&v->selected,sizeof v->selected);hash=hash_bytes(hash,&v->search_total,sizeof v->search_total);hash=hash_bytes(hash,&v->search_apps,sizeof v->search_apps);hash=hash_bytes(hash,&v->search_folders,sizeof v->search_folders);hash=hash_bytes(hash,v->index,v->count*sizeof v->index[0]);
   /* Sample each filter/query/style combination once; measure complete
      input-to-paint separately, preserving exact rendered bytes. */
   if(!rep&&q==style+1){strcpy(s->text,queries[q]);s->filter=(PlzSearchFilter)filter;start=now();plz_raster_clear(&r,0x141d2a);plz_search_panel_paint(s,v,l,&paint,(PlzStyle)style,NULL);paint_cost+=now()-start;
    visual=hash_bytes(visual,pix,bytes);}
  }
  /* Exercise the existing controller commands, from actual keyboard
     letters through filter/page/selection to a confirmed result. No launch
     is performed; the panel returns its normal explicit open decision. */
  assert(plz_search_panel_open(s,v,l));
  const char*typed="ARCHIVE";for(const char*c=typed;*c;c++){s->key=(size_t)(*c-'A');assert(plz_search_panel_command(s,v,l,PLZ_SEARCH_ACCEPT)==PLZ_SEARCH_STAY);}
  assert(v->count&&strcmp(s->text,"ARCHIVE")==0);
  assert(plz_search_panel_command(s,v,l,PLZ_SEARCH_FILTER_NEXT)==PLZ_SEARCH_STAY);
  assert(plz_search_panel_command(s,v,l,PLZ_SEARCH_FOCUS_NEXT)==PLZ_SEARCH_STAY);
  assert(plz_search_panel_command(s,v,l,PLZ_SEARCH_PAGE_NEXT)==PLZ_SEARCH_STAY);
  const PlzEntry*selected=plz_library_view_entry(v,l,v->selected);assert(selected);
  hash=hash_bytes(hash,selected->path,strlen(selected->path));
  for(unsigned style=0;style<PLZ_STYLE_COUNT;style++){plz_raster_clear(&r,0x141d2a);plz_search_panel_paint(s,v,l,&paint,(PlzStyle)style,NULL);visual=hash_bytes(visual,pix,bytes);}
  assert(plz_search_panel_command(s,v,l,PLZ_SEARCH_ACCEPT)==PLZ_SEARCH_OPEN_SELECTED);
  printf("entries %zu events %zu rebuild CPU %.3f ms/event paint total %.3f ms rows %016llx pixels %016llx\n",(size_t)(mode?4096u:500u),events,(double)cost/(events*1e6),(double)paint_cost/1e6,(unsigned long long)hash,(unsigned long long)visual);
  plz_library_free(l);
 }
 free(pix);free(v);free(s);
}
