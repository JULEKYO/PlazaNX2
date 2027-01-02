/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "session.h"
#include "config_replace.h"
#include <time.h>
#include <stdio.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#if defined(__SWITCH__) || defined(PLZ_ASYNC_SCAN_HOST_TEST)
#define PLZ_ASYNC_SCAN 1
#include <switch.h>
#include "artwork_cache.h"
#endif
#define SESSION_PATH_CAP 1024
/* Completion marker + bounded directory change index. No file listing is
 * repeated on unchanged restart; stat known nonstandard directories only.
 * It is written after actual background completion AND saved library.
 * Manual Full always bypasses; daily refresh covers coarse FAT timestamps. */
#define CHECKPOINT_OLD_BYTES 80u
#define CHECKPOINT_HEADER 88u
#define CHECKPOINT_MAX_DIRS 512u
#define CHECKPOINT_MAX_BYTES (CHECKPOINT_HEADER+CHECKPOINT_MAX_DIRS*(32u+PLZ_PATH_CAP)+8u)
#define CHECKPOINT_AGE_SECONDS 86400u
#define CHECKPOINT_MIN_TIME UINT64_C(1577836800)
typedef struct {PlzScanDirectoryStamp stamp;char relative[PLZ_PATH_CAP];} DirectoryRecord;
typedef struct {size_t count;bool partial,root_valid;PlzScanDirectoryStamp root;DirectoryRecord records[CHECKPOINT_MAX_DIRS];} DirectoryIndex;
static void directory_record(const char*rel,PlzScanDirectoryStamp stamp,void*context){DirectoryIndex*i=context;if(!i)return;if(!*rel){i->root=stamp;i->root_valid=stamp.mtime!=0;i->partial|=!i->root_valid;return;}if(!stamp.mtime||strlen(rel)>=PLZ_PATH_CAP||i->count==CHECKPOINT_MAX_DIRS){i->partial=true;return;}DirectoryRecord*d=&i->records[i->count++];d->stamp=stamp;strcpy(d->relative,rel);}
static bool stamp_equal(PlzScanDirectoryStamp a,PlzScanDirectoryStamp b){return a.mtime==b.mtime&&a.device==b.device&&a.inode==b.inode;}
static uint64_t hash_bytes(const void*bytes,size_t n){const uint8_t*p=bytes;uint64_t h=UINT64_C(14695981039346656037);while(n--)h=(h^*p++)*UINT64_C(1099511628211);return h;}
static void put64(uint8_t*p,uint64_t v){for(unsigned i=0;i<8;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint64_t get64(const uint8_t*p){uint64_t v=0;for(unsigned i=0;i<8;i++)v|=(uint64_t)p[i]<<(8*i);return v;}
static bool checkpoint_path(const char*config,const char*name,char*out,size_t cap){int n=snprintf(out,cap,"%s/%s",config,name);return n>0&&(size_t)n<cap;}
static bool checkpoint_directory(const char*config){struct stat st;return config&&*config&&!plz_config_stat(config,&st)&&S_ISDIR(st.st_mode);}
static bool checkpoint_format(const uint8_t*b,size_t n){if(n==CHECKPOINT_OLD_BYTES&&!memcmp(b,"PLZSCAN1",8))return get64(b+72)==hash_bytes(b,72)&&get64(b+16)>=CHECKPOINT_MIN_TIME;
 if(n<CHECKPOINT_HEADER+8||memcmp(b,"PLZSCAN2",8)||get64(b+n-8)!=hash_bytes(b,n-8)||get64(b+16)<CHECKPOINT_MIN_TIME||get64(b+72)>CHECKPOINT_MAX_DIRS||get64(b+80)>1)return false;
 size_t pos=CHECKPOINT_HEADER,end=n-8;for(size_t i=0;i<(size_t)get64(b+72);i++){if(pos>end||end-pos<32)return false;uint64_t len=get64(b+pos);if(!len||len>=PLZ_PATH_CAP||len>end-pos-32||!get64(b+pos+8)||memchr(b+pos+32,0,(size_t)len))return false;pos+=32+(size_t)len;}return pos==end;}
static PlzReplaceState checkpoint_read(const char*path,uint8_t**out,size_t*length){if(out)*out=NULL;if(length)*length=0;PlzReplaceState state=plz_config_file_state(path);if(state!=PLZ_REPLACE_VALID)return state;int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(path,flags);if(fd<0)return PLZ_REPLACE_IO;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<CHECKPOINT_OLD_BYTES||st.st_size>CHECKPOINT_MAX_BYTES){close(fd);return PLZ_REPLACE_INVALID;}size_t n=(size_t)st.st_size;uint8_t*b=malloc(n);if(!b){close(fd);return PLZ_REPLACE_IO;}size_t pos=0;while(pos<n){ssize_t got=read(fd,b+pos,n-pos);if(got<=0){free(b);close(fd);return PLZ_REPLACE_IO;}pos+=(size_t)got;}uint8_t extra;ssize_t trailing=read(fd,&extra,1);int closed=close(fd);if(trailing<0||closed){free(b);return PLZ_REPLACE_IO;}if(trailing||!checkpoint_format(b,n)){free(b);return PLZ_REPLACE_INVALID;}if(out)*out=b;else free(b);if(length)*length=n;return PLZ_REPLACE_VALID;}
static PlzReplaceState checkpoint_validate(const char*p){return checkpoint_read(p,NULL,NULL);}
static bool checkpoint_values(const char*root,const char*config,uint8_t*b){struct stat r,l;char lib[SESSION_PATH_CAP+64];time_t now=time(NULL);if(now<0||(uint64_t)now<CHECKPOINT_MIN_TIME||!checkpoint_directory(config)||plz_config_stat(root,&r)||!S_ISDIR(r.st_mode)||!checkpoint_path(config,"plz-library.v1",lib,sizeof lib)||plz_config_stat(lib,&l)||!S_ISREG(l.st_mode)||l.st_size<=0)return false;memset(b,0,CHECKPOINT_HEADER);memcpy(b,"PLZSCAN2",8);put64(b+8,hash_bytes(root,strlen(root)));put64(b+16,(uint64_t)now);put64(b+24,(uint64_t)r.st_mtime);put64(b+32,(uint64_t)r.st_dev);put64(b+40,(uint64_t)r.st_ino);put64(b+48,(uint64_t)l.st_mtime);put64(b+56,(uint64_t)l.st_size);put64(b+64,(uint64_t)l.st_ino);return true;}
static bool checkpoint_due(const char*root,const char*config,bool trusted_library,PlzScanStats*stats){uint8_t actual[CHECKPOINT_HEADER],*cached=NULL;size_t n=0;char p[SESSION_PATH_CAP+64];if(!trusted_library||!checkpoint_values(root,config,actual)||!checkpoint_path(config,"scan-background.v1",p,sizeof p)||checkpoint_read(p,&cached,&n)!=PLZ_REPLACE_VALID)return true;uint64_t now=get64(actual+16),then=get64(cached+16);bool due=n==CHECKPOINT_OLD_BYTES||then>now||now-then>=CHECKPOINT_AGE_SECONDS||get64(actual+8)!=get64(cached+8)||memcmp(actual+24,cached+24,48)!=0;
 if(!due){if(stats)stats->checkpoint_index_complete=get64(cached+80)==0;size_t pos=CHECKPOINT_HEADER;for(size_t i=0;i<(size_t)get64(cached+72);i++){size_t len=(size_t)get64(cached+pos);char relative[PLZ_PATH_CAP];memcpy(relative,cached+pos+32,len);relative[len]=0;PlzScanDirectoryStamp prior={get64(cached+pos+8),get64(cached+pos+16),get64(cached+pos+24)},actual_stamp;if(stats)stats->directory_stamp_checks++;if(!plz_scan_directory_stamp(root,relative,&actual_stamp)||!stamp_equal(prior,actual_stamp)){due=true;break;}pos+=32+len;}}
 free(cached);return due;}
static bool checkpoint_write(const char*root,const char*config,const DirectoryIndex*index){if(!index)return false;uint8_t header[CHECKPOINT_HEADER];char p[SESSION_PATH_CAP+64],bak[sizeof p],tmp[sizeof p],bad[sizeof p];if(!checkpoint_values(root,config,header)||!checkpoint_path(config,"scan-background.v1",p,sizeof p)||!checkpoint_path(config,"scan-background.v1.bak",bak,sizeof bak)||!checkpoint_path(config,"scan-background.v1.tmp",tmp,sizeof tmp)||!checkpoint_path(config,"scan-background.v1.corrupt",bad,sizeof bad))return false;
 /* In particular, never attach today's marker to an SD root changed while
    scanning or between the scan finishing and library persistence. */
 PlzScanDirectoryStamp root_stamp={get64(header+24),get64(header+32),get64(header+40)};if(index->root_valid&&!stamp_equal(index->root,root_stamp))return false;
 size_t bytes=CHECKPOINT_HEADER+8;for(size_t i=0;i<index->count;i++)bytes+=32+strlen(index->records[i].relative);if(bytes>CHECKPOINT_MAX_BYTES)return false;uint8_t*b=malloc(bytes);if(!b)return false;memcpy(b,header,sizeof header);put64(b+72,index->count);put64(b+80,index->partial?1:0);size_t pos=CHECKPOINT_HEADER;for(size_t i=0;i<index->count;i++){const DirectoryRecord*d=&index->records[i];size_t len=strlen(d->relative);put64(b+pos,len);put64(b+pos+8,d->stamp.mtime);put64(b+pos+16,d->stamp.device);put64(b+pos+24,d->stamp.inode);memcpy(b+pos+32,d->relative,len);pos+=32+len;}put64(b+pos,hash_bytes(b,pos));
 if(plz_config_prepare(config,p,bak,tmp,bad,checkpoint_validate)!=PLZ_REPLACE_VALID){free(b);return false;}int fd=open(tmp,O_CREAT|O_EXCL|O_WRONLY,0600);if(fd<0){free(b);return false;}pos=0;while(pos<bytes){ssize_t n=write(fd,b+pos,bytes-pos);if(n<=0)break;pos+=(size_t)n;}free(b);bool ok=pos==bytes&&fsync(fd)==0;if(close(fd))ok=false;return ok&&plz_config_commit(config,p,bak,tmp,bad,checkpoint_validate);}
#ifdef PLZ_ASYNC_SCAN
#define SCAN_QUEUE_CAP 64u
#define SCAN_CONSUME_CAP 32u
typedef struct {
 char path[PLZ_PATH_CAP],name[PLZ_NAME_CAP],publisher[PLZ_NAME_CAP],version[24];
 PlzEntryKind kind;PlzHeaderStatus status;PlzScanReason reason;uint64_t bytes;bool metadata,icon_available,content_only,hbmenu_favourite,diagnostic_only;PlzGamePlatform platform;
} ScanRecord;
typedef struct {
 Thread thread;Mutex lock;bool stop,cache_allowed,checkpoint_allowed,checkpoint_requested;
 char root[SESSION_PATH_CAP],cache_root[SESSION_PATH_CAP],config[SESSION_PATH_CAP],selected[PLZ_PATH_CAP];uint64_t generation,producing;
 PlzScanState state;PlzScanStats stats;PlzScanScope scope;
 size_t head,count;ScanRecord queue[SCAN_QUEUE_CAP];
} ScanWorker;
static void record_text(char*out,size_t cap,const char*text){size_t n=0;if(text)while(n+1<cap&&text[n])n++;if(n)memcpy(out,text,n);out[n]=0;}
static void worker_found(const PlzScanItem*i,void*context){
 ScanWorker*w=context;ScanRecord record={0};record_text(record.path,sizeof record.path,i->path);record_text(record.name,sizeof record.name,i->display_name);record_text(record.publisher,sizeof record.publisher,i->publisher);record_text(record.version,sizeof record.version,i->version);
 record.kind=i->kind;record.status=i->status;record.reason=i->reason;record.bytes=i->bytes;record.metadata=i->publisher&&i->version;record.icon_available=i->icon_available;record.content_only=i->content_only;record.hbmenu_favourite=i->hbmenu_favourite;record.diagnostic_only=i->diagnostic_only;record.platform=i->platform;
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
 ScanWorker*w=arg;PlzScan*scan=NULL;PlzArtworkCache*disk=NULL;DirectoryIndex*index=NULL;PlzScanStats probe={0};uint64_t current=0;unsigned steps=0;
 for(;;){char selected[PLZ_PATH_CAP]={0};mutexLock(&w->lock);bool stop=w->stop;uint64_t generation=w->generation;PlzScanScope scope=w->scope;if(scope==PLZ_SCAN_SCOPE_SELECTED&&generation!=current)strcpy(selected,w->selected);size_t queued=w->count;bool checkpoint_allowed=w->checkpoint_allowed,checkpoint_requested=w->checkpoint_requested;w->checkpoint_requested=false;mutexUnlock(&w->lock);
  if(stop)break;
  if(checkpoint_requested&&generation==current&&scope==PLZ_SCAN_SCOPE_BACKGROUND){(void)checkpoint_write(w->root,w->config,index);}
  if(generation!=current){if(scan)plz_scan_free(scan);plz_artwork_cache_close(disk);disk=NULL;free(index);index=NULL;probe=(PlzScanStats){0};current=generation;w->producing=current;
   if(scope==PLZ_SCAN_SCOPE_BACKGROUND&&!checkpoint_due(w->root,w->config,checkpoint_allowed,&probe)){mutexLock(&w->lock);if(w->generation==current){w->state=PLZ_SCAN_DONE;w->stats=probe;w->stats.background_scope=true;w->stats.checkpoint_skipped=true;}mutexUnlock(&w->lock);scan=NULL;continue;}
   scan=scope==PLZ_SCAN_SCOPE_SELECTED?plz_scan_new_selected(w->root,selected,worker_found,w):plz_scan_new_scope(w->root,0,0,worker_found,w,scope);if(scan){plz_scan_set_audit(scan,worker_found,w);if(scope==PLZ_SCAN_SCOPE_BACKGROUND&&(index=calloc(1,sizeof*index)))plz_scan_set_directory_audit(scan,directory_record,index);}steps=0;
   /* Explicit refresh always reads source metadata again; cache cannot
      defeat a user-requested rescan even if timestamps didn't change. */
   if(scan&&w->cache_allowed&&current==1&&w->cache_root[0]){disk=plz_artwork_cache_open_readonly(w->cache_root,w->root);if(disk)plz_scan_set_metadata_lookup(scan,worker_metadata_lookup,disk);}
   if(!scan){mutexLock(&w->lock);if(w->generation==current)w->state=PLZ_SCAN_PARTIAL;mutexUnlock(&w->lock);}
   continue;
  }
  if(!scan||queued>=SCAN_QUEUE_CAP){svcSleepThread(2000000);continue;}
  PlzScanState state=plz_scan_step(scan,1);PlzScanStats stats=plz_scan_stats(scan);stats.directory_stamp_checks=probe.directory_stamp_checks;stats.checkpoint_index_complete=state==PLZ_SCAN_DONE&&index&&!index->partial&&index->root_valid;
  mutexLock(&w->lock);if(w->generation==current&&!w->stop){w->state=state;w->stats=stats;}mutexUnlock(&w->lock);
  if(state!=PLZ_SCAN_ACTIVE){plz_scan_free(scan);scan=NULL;}
  if(++steps%8u==0)svcSleepThread(1000000);
 }
 if(scan)plz_scan_free(scan);
 plz_artwork_cache_close(disk);free(index);
}
static ScanWorker*worker_open(const char*root,const char*config,bool cache_allowed,PlzScanScope scope,bool checkpoint_allowed){
 ScanWorker*w=calloc(1,sizeof*w);if(!w)return NULL;strcpy(w->root,root);strcpy(w->config,config);w->cache_allowed=cache_allowed;w->checkpoint_allowed=checkpoint_allowed;size_t n=strlen(config);if(n>7&&!strcmp(config+n-7,"/config")){memcpy(w->cache_root,config,n-7);w->cache_root[n-7]=0;}w->generation=1;w->scope=scope;w->state=PLZ_SCAN_ACTIVE;mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,worker_main,w,NULL,0x10000,0x2f,-2))){free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}return w;
}
static void worker_restart(ScanWorker*w,PlzScanScope scope,bool checkpoint_allowed,const char*selected){mutexLock(&w->lock);w->scope=scope;if(selected)strcpy(w->selected,selected);else w->selected[0]=0;w->checkpoint_allowed=checkpoint_allowed;w->checkpoint_requested=false;if(++w->generation==0)w->generation=1;w->head=w->count=0;w->state=PLZ_SCAN_ACTIVE;w->stats=(PlzScanStats){0};mutexUnlock(&w->lock);}
static void worker_checkpoint(ScanWorker*w){mutexLock(&w->lock);if(w->scope==PLZ_SCAN_SCOPE_BACKGROUND&&w->state==PLZ_SCAN_DONE&&!w->stats.checkpoint_skipped)w->checkpoint_requested=true;mutexUnlock(&w->lock);}
static bool worker_pop(ScanWorker*w,ScanRecord*out){mutexLock(&w->lock);bool present=w->count!=0;if(present){*out=w->queue[w->head];w->head=(w->head+1)%SCAN_QUEUE_CAP;w->count--;}mutexUnlock(&w->lock);return present;}
static void worker_status(ScanWorker*w,PlzScanState*state,PlzScanStats*stats){mutexLock(&w->lock);*state=w->count?PLZ_SCAN_ACTIVE:w->state;*stats=w->stats;mutexUnlock(&w->lock);}
static void worker_close(ScanWorker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;w->head=w->count=0;mutexUnlock(&w->lock);(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);free(w);}
#endif
struct PlzSession {
 PlzLibrary *library; PlzScan *scan;DirectoryIndex*directory_index;PlzScanStats checkpoint_probe; uint8_t *fresh,*hbmenu_fresh;
#ifdef PLZ_ASYNC_SCAN
 ScanWorker *worker;uint64_t consumed;bool scan_started;
#endif
 size_t capacity; char root[SESSION_PATH_CAP],config[SESSION_PATH_CAP],selected_nro[PLZ_PATH_CAP];
 PlzScanState scan_state; PlzScanScope scan_scope; PlzScanStats scan_stats; PlzConfigResult load_status;bool recovery,discovery_dirty,background_attempted,checkpoint_requested,library_full,startup_quick_pending,startup_quick_complete;
 PlzScanDiagnosticSummary diagnostic_summary;size_t diagnostic_next;struct{PlzScanDiagnostic d;char path[PLZ_PATH_CAP];}diagnostics[PLZ_SCAN_DIAGNOSTIC_RECENT];
};
static bool copy_path(char*out,const char*value){if(!value||!*value||strlen(value)>=SESSION_PATH_CAP)return false;strcpy(out,value);return true;}
static size_t index_for(const PlzSession*s,const PlzEntry*entry){
 if(!s||!entry)return s?s->capacity:0;
 size_t i=plz_entry_index(s->library,entry->path);return i<s->capacity&&plz_entry_at(s->library,i)==entry?i:s->capacity;
}
static void diagnostic(PlzSession*s,const PlzScanItem*i,PlzScanReason reason){if((unsigned)reason>=PLZ_SCAN_REASON_COUNT)reason=PLZ_SCAN_REASON_NOT_SCANNED;s->diagnostic_summary.reasons[reason]++;s->diagnostic_summary.total++;size_t pos=s->diagnostic_next++%PLZ_SCAN_DIAGNOSTIC_RECENT;if(s->diagnostic_summary.recent<PLZ_SCAN_DIAGNOSTIC_RECENT)s->diagnostic_summary.recent++;PlzScanDiagnostic*d=&s->diagnostics[pos].d;*d=(PlzScanDiagnostic){.id=hash_bytes(i->path,strlen(i->path)),.bytes=i->bytes,.kind=i->kind,.reason=reason};const char*name=strrchr(i->path,'/');name=name?name+1:i->path;plz_display_text(d->name,sizeof d->name,name,strlen(name));snprintf(s->diagnostics[pos].path,sizeof s->diagnostics[pos].path,"%s",i->path);}
PlzScanDiagnosticSummary plz_session_scan_diagnostics(const PlzSession*s){return s?s->diagnostic_summary:(PlzScanDiagnosticSummary){0};}
bool plz_session_scan_diagnostic_at(const PlzSession*s,size_t n,bool show_name,PlzScanDiagnostic*out){if(!s||!out||n>=s->diagnostic_summary.recent)return false;size_t pos=(s->diagnostic_next-1-n)%PLZ_SCAN_DIAGNOSTIC_RECENT;*out=s->diagnostics[pos].d;if(!show_name)memset(out->name,0,sizeof out->name);return true;}
PlzScanReason plz_session_scan_reason(const PlzSession*s,const char*path){if(!s||!path)return PLZ_SCAN_REASON_NOT_SCANNED;if(!strncmp(path,"sdmc:/",6)&&plz_homebrew_internal_component(path+6))return PLZ_SCAN_REASON_INTERNAL_COMPONENT;const PlzEntry*e=plz_entry_find(s->library,path);if(e&&e->hidden)return PLZ_SCAN_REASON_HIDDEN;for(size_t n=0;n<s->diagnostic_summary.recent;n++){size_t pos=(s->diagnostic_next-1-n)%PLZ_SCAN_DIAGNOSTIC_RECENT;if(!strcmp(path,s->diagnostics[pos].path))return s->diagnostics[pos].d.reason;}if(e){size_t index=index_for(s,e);if(index<s->capacity&&(s->fresh[index]&1u)){if(e->kind==PLZ_HOME_BREW&&strlen(e->path)>=512)return PLZ_SCAN_REASON_LONG_LOADER_PATH;return (s->fresh[index]&2u)?e->icon_available?PLZ_SCAN_REASON_ACCEPTED:PLZ_SCAN_REASON_NO_ARTWORK:PLZ_SCAN_REASON_NO_METADATA;}}
 PlzScanReason p=plz_scan_nro_path_policy(path);return p==PLZ_SCAN_REASON_PROTECTED?p:PLZ_SCAN_REASON_NOT_SCANNED;}
static void checkpoint_after_persist(PlzSession*s){if(!s||s->recovery||s->checkpoint_requested||s->library_full||s->discovery_dirty||s->load_status!=PLZ_CONFIG_OK||s->scan_scope!=PLZ_SCAN_SCOPE_BACKGROUND||s->scan_state!=PLZ_SCAN_DONE||s->scan_stats.checkpoint_skipped)return;s->checkpoint_requested=true;
#ifdef PLZ_ASYNC_SCAN
 if(s->worker){worker_checkpoint(s->worker);return;}
#endif
 (void)checkpoint_write(s->root,s->config,s->directory_index);}
static void on_discover(const PlzScanItem*item,void*context){
 PlzSession*s=context;
 if(item->diagnostic_only||item->status!=PLZ_HEADER_RECOGNIZED){diagnostic(s,item,item->reason);return;}
 const PlzEntry*prior=plz_entry_find(s->library,item->path);bool is_new=prior==NULL,has_metadata=item->publisher&&item->version;
 /* Header recognition is weaker than metadata validation. If the current
    metadata read fails, retain an existing cached display/category rather
    than silently replacing it with a filename or moving its virtual folder.
    Freshness below still distinguishes that cached metadata. */
 if(prior&&prior->kind!=item->kind){diagnostic(s,item,PLZ_SCAN_REASON_UNSUPPORTED);return;}
 bool changed_name=prior&&has_metadata&&strcmp(prior->name,item->display_name)!=0;
 if(is_new||has_metadata){PlzResult result=plz_entry_discover(s->library,item->path,item->display_name,item->kind);if(result!=PLZ_OK){if(result==PLZ_LIMIT||result==PLZ_NO_MEMORY){s->library_full=true;diagnostic(s,item,PLZ_SCAN_REASON_LIBRARY_FULL);}else diagnostic(s,item,PLZ_SCAN_REASON_INVALID_PATH);return;}}
 if(!s->recovery&&(is_new||changed_name||(s->scan_scope==PLZ_SCAN_SCOPE_SELECTED&&prior&&has_metadata&&(strcmp(prior->publisher,item->publisher)||strcmp(prior->version,item->version)||prior->icon_available!=item->icon_available))))s->discovery_dirty=true;
 if(is_new&&item->hbmenu_favourite)(void)plz_entry_favourite(s->library,item->path,true);
 if(has_metadata)(void)plz_entry_metadata(s->library,item->path,item->publisher,item->version,item->icon_available);
 if(item->kind==PLZ_NUP_INVENTORY&&(is_new||has_metadata)){(void)plz_entry_content_only(s->library,item->path,item->content_only);(void)plz_entry_game_platform(s->library,item->path,item->platform); }
 size_t index=index_for(s,plz_entry_find(s->library,item->path));if(index<s->capacity){s->fresh[index]=1u|((item->publisher&&item->version)?2u:0u);s->hbmenu_fresh[index]=item->hbmenu_favourite?1:0;}
 diagnostic(s,item,prior&&prior->hidden?PLZ_SCAN_REASON_HIDDEN:item->reason);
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
 s->startup_quick_pending=plz_session_quick_refresh(s)&&!recovery;
 return s;
 fail:plz_session_free(s);return NULL;
}
PlzSession *plz_session_new(const char*sd_root,const char*config_dir,size_t capacity){return plz_session_new_mode(sd_root,config_dir,capacity,false);}
static void startup_quick_observe(PlzSession*s){if(s->startup_quick_pending&&s->scan_state!=PLZ_SCAN_ACTIVE){s->startup_quick_complete=s->scan_scope==PLZ_SCAN_SCOPE_QUICK&&s->scan_state==PLZ_SCAN_DONE&&!s->scan_stats.errors&&!s->scan_stats.depth_skipped;s->startup_quick_pending=false;}}
void plz_session_tick(PlzSession*s,unsigned budget){
 if(!s)return;
#ifdef PLZ_ASYNC_SCAN
 if(s->worker){
  if(budget>SCAN_CONSUME_CAP)budget=SCAN_CONSUME_CAP;
  ScanRecord record;while(budget--&&worker_pop(s->worker,&record)){
   PlzScanItem item={.path=record.path,.display_name=record.name,.kind=record.kind,.status=record.status,.reason=record.reason,.bytes=record.bytes,.publisher=record.metadata?record.publisher:NULL,.version=record.metadata?record.version:NULL,.icon_available=record.icon_available,.content_only=record.content_only,.hbmenu_favourite=record.hbmenu_favourite,.diagnostic_only=record.diagnostic_only,.platform=record.platform};
   if(!record.diagnostic_only)s->consumed++;
   on_discover(&item,s);
  }
  worker_status(s->worker,&s->scan_state,&s->scan_stats);s->scan_stats.candidates=s->consumed;if(s->scan_state==PLZ_SCAN_DONE&&s->library_full)s->scan_state=PLZ_SCAN_CAPPED;startup_quick_observe(s);checkpoint_after_persist(s);return;
 }
#endif
 if(!s->scan)return;
 s->scan_state=plz_scan_step(s->scan,budget);s->scan_stats=plz_scan_stats(s->scan);s->scan_stats.directory_stamp_checks=s->checkpoint_probe.directory_stamp_checks;s->scan_stats.checkpoint_index_complete=s->scan_scope==PLZ_SCAN_SCOPE_BACKGROUND&&s->scan_state==PLZ_SCAN_DONE&&s->directory_index&&!s->directory_index->partial&&s->directory_index->root_valid;
 if(s->scan_state!=PLZ_SCAN_ACTIVE){plz_scan_free(s->scan);s->scan=NULL;if(s->scan_state==PLZ_SCAN_DONE&&s->library_full)s->scan_state=PLZ_SCAN_CAPPED;startup_quick_observe(s);checkpoint_after_persist(s);}
}
PlzLibrary *plz_session_library(PlzSession*s){return s?s->library:NULL;}
const char *plz_session_sd_root(const PlzSession*s){return s?s->root:NULL;}
PlzScanState plz_session_scan_state(const PlzSession*s){return s?s->scan_state:PLZ_SCAN_PARTIAL;}
PlzScanScope plz_session_scan_scope(const PlzSession*s){return s?s->scan_scope:PLZ_SCAN_SCOPE_QUICK;}
bool plz_session_startup_quick_complete(const PlzSession*s){return s&&s->startup_quick_complete;}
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
 PlzConfigResult r=plz_library_save(s->library,s->config);if(r==PLZ_CONFIG_OK){s->load_status=PLZ_CONFIG_OK;s->discovery_dirty=false;checkpoint_after_persist(s);}return r;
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
 s->startup_quick_pending=false;
 if(s->recovery)scope=PLZ_SCAN_SCOPE_RECOVERY;
#ifdef PLZ_ASYNC_SCAN
 if(s->recovery)plz_session_stop_scan(s);
#else
 plz_session_stop_scan(s);
#endif
 if(scope!=PLZ_SCAN_SCOPE_BACKGROUND){memset(s->fresh,0,s->capacity);memset(s->hbmenu_fresh,0,s->capacity);memset(&s->diagnostic_summary,0,sizeof s->diagnostic_summary);s->diagnostic_next=0;s->library_full=false;}
 free(s->directory_index);s->directory_index=NULL;s->checkpoint_probe=(PlzScanStats){0};s->checkpoint_requested=false;
 /* Keep cached rows, display metadata and organization until rediscovery.
    Only current-scan freshness resets. Partial or capped scope cannot erase
    a user's application or move it to a different category by guessing. */
 s->scan_scope=scope;s->scan_stats=(PlzScanStats){0};s->scan_stats.quick_scope=scope==PLZ_SCAN_SCOPE_QUICK;s->scan_stats.background_scope=scope==PLZ_SCAN_SCOPE_BACKGROUND;
#ifdef PLZ_ASYNC_SCAN
 if(!s->recovery){s->consumed=0;if(s->worker)worker_restart(s->worker,scope,s->load_status==PLZ_CONFIG_OK,NULL);else s->worker=worker_open(s->root,s->config,!s->scan_started,scope,s->load_status==PLZ_CONFIG_OK);s->scan_started=true;s->scan_state=s->worker?PLZ_SCAN_ACTIVE:PLZ_SCAN_PARTIAL;return s->worker!=NULL;}
#endif
 if(scope==PLZ_SCAN_SCOPE_BACKGROUND&&!checkpoint_due(s->root,s->config,s->load_status==PLZ_CONFIG_OK,&s->checkpoint_probe)){s->scan_state=PLZ_SCAN_DONE;s->scan_stats=s->checkpoint_probe;s->scan_stats.background_scope=true;s->scan_stats.checkpoint_skipped=true;return true;}
 s->scan=plz_scan_new_scope(s->root,0,0,on_discover,s,scope);if(s->scan){plz_scan_set_audit(s->scan,on_discover,s);if(scope==PLZ_SCAN_SCOPE_BACKGROUND&&(s->directory_index=calloc(1,sizeof*s->directory_index)))plz_scan_set_directory_audit(s->scan,directory_record,s->directory_index);}
 s->scan_state=s->scan?PLZ_SCAN_ACTIVE:PLZ_SCAN_PARTIAL;return s->scan!=NULL;
}
bool plz_session_rescan(PlzSession*s){return refresh_scope(s,PLZ_SCAN_SCOPE_FULL);}
bool plz_session_refresh_selected_nro(PlzSession*s,const char*canonical){
 if(!s||s->recovery||s->scan_state==PLZ_SCAN_ACTIVE||plz_scan_nro_selected_policy(canonical)!=PLZ_SCAN_REASON_ACCEPTED)return false;
#ifdef PLZ_ASYNC_SCAN
 if(!s->worker)return false; /* ordinary active session only */
#else
 PlzScan*scan=plz_scan_new_selected(s->root,canonical,on_discover,s);if(!scan)return false;s->scan=scan;
#endif
 /* Preserve all previous freshness, diagnostics and organization. Only one
    selected source is reread. Never checkpoint this as a full/background scan. */
 strcpy(s->selected_nro,canonical);s->scan_scope=PLZ_SCAN_SCOPE_SELECTED;s->scan_state=PLZ_SCAN_ACTIVE;s->scan_stats=(PlzScanStats){0};s->checkpoint_probe=(PlzScanStats){0};s->library_full=false;
#ifdef PLZ_ASYNC_SCAN
 s->consumed=0;worker_restart(s->worker,PLZ_SCAN_SCOPE_SELECTED,false,canonical);
#endif
 return true;
}

const char*plz_session_selected_nro_path(const PlzSession*s){return s&&s->scan_scope==PLZ_SCAN_SCOPE_SELECTED?s->selected_nro:NULL;}
bool plz_session_quick_refresh(PlzSession*s){return refresh_scope(s,PLZ_SCAN_SCOPE_QUICK);}
bool plz_session_background_refresh(PlzSession*s){if(!s||s->recovery||s->background_attempted||s->scan_scope!=PLZ_SCAN_SCOPE_QUICK||s->scan_state!=PLZ_SCAN_DONE)return false;s->background_attempted=true;return refresh_scope(s,PLZ_SCAN_SCOPE_BACKGROUND);}
void plz_session_stop_scan(PlzSession*s){
 if(!s)return;
 s->startup_quick_pending=false;
#ifdef PLZ_ASYNC_SCAN
 if(s->worker){bool active=s->scan_state==PLZ_SCAN_ACTIVE;worker_close(s->worker);s->worker=NULL;if(active)s->scan_state=PLZ_SCAN_CANCELLED;return;}
#endif
 if(!s->scan)return;
 plz_scan_cancel(s->scan);s->scan_state=plz_scan_step(s->scan,0);s->scan_stats=plz_scan_stats(s->scan);s->scan_stats.directory_stamp_checks=s->checkpoint_probe.directory_stamp_checks;s->scan_stats.checkpoint_index_complete=s->scan_scope==PLZ_SCAN_SCOPE_BACKGROUND&&s->scan_state==PLZ_SCAN_DONE&&s->directory_index&&!s->directory_index->partial&&s->directory_index->root_valid;
 plz_scan_free(s->scan);s->scan=NULL;
}
void plz_session_free(PlzSession*s){if(s){plz_session_stop_scan(s);plz_library_free(s->library);free(s->fresh);free(s->hbmenu_fresh);free(s->directory_index);free(s);}}

bool plz_session_index_fresh(const PlzSession*s,size_t i){return s&&i<s->capacity&&(s->fresh[i]&1u)!=0;}
bool plz_session_index_metadata_fresh(const PlzSession*s,size_t i){return s&&i<s->capacity&&(s->fresh[i]&2u)!=0;}
