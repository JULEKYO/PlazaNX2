/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "store_worker.h"
#include "config_replace.h"
#include "sha256.h"
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
struct PlzStoreWorker {
 Thread thread;Mutex lock;bool stop,pending,busy,addons_only;
 PlzStoreRequest request;PlzStoreReply *done;
 char config[PLZ_STORE_PATH_CAP],addons[PLZ_STORE_PATH_CAP],sd[PLZ_STORE_PATH_CAP];
};
static bool join(char*out,size_t cap,const char*a,const char*b){int n=snprintf(out,cap,"%s/%s",a,b);return n>0&&(size_t)n<cap;}
static bool copy(char*out,size_t cap,const char*a){if(!a||!*a||strlen(a)>=cap)return false;strcpy(out,a);return true;}
static bool good_name(const char*s){
 if(!s||!*s||strlen(s)>=128||*s=='.')return false;
 for(const char*p=s;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p=='-'||*p=='_'||*p=='.'))return false;
 size_t n=strlen(s);return (n>9&&!strcmp(s+n-9,".plzaddon"))||(n>7&&!strcmp(s+n-7,".plzpkg"));
}
static bool ordinary_dir(const char*p){struct stat s;return !plz_config_stat(p,&s)&&S_ISDIR(s.st_mode);}
static FILE *open_regular(const char*p,uint64_t max,uint64_t*size){
 struct stat s;if(plz_config_stat(p,&s)||!S_ISREG(s.st_mode)||s.st_size<0||(uint64_t)s.st_size>max)return NULL;
 int flags=O_RDONLY;
#ifndef __SWITCH__
 flags|=O_NOFOLLOW;
#endif
 int fd=open(p,flags);if(fd<0)return NULL;
 if(fstat(fd,&s)||!S_ISREG(s.st_mode)||s.st_size<0||(uint64_t)s.st_size>max){close(fd);return NULL;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return NULL;}if(size)*size=(uint64_t)s.st_size;return f;
}
static bool absent(const char*p){struct stat s;return plz_config_stat(p,&s)!=0&&errno==ENOENT;}
static PlzStoreSource catalog_load(const char*root,const char*leaf,PlzHpakRepo repo,PlzHpakCatalog*c){
 char p[PLZ_STORE_PATH_CAP],d[PLZ_STORE_PATH_CAP];
 if(!join(d,sizeof d,root,"store")||!join(p,sizeof p,d,leaf))return PLZ_STORE_SOURCE_INVALID;
 if(absent(d))return PLZ_STORE_SOURCE_MISSING;
 if(!ordinary_dir(d))return PLZ_STORE_SOURCE_INVALID;
 if(absent(p))return PLZ_STORE_SOURCE_MISSING;
 uint64_t n;FILE*f=open_regular(p,PLZ_HPAK_JSON_MAX,&n);if(!f)return PLZ_STORE_SOURCE_INVALID;
 char*b=malloc((size_t)n+1);if(!b){fclose(f);return PLZ_STORE_SOURCE_INVALID;}
 bool ok=fread(b,1,(size_t)n,f)==(size_t)n&&fgetc(f)==EOF&&!ferror(f);
 if(fclose(f))ok=false;
 if(ok)ok=plz_hpak_parse(c,repo,b,(size_t)n);
 free(b);return ok?PLZ_STORE_SOURCE_READY:PLZ_STORE_SOURCE_INVALID;
}
static int inbox_cmp(const void*a,const void*b){return strcmp(((const PlzStoreInbox*)a)->filename,((const PlzStoreInbox*)b)->filename);}
static PlzAddonResult inbox(PlzStoreWorker*w,PlzStoreSnapshot*s){
 char d[PLZ_STORE_PATH_CAP];if(!join(d,sizeof d,w->config,"addon-inbox"))return PLZ_ADDON_INVALID;
 if(absent(d))return PLZ_ADDON_OK;
 if(!ordinary_dir(d))return PLZ_ADDON_INVALID;
 DIR*dir=opendir(d);if(!dir)return PLZ_ADDON_IO;
 PlzAddonResult r=PLZ_ADDON_OK;size_t visited=0;
 for(;;){
  errno=0;struct dirent*e=readdir(dir);if(!e){if(errno)r=PLZ_ADDON_IO;break;}
  if(++visited>4096){r=PLZ_ADDON_TOO_LARGE;break;}
  if(!good_name(e->d_name))continue;
  if(s->inbox_count>=PLZ_STORE_INBOX_CAP){r=PLZ_ADDON_TOO_LARGE;break;}
  char p[PLZ_STORE_PATH_CAP];struct stat st;
  if(!join(p,sizeof p,d,e->d_name)||plz_config_stat(p,&st)||!S_ISREG(st.st_mode)||st.st_size<0)continue;
  PlzStoreInbox*i=&s->inbox[s->inbox_count++];strcpy(i->filename,e->d_name);i->size=(uint64_t)st.st_size;
 }
 if(closedir(dir)&&r==PLZ_ADDON_OK)r=PLZ_ADDON_IO;
 qsort(s->inbox,s->inbox_count,sizeof s->inbox[0],inbox_cmp);return r;
}
static int installed_cmp(const void*a,const void*b){
 const PlzAddonListing*x=a,*y=b;
 int order=strcmp(*x->name?x->name:x->id,*y->name?y->name:y->id);
 return order?order:strcmp(x->id,y->id);
}
static PlzStoreSnapshot*refresh(PlzStoreWorker*w){
 PlzStoreSnapshot*s=calloc(1,sizeof *s);if(!s)return NULL;
 if(!w->addons_only){
 s->source[0]=catalog_load(w->config,"core.json",PLZ_HPAK_CORE,&s->catalog);
 s->source[1]=catalog_load(w->config,"community.json",PLZ_HPAK_COMMUNITY,&s->catalog);
 }
 s->inbox_result=inbox(w,s);
 s->installed_result=plz_addon_list(w->addons,s->installed,PLZ_STORE_INSTALLED_CAP,&s->installed_count);
 if(w->addons_only)qsort(s->installed,s->installed_count,sizeof s->installed[0],installed_cmp);
 return s;
}
static bool inbox_path(PlzStoreWorker*w,const char*name,char out[PLZ_STORE_PATH_CAP]){
 char d[PLZ_STORE_PATH_CAP];return good_name(name)&&join(d,sizeof d,w->config,"addon-inbox")&&ordinary_dir(d)&&join(out,PLZ_STORE_PATH_CAP,d,name);
}
static bool same_state(const PlzAddonState*a,const PlzAddonState*b){return a->enabled==b->enabled&&!strcmp(a->current,b->current)&&!strcmp(a->previous,b->previous);}
static PlzStoreStamp stamp_of(const struct stat*s){return (PlzStoreStamp){(uint64_t)s->st_dev,(uint64_t)s->st_ino,(uint64_t)s->st_size,(int64_t)s->st_mtime,(int64_t)s->st_ctime};}
static bool same_stamp(PlzStoreStamp a,PlzStoreStamp b){return a.device==b.device&&a.inode==b.inode&&a.bytes==b.bytes&&a.modified==b.modified&&a.changed==b.changed;}
static bool path_stamp(const char*p,bool directory,PlzStoreStamp*out){struct stat s;if(plz_config_stat(p,&s)||(directory?!S_ISDIR(s.st_mode):!S_ISREG(s.st_mode)))return false;*out=stamp_of(&s);return true;}
static bool exact_hash(const char*p,const char*expected,uint64_t max,PlzStoreStamp*stamp){
 uint64_t n;FILE*f=open_regular(p,max,&n);if(!f)return false;
 struct stat st;PlzStoreStamp initial,after;if(fstat(fileno(f),&st)){fclose(f);return false;}initial=stamp_of(&st);
 unsigned char b[16384],digest[32];PlzSha256 h;plz_sha256_init(&h);
 bool ok=true;while(n){size_t k=n>sizeof b?sizeof b:(size_t)n;if(fread(b,1,k,f)!=k){ok=false;break;}plz_sha256_update(&h,b,k);n-=k;}
 if(fgetc(f)!=EOF||ferror(f)||fstat(fileno(f),&st)||!same_stamp(initial,stamp_of(&st)))ok=false;
 if(fclose(f))ok=false;
 if(!path_stamp(p,false,&after)||!same_stamp(initial,after))ok=false;
 if(!ok)return false;
 if(stamp)*stamp=initial;
 plz_sha256_final(&h,digest);char actual[65];for(size_t i=0;i<32;i++)snprintf(actual+i*2,3,"%02x",digest[i]);
 return !strcmp(actual,expected);
}
/* Official HPAK 1.0.3 release-loader and run payload identities. An ordinary
 * loader handoff would otherwise migrate/delete stale files or download the
 * main NRO. Block every observed startup mutation candidate before launch. */
#define HPAK_LOADER "bde88194585a79b5a98ff0b77087045d66fc68b8fa8a31cd600eabcf5109c0aa"
#define HPAK_MAIN "47112d143f54d3485562c5f6ad3d53d9f72a5df97afe073e9410f45f8c16bf1b"
static PlzAddonResult check_hpak(PlzStoreWorker*w,const char*loader_hash,const char*main_hash,char path[PLZ_STORE_PATH_CAP],PlzStoreHandoffStamp*out){
 path[0]=0;
 char dir[PLZ_STORE_PATH_CAP],run[PLZ_STORE_PATH_CAP],inside[PLZ_STORE_PATH_CAP],outside[PLZ_STORE_PATH_CAP],p[PLZ_STORE_PATH_CAP];
 if(!join(dir,sizeof dir,w->sd,"switch/hpak")||!ordinary_dir(dir)||!join(run,sizeof run,dir,"run")||!ordinary_dir(run))return PLZ_ADDON_NOT_FOUND;
 PlzStoreHandoffStamp stamps={0};if(!path_stamp(dir,true,&stamps.dir)||!path_stamp(run,true,&stamps.run))return PLZ_ADDON_INVALID;
 if(!join(inside,sizeof inside,dir,"hpak.nro")||!join(outside,sizeof outside,w->sd,"switch/hpak.nro"))return PLZ_ADDON_INVALID;
 bool i=!absent(inside),o=!absent(outside);
 if(i==o)return i?PLZ_ADDON_CONFLICT:PLZ_ADDON_NOT_FOUND;
 const char*loader=i?inside:outside;
 if(!exact_hash(loader,loader_hash,2u*1024u*1024u,&stamps.loader))return PLZ_ADDON_CHANGED;
 if(!join(p,sizeof p,run,"hpak_main.nro")||!exact_hash(p,main_hash,12u*1024u*1024u,&stamps.main))return PLZ_ADDON_CHANGED;
 const char*legacy[]={"hpak_main.bin","hpak_main.nro","run/hpak_main.new"};
 for(size_t k=0;k<sizeof legacy/sizeof *legacy;k++)if(!join(p,sizeof p,dir,legacy[k])||!absent(p))return PLZ_ADDON_CONFLICT;
 DIR*d=opendir(dir);if(!d)return PLZ_ADDON_IO;
 PlzAddonResult r=PLZ_ADDON_OK;size_t visited=0;
 for(;;){
  errno=0;struct dirent*e=readdir(d);if(!e){if(errno)r=PLZ_ADDON_IO;break;}
  if(++visited>4096){r=PLZ_ADDON_TOO_LARGE;break;}
  size_t n=strlen(e->d_name);
  if(n>4&&!strcmp(e->d_name+n-4,".nro")&&(!i||strcmp(e->d_name,"hpak.nro"))){r=PLZ_ADDON_CONFLICT;break;}
 }
 if(closedir(d)&&r==PLZ_ADDON_OK)r=PLZ_ADDON_IO;
 if(r==PLZ_ADDON_OK){
  strcpy(path,i?"sdmc:/switch/hpak/hpak.nro":"sdmc:/switch/hpak.nro");
  if(!plz_store_handoff_fresh(w->sd,path,&stamps)){path[0]=0;return PLZ_ADDON_CHANGED;}
  if(out)*out=stamps;
 }
 return r;
}
bool plz_store_handoff_fresh(const char*sd,const char*path,const PlzStoreHandoffStamp*s){
 if(!sd||!path||!s||(strcmp(path,"sdmc:/switch/hpak/hpak.nro")&&strcmp(path,"sdmc:/switch/hpak.nro")))return false;
 char file[PLZ_STORE_PATH_CAP];PlzStoreStamp now;
 const char*leaves[]={path+6,"switch/hpak/run/hpak_main.nro","switch/hpak","switch/hpak/run"};
 const PlzStoreStamp *expected[]={&s->loader,&s->main,&s->dir,&s->run};
 for(size_t i=0;i<4;i++)if(!join(file,sizeof file,sd,leaves[i])||!path_stamp(file,i>1,&now)||!same_stamp(now,*expected[i]))return false;
 return true;
}
#ifdef PLZ_STORE_TEST
PlzAddonResult plz_store_test_hpak(const char*sd,const char*ldr,const char*main,char path[PLZ_STORE_PATH_CAP],PlzStoreHandoffStamp*stamp){
 PlzStoreWorker w={0};if(!copy(w.sd,sizeof w.sd,sd))return PLZ_ADDON_INVALID;return check_hpak(&w,ldr,main,path,stamp);
}
#endif
static PlzStoreReply*perform(PlzStoreWorker*w,const PlzStoreRequest*q){
 PlzStoreReply*r=calloc(1,sizeof *r);if(!r)return NULL;
 r->op=q->op;r->status=PLZ_ADDON_INVALID;
 if(q->op==PLZ_STORE_REFRESH){r->snapshot=refresh(w);r->status=r->snapshot?PLZ_ADDON_OK:PLZ_ADDON_IO;}
 else if(q->op==PLZ_STORE_INSPECT){
  char path[PLZ_STORE_PATH_CAP];uint64_t size;FILE*f;
  if(inbox_path(w,q->filename,path)&&(f=open_regular(path,PLZ_ADDON_MAX_BYTES+65536u,&size))){
   fclose(f);r->preview=calloc(1,sizeof *r->preview);
   if(r->preview){r->status=plz_addon_inspect(path,r->preview);r->package_bytes=r->preview->package_bytes;
    if(r->status==PLZ_ADDON_OK){PlzAddonResult state=plz_addon_state(w->addons,r->preview->id,&r->preview_state);r->preview_absent=state==PLZ_ADDON_NOT_FOUND;if(state!=PLZ_ADDON_OK&&!r->preview_absent)r->status=PLZ_ADDON_CONFLICT;}}else r->status=PLZ_ADDON_IO;
  }else r->status=PLZ_ADDON_NOT_FOUND;
 }else if(!q->confirmed)r->status=PLZ_ADDON_CONFIRM_REQUIRED;
 else if(q->op==PLZ_STORE_HPAK)r->status=check_hpak(w,HPAK_LOADER,HPAK_MAIN,r->handoff,&r->handoff_stamp);
 else if(q->op==PLZ_STORE_INSTALL){char p[PLZ_STORE_PATH_CAP];if(inbox_path(w,q->filename,p)){
  PlzAddonState current;PlzAddonResult state=plz_addon_state(w->addons,q->id,&current);
  if((q->expected_absent&&state==PLZ_ADDON_NOT_FOUND)||(!q->expected_absent&&state==PLZ_ADDON_OK&&same_state(&current,&q->expected)))r->status=plz_addon_install(w->addons,p,q->sha,true);
  else r->status=PLZ_ADDON_CHANGED;
 }r->snapshot=refresh(w);}
 else{
  PlzAddonState state;r->status=plz_addon_state(w->addons,q->id,&state);
  if(r->status==PLZ_ADDON_OK&&!same_state(&state,&q->expected))r->status=PLZ_ADDON_CHANGED;
  if(r->status==PLZ_ADDON_OK)switch(q->op){
   case PLZ_STORE_ENABLE:r->status=plz_addon_set_enabled(w->addons,q->id,true,true);break;
   case PLZ_STORE_DISABLE:r->status=plz_addon_set_enabled(w->addons,q->id,false,true);break;
   case PLZ_STORE_REMOVE:r->status=plz_addon_remove(w->addons,q->id,true);break;
   case PLZ_STORE_ROLLBACK:r->status=plz_addon_rollback(w->addons,q->id,true);break;
   default:r->status=PLZ_ADDON_INVALID;break;
  }
  r->snapshot=refresh(w);
 }
 if(r->op==PLZ_STORE_HPAK)snprintf(r->notice,sizeof r->notice,"%s",r->status==PLZ_ADDON_OK?"Verified HPAK 1.0.3 loader and installed main":r->status==PLZ_ADDON_NOT_FOUND?"Install official HPAK first; no automatic download":r->status==PLZ_ADDON_CHANGED?"HPAK files not exactly verified for supported release":"HPAK has staged/legacy/conflicting files; open it manually");
 else snprintf(r->notice,sizeof r->notice,"%s",plz_addon_result_name(r->status));
 return r;
}
void plz_store_reply_free(PlzStoreReply*r){if(r){free(r->snapshot);free(r->preview);free(r);}}
static void main_worker(void*arg){
 PlzStoreWorker*w=arg;
 for(;;){
  mutexLock(&w->lock);bool stop=w->stop,pending=w->pending;PlzStoreRequest q=w->request;w->pending=false;mutexUnlock(&w->lock);
  if(stop)break;
  if(!pending){svcSleepThread(10000000);continue;}
  PlzStoreReply*r=perform(w,&q);
  if(!r){r=calloc(1,sizeof*r);if(r){r->op=q.op;r->status=PLZ_ADDON_IO;strcpy(r->notice,"Out of memory");}}
  mutexLock(&w->lock);w->done=r;w->busy=false;mutexUnlock(&w->lock);
 }
}
static PlzStoreWorker*worker_new(const char*c,const char*a,const char*sd,bool addons_only){
 PlzStoreWorker*w=calloc(1,sizeof*w);if(!w)return NULL;
 if(!copy(w->config,sizeof w->config,c)||!copy(w->addons,sizeof w->addons,a)||!copy(w->sd,sizeof w->sd,sd)){free(w);return NULL;}
 w->addons_only=addons_only;mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,main_worker,w,NULL,0x20000,0x2e,-2))){free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}return w;
}
PlzStoreWorker*plz_store_worker_new(const char*c,const char*a,const char*sd){return worker_new(c,a,sd,false);}
PlzStoreWorker*plz_store_worker_new_addons(const char*c,const char*a,const char*sd){return worker_new(c,a,sd,true);}
bool plz_store_worker_request(PlzStoreWorker*w,const PlzStoreRequest*q){
 if(!w||!q||(unsigned)q->op>PLZ_STORE_HPAK||(w->addons_only&&q->op==PLZ_STORE_HPAK)||
    !memchr(q->filename,0,sizeof q->filename)||!memchr(q->id,0,sizeof q->id)||
    !memchr(q->sha,0,sizeof q->sha)||!memchr(q->expected.current,0,sizeof q->expected.current)||
    !memchr(q->expected.previous,0,sizeof q->expected.previous))return false;
 mutexLock(&w->lock);bool ok=!w->busy&&!w->done&&!w->stop;
 if(ok){w->request=*q;w->pending=w->busy=true;}mutexUnlock(&w->lock);return ok;
}
bool plz_store_worker_busy(PlzStoreWorker*w){if(!w)return false;mutexLock(&w->lock);bool b=w->busy;mutexUnlock(&w->lock);return b;}
PlzStoreReply*plz_store_worker_take(PlzStoreWorker*w){if(!w)return NULL;mutexLock(&w->lock);PlzStoreReply*r=w->done;w->done=NULL;mutexUnlock(&w->lock);return r;}
void plz_store_worker_close(PlzStoreWorker*w){
 if(!w)return;
 mutexLock(&w->lock);w->stop=true;w->pending=false;mutexUnlock(&w->lock);
 threadWaitForExit(&w->thread);threadClose(&w->thread);plz_store_reply_free(w->done);free(w);
}
