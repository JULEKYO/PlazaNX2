/* SPDX-License-Identifier: ISC */
#include "stream_worker.h"
#include <switch.h>
#include <stdlib.h>
#include <string.h>
typedef enum {NONE,SCAN,VERIFY} Command;
struct PlzStreamWorker{
 Thread thread;Mutex lock;bool stop,started;char root[1024];
 Command command;PlzStreamSnapshot snapshot;
};
typedef struct {PlzStreamWorker*w;uint64_t g;} Check;
static bool keep(void*x){
 Check*c=x;mutexLock(&c->w->lock);bool yes=!c->w->stop&&c->g==c->w->snapshot.generation;mutexUnlock(&c->w->lock);return yes;
}
static void worker(void*context){
 PlzStreamWorker*w=context;
 for(;;){
  mutexLock(&w->lock);
  bool stop=w->stop;Command cmd=w->command;w->command=NONE;
  uint64_t g=w->snapshot.generation;size_t index=w->snapshot.selected;
  PlzStreamCandidate selected={0};if(cmd==VERIFY&&index<PLZ_STREAM_ROWS)selected=w->snapshot.rows[index].candidate;
  mutexUnlock(&w->lock);
  if(stop)break;
  if(cmd==NONE){svcSleepThread(30000000);continue;}
  Check check={w,g};
  if(cmd==SCAN){
   for(size_t i=0;i<plz_stream_path_count()&&i<PLZ_STREAM_ROWS&&keep(&check);i++){
    PlzStreamCandidate c;PlzStreamState result=plz_stream_probe_cancellable(w->root,i,&c,keep,&check);
    mutexLock(&w->lock);
    if(!w->stop&&w->snapshot.generation==g){w->snapshot.rows[i]=(PlzStreamRow){.state=result,.candidate=c};w->snapshot.checked=i+1;}
    mutexUnlock(&w->lock);
   }
   mutexLock(&w->lock);if(!w->stop&&w->snapshot.generation==g)w->snapshot.state=PLZ_STREAM_WORK_LIST;mutexUnlock(&w->lock);
  }else if(cmd==VERIFY){
   PlzStreamHandoff handoff;PlzStreamState result=plz_stream_prepare_cancellable(w->root,&selected,true,&handoff,keep,&check);
   mutexLock(&w->lock);
   if(!w->stop&&w->snapshot.generation==g){w->snapshot.state=result==PLZ_STREAM_READY?PLZ_STREAM_WORK_PREPARED:PLZ_STREAM_WORK_FAILED;if(result==PLZ_STREAM_READY)w->snapshot.prepared=handoff;else memset(&w->snapshot.prepared,0,sizeof w->snapshot.prepared);}
   mutexUnlock(&w->lock);
  }
 }
}
PlzStreamWorker*plz_stream_worker_open(const char*root){
 if(!root||!*root||strlen(root)>=1024||plz_stream_path_count()!=PLZ_STREAM_ROWS)return NULL;
 PlzStreamWorker*w=calloc(1,sizeof *w);if(!w)return NULL;
 strcpy(w->root,root);mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,worker,w,NULL,0x10000,0x2c,-2))){free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}
 w->started=true;return w;
}
bool plz_stream_worker_refresh(PlzStreamWorker*w){
 if(!w)return false;
 mutexLock(&w->lock);
 bool ok=!w->stop&&w->snapshot.state!=PLZ_STREAM_WORK_VERIFYING&&w->snapshot.state!=PLZ_STREAM_WORK_SCANNING;
 if(ok){uint64_t g=w->snapshot.generation+1;memset(&w->snapshot,0,sizeof w->snapshot);w->snapshot.generation=g;w->snapshot.state=PLZ_STREAM_WORK_SCANNING;w->command=SCAN;}
 mutexUnlock(&w->lock);return ok;
}
bool plz_stream_worker_confirm(PlzStreamWorker*w,uint64_t g,size_t i,bool confirmed){
 if(!w||!confirmed||i>=PLZ_STREAM_ROWS)return false;
 mutexLock(&w->lock);
 bool ok=!w->stop&&w->snapshot.state==PLZ_STREAM_WORK_LIST&&w->snapshot.generation==g&&w->snapshot.rows[i].state==PLZ_STREAM_CANDIDATE;
 if(ok){w->snapshot.selected=i;w->snapshot.state=PLZ_STREAM_WORK_VERIFYING;w->command=VERIFY;}
 mutexUnlock(&w->lock);return ok;
}
void plz_stream_worker_poll(PlzStreamWorker*w,PlzStreamSnapshot*out){
 if(!out)return;
 if(!w){memset(out,0,sizeof *out);out->state=PLZ_STREAM_WORK_FAILED;return;}
 mutexLock(&w->lock);*out=w->snapshot;mutexUnlock(&w->lock);
}
bool plz_stream_worker_take(PlzStreamWorker*w,uint64_t g,PlzStreamHandoff*out){
 if(!w||!out)return false;
 memset(out,0,sizeof *out);
 mutexLock(&w->lock);bool ok=!w->stop&&w->snapshot.state==PLZ_STREAM_WORK_PREPARED&&w->snapshot.generation==g;
 if(ok){*out=w->snapshot.prepared;memset(&w->snapshot.prepared,0,sizeof w->snapshot.prepared);w->snapshot.state=PLZ_STREAM_WORK_LIST;}
 mutexUnlock(&w->lock);return ok;
}
void plz_stream_worker_cancel(PlzStreamWorker*w){
 if(!w)return;
 mutexLock(&w->lock);uint64_t g=w->snapshot.generation+1;memset(&w->snapshot,0,sizeof w->snapshot);w->snapshot.generation=g;w->command=NONE;mutexUnlock(&w->lock);
}
void plz_stream_worker_close(PlzStreamWorker*w){
 if(!w)return;
 mutexLock(&w->lock);w->stop=true;w->command=NONE;mutexUnlock(&w->lock);
 if(w->started){(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);}
 free(w);
}
