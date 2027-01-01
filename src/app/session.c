/* SPDX-License-Identifier: ISC */
#include "session.h"
#include <stdlib.h>
#include <string.h>
#if defined(__SWITCH__) || defined(PLZ_ASYNC_SCAN_HOST_TEST)
#define PLZ_ASYNC_SCAN 1
#include <switch.h>
#include "artwork_cache.h"
#endif
#define SESSION_PATH_CAP 1024
#ifdef PLZ_ASYNC_SCAN
#define SCAN_QUEUE_CAP 64u
#define SCAN_CONSUME_CAP 32u
typedef struct {
 char path[PLZ_PATH_CAP],name[PLZ_NAME_CAP],publisher[PLZ_NAME_CAP],version[24];
 PlzEntryKind kind;PlzHeaderStatus status;uint64_t bytes;bool metadata,icon_available,content_only,hbmenu_favourite;PlzGamePlatform platform;
} ScanRecord;
typedef struct {
 Thread thread;Mutex lock;bool stop,cache_allowed;
 char root[SESSION_PATH_CAP],cache_root[SESSION_PATH_CAP];uint64_t generation,producing;
 PlzScanState state;PlzScanStats stats;PlzScanScope scope;
 size_t head,count;ScanRecord queue[SCAN_QUEUE_CAP];
} ScanWorker;
static void record_text(char*out,size_t cap,const char*text){size_t n=0;if(text)while(n+1<cap&&text[n])n++;if(n)memcpy(out,text,n);out[n]=0;}
static void worker_found(const PlzScanItem*i,void*context){
 ScanWorker*w=context;ScanRecord record={0};record_text(record.path,sizeof record.path,i->path);record_text(record.name,sizeof record.name,i->display_name);record_text(record.publisher,sizeof record.publisher,i->publisher);record_text(record.version,sizeof record.version,i->version);
 record.kind=i->kind;record.status=i->status;record.bytes=i->bytes;record.metadata=i->publisher&&i->version;record.icon_available=i->icon_available;record.content_only=i->content_only;record.hbmenu_favourite=i->hbmenu_favourite;record.platform=i->platform;
 /* The scan owns these transient source pointers. Only the complete copy
    crosses the lock. Backpressure never holds a lock or blocks rendering. */
 for(;;){mutexLock(&w->lock);bool stale=w->stop||w->generation!=w->producing;
  if(stale){mutexUnlock(&w->lock);return;}
  if(w->count<SCAN_QUEUE_CAP){w->queue[(w->head+w->count)%SCAN_QUEUE_CAP]=record;w->count++;mutexUnlock(&w->lock);return;}
  mutexUnlock(&w->lock);svcSleepThread(1000000);
 }
}
/* Only NRO metadata reuse: NUP's TOC and verified platform/content-only
   semantics are always revalidated from its actual first source segment. */
static bool worker_metadata_lookup(void*context,const char*path,PlzNroMetadata*out){
 PlzArtworkCache*disk=context;if(!disk||!path||strlen(path)>=PLZ_PATH_CAP||!out)return false;
 PlzEntry probe={0};strcpy(probe.path,path);probe.kind=PLZ_HOME_BREW;PlzCachedMetadata m;
 if(!plz_artwork_cache_read_metadata(disk,&probe,&m)||!m.source_metadata_known)return false;
 memset(out,0,sizeof*out);memcpy(out->name,m.name,sizeof out->name);memcpy(out->publisher,m.publisher,sizeof out->publisher);memcpy(out->version,m.version,sizeof out->version);out->icon_available=m.icon_available;return true;
}
static void worker_main(void*arg){
 ScanWorker*w=arg;PlzScan*scan=NULL;PlzArtworkCache*disk=NULL;uint64_t current=0;unsigned steps=0;
 for(;;){mutexLock(&w->lock);bool stop=w->stop;uint64_t generation=w->generation;PlzScanScope scope=w->scope;size_t queued=w->count;mutexUnlock(&w->lock);
  if(stop)break;
  if(generation!=current){if(scan)plz_scan_free(scan);plz_artwork_cache_close(disk);disk=NULL;current=generation;w->producing=current;scan=plz_scan_new_scope(w->root,0,0,worker_found,w,scope);steps=0;
   /* Explicit refresh always reads source metadata again; cache cannot
      defeat a user-requested rescan even if timestamps didn't change. */
   if(scan&&w->cache_allowed&&current==1&&w->cache_root[0]){disk=plz_artwork_cache_open_readonly(w->cache_root,w->root);if(disk)plz_scan_set_metadata_lookup(scan,worker_metadata_lookup,disk);}
   if(!scan){mutexLock(&w->lock);if(w->generation==current)w->state=PLZ_SCAN_PARTIAL;mutexUnlock(&w->lock);}
   continue;
  }
  if(!scan||queued>=SCAN_QUEUE_CAP){svcSleepThread(2000000);continue;}
  PlzScanState state=plz_scan_step(scan,1);PlzScanStats stats=plz_scan_stats(scan);
  mutexLock(&w->lock);if(w->generation==current&&!w->stop){w->state=state;w->stats=stats;}mutexUnlock(&w->lock);
  if(state!=PLZ_SCAN_ACTIVE){plz_scan_free(scan);scan=NULL;}
  if(++steps%8u==0)svcSleepThread(1000000);
 }
 if(scan)plz_scan_free(scan);
 plz_artwork_cache_close(disk);
}
static ScanWorker*worker_open(const char*root,const char*config,bool cache_allowed,PlzScanScope scope){
 ScanWorker*w=calloc(1,sizeof*w);if(!w)return NULL;strcpy(w->root,root);w->cache_allowed=cache_allowed;size_t n=strlen(config);if(n>7&&!strcmp(config+n-7,"/config")){memcpy(w->cache_root,config,n-7);w->cache_root[n-7]=0;}w->generation=1;w->scope=scope;w->state=PLZ_SCAN_ACTIVE;mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,worker_main,w,NULL,0x10000,0x2f,-2))){free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}return w;
}
static void worker_restart(ScanWorker*w,PlzScanScope scope){mutexLock(&w->lock);w->scope=scope;if(++w->generation==0)w->generation=1;w->head=w->count=0;w->state=PLZ_SCAN_ACTIVE;w->stats=(PlzScanStats){0};mutexUnlock(&w->lock);}
static bool worker_pop(ScanWorker*w,ScanRecord*out){mutexLock(&w->lock);bool present=w->count!=0;if(present){*out=w->queue[w->head];w->head=(w->head+1)%SCAN_QUEUE_CAP;w->count--;}mutexUnlock(&w->lock);return present;}
static void worker_status(ScanWorker*w,PlzScanState*state,PlzScanStats*stats){mutexLock(&w->lock);*state=w->count?PLZ_SCAN_ACTIVE:w->state;*stats=w->stats;mutexUnlock(&w->lock);}
static void worker_close(ScanWorker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;w->head=w->count=0;mutexUnlock(&w->lock);(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);free(w);}
#endif
struct PlzSession {
 PlzLibrary *library; PlzScan *scan; uint8_t *fresh,*hbmenu_fresh;
#ifdef PLZ_ASYNC_SCAN
 ScanWorker *worker;uint64_t consumed;bool scan_started;
#endif
 size_t capacity; char root[SESSION_PATH_CAP],config[SESSION_PATH_CAP];
 PlzScanState scan_state; PlzScanScope scan_scope; PlzScanStats scan_stats; PlzConfigResult load_status;bool recovery,discovery_dirty;
};
static bool copy_path(char*out,const char*value){if(!value||!*value||strlen(value)>=SESSION_PATH_CAP)return false;strcpy(out,value);return true;}
static size_t index_for(const PlzSession*s,const PlzEntry*entry){
 if(!s||!entry)return s?s->capacity:0;
 for(size_t i=0;i<plz_entry_count(s->library);i++)if(plz_entry_at(s->library,i)==entry)return i;
 return s->capacity;
}
static void on_discover(const PlzScanItem*item,void*context){
 PlzSession*s=context;
 if(item->status!=PLZ_HEADER_RECOGNIZED)return;
 const PlzEntry*prior=plz_entry_find(s->library,item->path);bool is_new=prior==NULL,has_metadata=item->publisher&&item->version;
 /* Header recognition is weaker than metadata validation. If the current
    metadata read fails, retain an existing cached display/category rather
    than silently replacing it with a filename or moving its virtual folder.
    Freshness below still distinguishes that cached metadata. */
 if(prior&&prior->kind!=item->kind)return;
 bool changed_name=prior&&has_metadata&&strcmp(prior->name,item->display_name)!=0;
 if((is_new||has_metadata)&&plz_entry_discover(s->library,item->path,item->display_name,item->kind)!=PLZ_OK)return;
 if(!s->recovery&&(is_new||changed_name))s->discovery_dirty=true;
 if(is_new&&item->hbmenu_favourite)(void)plz_entry_favourite(s->library,item->path,true);
 if(has_metadata)(void)plz_entry_metadata(s->library,item->path,item->publisher,item->version,item->icon_available);
 if(item->kind==PLZ_NUP_INVENTORY&&(is_new||has_metadata)){(void)plz_entry_content_only(s->library,item->path,item->content_only);(void)plz_entry_game_platform(s->library,item->path,item->platform); }
 size_t index=index_for(s,plz_entry_find(s->library,item->path));if(index<s->capacity){s->fresh[index]=1u|((item->publisher&&item->version)?2u:0u);s->hbmenu_fresh[index]=item->hbmenu_favourite?1:0;}
}
PlzSession *plz_session_new_mode(const char*sd_root,const char*config_dir,size_t capacity,bool recovery){
 if(!capacity||capacity>PLZ_LIBRARY_MAX)return NULL;
#ifdef __SWITCH__
 if(!sd_root||strcmp(sd_root,"sdmc:/")||!config_dir||strcmp(config_dir,"sdmc:/switch/Plaza-NX2/config"))return NULL;
#endif
 PlzSession*s=calloc(1,sizeof*s);if(!s)return NULL;
 s->capacity=capacity;s->scan_state=PLZ_SCAN_PARTIAL;s->recovery=recovery;
 if(!copy_path(s->root,sd_root)||!copy_path(s->config,config_dir))goto fail;
 s->library=plz_library_new(capacity);s->fresh=calloc(capacity,1);s->hbmenu_fresh=calloc(capacity,1);
 if(!s->library||!s->fresh||!s->hbmenu_fresh)goto fail;
 /* Corrupt/missing config does not prevent an explicit read-only session.
    The library codec protects an invalid primary on subsequent save. */
 s->load_status=recovery?PLZ_CONFIG_IO:plz_library_load(s->library,s->config);
 (void)plz_session_quick_refresh(s);
 return s;
 fail:plz_session_free(s);return NULL;
}
PlzSession *plz_session_new(const char*sd_root,const char*config_dir,size_t capacity){return plz_session_new_mode(sd_root,config_dir,capacity,false);}
void plz_session_tick(PlzSession*s,unsigned budget){
 if(!s)return;
#ifdef PLZ_ASYNC_SCAN
 if(s->worker){
  if(budget>SCAN_CONSUME_CAP)budget=SCAN_CONSUME_CAP;
  ScanRecord record;while(budget--&&worker_pop(s->worker,&record)){
   PlzScanItem item={.path=record.path,.display_name=record.name,.kind=record.kind,.status=record.status,.bytes=record.bytes,.publisher=record.metadata?record.publisher:NULL,.version=record.metadata?record.version:NULL,.icon_available=record.icon_available,.content_only=record.content_only,.hbmenu_favourite=record.hbmenu_favourite,.platform=record.platform};
   s->consumed++;on_discover(&item,s);
  }
  worker_status(s->worker,&s->scan_state,&s->scan_stats);s->scan_stats.candidates=s->consumed;return;
 }
#endif
 if(!s->scan)return;
 s->scan_state=plz_scan_step(s->scan,budget);s->scan_stats=plz_scan_stats(s->scan);
 if(s->scan_state!=PLZ_SCAN_ACTIVE){plz_scan_free(s->scan);s->scan=NULL;}
}
PlzLibrary *plz_session_library(PlzSession*s){return s?s->library:NULL;}
const char *plz_session_sd_root(const PlzSession*s){return s?s->root:NULL;}
PlzScanState plz_session_scan_state(const PlzSession*s){return s?s->scan_state:PLZ_SCAN_PARTIAL;}
PlzScanScope plz_session_scan_scope(const PlzSession*s){return s?s->scan_scope:PLZ_SCAN_SCOPE_QUICK;}
PlzScanStats plz_session_scan_stats(const PlzSession*s){return s?s->scan_stats:(PlzScanStats){0};}
PlzConfigResult plz_session_load_status(const PlzSession*s){return s?s->load_status:PLZ_CONFIG_IO;}
size_t plz_session_import_hbmenu_favourites(PlzSession*s){
 if(!s||s->recovery)return 0;
 size_t changed=0;
 for(size_t i=0;i<plz_entry_count(s->library);i++){
  const PlzEntry*e=plz_entry_at(s->library,i);
  if(!s->fresh[i]||e->kind!=PLZ_HOME_BREW||e->favourite)continue;
#ifdef PLZ_ASYNC_SCAN
  bool marker=s->hbmenu_fresh[i]!=0; /* Current worker scan snapshot, no SD walk on render. */
#else
  bool marker=plz_scan_hbmenu_favourite(s->root,e->path);
#endif
  if(marker&&plz_entry_favourite(s->library,e->path,true)==PLZ_OK)changed++;
 }
 return changed;
}
PlzConfigResult plz_session_save(PlzSession*s){
 if(!s||s->recovery)return PLZ_CONFIG_IO;
 /* Do not replace data that was inaccessible or too large to load. */
 if(s->load_status!=PLZ_CONFIG_OK&&s->load_status!=PLZ_CONFIG_BACKUP&&s->load_status!=PLZ_CONFIG_MISSING)return s->load_status;
 PlzConfigResult r=plz_library_save(s->library,s->config);if(r==PLZ_CONFIG_OK){s->load_status=PLZ_CONFIG_OK;s->discovery_dirty=false;}return r;
}
bool plz_session_discovery_dirty(const PlzSession*s){return s&&s->discovery_dirty;}
bool plz_session_homebrew_path(PlzSession*s,const char*selected,char*out,size_t cap){
 if(!s||!selected||!out||!cap)return false;
 out[0]=0;
 const PlzEntry*e=plz_entry_find(s->library,selected);
 if(!e||e->kind!=PLZ_HOME_BREW)return false;
 size_t i=index_for(s,e),n=strlen(e->path);
 /* Persisted library rows are available immediately, but no cached row
    gets launch permission without a current path/header revalidation. */
 if(i>=s->capacity||(s->recovery&&!s->fresh[i])||n>=cap||!plz_scan_revalidate_nro(s->root,e->path))return false;
 s->fresh[i]|=1u;memcpy(out,e->path,n+1);return true;
}
static bool refresh_scope(PlzSession*s,PlzScanScope scope){
 if(!s||!s->fresh)return false;
 if(s->recovery)scope=PLZ_SCAN_SCOPE_RECOVERY;
#ifdef PLZ_ASYNC_SCAN
 if(s->recovery)plz_session_stop_scan(s);
#else
 plz_session_stop_scan(s);
#endif
 memset(s->fresh,0,s->capacity);memset(s->hbmenu_fresh,0,s->capacity);
 /* Keep cached rows, display metadata and organization until rediscovery.
    Only current-scan freshness resets. Partial or capped scope cannot erase
    a user's application or move it to a different category by guessing. */
 s->scan_scope=scope;s->scan_stats=(PlzScanStats){0};s->scan_stats.quick_scope=scope==PLZ_SCAN_SCOPE_QUICK;
#ifdef PLZ_ASYNC_SCAN
 if(!s->recovery){s->consumed=0;if(s->worker)worker_restart(s->worker,scope);else s->worker=worker_open(s->root,s->config,!s->scan_started,scope);s->scan_started=true;s->scan_state=s->worker?PLZ_SCAN_ACTIVE:PLZ_SCAN_PARTIAL;return s->worker!=NULL;}
#endif
 s->scan=plz_scan_new_scope(s->root,0,0,on_discover,s,scope);
 s->scan_state=s->scan?PLZ_SCAN_ACTIVE:PLZ_SCAN_PARTIAL;return s->scan!=NULL;
}
bool plz_session_rescan(PlzSession*s){return refresh_scope(s,PLZ_SCAN_SCOPE_FULL);}
bool plz_session_quick_refresh(PlzSession*s){return refresh_scope(s,PLZ_SCAN_SCOPE_QUICK);}
void plz_session_stop_scan(PlzSession*s){
 if(!s)return;
#ifdef PLZ_ASYNC_SCAN
 if(s->worker){bool active=s->scan_state==PLZ_SCAN_ACTIVE;worker_close(s->worker);s->worker=NULL;if(active)s->scan_state=PLZ_SCAN_CANCELLED;return;}
#endif
 if(!s->scan)return;
 plz_scan_cancel(s->scan);s->scan_state=plz_scan_step(s->scan,0);s->scan_stats=plz_scan_stats(s->scan);
 plz_scan_free(s->scan);s->scan=NULL;
}
void plz_session_free(PlzSession*s){if(s){plz_session_stop_scan(s);plz_library_free(s->library);free(s->fresh);free(s->hbmenu_fresh);free(s);}}

bool plz_session_index_fresh(const PlzSession*s,size_t i){return s&&i<s->capacity&&(s->fresh[i]&1u)!=0;}
bool plz_session_index_metadata_fresh(const PlzSession*s,size_t i){return s&&i<s->capacity&&(s->fresh[i]&2u)!=0;}
