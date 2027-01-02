/* SPDX-License-Identifier: ISC
 * Recording host worker test: real pthread + deliberate blocked decoder.
 * No claim about native SD scheduling. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "background_worker.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static pthread_t ui;
/* The worker distinguishes inaccessible paths from missing files. Keep the
 * fake decoder paths under a real, accessible temporary root; /root can
 * produce EACCES on unprivileged CI rather than ENOENT. */
static char fixture_root[]="/tmp/plz-wallpaper-XXXXXX";
static char legacy_path[128];
static bool fixture_path(const char *path,const char *suffix){size_t n=strlen(fixture_root);return !strncmp(path,fixture_root,n)&&!strcmp(path+n,suffix);}
static pthread_mutex_t test_lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv=PTHREAD_COND_INITIALIZER;
static bool blocked,release,custom_available=true,legacy_available=true,global_available;
static unsigned calls,active,peak_active;
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
void plz_background_free(PlzBackground*b){free(b->rgba);*b=(PlzBackground){0};}
bool plz_background_load(PlzBackground*b,const char*path,unsigned width,unsigned height){
 assert(!pthread_equal(pthread_self(),ui));pthread_mutex_lock(&test_lock);++calls;++active;if(active>peak_active)peak_active=active;
 unsigned color=0;
 if(fixture_path(path,"/themes/Wii/background.png"))color=1;
 else if(fixture_path(path,"/themes/DS/background.jpg"))color=2;
 else if(fixture_path(path,"/themes/3DS/background.png")){color=3;blocked=true;pthread_cond_broadcast(&cv);while(!release)pthread_cond_wait(&cv,&test_lock);}
 else if(fixture_path(path,"/themes/Switch/background.png"))color=4;
 else if(custom_available&&fixture_path(path,"/themes/Custom/background.png"))color=5;
 else if(fixture_path(path,"/local/wallpaper.png"))color=6;
 else if(legacy_available&&fixture_path(path,"/legacy/wallpaper.jpg"))color=7;
 else if(global_available&&fixture_path(path,"/background.jpeg"))color=8;
 --active;pthread_mutex_unlock(&test_lock);
 if(!color)return false;
 size_t n=(size_t)width*height*4;uint8_t*p=malloc(n);assert(p);memset(p,(int)color,n);*b=(PlzBackground){p,width,height};return true;
}
bool plz_background_load_inbox(PlzBackground*b,const char*root,unsigned slot,unsigned w,unsigned h){
 (void)b;(void)root;(void)slot;(void)w;(void)h;return false;
}
static PlzBackgroundWorkerStatus wait_state(PlzBackgroundWorker*w,PlzBackgroundWorkerState state){
 for(unsigned i=0;i<500;i++){PlzBackgroundWorkerStatus s=plz_background_worker_status(w);assert(s.cached_count<=2&&s.cached_bytes<=PLZ_BACKGROUND_CACHE_BYTES);if(s.state==state)return s;sleep_ns(2000000);}
 PlzBackgroundWorkerStatus s=plz_background_worker_status(w);fprintf(stderr,"worker timeout: wanted=%d actual=%d generation=%llu rejected=%d\n",(int)state,(int)s.state,(unsigned long long)s.generation,(int)s.rejected_candidate);assert(!"worker timeout");return(PlzBackgroundWorkerStatus){0};
}
static void image(PlzBackgroundWorker*w,unsigned color,unsigned width,unsigned height){PlzBackground b=plz_background_worker_get(w);assert(b.rgba&&b.w==width&&b.h==height&&*b.rgba==color&&b.rgba[(size_t)width*height*4-1]==color);}
static void*unblock_later(void*unused){(void)unused;sleep_ns(30000000);pthread_mutex_lock(&test_lock);release=true;pthread_cond_broadcast(&cv);pthread_mutex_unlock(&test_lock);return NULL;}
static unsigned get_calls(void){pthread_mutex_lock(&test_lock);unsigned n=calls;pthread_mutex_unlock(&test_lock);return n;}
static void set_flags(bool custom,bool legacy,bool global){pthread_mutex_lock(&test_lock);custom_available=custom;legacy_available=legacy;global_available=global;pthread_mutex_unlock(&test_lock);}
int main(void){
 ui=pthread_self();assert(mkdtemp(fixture_root));assert(snprintf(legacy_path,sizeof legacy_path,"%s/legacy/wallpaper.jpg",fixture_root)>0);PlzBackgroundWorker*w=plz_background_worker_open(fixture_root,legacy_path);assert(w);
 assert(!plz_background_worker_get(w).rgba);assert(plz_background_worker_request(w,PLZ_WII,false,NULL,320,180,false));wait_state(w,PLZ_BG_WORKER_READY);image(w,1,320,180);
 assert(plz_background_worker_request(w,PLZ_DS,false,NULL,320,180,false));{PlzBackground immediate=plz_background_worker_get(w);assert(!immediate.rgba||*immediate.rgba==2);}wait_state(w,PLZ_BG_WORKER_READY);image(w,2,320,180);
 unsigned before=get_calls();assert(plz_background_worker_request(w,PLZ_WII,false,NULL,320,180,false));assert(plz_background_worker_status(w).cache_hit);image(w,1,320,180);assert(get_calls()==before);
 /* Block decoder completely. Render-side request/get/status must still return. */
 assert(plz_background_worker_request(w,PLZ_3DS,false,NULL,320,180,false));
 pthread_mutex_lock(&test_lock);while(!blocked)pthread_cond_wait(&cv,&test_lock);pthread_mutex_unlock(&test_lock);
 assert(!plz_background_worker_get(w).rgba);assert(plz_background_worker_request(w,PLZ_DS,false,NULL,320,180,false));image(w,2,320,180);assert(plz_background_worker_status(w).cache_hit);
 assert(plz_background_worker_request(w,PLZ_SWITCH,false,NULL,320,180,false));assert(!plz_background_worker_get(w).rgba);
 pthread_mutex_lock(&test_lock);release=true;pthread_cond_broadcast(&cv);pthread_mutex_unlock(&test_lock);
 PlzBackgroundWorkerStatus s=wait_state(w,PLZ_BG_WORKER_READY);assert(s.discarded>=1);image(w,4,320,180);
 before=get_calls();assert(plz_background_worker_request(w,PLZ_SWITCH,false,NULL,320,180,false));image(w,4,320,180);assert(get_calls()==before);
 assert(plz_background_worker_request(w,PLZ_SWITCH,false,NULL,320,180,true));wait_state(w,PLZ_BG_WORKER_READY);image(w,4,320,180);assert(get_calls()>before);
 assert(plz_background_worker_request(w,PLZ_WII,true,"local/wallpaper.png",320,180,false));wait_state(w,PLZ_BG_WORKER_READY);image(w,6,320,180);
 assert(plz_background_worker_request(w,PLZ_WII,true,NULL,320,180,false));wait_state(w,PLZ_BG_WORKER_READY);image(w,5,320,180);
 set_flags(false,true,false);assert(plz_background_worker_request(w,PLZ_SWITCH_2,true,NULL,320,180,false));wait_state(w,PLZ_BG_WORKER_READY);image(w,7,320,180);
 set_flags(false,false,true);assert(plz_background_worker_request(w,PLZ_SWITCH_2,false,NULL,320,180,false));wait_state(w,PLZ_BG_WORKER_READY);image(w,8,320,180);
 set_flags(false,false,false);assert(plz_background_worker_request(w,PLZ_SWITCH_2,false,NULL,320,180,true));wait_state(w,PLZ_BG_WORKER_MISSING);assert(!plz_background_worker_get(w).rgba);
 assert(!plz_background_worker_request(w,PLZ_WII,true,"../../outside.png",320,180,false));assert(plz_background_worker_status(w).state==PLZ_BG_WORKER_INVALID&&!plz_background_worker_get(w).rgba);
 assert(!plz_background_worker_request(w,PLZ_WII,true,"/outside.png",320,180,false));assert(!plz_background_worker_request(w,PLZ_WII,false,NULL,2049,10,false));
 /* 16 MiB image evicts old cache, not unbounded retained allocations. */
 assert(plz_background_worker_request(w,PLZ_WII,false,NULL,2048,2048,false));s=wait_state(w,PLZ_BG_WORKER_READY);assert(s.cached_count==1&&s.cached_bytes==PLZ_BACKGROUND_CACHE_BYTES);image(w,1,2048,2048);
 assert(plz_background_worker_request(w,PLZ_DS,false,NULL,2048,2048,false));s=wait_state(w,PLZ_BG_WORKER_READY);assert(s.cached_count==1&&s.cached_bytes==PLZ_BACKGROUND_CACHE_BYTES);image(w,2,2048,2048);
 assert(peak_active==1);plz_background_worker_close(w);
 /* Close joins an in-flight decode rather than letting it survive hot reload. */
 pthread_mutex_lock(&test_lock);blocked=false;release=false;pthread_mutex_unlock(&test_lock);
 w=plz_background_worker_open(fixture_root,NULL);assert(w&&plz_background_worker_request(w,PLZ_3DS,false,NULL,320,180,false));
 pthread_mutex_lock(&test_lock);while(!blocked)pthread_cond_wait(&cv,&test_lock);pthread_mutex_unlock(&test_lock);
 pthread_t unblock;assert(!pthread_create(&unblock,NULL,unblock_later,NULL));plz_background_worker_close(w);assert(!pthread_join(unblock,NULL));assert(!active);assert(!rmdir(fixture_root));
 puts("PASS async wallpaper worker: no UI decoder, blocked stale generation, latest-key binding, 2-slot LRU, 16 MiB budget, path priorities, forced reload, missing fallback and joined shutdown");
}
