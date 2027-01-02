/* SPDX-License-Identifier: ISC — synthetic ordinary SD fixture; no real user data. */
#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include <switch.h>
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static pthread_t main_thread;
static atomic_uint dirs,main_dirs,source_opens,metadata_reads,read_calls;
static atomic_ullong read_bytes;
static atomic_bool measure;
static uint64_t now(clockid_t type){struct timespec t;assert(!clock_gettime(type,&t));return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
DIR*__real_opendir(const char*);DIR*__real_fdopendir(int);
static void dir_count(void){if(atomic_load(&measure)){atomic_fetch_add(&dirs,1);if(pthread_equal(pthread_self(),main_thread))atomic_fetch_add(&main_dirs,1);}}
DIR*__wrap_opendir(const char*p){assert(!atomic_load(&measure)||!strstr(p,"/Nintendo/"));dir_count();return __real_opendir(p);}
DIR*__wrap_fdopendir(int fd){dir_count();return __real_fdopendir(fd);}
int __real_open(const char*,int,...);
int __wrap_open(const char*p,int flags,...){if(atomic_load(&measure)){assert(!strstr(p,"/Nintendo/"));size_t n=strlen(p);if(n>=4&&!strcmp(p+n-4,".nro"))atomic_fetch_add(&source_opens,1);}if(flags&O_CREAT){va_list a;va_start(a,flags);mode_t mode=(mode_t)va_arg(a,int);va_end(a);return __real_open(p,flags,mode);}return __real_open(p,flags);}
size_t __real_fread(void*,size_t,size_t,FILE*);
size_t __wrap_fread(void*p,size_t n,size_t count,FILE*f){size_t got=__real_fread(p,n,count,f);if(atomic_load(&measure)){atomic_fetch_add(&read_calls,1);atomic_fetch_add(&read_bytes,n*got);}return got;}
bool __real_plz_nro_metadata_read(const char*,PlzNroMetadata*,unsigned char*,size_t,size_t*);
bool __wrap_plz_nro_metadata_read(const char*p,PlzNroMetadata*m,unsigned char*i,size_t c,size_t*n){if(atomic_load(&measure))atomic_fetch_add(&metadata_reads,1);return __real_plz_nro_metadata_read(p,m,i,c,n);}
static void*start(void*arg){Thread*t=arg;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*stack,size_t bytes,int priority,int cpu){(void)stack;(void)bytes;(void)priority;(void)cpu;t->entry=fn;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t ns){if(ns>0){struct timespec t={ns/1000000000,ns%1000000000};nanosleep(&t,NULL);}}
static void path(char*out,const char*a,const char*b){assert(snprintf(out,2048,"%s/%s",a,b)>0);}
static void put(const char*p,const void*d,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(d,1,n,f)==n&&!fclose(f));}
static void le(unsigned char*p,uint64_t v,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(v>>(i*8));}
static void fixture(const char*sw,unsigned n,unsigned candidates,bool remove){char file[2048],name[64];unsigned char raw[128+56+0x4000]={0};memcpy(raw+16,"NRO0",4);le(raw+24,128,4);unsigned char*a=raw+128;memcpy(a,"ASET",4);le(a+24,56,8);le(a+32,0x4000,8);memcpy(a+56+0x200,"Synthetic publisher",20);memcpy(a+56+0x3060,"1.0",3);
 for(unsigned i=0;i<n;i++){snprintf(name,sizeof name,i<candidates?"Sample%05u.nro":"Asset%05u.txt",i);path(file,sw,name);if(remove){assert(!unlink(file));continue;}if(i<candidates){snprintf((char*)a+56,96,"Synthetic %05u",i);put(file,raw,sizeof raw);}else put(file,"fixture",7);}
}
static void counters_reset(void){atomic_store(&dirs,0);atomic_store(&main_dirs,0);atomic_store(&source_opens,0);atomic_store(&metadata_reads,0);atomic_store(&read_calls,0);atomic_store(&read_bytes,0);atomic_store(&measure,true);}
static uint64_t hash_text(uint64_t h,const char*s){for(;*s;s++)h=(h^(unsigned char)*s)*UINT64_C(1099511628211);return h;}
static uint64_t verify(PlzSession*s,unsigned n,bool warm){PlzLibrary*l=plz_session_library(s);assert(plz_entry_count(l)==n);uint64_t h=UINT64_C(14695981039346656037);for(unsigned i=0;i<n;i++){char id[96],upper[96],name[96];snprintf(id,sizeof id,"sdmc:/switch/Sample%05u.nro",i);snprintf(upper,sizeof upper,"SDMC:/SWITCH/SAMPLE%05u.NRO",i);snprintf(name,sizeof name,"Synthetic %05u",i);const PlzEntry*e=plz_entry_find(l,id);assert(e&&e==plz_entry_find(l,upper)&&!strcmp(e->name,name)&&e->kind==PLZ_HOME_BREW);if(warm&&i==0)assert(e->favourite&&!strcmp(e->alias,"Saved alias"));h=hash_text(hash_text(h,e->path),e->name);}assert(!plz_entry_find(l,"sdmc:/Nintendo/Protected.nro"));return h;}
static PlzSession* measure_scan(const char*sd,const char*cfg,unsigned count,unsigned n,bool warm){
 counters_reset();uint64_t begin=now(CLOCK_MONOTONIC);PlzSession*s=plz_session_new(sd,cfg,PLZ_LIBRARY_MAX);uint64_t ready=now(CLOCK_MONOTONIC)-begin;assert(s);size_t cached=plz_entry_count(plz_session_library(s));assert(cached==(warm?n:0));uint64_t first=cached?ready:0,cpu=0,peak=0;unsigned steps=0;
 while(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE){assert(++steps<20000);uint64_t cpu_start=now(CLOCK_THREAD_CPUTIME_ID),start=now(CLOCK_MONOTONIC);plz_session_tick(s,32);uint64_t end=now(CLOCK_MONOTONIC),elapsed=end-start;cpu+=now(CLOCK_THREAD_CPUTIME_ID)-cpu_start;if(elapsed>peak)peak=elapsed;if(!first&&plz_entry_count(plz_session_library(s)))first=end-begin;if(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE)svcSleepThread(1000000);}
 uint64_t complete=now(CLOCK_MONOTONIC)-begin;atomic_store(&measure,false);PlzScanStats x=plz_session_scan_stats(s);assert(plz_session_scan_state(s)==PLZ_SCAN_DONE&&x.candidates==n&&atomic_load(&main_dirs)==0);uint64_t h=verify(s,n,warm);
 printf("entries=%u apps=%u %s cached=%zu init_ms=%.3f usable_ms=%.3f complete_ms=%.3f consume_cpu_ms=%.3f largest_tick_ms=%.3f visited=%llu dirs=%u source_opens=%u metadata_reads=%u fread_calls=%u fread_bytes=%llu hash=%016llx\n",count,n,warm?"warm":"cold",cached,ready/1e6,first/1e6,complete/1e6,cpu/1e6,peak/1e6,(unsigned long long)x.visited,atomic_load(&dirs),atomic_load(&source_opens),atomic_load(&metadata_reads),atomic_load(&read_calls),atomic_load(&read_bytes),(unsigned long long)h);fflush(stdout);return s;
}
int main(void){main_thread=pthread_self();unsigned counts[]={500,5000,10000};for(unsigned k=0;k<3;k++){
 unsigned n=counts[k],apps=n*2/5;char tmp[]="/tmp/plz-identity-bench-XXXXXX";assert(mkdtemp(tmp));char sd[2048],cfg[2048],sw[2048],protected[2048],secret[2048],file[2048];path(sd,tmp,"sd");path(cfg,tmp,"cfg");assert(!mkdir(sd,0700)&&!mkdir(cfg,0700));path(sw,sd,"switch");path(protected,sd,"Nintendo");assert(!mkdir(sw,0700)&&!mkdir(protected,0700));path(secret,protected,"Protected.nro");put(secret,"not a real program",18);fixture(sw,n,apps,false);
 PlzSession*s=measure_scan(sd,cfg,n,apps,false);PlzLibrary*l=plz_session_library(s);assert(plz_entry_favourite(l,"sdmc:/switch/Sample00000.nro",true)==PLZ_OK&&plz_entry_alias(l,"sdmc:/switch/Sample00000.nro","Saved alias")==PLZ_OK&&plz_session_save(s)==PLZ_CONFIG_OK);plz_session_free(s);
 s=measure_scan(sd,cfg,n,apps,true);char launch[1024];assert(plz_session_homebrew_path(s,"sdmc:/switch/Sample00000.nro",launch,sizeof launch));path(file,sw,"Sample00000.nro");put(file,"malformed",9);assert(!plz_session_homebrew_path(s,"sdmc:/switch/Sample00000.nro",launch,sizeof launch));assert(plz_session_refresh_selected_nro(s,"sdmc:/switch/Sample00000.nro"));while(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE){plz_session_tick(s,32);svcSleepThread(1000000);}assert(plz_session_scan_reason(s,"sdmc:/switch/Sample00000.nro")==PLZ_SCAN_REASON_MALFORMED);plz_session_free(s);
 fixture(sw,n,apps,true);path(file,cfg,"plz-library.v1");assert(!unlink(file)&&!unlink(secret)&&!rmdir(protected)&&!rmdir(sw)&&!rmdir(sd)&&!rmdir(cfg)&&!rmdir(tmp));
}puts("PASS exact discovered identities, case folding, preserved user alias/favourite, protected exclusion and current header invalidation");}
