/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void path(char*out,const char*a,const char*b){assert(snprintf(out,2048,"%s/%s",a,b)>0);}
static void put(const char*p,const void*d,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(d,1,n,f)==n&&!fclose(f));}
static void le(unsigned char*p,uint64_t v,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(v>>(i*8));}
static void many(const char*dir,unsigned n,bool remove_files){char name[48],p[2048];for(unsigned i=0;i<n;i++){snprintf(name,sizeof name,"resource-%05u.txt",i);path(p,dir,name);if(remove_files)assert(!unlink(p));else put(p,"x",1);}}
static void complete(PlzSession*s){for(unsigned n=0;n<2000;n++){if(plz_session_scan_state(s)!=PLZ_SCAN_ACTIVE)return;plz_session_tick(s,128);}assert(!"scan timeout");}
int main(void){
 char tmp[]="/tmp/plz-quick-start-XXXXXX";assert(mkdtemp(tmp));char sd[2048],cfg[2048],sw[2048],tool[2048],assets[2048],roms[2048],romgame[2048],games[2048],kaihen[2048],bin[2048],other[2048],data[2048];
 path(sd,tmp,"sd");path(cfg,tmp,"cfg");assert(!mkdir(sd,0700)&&!mkdir(cfg,0700));path(sw,sd,"switch");path(roms,sd,"ROMS");path(games,sd,"Games");path(kaihen,sd,"kaiHEN");path(other,sd,"Unrelated");assert(!mkdir(sw,0700)&&!mkdir(roms,0700)&&!mkdir(games,0700)&&!mkdir(kaihen,0700)&&!mkdir(other,0700));
 path(tool,sw,"Tool");path(romgame,roms,"Game");path(bin,kaihen,"bin");path(data,other,"Data");assert(!mkdir(tool,0700)&&!mkdir(romgame,0700)&&!mkdir(bin,0700)&&!mkdir(data,0700));path(assets,tool,"assets");assert(!mkdir(assets,0700));
 unsigned char nro[128]={0};memcpy(nro+16,"NRO0",4);nro[24]=128;
 unsigned char nup[160]={0};memcpy(nup,"NUP\1",4);le(nup+4,128,2);le(nup+6,1,2);le(nup+8,128,8);le(nup+16,16,8);le(nup+56,144,8);le(nup+64,160,8);le(nup+72,1,4);
 char existing[2048],shortcut[2048],nested[2048],rom[2048],game[2048],arbitrary[2048],new_game[2048],p[2048];
 path(existing,sw,"Existing.nro");path(shortcut,sw,"BreRun-shortcut.nro");path(nested,assets,"Nested.nro");path(rom,romgame,"001");path(game,games,"Known.nup");path(arbitrary,data,"Other.nup");put(existing,nro,sizeof nro);put(shortcut,nro,sizeof nro);put(nested,nro,sizeof nro);put(rom,nup,128);put(game,nup,sizeof nup);put(arbitrary,nup,sizeof nup);
 many(data,6000,false);many(assets,4000,false);many(bin,100,false);
 /* Simulate a previously saved user library: stale rows and user favourite
    remain visible and no scan may silently remove them. */
 PlzLibrary*l=plz_library_new(32);assert(l&&plz_entry_discover(l,"sdmc:/switch/Existing.nro","Saved existing",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_favourite(l,"sdmc:/switch/Existing.nro",true)==PLZ_OK&&plz_entry_discover(l,"sdmc:/switch/Removed.nro","Saved removed",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_discover(l,"sdmc:/Unrelated/Old.nup","Saved old game",PLZ_NUP_INVENTORY)==PLZ_OK&&plz_library_save(l,cfg)==PLZ_CONFIG_OK);plz_library_free(l);
 PlzSession*s=plz_session_new(sd,cfg,32);assert(s&&plz_session_scan_scope(s)==PLZ_SCAN_SCOPE_QUICK&&plz_entry_count(plz_session_library(s))==3&&!plz_session_discovery_dirty(s));
 assert(plz_entry_find(plz_session_library(s),"sdmc:/switch/Existing.nro")->favourite);char launch[1024];assert(plz_session_homebrew_path(s,"sdmc:/switch/Existing.nro",launch,sizeof launch)&&!plz_session_homebrew_path(s,"sdmc:/switch/Removed.nro",launch,sizeof launch));
 complete(s);PlzScanStats quick=plz_session_scan_stats(s);assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&quick.quick_scope&&quick.visited<100&&quick.directories_opened<12&&plz_session_discovery_dirty(s));
 l=plz_session_library(s);assert(!strcmp(plz_entry_find(l,"sdmc:/switch/Existing.nro")->name,"Saved existing"));assert(plz_entry_find(l,"sdmc:/switch/BreRun-shortcut.nro")&&plz_entry_find(l,"sdmc:/ROMS/Game/001")&&plz_entry_find(l,"sdmc:/Games/Known.nup")&&!plz_entry_find(l,"sdmc:/switch/Tool/assets/Nested.nro")&&!plz_entry_find(l,"sdmc:/Unrelated/Data/Other.nup")&&plz_entry_find(l,"sdmc:/switch/Removed.nro"));
 assert(plz_session_rescan(s)&&plz_session_scan_scope(s)==PLZ_SCAN_SCOPE_FULL);complete(s);PlzScanStats full=plz_session_scan_stats(s);assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&!full.quick_scope&&full.visited>10000&&plz_entry_find(l,"sdmc:/switch/Tool/assets/Nested.nro")&&plz_entry_find(l,"sdmc:/Unrelated/Data/Other.nup"));
 printf("PROFILE quick visited=%" PRIu64 " opened=%" PRIu64 "; full visited=%" PRIu64 " opened=%" PRIu64 " (synthetic SD, not hardware timing)\n",quick.visited,quick.directories_opened,full.visited,full.directories_opened);
 /* New/removed files in user-confirmed root become visible/blocked on bounded refresh. */
 path(new_game,roms,"New.nup");put(new_game,nup,sizeof nup);assert(!unlink(existing)&&plz_session_quick_refresh(s));complete(s);assert(plz_entry_find(l,"sdmc:/ROMS/New.nup")&&plz_entry_find(l,"sdmc:/switch/Existing.nro")&&!plz_session_homebrew_path(s,"sdmc:/switch/Existing.nro",launch,sizeof launch));
 /* Large known root is processed to completion; no permanent 2048 discard. */
 many(roms,2100,false);assert(plz_session_quick_refresh(s));complete(s);PlzScanStats capped=plz_session_scan_stats(s);assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&capped.quick_scope&&capped.visited>2100&&plz_entry_find(l,"sdmc:/Games/Known.nup")&&plz_entry_find(l,"sdmc:/Unrelated/Old.nup"));many(roms,2100,true);
 plz_session_free(s);s=plz_session_new("/definitely/nonexistent-plaza-sd",cfg,32);assert(s&&plz_entry_count(plz_session_library(s))==3);complete(s);assert(plz_session_scan_state(s)==PLZ_SCAN_PARTIAL&&plz_entry_count(plz_session_library(s))==3);assert(!plz_session_homebrew_path(s,"sdmc:/switch/Existing.nro",launch,sizeof launch));plz_session_free(s);
 many(data,6000,true);many(assets,4000,true);many(bin,100,true);assert(!unlink(shortcut)&&!unlink(nested)&&!unlink(rom)&&!unlink(game)&&!unlink(arbitrary)&&!unlink(new_game));path(p,cfg,"plz-library.v1");assert(!unlink(p));assert(!rmdir(assets)&&!rmdir(tool)&&!rmdir(sw)&&!rmdir(romgame)&&!rmdir(roms)&&!rmdir(games)&&!rmdir(bin)&&!rmdir(kaihen)&&!rmdir(data)&&!rmdir(other)&&!rmdir(sd)&&!rmdir(cfg)&&!rmdir(tmp));
 puts("PASS cached library immediately visible, quick known roots/ROMS and ordinary shortcuts, full refresh, new/removed files, large root and unavailable SD preserving cached rows");
}
