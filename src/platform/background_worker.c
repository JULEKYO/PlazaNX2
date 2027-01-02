/* SPDX-License-Identifier: ISC
 * Dedicated read-only wallpaper decode worker; no SD I/O under mutex or on UI. */
#define _POSIX_C_SOURCE 200809L
#include "background_worker.h"
#include "worker_signal.h"
#include "worker_core.h"
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#define PATH_CAP 512u
#define CUSTOM_CAP 256u
#define MAX_DIM 2048u
#define NO_SLOT (-1)
typedef struct {PlzStyle style;bool custom,strict;unsigned inbox,width,height;char relative[CUSTOM_CAP];} Key;
typedef struct {Key key;PlzBackground bg;uint64_t used;bool valid;PlzBackgroundSource source;bool rejected;} Slot;
struct PlzBackgroundWorker {
 Thread thread;Mutex lock;PlzWorkerSignal wake;bool stop,pending;Key desired;
 uint64_t generation,stamp;int bound;
 PlzBackgroundWorkerState state;bool hit,rejected;PlzBackgroundSource source;
 uint64_t decodes,discarded;char root[PATH_CAP],legacy[PATH_CAP];
 Slot slots[PLZ_BACKGROUND_CACHE_SLOTS];
};
static bool string_copy(char*out,size_t cap,const char*s){if(!s||!*s||strlen(s)>=cap)return false;strcpy(out,s);return true;}
static bool equal(Key a,Key b){return a.style==b.style&&a.custom==b.custom&&a.strict==b.strict&&a.inbox==b.inbox&&a.width==b.width&&a.height==b.height&&!strcmp(a.relative,b.relative);}
static bool suffix(const char*path,const char*end){size_t n=strlen(path),m=strlen(end);if(n<m)return false;for(size_t i=0;i<m;i++){char a=path[n-m+i],b=end[i];if(a>='A'&&a<='Z')a=(char)(a-'A'+'a');if(a!=b)return false;}return true;}
static bool relative_ok(const char*p){
 if(!p||!*p||*p=='/'||strlen(p)>=CUSTOM_CAP)return false;
 const char*start=p;for(const char*s=p;;s++){
  unsigned char ch=(unsigned char)*s;if(ch=='/'||!ch){size_t n=(size_t)(s-start);if(!n||(n==1&&*start=='.')||(n==2&&start[0]=='.'&&start[1]=='.'))return false;if(!ch)break;start=s+1;}
  else if(ch=='\\'||ch==':'||ch<32||ch==127)return false;
 }
 return suffix(p,".png")||suffix(p,".jpg")||suffix(p,".jpeg");
}
static size_t bytes(const PlzBackground*b){return b->rgba?(size_t)b->w*b->h*4u:0;}
static size_t cache_bytes(PlzBackgroundWorker*w){size_t n=0;for(unsigned i=0;i<PLZ_BACKGROUND_CACHE_SLOTS;i++)n+=bytes(&w->slots[i].bg);return n;}
static int find(PlzBackgroundWorker*w,Key key){for(unsigned i=0;i<PLZ_BACKGROUND_CACHE_SLOTS;i++)if(w->slots[i].valid&&equal(w->slots[i].key,key))return(int)i;return NO_SLOT;}
static PlzBackground detach_slot(Slot*s){PlzBackground b=s->bg;memset(s,0,sizeof *s);return b;}
static void free_slot(Slot*s){PlzBackground b=detach_slot(s);plz_background_free(&b);}
static int victim(PlzBackgroundWorker*w){
 int v=NO_SLOT;
 for(unsigned i=0;i<PLZ_BACKGROUND_CACHE_SLOTS;i++){if((int)i==w->bound)continue;if(!w->slots[i].valid)return(int)i;if(v<0||w->slots[i].used<w->slots[v].used)v=(int)i;}
 return v;
}
static void next_generation(PlzBackgroundWorker*w){if(++w->generation==0)++w->generation;}
static bool stale(PlzBackgroundWorker*w,uint64_t gen){mutexLock(&w->lock);bool yes=w->stop||w->generation!=gen;mutexUnlock(&w->lock);return yes;}
static bool checked_load(PlzBackground*b,const char*path,Key key,bool*rejected){
 if(plz_background_load(b,path,key.width,key.height))return true;
 struct stat st;if(stat(path,&st)==0||(errno!=ENOENT&&errno!=ENOTDIR))*rejected=true;
 return false;
}
static bool load_relative(PlzBackgroundWorker*w,PlzBackground*b,Key key,const char*relative,bool*rejected){
 char path[PATH_CAP+CUSTOM_CAP+2];int n=snprintf(path,sizeof path,"%s/%s",w->root,relative);return n>0&&(size_t)n<sizeof path&&checked_load(b,path,key,rejected);
}
static bool decode(PlzBackgroundWorker*w,PlzBackground*b,Key key,uint64_t gen,PlzBackgroundSource*source,bool*rejected){
 static const char*styles[]={"Wii","DS","3DS","WiiU","Switch","Switch2"};
 static const char*exts[]={"png","jpg","jpeg"};
 const char*roots[3]={key.custom?"Custom":NULL,styles[key.style],NULL};
 if(key.inbox&&!stale(w,gen)){
  if(plz_background_load_inbox(b,w->root,key.inbox,key.width,key.height)){*source=PLZ_BG_SOURCE_EXPLICIT;return true;}
  *rejected=true;if(key.strict)return false;
 }
 if(*key.relative&&!stale(w,gen)&&load_relative(w,b,key,key.relative,rejected)){*source=PLZ_BG_SOURCE_EXPLICIT;return true;}
 for(unsigned i=0;i<3;i++){
  if(i==0&&!roots[i])continue;
  for(unsigned j=0;j<3;j++){
   if(stale(w,gen))return false;
   char relative[80];int n=roots[i]?snprintf(relative,sizeof relative,"themes/%s/background.%s",roots[i],exts[j]):snprintf(relative,sizeof relative,"background.%s",exts[j]);
   if(n>0&&(size_t)n<sizeof relative&&load_relative(w,b,key,relative,rejected)){*source=i==0?PLZ_BG_SOURCE_CUSTOM:i==1?PLZ_BG_SOURCE_STYLE:PLZ_BG_SOURCE_GLOBAL;return true;}
  }
 }
 if(key.custom&&*w->legacy&&!stale(w,gen)&&checked_load(b,w->legacy,key,rejected)){*source=PLZ_BG_SOURCE_LEGACY;return true;}
 return false;
}
static void worker_main(void*arg){
 PlzBackgroundWorker*w=arg;
 for(;;){
  mutexLock(&w->lock);while(!w->stop&&!w->pending)plz_worker_signal_wait(&w->wake,&w->lock);bool stop=w->stop,pending=w->pending;Key key=w->desired;uint64_t generation=w->generation;if(pending)w->pending=false;mutexUnlock(&w->lock);
  if(stop)break;
  if(!pending)continue;
  PlzBackground candidate={0};PlzBackgroundSource source=PLZ_BG_SOURCE_NONE;bool rejected=false;bool loaded=decode(w,&candidate,key,generation,&source,&rejected);
  mutexLock(&w->lock);
  if(w->stop||w->generation!=generation){++w->discarded;mutexUnlock(&w->lock);plz_background_free(&candidate);continue;}
  PlzBackground retired[PLZ_BACKGROUND_CACHE_SLOTS]={0};unsigned count=0;
  if(loaded&&bytes(&candidate)<=PLZ_BACKGROUND_CACHE_BYTES){
   int slot=victim(w);if(slot>=0){retired[count++]=detach_slot(&w->slots[slot]);
    /* At most one other slot exists. Detach under the lock, release memory
       after unlocking so render get/request never waits for a large free. */
    if(cache_bytes(w)+bytes(&candidate)>PLZ_BACKGROUND_CACHE_BYTES){
     for(unsigned i=0;i<PLZ_BACKGROUND_CACHE_SLOTS;i++)if((int)i!=slot&&(int)i!=w->bound&&w->slots[i].bg.rgba){retired[count++]=detach_slot(&w->slots[i]);break;}
    }
    if(cache_bytes(w)+bytes(&candidate)<=PLZ_BACKGROUND_CACHE_BYTES){w->slots[slot]=(Slot){key,candidate,++w->stamp,true,source,rejected};w->source=source;candidate=(PlzBackground){0};w->bound=slot;w->state=PLZ_BG_WORKER_READY;++w->decodes;}
    else w->state=PLZ_BG_WORKER_MISSING;
   }else w->state=PLZ_BG_WORKER_MISSING;
  }else w->state=rejected?PLZ_BG_WORKER_INVALID:PLZ_BG_WORKER_MISSING;
  w->rejected=rejected;
  mutexUnlock(&w->lock);for(unsigned i=0;i<count;i++)plz_background_free(&retired[i]);plz_background_free(&candidate);
 }
}
PlzBackgroundWorker *plz_background_worker_open(const char*root,const char*legacy){
 PlzBackgroundWorker*w=calloc(1,sizeof*w);if(!w)return NULL;
 if(!string_copy(w->root,sizeof w->root,root)||(legacy&&*legacy&&!string_copy(w->legacy,sizeof w->legacy,legacy))){free(w);return NULL;}
 w->bound=NO_SLOT;mutexInit(&w->lock);if(!plz_worker_signal_init(&w->wake)){free(w);return NULL;}
 if(R_FAILED(plz_worker_create(&w->thread,worker_main,w,0x20000,0x2e,PLZ_WORKER_WALLPAPER))&&R_FAILED(plz_worker_create(&w->thread,worker_main,w,0x20000,0x2d,PLZ_WORKER_WALLPAPER))){plz_worker_signal_drop(&w->wake);free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);plz_worker_signal_drop(&w->wake);free(w);return NULL;}return w;
}
static bool request(PlzBackgroundWorker*w,PlzStyle style,bool custom,const char*relative,unsigned inbox,bool strict,unsigned width,unsigned height,bool force){
 if(!w)return false;
 Key k={.style=style,.custom=custom,.inbox=inbox,.strict=strict,.width=width,.height=height};
 bool valid=(unsigned)style<PLZ_STYLE_COUNT&&width&&height&&width<=MAX_DIM&&height<=MAX_DIM&&inbox<=PLZ_WALLPAPER_SLOTS&&(!strict||inbox)&&(!relative||(!inbox&&custom&&relative_ok(relative)));
 if(valid&&relative)strcpy(k.relative,relative);
 mutexLock(&w->lock);
 if(!valid){next_generation(w);w->pending=false;w->bound=NO_SLOT;w->hit=false;w->source=PLZ_BG_SOURCE_NONE;w->rejected=false;w->state=PLZ_BG_WORKER_INVALID;mutexUnlock(&w->lock);return false;}
 if(!force&&w->state!=PLZ_BG_WORKER_IDLE&&w->state!=PLZ_BG_WORKER_INVALID&&equal(k,w->desired)){mutexUnlock(&w->lock);return true;}
 next_generation(w);w->desired=k;w->pending=false;w->bound=NO_SLOT;w->hit=false;w->source=PLZ_BG_SOURCE_NONE;w->rejected=false;
 /* Theme roots can fall back to a shared global/legacy file. Explicit
    reload invalidates all decoded keys, not only the current style. */
 int cached=NO_SLOT;if(force){for(unsigned i=0;i<PLZ_BACKGROUND_CACHE_SLOTS;i++)w->slots[i].valid=false;}else cached=find(w,k);
 if(cached>=0){w->bound=cached;w->slots[cached].used=++w->stamp;w->state=PLZ_BG_WORKER_READY;w->hit=true;w->source=w->slots[cached].source;w->rejected=w->slots[cached].rejected;}
 else{w->state=PLZ_BG_WORKER_LOADING;w->pending=true;plz_worker_signal_notify(&w->wake);}
 mutexUnlock(&w->lock);return true;
}
bool plz_background_worker_request(PlzBackgroundWorker*w,PlzStyle style,bool custom,const char*relative,unsigned width,unsigned height,bool force){return request(w,style,custom,relative,0,false,width,height,force);}
bool plz_background_worker_inbox(PlzBackgroundWorker*w,PlzStyle style,bool custom,unsigned slot,bool strict,unsigned width,unsigned height,bool force){return request(w,style,custom,NULL,slot,strict,width,height,force);}
PlzBackground plz_background_worker_get(PlzBackgroundWorker*w){
 if(!w)return(PlzBackground){0};
 mutexLock(&w->lock);PlzBackground b=w->bound>=0?w->slots[w->bound].bg:(PlzBackground){0};mutexUnlock(&w->lock);return b;
}
PlzBackgroundWorkerStatus plz_background_worker_status(PlzBackgroundWorker*w){
 if(!w)return(PlzBackgroundWorkerStatus){0};
 mutexLock(&w->lock);PlzBackgroundWorkerStatus s={.source=w->source,.rejected_candidate=w->rejected,.state=w->state,.generation=w->generation,.cache_hit=w->hit,.cached_bytes=cache_bytes(w),.decodes=w->decodes,.discarded=w->discarded};
 for(unsigned i=0;i<PLZ_BACKGROUND_CACHE_SLOTS;i++)if(w->slots[i].valid)++s.cached_count;
 mutexUnlock(&w->lock);return s;
}
void plz_background_worker_close(PlzBackgroundWorker*w){
 if(!w)return;
 mutexLock(&w->lock);w->stop=true;w->pending=false;w->bound=NO_SLOT;plz_worker_signal_notify(&w->wake);mutexUnlock(&w->lock);
 (void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);
 plz_worker_signal_drop(&w->wake);for(unsigned i=0;i<PLZ_BACKGROUND_CACHE_SLOTS;i++)free_slot(&w->slots[i]);
 free(w);
}
