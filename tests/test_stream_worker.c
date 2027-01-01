#define _POSIX_C_SOURCE 200809L
/* SPDX-License-Identifier: ISC — host threading model, no real device API */
#include <switch.h>
#include "../src/platform/stream_worker.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>
static void*start(void*p){Thread*t=p;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*entry)(void*),void*arg,void*stack,size_t size,int priority,int cpu){(void)stack;(void)size;(void)priority;(void)cpu;t->entry=entry;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t n){if(n>0){struct timespec t={n/1000000000,n%1000000000};nanosleep(&t,NULL);}}
static void le32(unsigned char*p,unsigned v){for(unsigned i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static void fixture(const char *path,unsigned char tweak){
 unsigned char b[128+56+0x4000]={0};memcpy(b+16,"NRO0",4);le32(b+24,128);
 b[0]=tweak;memcpy(b+128,"ASET",4);le32(b+128+24,56);le32(b+128+32,0x4000);
 strcpy((char*)b+128+56,"Super Moonlight NX2");strcpy((char*)b+128+56+0x200,"Azkali / UnderwaterOverground / David Kalil Braga");strcpy((char*)b+128+56+0x3060,"1.0.0");
 FILE*f=fopen(path,"wb");assert(f);assert(fwrite(b,1,sizeof b,f)==sizeof b);assert(!fclose(f));
}
static PlzStreamSnapshot wait(PlzStreamWorker*w,PlzStreamWorkState state){
 PlzStreamSnapshot s={0};
 for(unsigned i=0;i<300;i++){plz_stream_worker_poll(w,&s);if(s.state==state)return s;svcSleepThread(10000000);}
 fprintf(stderr,"timeout in worker state %d wanted %d\n",s.state,state);abort();
}
static bool abort_hash(void*x){(void)x;return false;}
int main(void){
 char d[]="/tmp/plz-stream-worker-XXXXXX";assert(mkdtemp(d));assert(!chdir(d));assert(!mkdir("switch",0700));assert(!mkdir("switch/moonlight-nx2",0700));const char*path="switch/moonlight-nx2/moonlight-nx2.nro";
 fixture(path,0);
 PlzStreamCandidate trash;assert(plz_stream_probe_cancellable(d,0,&trash,abort_hash,NULL)==PLZ_STREAM_CHANGED);
 PlzStreamWorker*w=plz_stream_worker_open(d);assert(w);assert(plz_stream_worker_refresh(w));assert(!plz_stream_worker_refresh(w));
 PlzStreamSnapshot s=wait(w,PLZ_STREAM_WORK_LIST);assert(s.checked==4&&s.rows[0].state==PLZ_STREAM_CANDIDATE&&s.rows[1].state==PLZ_STREAM_MISSING);
 assert(!plz_stream_worker_confirm(w,s.generation,0,false));assert(!plz_stream_worker_confirm(w,s.generation+1,0,true));assert(!plz_stream_worker_confirm(w,s.generation,1,true));
 PlzStreamHandoff h;assert(!plz_stream_worker_take(w,s.generation,&h));assert(plz_stream_worker_confirm(w,s.generation,0,true));(void)wait(w,PLZ_STREAM_WORK_PREPARED);
 assert(plz_stream_worker_take(w,s.generation,&h));assert(plz_stream_handoff_fresh(d,&h));assert(!strcmp(h.path,"sdmc:/switch/moonlight-nx2/moonlight-nx2.nro"));assert(!plz_stream_worker_take(w,s.generation,&h));
 fixture(path,1);assert(plz_stream_worker_confirm(w,s.generation,0,true));(void)wait(w,PLZ_STREAM_WORK_FAILED);assert(!plz_stream_worker_take(w,s.generation,&h));
 assert(plz_stream_worker_refresh(w));s=wait(w,PLZ_STREAM_WORK_LIST);assert(plz_stream_worker_confirm(w,s.generation,0,true));plz_stream_worker_cancel(w);assert(!plz_stream_worker_take(w,s.generation,&h));assert(plz_stream_worker_refresh(w));s=wait(w,PLZ_STREAM_WORK_LIST);
 assert(plz_stream_worker_confirm(w,s.generation,0,true));(void)wait(w,PLZ_STREAM_WORK_PREPARED);assert(plz_stream_worker_take(w,s.generation,&h));FILE*f=fopen(path,"ab");assert(f);fputc(1,f);assert(!fclose(f));assert(!plz_stream_handoff_fresh(d,&h));
 plz_stream_worker_close(w);
 assert(!unlink(path));assert(!rmdir("switch/moonlight-nx2"));assert(!rmdir("switch"));assert(!chdir("/tmp"));assert(!rmdir(d));
 puts("PASS asynchronous exact-source candidate scan, explicit consent/stale rejection, one-shot prepared handoff, changed hash, verification cancellation, final stamp guard");
}
