/* SPDX-License-Identifier: ISC
 * Real PNG/JPEG decoder + compiled platform worker on host thread APIs. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "background_worker.h"
#include "icon_fixtures.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
static void path(char*out,const char*root,const char*leaf){assert(snprintf(out,512,"%s/%s",root,leaf)>0);}
static void write_file(const char*p,const void*data,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(data,1,n,f)==n&&!fclose(f));}
static void wait_state(PlzBackgroundWorker*w,PlzBackgroundWorkerState state){for(unsigned i=0;i<1000;i++){if(plz_background_worker_status(w).state==state)return;sleep_ns(2000000);}assert(!"worker timeout");}
int main(void){
 char root[]="/tmp/plz-bg-real-XXXXXX";assert(mkdtemp(root));char themes[512],wii[512],file[512],global[512];path(themes,root,"themes");path(wii,themes,"Wii");assert(!mkdir(themes,0700)&&!mkdir(wii,0700));path(file,wii,"background.png");path(global,root,"background.jpg");write_file(file,png,sizeof png);write_file(global,jpeg,sizeof jpeg);
 PlzBackgroundWorker*w=plz_background_worker_open(root,NULL);assert(w);assert(plz_background_worker_request(w,PLZ_WII,false,NULL,1280,720,false));wait_state(w,PLZ_BG_WORKER_READY);PlzBackground b=plz_background_worker_get(w);assert(b.rgba&&b.w==240&&b.h==720&&b.rgba[0]==12&&b.rgba[1]==99&&b.rgba[2]==220);
 assert(plz_background_worker_status(w).source==PLZ_BG_SOURCE_STYLE);
 const uint8_t*original=b.rgba;assert(plz_background_worker_request(w,PLZ_DS,false,NULL,300,300,false));wait_state(w,PLZ_BG_WORKER_READY);b=plz_background_worker_get(w);assert(b.rgba&&b.w<=300&&b.h<=300&&b.rgba!=original);assert(plz_background_worker_status(w).source==PLZ_BG_SOURCE_GLOBAL);
 assert(plz_background_worker_request(w,PLZ_WII,false,NULL,1280,720,false));assert(plz_background_worker_get(w).rgba==original&&plz_background_worker_status(w).cache_hit);
 write_file(file,"invalid",7);assert(plz_background_worker_request(w,PLZ_WII,false,NULL,1280,720,true));wait_state(w,PLZ_BG_WORKER_READY);assert(plz_background_worker_status(w).source==PLZ_BG_SOURCE_GLOBAL&&plz_background_worker_status(w).rejected_candidate);assert(!unlink(global));assert(plz_background_worker_request(w,PLZ_WII,false,NULL,1280,720,true));wait_state(w,PLZ_BG_WORKER_INVALID);assert(!plz_background_worker_get(w).rgba&&plz_background_worker_status(w).rejected_candidate);assert(!unlink(file));assert(plz_background_worker_request(w,PLZ_WII,false,NULL,1280,720,true));wait_state(w,PLZ_BG_WORKER_MISSING);assert(!plz_background_worker_status(w).rejected_candidate);
 write_file(file,png,sizeof png);assert(plz_background_worker_request(w,PLZ_WII,true,"themes/Wii/background.png",1920,1080,true));wait_state(w,PLZ_BG_WORKER_READY);b=plz_background_worker_get(w);assert(b.rgba&&b.w==360&&b.h==1080&&b.rgba[0]==12);assert(plz_background_worker_status(w).source==PLZ_BG_SOURCE_EXPLICIT);
 char inbox[512],one[512],two[512],four[512],sym[512];path(inbox,themes,"inbox");assert(!mkdir(inbox,0700));path(one,inbox,"wallpaper-1.png");path(two,inbox,"wallpaper-2.png");path(four,inbox,"wallpaper-1.jpg");
 write_file(one,png,sizeof png);write_file(two,jpeg,sizeof jpeg);write_file(four,jpeg,sizeof jpeg);
 assert(plz_background_worker_inbox(w,PLZ_WII,false,1,true,432,243,true));wait_state(w,PLZ_BG_WORKER_READY);assert(plz_background_worker_get(w).rgba[0]==12&&plz_background_worker_status(w).source==PLZ_BG_SOURCE_EXPLICIT);
 assert(plz_background_worker_inbox(w,PLZ_WII,false,4,true,432,243,true));wait_state(w,PLZ_BG_WORKER_READY);
 assert(plz_background_worker_inbox(w,PLZ_WII,false,2,true,432,243,true));wait_state(w,PLZ_BG_WORKER_INVALID);assert(!plz_background_worker_get(w).rgba);
 assert(plz_background_worker_inbox(w,PLZ_WII,false,2,false,432,243,true));wait_state(w,PLZ_BG_WORKER_READY);assert(plz_background_worker_status(w).source==PLZ_BG_SOURCE_STYLE);
 assert(!unlink(two)&&!symlink(file,two));assert(plz_background_worker_inbox(w,PLZ_WII,false,2,true,432,243,true));wait_state(w,PLZ_BG_WORKER_INVALID);assert(!plz_background_worker_get(w).rgba);
 assert(!unlink(two)&&!unlink(one)&&!unlink(four)&&!rmdir(inbox));
 path(sym,wii,"wallpaper-1.png");write_file(sym,png,sizeof png);assert(!symlink(wii,inbox));assert(plz_background_worker_inbox(w,PLZ_WII,false,1,true,432,243,true));wait_state(w,PLZ_BG_WORKER_INVALID);assert(!plz_background_worker_get(w).rgba);assert(!unlink(inbox)&&!unlink(sym));
 plz_background_worker_close(w);assert(!unlink(file)&&!rmdir(wii)&&!rmdir(themes)&&!rmdir(root));puts("PASS real asynchronous PNG/JPEG decode, aspect-fit 720p/1080p, cache reuse, corrupt/missing refresh and custom explicit path");
}
