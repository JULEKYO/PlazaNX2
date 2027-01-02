/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "album_art.h"
#include "album_art_worker.h"
#include "switch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include <time.h>
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
static atomic_bool block_first,entered,release_first;
PlzAlbumState __real_plz_album_read(const char*,const char*,PlzAlbumThumb*);
PlzAlbumState __wrap_plz_album_read(const char*r,const char*p,PlzAlbumThumb*t){
 if(atomic_load(&block_first)&&!strcmp(p,"Music/A.mp3")){atomic_store(&entered,true);while(!atomic_load(&release_first))sleep_ns(1000000);}
 return __real_plz_album_read(r,p,t);
}
static void color(const PlzAlbumThumb*t,unsigned channel){assert(t->w&&t->h&&t->w<=96&&t->h<=96);const uint8_t*p=t->rgba+((t->h/2)*t->w+t->w/2)*4;assert(p[channel]>210&&p[(channel+1)%3]<45&&p[3]==255);}
static PlzAlbumThumb*wait_thumb(PlzAlbumWorker*w){for(unsigned i=0;i<2000;i++){PlzAlbumThumb*t=plz_album_worker_take(w);if(t)return t;sleep_ns(1000000);}assert(!"worker timeout");return NULL;}
int main(int argc,char**argv){
 assert(argc==2);const char*r=argv[1];PlzAlbumThumb*t=calloc(1,sizeof *t);assert(t);
 assert(plz_album_read(r,"Music/A.mp3",t)==PLZ_ART_READY);assert(t->w==96&&t->h==64);color(t,0);
 assert(plz_album_read(r,"Music/B.flac",t)==PLZ_ART_READY);assert(t->w==64&&t->h==96);color(t,1);
 assert(plz_album_read(r,"Music/NoCover.flac",t)==PLZ_ART_NONE&&!t->w);
 assert(plz_album_read(r,"Music/Oversize.flac",t)==PLZ_ART_UNSUPPORTED&&!t->w);
 assert(plz_album_read(r,"Music/Bad.mp3",t)==PLZ_ART_UNSUPPORTED&&!t->w);
 assert(plz_album_read(r,"Music/Link.mp3",t)==PLZ_ART_NONE&&!t->w);
 assert(plz_album_read(r,"Music/alias/A.mp3",t)==PLZ_ART_NONE&&!t->w);
 assert(!plz_album_relative_allowed("Music/../save.mp3"));assert(!plz_album_relative_allowed("switch/Plaza-NX2/music-other/secret.mp3"));
 assert(!plz_album_relative_allowed("Music/.hidden.mp3"));assert(!plz_album_relative_allowed("switch/Plaza-NX2/config/secret.mp3"));
 free(t);
 PlzAlbumWorker*w=plz_album_worker_open(r);assert(w);atomic_store(&block_first,true);
 assert(plz_album_worker_request(w,"Music/A.mp3",1));for(unsigned i=0;i<1000&&!atomic_load(&entered);i++)sleep_ns(1000000);assert(atomic_load(&entered));
 assert(plz_album_worker_request(w,"Music/B.flac",2));atomic_store(&release_first,true);
 t=wait_thumb(w);assert(t->generation==2&&!strcmp(t->relative,"Music/B.flac")&&t->state==PLZ_ART_READY);color(t,1);free(t);
 /* Request then explicit cancel; old in-flight result cannot publish. */
 atomic_store(&release_first,false);atomic_store(&entered,false);assert(plz_album_worker_request(w,"Music/A.mp3",3));for(unsigned i=0;i<1000&&!atomic_load(&entered);i++)sleep_ns(1000000);assert(atomic_load(&entered));plz_album_worker_cancel(w);atomic_store(&release_first,true);sleep_ns(100000000);assert(!plz_album_worker_take(w));
 assert(plz_album_worker_request(w,"Music/NoCover.flac",4));t=wait_thumb(w);assert(t->generation==4&&t->state==PLZ_ART_NONE&&!t->w);free(t);plz_album_worker_close(w);
 puts("PASS actual APIC PNG and FLAC PICTURE JPEG pixels, aspect, strict dimensions/paths/corruption, selected worker replacement and cancellation never publish stale cover");
}
