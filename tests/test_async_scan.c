/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include "artwork_cache.h"
#include <assert.h>
#include <dirent.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <switch.h>
static pthread_t main_thread;
static atomic_uint worker_dirs,main_dirs,joins,cached_source_reads;
static atomic_bool allow_main_directory;
DIR*__real_opendir(const char*);DIR*__real_fdopendir(int);
static void record_dir(void){if(pthread_equal(pthread_self(),main_thread)){assert(atomic_load(&allow_main_directory));atomic_fetch_add(&main_dirs,1);}else atomic_fetch_add(&worker_dirs,1);}
DIR*__wrap_opendir(const char*p){record_dir();return __real_opendir(p);}
DIR*__wrap_fdopendir(int fd){record_dir();return __real_fdopendir(fd);}
bool __real_plz_nro_metadata_read(const char*,PlzNroMetadata*,unsigned char*,size_t,size_t*);
bool __wrap_plz_nro_metadata_read(const char*p,PlzNroMetadata*out,unsigned char*icon,size_t cap,size_t*n){if(strstr(p,"Cached.nro"))atomic_fetch_add(&cached_source_reads,1);return __real_plz_nro_metadata_read(p,out,icon,cap,n);}
static void*start(void*arg){Thread*t=arg;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*stack,size_t bytes,int priority,int cpu){(void)stack;(void)bytes;(void)priority;(void)cpu;t->entry=fn;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}
Result threadWaitForExit(Thread*t){Result r=(Result)pthread_join(t->id,NULL);atomic_fetch_add(&joins,1);return r;}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t ns){if(ns>0){struct timespec t={ns/1000000000,ns%1000000000};nanosleep(&t,NULL);}}
static void path(char*out,const char*a,const char*b){assert(snprintf(out,2048,"%s/%s",a,b)>0);}
static void put(const char*p,const void*d,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(d,1,n,f)==n&&!fclose(f));}
static void make_apps(const char*sw,unsigned n,bool remove_files){unsigned char nro[128]={0};memcpy(nro+16,"NRO0",4);nro[24]=128;char name[40],p[2048];for(unsigned i=0;i<n;i++){snprintf(name,sizeof name,"app%03u.nro",i);path(p,sw,name);if(remove_files)assert(!unlink(p));else put(p,nro,sizeof nro);}}
static void wait_full(PlzSession*s){for(unsigned n=0;n<2000;n++){plz_session_tick(s,0);PlzScanStats x=plz_session_scan_stats(s);assert(x.candidates==0);if(x.visited>=64){assert(x.visited<=75);return;}svcSleepThread(1000000);}assert(!"worker did not fill bounded queue");}
static void complete(PlzSession*s,unsigned budget){for(unsigned n=0;n<5000;n++){plz_session_tick(s,budget);if(plz_session_scan_state(s)!=PLZ_SCAN_ACTIVE)return;svcSleepThread(1000000);}assert(!"scan timeout");}
static void le(unsigned char*p,uint64_t v,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(v>>(i*8));}
static void reused_metadata(void){
 char tmp[]="/tmp/plz-async-cache-XXXXXX";assert(mkdtemp(tmp));char sd[2048],sw[2048],root[2048],cfg[2048],file[2048],cache[2048],dir[2048];
 path(sd,tmp,"sd");assert(!mkdir(sd,0700));path(sw,sd,"switch");assert(!mkdir(sw,0700));path(root,sw,"Plaza-NX2");assert(!mkdir(root,0700));path(cfg,root,"config");assert(!mkdir(cfg,0700));path(file,sw,"Cached.nro");
 size_t n=128+56+0x4000;unsigned char*raw=calloc(1,n+1);assert(raw);memcpy(raw+16,"NRO0",4);le(raw+24,128,4);unsigned char*a=raw+128;memcpy(a,"ASET",4);le(a+24,56,8);le(a+32,0x4000,8);unsigned char*m=a+56;memcpy(m,"Actual cached name",18);memcpy(m+0x200,"Actual publisher",16);memcpy(m+0x3060,"1.0",3);put(file,raw,n);
 PlzNroMetadata source;assert(__real_plz_nro_metadata_read(file,&source,NULL,0,NULL)&&!strcmp(source.name,"Actual cached name"));
 PlzEntry e={0};strcpy(e.path,"sdmc:/switch/Cached.nro");strcpy(e.name,source.name);strcpy(e.publisher,source.publisher);strcpy(e.version,source.version);e.kind=PLZ_HOME_BREW;e.icon_available=source.icon_available;
 atomic_store(&allow_main_directory,true);assert(!plz_artwork_cache_open_readonly(root,sd));PlzArtworkCache*writer=plz_artwork_cache_open(root,sd,8);PlzArtworkToken token;assert(writer&&plz_artwork_cache_source(writer,&e,&token)&&plz_artwork_cache_store_metadata(writer,&e,&token));atomic_store(&allow_main_directory,false);
 unsigned before=atomic_load(&cached_source_reads);PlzSession*s=plz_session_new(sd,cfg,32);assert(s);complete(s,8);
 const PlzEntry*actual=plz_entry_find(plz_session_library(s),e.path);assert(actual&&!strcmp(actual->name,e.name)&&!strcmp(actual->publisher,e.publisher)&&actual->icon_available==e.icon_available&&plz_session_scan_stats(s).metadata_cache_hits==1&&atomic_load(&cached_source_reads)==before);
 /* Explicit refresh bypasses cache even when source stamp unchanged. */
 assert(plz_session_rescan(s));complete(s,8);assert(plz_session_scan_stats(s).metadata_cache_hits==0&&atomic_load(&cached_source_reads)==before+1);plz_session_free(s);
 /* Size changed; a new initial scan cannot reuse the old cache. */
 put(file,raw,n+1);s=plz_session_new(sd,cfg,32);assert(s);complete(s,8);assert(plz_session_scan_stats(s).metadata_cache_hits==0&&atomic_load(&cached_source_reads)==before+2);plz_session_free(s);
 atomic_store(&allow_main_directory,true);assert(plz_artwork_cache_clear(writer));plz_artwork_cache_close(writer);path(cache,root,"cache");path(dir,cache,"artwork-v2");assert(!rmdir(dir)&&!rmdir(cache));atomic_store(&allow_main_directory,false);free(raw);assert(!unlink(file)&&!rmdir(cfg)&&!rmdir(root)&&!rmdir(sw)&&!rmdir(sd)&&!rmdir(tmp));
}
static void background_index(void){
 char tmp[]="/tmp/plz-async-background-XXXXXX";assert(mkdtemp(tmp));char sd[2048],cfg[2048],outer[2048],inner[2048],nro[2048],marker[2048],library[2048];path(sd,tmp,"sd");path(cfg,tmp,"cfg");assert(!mkdir(sd,0700)&&!mkdir(cfg,0700));path(outer,sd,"External Apps");path(inner,outer,"Tools");assert(!mkdir(outer,0700)&&!mkdir(inner,0700));path(nro,inner,"External.nro");unsigned char raw[128]={0};memcpy(raw+16,"NRO0",4);raw[24]=128;put(nro,raw,sizeof raw);
 atomic_store(&allow_main_directory,false);PlzSession*s=plz_session_new(sd,cfg,16);assert(s);complete(s,8);assert(plz_session_background_refresh(s));complete(s,8);assert(plz_entry_find(plz_session_library(s),"sdmc:/External Apps/Tools/External.nro")&&plz_session_scan_stats(s).checkpoint_index_complete);path(marker,cfg,"scan-background.v1");assert(access(marker,F_OK)!=0);assert(plz_session_save(s)==PLZ_CONFIG_OK);for(unsigned n=0;n<2000&&access(marker,F_OK)!=0;n++)svcSleepThread(1000000);assert(access(marker,F_OK)==0);plz_session_free(s);
 s=plz_session_new(sd,cfg,16);assert(s);complete(s,8);unsigned before=atomic_load(&worker_dirs);assert(plz_session_background_refresh(s));complete(s,8);PlzScanStats x=plz_session_scan_stats(s);assert(x.checkpoint_skipped&&x.directory_stamp_checks==2&&x.visited==0&&atomic_load(&worker_dirs)==before);plz_session_free(s);
 path(library,cfg,"plz-library.v1");assert(!unlink(marker)&&!unlink(library)&&!unlink(nro)&&!rmdir(inner)&&!rmdir(outer)&&!rmdir(sd)&&!rmdir(cfg)&&!rmdir(tmp));puts("PASS background marker persisted by worker, unchanged nested directories stat-only and zero directory enumeration");
}

static void selected_refresh(void){
 char tmp[]="/tmp/plz-selected-refresh-XXXXXX";assert(mkdtemp(tmp));char sd[2048],cfg[2048],outer[2048],nro[2048],bad[2048],link[2048],marker[2048],library[2048];
 path(sd,tmp,"sd");path(cfg,tmp,"cfg");assert(!mkdir(sd,0700)&&!mkdir(cfg,0700));path(outer,sd,"Manual Apps");assert(!mkdir(outer,0700));path(nro,outer,"Manual.nro");path(bad,outer,"Broken.nro");path(link,outer,"Link.nro");
 const char*id="sdmc:/Manual Apps/Manual.nro";
 PlzSession*s=plz_session_new(sd,cfg,4);assert(s);complete(s,8);assert(!plz_entry_count(plz_session_library(s)));
 unsigned char raw[128+56+0x4000]={0};memcpy(raw+16,"NRO0",4);le(raw+24,128,4);unsigned char*a=raw+128;memcpy(a,"ASET",4);le(a+24,56,8);le(a+32,0x4000,8);memcpy(a+56,"Manual App",10);memcpy(a+56+0x200,"Original publisher",18);memcpy(a+56+0x3060,"1.0",3);put(nro,raw,sizeof raw);
 path(marker,outer,".Manual.nro.star");put(marker,"",0);put(bad,"not an nro",10);assert(!symlink(nro,link));
 unsigned before=atomic_load(&worker_dirs);assert(!plz_session_refresh_selected_nro(s,"sdmc:/Nintendo/secret.nro"));assert(!plz_session_refresh_selected_nro(s,"sdmc:/switch/Plaza-NX2/update-inbox/evil.nro"));assert(!plz_session_refresh_selected_nro(s,"sdmc:/Manual Apps/no.txt"));
 assert(plz_session_refresh_selected_nro(s,id));assert(!plz_session_refresh_selected_nro(s,id));complete(s,8);
 PlzScanStats x=plz_session_scan_stats(s);assert(x.visited==1&&x.candidates==1&&x.directories_opened==0&&atomic_load(&worker_dirs)==before);
 PlzLibrary*l=plz_session_library(s);const PlzEntry*e=plz_entry_find(l,id);assert(e&&!strcmp(e->name,"Manual App")&&e->favourite&&plz_entry_count(l)==1);
 uint32_t folder=0;assert(plz_folder_create(l,"My Tools",0,&folder)==PLZ_OK&&plz_entry_folder(l,id,folder)==PLZ_OK);assert(plz_session_save(s)==PLZ_CONFIG_OK);
 memcpy(a+56,"Renamed App",11);put(nro,raw,sizeof raw);assert(plz_session_refresh_selected_nro(s,id));complete(s,8);e=plz_entry_find(l,id);assert(e&&!strcmp(e->name,"Renamed App")&&e->favourite&&e->folder==folder&&plz_entry_count(l)==1);
 assert(plz_session_refresh_selected_nro(s,"sdmc:/Manual Apps/Broken.nro"));complete(s,8);assert(plz_session_scan_reason(s,"sdmc:/Manual Apps/Broken.nro")==PLZ_SCAN_REASON_MALFORMED&&!plz_entry_find(l,"sdmc:/Manual Apps/Broken.nro"));
 assert(plz_session_refresh_selected_nro(s,"sdmc:/Manual Apps/Link.nro"));complete(s,8);assert(plz_session_scan_reason(s,"sdmc:/Manual Apps/Link.nro")==PLZ_SCAN_REASON_PROTECTED&&!plz_entry_find(l,"sdmc:/Manual Apps/Link.nro"));
 assert(atomic_load(&worker_dirs)==before);assert(plz_session_save(s)==PLZ_CONFIG_OK);plz_session_free(s);
 s=plz_session_new(sd,cfg,4);assert(s);complete(s,8);e=plz_entry_find(plz_session_library(s),id);assert(e&&e->favourite&&e->folder==folder&&!strcmp(e->name,"Renamed App"));plz_session_free(s);
 path(library,cfg,"plz-library.v1");assert(!unlink(library));path(library,cfg,"plz-library.v1.bak");(void)unlink(library);
 assert(!unlink(marker)&&!unlink(nro)&&!unlink(bad)&&!unlink(link)&&!rmdir(outer)&&!rmdir(sd)&&!rmdir(cfg)&&!rmdir(tmp));puts("PASS selected NRO worker: one file, no directory walk, metadata, favorite/folder/persistence, malformed/protected/symlink exclusion");
}
int main(void){
 main_thread=pthread_self();char tmp[]="/tmp/plz-async-scan-XXXXXX";assert(mkdtemp(tmp));char sd[2048],cfg[2048],sw[2048],p[2048],marker[2048],nup_path[2048];path(sd,tmp,"sd");path(cfg,tmp,"cfg");assert(!mkdir(sd,0700)&&!mkdir(cfg,0700));path(sw,sd,"switch");assert(!mkdir(sw,0700));make_apps(sw,160,false);
 PlzSession*s=plz_session_new(sd,cfg,512);assert(s&&plz_session_scan_state(s)==PLZ_SCAN_ACTIVE);wait_full(s);assert(!plz_entry_count(plz_session_library(s))&&atomic_load(&worker_dirs)>0&&!atomic_load(&main_dirs));
 /* Restart while producer is blocked by backpressure. Discard old queue and
    never publish old generation records into the replacement library. */
 make_apps(sw,160,true);unsigned char nro[128]={0};memcpy(nro+16,"NRO0",4);nro[24]=128;path(p,sw,"Replacement.nro");put(p,nro,sizeof nro);path(marker,sw,".Replacement.nro.star");put(marker,"",0);
 unsigned char nup[128]={0};memcpy(nup,"NUP\1",4);nup[4]=128;nup[6]=1;nup[8]=128;nup[16]=16;nup[56]=144;nup[64]=160;nup[72]=1;path(nup_path,sd,"Split.nup.001");put(nup_path,nup,sizeof nup);
 assert(plz_session_rescan(s));complete(s,1);assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&plz_entry_count(plz_session_library(s))==2&&plz_session_scan_stats(s).candidates==2);
 assert(plz_entry_find(plz_session_library(s),"sdmc:/switch/Replacement.nro")->favourite);
 assert(plz_entry_favourite(plz_session_library(s),"sdmc:/switch/Replacement.nro",false)==PLZ_OK&&plz_session_import_hbmenu_favourites(s)==1);
 assert(!plz_entry_find(plz_session_library(s),"sdmc:/switch/app000.nro"));assert(plz_entry_find(plz_session_library(s),"sdmc:/Split.nup.001")->kind==PLZ_NUP_INVENTORY);
 make_apps(sw,160,false);assert(plz_session_rescan(s));wait_full(s);plz_session_tick(s,1000);assert(plz_session_scan_stats(s).candidates<=32&&plz_session_scan_stats(s).candidates>0);
 complete(s,8);assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&plz_entry_count(plz_session_library(s))==162&&plz_session_scan_stats(s).candidates==162);
 assert(plz_session_rescan(s));wait_full(s);plz_session_stop_scan(s);assert(plz_session_scan_state(s)==PLZ_SCAN_CANCELLED&&atomic_load(&joins)==1);
 assert(plz_session_rescan(s));complete(s,16);assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&plz_entry_count(plz_session_library(s))==162);plz_session_free(s);assert(atomic_load(&joins)==2&&!atomic_load(&main_dirs));
 /* Explicit read-only recovery still runs the existing synchronous path. */
 atomic_store(&allow_main_directory,true);s=plz_session_new_mode(sd,cfg,512,true);assert(s);complete(s,16);assert(plz_entry_count(plz_session_library(s))==161&&atomic_load(&main_dirs)>0&&atomic_load(&joins)==2&&!plz_session_import_hbmenu_favourites(s));plz_session_free(s);
 make_apps(sw,160,true);assert(!unlink(p)&&!unlink(marker)&&!unlink(nup_path)&&!rmdir(sw)&&!rmdir(sd)&&!rmdir(cfg)&&!rmdir(tmp));
 reused_metadata();background_index();selected_refresh();
 puts("PASS actual worker filesystem traversal off main, bounded queue/backpressure, generation replacement, capped consumption, cancellation/join, read-only recovery");
}
