#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void file(const char*path,const void*b,size_t n){FILE*f=fopen(path,"wb");assert(f);assert(fwrite(b,1,n,f)==n);assert(!fclose(f));}
static void path(char*out,const char*root,const char*rel){assert(snprintf(out,1024,"%s/%s",root,rel)>0);}
static void complete(PlzSession*s){for(unsigned n=0;n<100;n++){if(plz_session_scan_state(s)!=PLZ_SCAN_ACTIVE)return;plz_session_tick(s,4);}assert(!"scan timeout");}
int main(void){
 char root[]="/tmp/plz-session-XXXXXX";assert(mkdtemp(root));char sd[1024],config[1024],sw[1024],nro[1024],cfg[1024],bak[1024],game[1024],out[1024];
 path(sd,root,"sd");path(config,root,"config");assert(!mkdir(sd,0700)&&!mkdir(config,0700));
 path(sw,sd,"switch");assert(!mkdir(sw,0700));path(nro,sw,"Test.nro");char marker[1024];path(marker,sw,".Test.nro.star");file(marker,"",0);path(game,sd,"test.nup");
 unsigned char b[128]={0};memcpy(b+16,"NRO0",4);b[24]=128;file(nro,b,sizeof b);
 unsigned char n[160]={0};memcpy(n,"NUP\1",4);n[4]=128;n[6]=1;n[8]=128;n[16]=16;n[56]=144;n[64]=160;n[72]=1;file(game,n,sizeof n);
 PlzSession*s=plz_session_new(sd,config,10);assert(s&&plz_session_load_status(s)==PLZ_CONFIG_MISSING);
 path(cfg,config,"plz-library.v1");path(bak,config,"plz-library.v1.bak");assert(access(cfg,F_OK)<0);
 assert(!plz_session_homebrew_path(s,"sdmc:/switch/Test.nro",out,sizeof out));complete(s);
 assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&plz_entry_count(plz_session_library(s))==2);
 assert(plz_entry_find(plz_session_library(s),"sdmc:/switch/Test.nro")->favourite);
 assert(plz_entry_favourite(plz_session_library(s),"sdmc:/switch/Test.nro",false)==PLZ_OK);
 assert(plz_session_rescan(s));complete(s);assert(!plz_entry_find(plz_session_library(s),"sdmc:/switch/Test.nro")->favourite);
 assert(plz_session_import_hbmenu_favourites(s)==1&&plz_entry_find(plz_session_library(s),"sdmc:/switch/Test.nro")->favourite);
 assert(plz_session_homebrew_path(s,"sdmc:/switch/Test.nro",out,sizeof out)&&!strcmp(out,"sdmc:/switch/Test.nro"));
 assert(!plz_session_homebrew_path(s,"sdmc:/test.nup",out,sizeof out));
 uint32_t folder;assert(plz_folder_create(plz_session_library(s),"Games",0,&folder)==PLZ_OK);
 assert(plz_entry_folder(plz_session_library(s),"sdmc:/switch/Test.nro",folder)==PLZ_OK);
 assert(plz_session_save(s)==PLZ_CONFIG_OK&&!access(cfg,F_OK));
 assert(!unlink(nro));assert(!plz_session_homebrew_path(s,"sdmc:/switch/Test.nro",out,sizeof out));plz_session_free(s);
 s=plz_session_new(sd,config,10);assert(s&&plz_session_load_status(s)==PLZ_CONFIG_OK);
 assert(plz_entry_find(plz_session_library(s),"sdmc:/switch/Test.nro")->folder==folder);
 complete(s);assert(!plz_session_homebrew_path(s,"sdmc:/switch/Test.nro",out,sizeof out));
 assert(plz_session_rescan(s));plz_session_stop_scan(s);assert(plz_session_scan_state(s)==PLZ_SCAN_CANCELLED);plz_session_free(s);
 /* Read-only recovery when primary config is corrupt and no backup. */
 file(cfg,"bad",3);s=plz_session_new(sd,config,10);assert(s&&plz_session_load_status(s)==PLZ_CONFIG_INVALID);
 assert(plz_session_save(s)==PLZ_CONFIG_INVALID);plz_session_free(s);
 FILE*f=fopen(cfg,"rb");char check[4]={0};assert(f&&fread(check,1,3,f)==3&&!memcmp(check,"bad",3));fclose(f);
 assert(access(bak,F_OK)<0);
 /* Explicit recovery never parses the corrupt primary, never scans games or backend. */
 char backend[1024],backnro[1024],own[1024],ownnro[1024];
 path(backend,sw,"nx2-brerun");path(backnro,backend,"nx2-brerun.nro");path(own,sw,"Plaza-NX2");path(ownnro,own,"Plaza-NX2.nro");
 assert(!mkdir(backend,0700)&&!mkdir(own,0700));file(backnro,b,sizeof b);file(ownnro,b,sizeof b);file(nro,b,sizeof b);
 s=plz_session_new_mode(sd,config,10,true);assert(s&&plz_session_load_status(s)==PLZ_CONFIG_IO);complete(s);
 assert(!plz_entry_find(plz_session_library(s),"sdmc:/switch/Test.nro")->favourite&&plz_session_import_hbmenu_favourites(s)==0);
 assert(plz_entry_count(plz_session_library(s))==1&&plz_session_homebrew_path(s,"sdmc:/switch/Test.nro",out,sizeof out));
 assert(!plz_session_homebrew_path(s,"sdmc:/switch/nx2-brerun/nx2-brerun.nro",out,sizeof out));
 assert(!plz_session_homebrew_path(s,"sdmc:/switch/Plaza-NX2/Plaza-NX2.nro",out,sizeof out));
 assert(plz_session_save(s)==PLZ_CONFIG_IO);plz_session_free(s);
 f=fopen(cfg,"rb");assert(f&&fread(check,1,3,f)==3&&!memcmp(check,"bad",3));fclose(f);
 assert(!unlink(nro)&&!unlink(backnro)&&!unlink(ownnro)&&!rmdir(backend)&&!rmdir(own));
 struct stat ms;assert(!lstat(marker,&ms)&&ms.st_size==0);assert(!unlink(marker));
 assert(!unlink(cfg)&&!unlink(game)&&!rmdir(sw)&&!rmdir(sd)&&!rmdir(config)&&!rmdir(root));
 puts("PASS session entry/exit, actual incremental scan, stale NRO blocked, NUP not launch path, explicit config write only, corrupt config preserved");
}
