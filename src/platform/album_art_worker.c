/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "album_art_worker.h"
#include "worker_signal.h"
#include <switch.h>
#include <stdlib.h>
#include <string.h>
struct PlzAlbumWorker {Thread thread;Mutex lock;PlzWorkerSignal wake;bool stop,pending;uint64_t generation,failed_generation;char root[PLZ_ALBUM_PATH],relative[PLZ_ALBUM_PATH];PlzAlbumThumb*done;};
static void run(void*x){
 PlzAlbumWorker*w=x;
 for(;;){
  mutexLock(&w->lock);while(!w->stop&&!w->pending)plz_worker_signal_wait(&w->wake,&w->lock);
  bool stop=w->stop;uint64_t gen=w->generation;char path[PLZ_ALBUM_PATH];strcpy(path,w->relative);w->pending=false;mutexUnlock(&w->lock);if(stop)break;
  PlzAlbumThumb*t=calloc(1,sizeof *t);
  if(t){t->generation=gen;strcpy(t->relative,path);t->state=plz_album_read(w->root,path,t);}
  mutexLock(&w->lock);
  if(!w->stop&&w->generation==gen&&!strcmp(w->relative,path)){free(w->done);w->done=t;if(!t)w->failed_generation=gen;t=NULL;}
  mutexUnlock(&w->lock);free(t);
 }
}
PlzAlbumWorker*plz_album_worker_open(const char*root){
 if(!root||!*root||strlen(root)>=PLZ_ALBUM_PATH)return NULL;
 PlzAlbumWorker*w=calloc(1,sizeof*w);if(!w)return NULL;strcpy(w->root,root);mutexInit(&w->lock);
 if(!plz_worker_signal_init(&w->wake)){free(w);return NULL;}
 if(R_FAILED(threadCreate(&w->thread,run,w,NULL,0x20000,0x2e,-2))){plz_worker_signal_drop(&w->wake);free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);plz_worker_signal_drop(&w->wake);free(w);return NULL;}return w;
}
bool plz_album_worker_request(PlzAlbumWorker*w,const char*path,uint64_t gen){
 if(!w||!gen||!plz_album_relative_allowed(path))return false;
 mutexLock(&w->lock);bool ok=!w->stop;
 if(ok){w->generation=gen;w->failed_generation=0;strcpy(w->relative,path);w->pending=true;free(w->done);w->done=NULL;plz_worker_signal_notify(&w->wake);}
 mutexUnlock(&w->lock);return ok;
}
void plz_album_worker_cancel(PlzAlbumWorker*w){if(!w)return;mutexLock(&w->lock);w->generation=0;w->failed_generation=0;w->relative[0]=0;w->pending=false;free(w->done);w->done=NULL;mutexUnlock(&w->lock);}
PlzAlbumThumb*plz_album_worker_take(PlzAlbumWorker*w){if(!w)return NULL;mutexLock(&w->lock);PlzAlbumThumb*t=w->done;w->done=NULL;mutexUnlock(&w->lock);return t;}
void plz_album_worker_close(PlzAlbumWorker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;w->pending=false;plz_worker_signal_notify(&w->wake);mutexUnlock(&w->lock);threadWaitForExit(&w->thread);threadClose(&w->thread);plz_worker_signal_drop(&w->wake);free(w->done);free(w);}

bool plz_album_worker_failed(PlzAlbumWorker*w,uint64_t gen){if(!w||!gen)return false;mutexLock(&w->lock);bool yes=w->failed_generation==gen;mutexUnlock(&w->lock);return yes;}
