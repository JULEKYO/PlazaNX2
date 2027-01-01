#define _POSIX_C_SOURCE 200809L
#include "launch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct {bool available,accept;unsigned calls;char path[512],argv[2048];} Hooks;
static bool available(void*c){return ((Hooks*)c)->available;}
static bool request(void*c,const char*p,const char*a){Hooks*h=c;h->calls++;strcpy(h->path,p);strcpy(h->argv,a);return h->accept;}
static void file(const char*path,const void*b,size_t n){FILE*f=fopen(path,"wb");assert(f);assert(fwrite(b,1,n,f)==n);assert(!fclose(f));}
static void join_path(char*out,const char*root,const char*rel){assert(snprintf(out,1024,"%s/%s",root,rel)>0);}
int main(void){
 char root[]="/tmp/plz-launch-XXXXXX";assert(mkdtemp(root));char sd[1024],config[1024],sw[1024],nro[1024],game[1024];
 join_path(sd,root,"sd");join_path(config,root,"config");assert(!mkdir(sd,0700)&&!mkdir(config,0700));
 join_path(sw,sd,"switch");assert(!mkdir(sw,0700));join_path(nro,sw,"Test App.nro");join_path(game,sd,"test.nup");
 unsigned char b[128]={0};memcpy(b+16,"NRO0",4);b[24]=128;file(nro,b,sizeof b);
 unsigned char n[160]={0};memcpy(n,"NUP\1",4);n[4]=128;n[6]=1;n[8]=128;n[16]=16;n[56]=144;n[64]=160;n[72]=1;file(game,n,sizeof n);
 PlzSession*s=plz_session_new(sd,config,10);assert(s);
 Hooks h={0};PlzLoader loader={available,request,&h};
 assert(plz_launch_homebrew(s,"sdmc:/switch/Test App.nro",&loader)==PLZ_LAUNCH_NOT_HOME_BREW);
 for(unsigned i=0;i<100&&plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;i++)plz_session_tick(s,4);
 assert(plz_entry_count(plz_session_library(s))==2);
 assert(plz_launch_homebrew(s,"sdmc:/test.nup",&loader)==PLZ_LAUNCH_NOT_HOME_BREW&&!h.calls);
 assert(plz_launch_homebrew(s,"sdmc:/switch/Test App.nro",&loader)==PLZ_LAUNCH_UNAVAILABLE&&!h.calls);
 h.available=true;
 assert(plz_launch_homebrew(s,"sdmc:/switch/Test App.nro",&loader)==PLZ_LAUNCH_REJECTED&&h.calls==1);
 h.accept=true;assert(plz_launch_homebrew(s,"sdmc:/switch/Test App.nro",&loader)==PLZ_LAUNCH_READY&&h.calls==2);
 assert(!strcmp(h.path,"sdmc:/switch/Test App.nro")&&!strcmp(h.argv,"\"sdmc:/switch/Test App.nro\""));
 assert(!unlink(nro));assert(plz_launch_homebrew(s,"sdmc:/switch/Test App.nro",&loader)==PLZ_LAUNCH_NOT_HOME_BREW&&h.calls==2);
 plz_session_free(s);assert(!unlink(game)&&!rmdir(sw)&&!rmdir(sd)&&!rmdir(config)&&!rmdir(root));
 puts("PASS explicit ordinary NRO handoff: fresh revalidation, no NUP, unavailable loader and rejection, safe argv, stale file blocked");
}
