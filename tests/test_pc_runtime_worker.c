/* SPDX-License-Identifier: ISC — host native worker doubles, synthetic fixtures. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "pc_runtime_view.h"
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
static void write_file(const char*p,const void*b,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(b,1,n,f)==n&&!fclose(f));}
static void path(char*out,const char*root,const char*relative){assert(snprintf(out,512,"%s/%s",root,relative)>0);}
static bool poll(PlzRuntimeView*v,PlzRuntimeWorker*w,PlzRuntimeReview*out){for(unsigned i=0;i<1000;i++){bool ready=plz_runtime_view_tick(v,w,out);if(ready||v->stage==PLZ_RTV_REVIEWED||v->stage==PLZ_RTV_ERROR)return ready;sleep_ns(1000000);}assert(!"worker timeout");return false;}
int main(void){char root[]="/tmp/plz-rt-worker-XXXXXX",switchdir[512],dir[512],nro[512],marker[512];assert(mkdtemp(root));path(switchdir,root,"switch");assert(!mkdir(switchdir,0700));path(dir,switchdir,"butterscotch");assert(!mkdir(dir,0700));path(nro,dir,"butterscotch.nro");path(marker,dir,"data.win");unsigned char raw[128]={0};memcpy(raw+16,"NRO0",4);raw[24]=128;write_file(nro,raw,sizeof raw);write_file(marker,"fixture",7);PlzRuntimeWorker*w=plz_runtime_worker_open(root);assert(w);PlzRuntimeView v;PlzRuntimeReview out;plz_runtime_view_open(&v);plz_runtime_view_touch(&v,w,200,112);assert(v.stage==PLZ_RTV_DETAIL);plz_runtime_view_touch(&v,w,200,590);assert(v.stage==PLZ_RTV_REVIEWING);uint64_t gen=v.generation;plz_runtime_view_touch(&v,w,1050,590);assert(v.stage==PLZ_RTV_DETAIL);sleep_ns(20000000);assert(plz_runtime_worker_status(w).state==PLZ_RTW_IDLE&&plz_runtime_worker_status(w).generation!=gen&&!plz_runtime_view_tick(&v,w,&out));
 plz_runtime_view_command(&v,w,0,true,false);assert(!poll(&v,w,&out)&&v.stage==PLZ_RTV_REVIEWED);assert(!plz_runtime_view_tick(&v,w,&out));write_file(marker,"changed fixture",15);plz_runtime_view_touch(&v,w,200,590);assert(v.stage==PLZ_RTV_RECHECKING&&!poll(&v,w,&out)&&v.stage==PLZ_RTV_ERROR&&v.result==PLZ_RT_CHANGED);plz_runtime_view_touch(&v,w,200,590);assert(!poll(&v,w,&out)&&v.stage==PLZ_RTV_REVIEWED);plz_runtime_view_touch(&v,w,200,590);assert(poll(&v,w,&out)&&v.stage==PLZ_RTV_HANDOFF);assert(!plz_runtime_view_tick(&v,w,&out));assert(out.marker_size==15&&!strcmp(out.nro,"sdmc:/switch/butterscotch/butterscotch.nro"));
 /* Catalog-only review has no handoff even if A is pressed repeatedly. */
 plz_runtime_view_open_catalog(&v);assert(v.catalog_only&&v.stage==PLZ_RTV_LIST);
 plz_runtime_catalog_command(&v,w,0,0,0,true,false);assert(v.stage==PLZ_RTV_DETAIL);
 plz_runtime_catalog_command(&v,w,0,0,0,true,false);assert(!poll(&v,w,&out)&&v.stage==PLZ_RTV_REVIEWED);gen=v.generation;
 for(unsigned i=0;i<5;i++){plz_runtime_catalog_command(&v,w,0,0,0,true,false);assert(v.stage==PLZ_RTV_REVIEWED&&!plz_runtime_view_tick(&v,w,&out)&&plz_runtime_worker_status(w).generation==gen);}
 plz_runtime_catalog_command(&v,w,0,0,0,false,true);assert(v.stage==PLZ_RTV_DETAIL);
 plz_runtime_catalog_command(&v,w,0,0,0,false,true);assert(v.stage==PLZ_RTV_LIST);
 plz_runtime_catalog_command(&v,w,0,0,1,false,false);plz_runtime_catalog_command(&v,w,0,1,0,true,false);assert(v.catalog_index==9&&v.stage==PLZ_RTV_DETAIL);
 plz_runtime_catalog_command(&v,w,0,0,0,true,false);assert(plz_runtime_worker_status(w).state==PLZ_RTW_IDLE&&v.stage==PLZ_RTV_DETAIL);
 plz_runtime_catalog_command(&v,w,0,0,0,false,true);plz_runtime_catalog_command(&v,w,1,0,0,true,false);assert(v.catalog_index==10&&v.stage==PLZ_RTV_DETAIL);
 plz_runtime_view_touch(&v,w,100,620);assert(v.stage==PLZ_RTV_DETAIL&&plz_runtime_worker_status(w).state==PLZ_RTW_IDLE);
 plz_runtime_view_touch(&v,w,1100,680);assert(v.stage==PLZ_RTV_LIST);plz_runtime_view_touch(&v,w,1100,680);assert(v.stage==PLZ_RTV_CLOSED);
 plz_runtime_view_open(&v);plz_runtime_view_command(&v,w,1,true,false);assert(v.stage==PLZ_RTV_DETAIL&&v.selected==PLZ_RUNTIME_XASH3D);plz_runtime_view_command(&v,w,0,true,false);assert(v.stage==PLZ_RTV_DETAIL&&plz_runtime_worker_status(w).state==PLZ_RTW_IDLE); char doom[512],dn[512],dw[512],dc[512],ec[512];path(doom,switchdir,"doom");assert(!mkdir(doom,0700));path(dn,doom,"doom.nro");path(dw,doom,"doom2.wad");path(dc,doom,"default.cfg");path(ec,doom,"chocolate-doom.cfg");
 write_file(dn,raw,sizeof raw);unsigned char wad[64]={0};memcpy(wad,"IWAD",4);wad[4]=3;wad[8]=16;memcpy(wad+24,"MAP01",5);wad[32]=12;wad[36]=1;memcpy(wad+40,"PLAYPAL",7);wad[48]=13;wad[52]=1;memcpy(wad+56,"COLORMAP",8);write_file(dw,wad,sizeof wad);
 assert(plz_runtime_review_root(root,PLZ_RUNTIME_DOOM,NULL,NULL,NULL,NULL,&out)==PLZ_RT_AUX_MISSING);
 write_file(dc,"cfg",3);write_file(ec,"cfg",3);
 plz_runtime_view_open(&v);plz_runtime_view_touch(&v,w,200,92+8*56+10);assert(v.stage==PLZ_RTV_DETAIL&&v.selected==PLZ_RUNTIME_DOOM);plz_runtime_view_touch(&v,w,200,590);assert(!poll(&v,w,&out)&&v.stage==PLZ_RTV_REVIEWED);
 write_file(ec,"changed cfg",11);plz_runtime_view_touch(&v,w,200,590);assert(!poll(&v,w,&out)&&v.stage==PLZ_RTV_ERROR&&v.result==PLZ_RT_CHANGED);
 plz_runtime_view_touch(&v,w,200,590);assert(!poll(&v,w,&out)&&v.stage==PLZ_RTV_REVIEWED);plz_runtime_view_touch(&v,w,200,590);assert(poll(&v,w,&out)&&out.kind==PLZ_RUNTIME_DOOM&&v.stage==PLZ_RTV_HANDOFF);
 PlzRuntimeReview before,after;assert(plz_runtime_review_root(root,PLZ_RUNTIME_DOOM,NULL,NULL,NULL,NULL,&before)==PLZ_RT_OK);
 struct stat orig;assert(!stat(dw,&orig));wad[16]=14;write_file(dw,wad,sizeof wad);struct timespec times[2]={orig.st_atim,orig.st_mtim};assert(!utimensat(AT_FDCWD,dw,times,0));
 assert(plz_runtime_review_root(root,PLZ_RUNTIME_DOOM,NULL,NULL,NULL,NULL,&after)==PLZ_RT_OK&&!plz_runtime_review_matches(&before,&after)&&before.marker_size==after.marker_size&&before.marker_mtime==after.marker_mtime);
 wad[16]=0;write_file(dw,wad,sizeof wad);
 wad[32]=99;write_file(dw,wad,sizeof wad);assert(plz_runtime_review_root(root,PLZ_RUNTIME_DOOM,NULL,NULL,NULL,NULL,&out)==PLZ_RT_INVALID_WAD);wad[32]=12;write_file(dw,wad,sizeof wad);
 raw[60]=77;write_file(dn,raw,sizeof raw);assert(plz_runtime_review_root(root,PLZ_RUNTIME_DOOM,NULL,NULL,NULL,NULL,&out)==PLZ_RT_NRO_HASH_MISMATCH);
 assert(!unlink(dn)&&!unlink(dw)&&!unlink(dc)&&!unlink(ec)&&!rmdir(doom));
 plz_runtime_worker_close(w);assert(!unlink(nro)&&!unlink(marker)&&!rmdir(dir)&&!rmdir(switchdir)&&!rmdir(root));puts("PASS runtime worker cancel/generation, touch review, explicit recheck, changed marker reject, one-shot Open, candidate details only");}
