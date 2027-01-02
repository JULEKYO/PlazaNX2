/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "file_browser.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__SWITCH__) || defined(PLZ_BROWSER_ASYNC_HOST_TEST)
#define PLZ_BROWSER_ASYNC 1
#include <switch.h>
#endif
#define ROOT_CAP 1024u
#define LOCAL_CAP (ROOT_CAP+PLZ_PATH_CAP)
#define VISIT_LIMIT 4096u
#define STEP_CAP 32u
#define QUEUE_CAP 32u
typedef struct {DIR*dir;char local[LOCAL_CAP],relative[PLZ_PATH_CAP];PlzBrowserState state;PlzBrowserStats stats;} Iterator;
static unsigned char fold(unsigned char x){return x>='A'&&x<='Z'?(unsigned char)(x+32):x;}
static bool prefix(const char*s,const char*p){while(*p){if(!*s||fold((unsigned char)*s++)!=fold((unsigned char)*p++))return false;}return *s==0||*s=='/';}
static bool safe_name(const char*s){size_t n=0;if(!s)return false;while(n<PLZ_FILE_BROWSER_NAME_CAP&&s[n]){unsigned char x=(unsigned char)s[n];if(x<32||x==127||strchr("/\\:*?\"<>|",x))return false;n++;}return n&&n<PLZ_FILE_BROWSER_NAME_CAP&&strcmp(s,".")&&strcmp(s,"..")&&s[n-1]!=' '&&s[n-1]!='.';}
static bool protected_path(const char*rel){
 if(!rel||!*rel)return false;
 /* Plaza's own themes/icons are browseable; private config/cache/save roots
    and all system installation roots are locked. Never recurse automatically. */
 if(prefix(rel,"switch/Plaza-NX2"))return plz_inventory_private_relative(rel);
 return plz_inventory_reserved_relative(rel)||plz_inventory_private_relative(rel)||prefix(rel,"iz2s/modules")||prefix(rel,"switch/nx2-brerun-test");
}
static bool combine(char*out,size_t cap,const char*a,const char*b){int n=snprintf(out,cap,"%s%s%s",a,*a&&a[strlen(a)-1]!='/'?"/":"",b);return n>=0&&(size_t)n<cap;}
static bool resolve_dir(const char*root,const char*rel,char out[LOCAL_CAP]){
 struct stat st;if(!root||!*root||strlen(root)>=ROOT_CAP||!rel||strlen(rel)>=PLZ_PATH_CAP||protected_path(rel)||lstat(root,&st)||!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode))return false;
 if(!combine(out,LOCAL_CAP,root,""))return false;
 size_t used=strlen(out);const char*p=rel;
 while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);if(!n||n>=PLZ_FILE_BROWSER_NAME_CAP||used+n+2>LOCAL_CAP)return false;
  char name[PLZ_FILE_BROWSER_NAME_CAP];memcpy(name,p,n);name[n]=0;if(!safe_name(name))return false;
  memcpy(out+used,name,n);used+=n;out[used]=0;if(lstat(out,&st)||!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode))return false;
  if(!slash)break;
  if(!slash[1])return false;
  out[used++]='/';out[used]=0;p=slash+1;
 }
 return true;
}
static void iter_close(Iterator*i){if(i->dir){closedir(i->dir);i->dir=NULL;}}
static void iter_open(Iterator*i,const char*root,const char*rel){
 memset(i,0,sizeof*i);i->state=PLZ_BROWSER_UNAVAILABLE;if(!resolve_dir(root,rel,i->local))return;strcpy(i->relative,rel);
#if defined(__linux__) && defined(O_DIRECTORY) && defined(O_NOFOLLOW)
 int fd=open(i->local,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);if(fd>=0){i->dir=fdopendir(fd);if(!i->dir)close(fd);}
#else
 i->dir=opendir(i->local);
#endif
 if(i->dir)i->state=PLZ_BROWSER_LOADING;
}
static bool iter_step(Iterator*i,PlzBrowserRow*out){
 if(!i->dir||i->state!=PLZ_BROWSER_LOADING)return false;
 if(i->stats.visited>=VISIT_LIMIT||i->stats.listed>=PLZ_FILE_BROWSER_LIMIT){i->state=PLZ_BROWSER_TRUNCATED;iter_close(i);return false;}
 errno=0;struct dirent*d=readdir(i->dir);if(!d){i->state=errno?PLZ_BROWSER_UNAVAILABLE:PLZ_BROWSER_READY;iter_close(i);return false;}
 if(!strcmp(d->d_name,".")||!strcmp(d->d_name,".."))return false;
 i->stats.visited++;if(!safe_name(d->d_name)){i->stats.skipped++;return false;}
 char rel[PLZ_PATH_CAP],local[LOCAL_CAP];struct stat st;
 if(!combine(rel,sizeof rel,i->relative,d->d_name)||!combine(local,sizeof local,i->local,d->d_name)||lstat(local,&st)||S_ISLNK(st.st_mode)||(!S_ISREG(st.st_mode)&&!S_ISDIR(st.st_mode))){i->stats.skipped++;return false;}
 memset(out,0,sizeof*out);strcpy(out->name,d->d_name);plz_display_text(out->display,sizeof out->display,d->d_name,strlen(d->d_name));
 if(!out->display[0]){i->stats.skipped++;return false;}
 out->kind=S_ISDIR(st.st_mode)?(protected_path(rel)?PLZ_BROWSER_PROTECTED:PLZ_BROWSER_FOLDER):PLZ_BROWSER_FILE;
 if(out->kind==PLZ_BROWSER_FILE&&st.st_size>=0)out->bytes=(uint64_t)st.st_size;
 if(st.st_mtime>0){out->timestamp_known=true;out->modified=(int64_t)st.st_mtime;}
 i->stats.listed++;return true;
}
#ifdef PLZ_BROWSER_ASYNC
typedef struct {Thread thread;Mutex lock;bool stop;uint64_t generation;char root[ROOT_CAP],desired[PLZ_PATH_CAP];PlzBrowserRow queue[QUEUE_CAP];size_t head,count;PlzBrowserState state;PlzBrowserStats stats;} Worker;
static void worker_main(void*arg){
 Worker*w=arg;Iterator it={0};uint64_t current=0;unsigned steps=0;
 for(;;){char rel[PLZ_PATH_CAP];mutexLock(&w->lock);bool stop=w->stop;uint64_t generation=w->generation;size_t queued=w->count;if(generation!=current)strcpy(rel,w->desired);mutexUnlock(&w->lock);
  if(stop)break;
  if(generation!=current){iter_close(&it);current=generation;iter_open(&it,w->root,rel);steps=0;mutexLock(&w->lock);if(w->generation==current&&!w->stop){w->state=it.state;w->stats=it.stats;}mutexUnlock(&w->lock);continue;}
  if(it.state!=PLZ_BROWSER_LOADING||queued>=QUEUE_CAP){svcSleepThread(2000000);continue;}
  PlzBrowserRow row;bool found=iter_step(&it,&row);mutexLock(&w->lock);
  if(w->generation==current&&!w->stop){if(found&&w->count<QUEUE_CAP){w->queue[(w->head+w->count)%QUEUE_CAP]=row;w->count++;}w->state=it.state;w->stats=it.stats;}
  mutexUnlock(&w->lock);if(++steps%8u==0)svcSleepThread(1000000);
 }
 iter_close(&it);
}
static Worker*worker_open(const char*root){Worker*w=calloc(1,sizeof*w);if(!w)return NULL;strcpy(w->root,root);w->generation=1;w->state=PLZ_BROWSER_LOADING;mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,worker_main,w,NULL,0x10000,0x2f,-2))){free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}return w;
}
static void worker_request(Worker*w,const char*rel){mutexLock(&w->lock);if(++w->generation==0)w->generation=1;strcpy(w->desired,rel);w->head=w->count=0;w->state=PLZ_BROWSER_LOADING;w->stats=(PlzBrowserStats){0};mutexUnlock(&w->lock);}
static bool worker_pop(Worker*w,PlzBrowserRow*out){mutexLock(&w->lock);bool found=w->count!=0;if(found){*out=w->queue[w->head];w->head=(w->head+1)%QUEUE_CAP;w->count--;}mutexUnlock(&w->lock);return found;}
static void worker_status(Worker*w,PlzBrowserState*state,PlzBrowserStats*stats){mutexLock(&w->lock);*state=w->count?PLZ_BROWSER_LOADING:w->state;*stats=w->stats;mutexUnlock(&w->lock);}
static void worker_close(Worker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;w->head=w->count=0;mutexUnlock(&w->lock);(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);free(w);}
#endif
struct PlzFileBrowser{
 char root[ROOT_CAP],relative[PLZ_PATH_CAP],shown_path[PLZ_PATH_CAP+6],notice[128],discovery[160];bool discovery_action;PlzBrowserRow*rows,info;bool showing_info,sorted;size_t count,selected;PlzBrowserState state;PlzBrowserStats stats;
#ifdef PLZ_BROWSER_ASYNC
 Worker*worker;
#else
 Iterator iter;
#endif
};
static int compare(const void*a,const void*b){const PlzBrowserRow*x=a,*y=b;bool xf=x->kind==PLZ_BROWSER_FILE,yf=y->kind==PLZ_BROWSER_FILE;if(xf!=yf)return xf?1:-1;const unsigned char*p=(const unsigned char*)x->name,*q=(const unsigned char*)y->name;while(*p&&*q){unsigned char u=fold(*p++),v=fold(*q++);if(u!=v)return u<v?-1:1;}return (*p!=0)-(*q!=0);}
static void finalize(PlzFileBrowser*b){if(b->sorted||b->state==PLZ_BROWSER_LOADING)return;b->sorted=true;if(!b->count)return;char selected[PLZ_FILE_BROWSER_NAME_CAP];strcpy(selected,b->rows[b->selected].name);qsort(b->rows,b->count,sizeof*b->rows,compare);for(size_t i=0;i<b->count;i++)if(!strcmp(b->rows[i].name,selected)){b->selected=i;break;}}
static bool navigate(PlzFileBrowser*b,const char*rel){
 if(!b||!rel||strlen(rel)>=PLZ_PATH_CAP||protected_path(rel))return false;
 strcpy(b->relative,rel);snprintf(b->shown_path,sizeof b->shown_path,"sdmc:/%s",rel);b->notice[0]=0;b->showing_info=b->sorted=false;b->count=b->selected=0;b->stats=(PlzBrowserStats){0};b->state=PLZ_BROWSER_LOADING;
#ifdef PLZ_BROWSER_ASYNC
 if(!b->worker){b->worker=worker_open(b->root);if(!b->worker){b->state=PLZ_BROWSER_UNAVAILABLE;return false;}if(*rel)worker_request(b->worker,rel);}
 else worker_request(b->worker,rel);
#else
 iter_close(&b->iter);iter_open(&b->iter,b->root,rel);b->state=b->iter.state;
#endif
 return true;
}
PlzFileBrowser*plz_file_browser_open(const char*root){
 if(!root||!*root||strlen(root)>=ROOT_CAP)return NULL;
#ifdef __SWITCH__
 if(strcmp(root,"sdmc:/"))return NULL;
#endif
 PlzFileBrowser*b=calloc(1,sizeof*b);if(!b)return NULL;b->rows=calloc(PLZ_FILE_BROWSER_LIMIT,sizeof*b->rows);if(!b->rows){free(b);return NULL;}strcpy(b->root,root);(void)navigate(b,"");return b;
}
void plz_file_browser_close(PlzFileBrowser*b){if(!b)return;
#ifdef PLZ_BROWSER_ASYNC
 worker_close(b->worker);
#else
 iter_close(&b->iter);
#endif
 free(b->rows);free(b);}
void plz_file_browser_tick(PlzFileBrowser*b,unsigned budget){if(!b||b->state!=PLZ_BROWSER_LOADING)return;if(budget>STEP_CAP)budget=STEP_CAP;
#ifdef PLZ_BROWSER_ASYNC
 if(!b->worker)return;
 PlzBrowserRow row;while(budget--&&worker_pop(b->worker,&row))if(b->count<PLZ_FILE_BROWSER_LIMIT)b->rows[b->count++]=row;
 worker_status(b->worker,&b->state,&b->stats);
#else
 while(budget--&&b->iter.state==PLZ_BROWSER_LOADING){PlzBrowserRow row;if(iter_step(&b->iter,&row)&&b->count<PLZ_FILE_BROWSER_LIMIT)b->rows[b->count++]=row;}
 b->state=b->iter.state;b->stats=b->iter.stats;
#endif
 b->stats.listed=b->count;finalize(b);
}
PlzBrowserState plz_file_browser_state(const PlzFileBrowser*b){return b?b->state:PLZ_BROWSER_UNAVAILABLE;}
PlzBrowserStats plz_file_browser_stats(const PlzFileBrowser*b){return b?b->stats:(PlzBrowserStats){0};}
const char*plz_file_browser_path(const PlzFileBrowser*b){return b?b->shown_path:"sdmc:/";}
const char*plz_file_browser_notice(const PlzFileBrowser*b){return b?b->notice:"";}
size_t plz_file_browser_count(const PlzFileBrowser*b){return b?b->count:0;}
size_t plz_file_browser_selected(const PlzFileBrowser*b){return b?b->selected:0;}
const PlzBrowserRow*plz_file_browser_row(const PlzFileBrowser*b,size_t row){return b&&row<b->count?&b->rows[row]:NULL;}
const PlzBrowserRow*plz_file_browser_info(const PlzFileBrowser*b){return b&&b->showing_info?&b->info:NULL;}
bool plz_file_browser_info_path(const PlzFileBrowser*b,char*out,size_t cap){
 if(!b||!b->showing_info||!out||!cap||!safe_name(b->info.name))return false;
 char relative[PLZ_PATH_CAP];if(!combine(relative,sizeof relative,b->relative,b->info.name)||protected_path(relative))return false;
 int n=snprintf(out,cap,"sdmc:/%s",relative);return n>0&&(size_t)n<cap;
}
void plz_file_browser_discovery(PlzFileBrowser*b,const char*status,bool action){if(b&&b->showing_info){snprintf(b->discovery,sizeof b->discovery,"%s",status?status:"");b->discovery_action=action;}}
const char*plz_file_browser_discovery_status(const PlzFileBrowser*b){return b&&b->showing_info?b->discovery:"";}
bool plz_file_browser_discovery_action(const PlzFileBrowser*b){return b&&b->showing_info&&b->discovery_action;}
bool plz_file_browser_choose(PlzFileBrowser*b,size_t row){if(!b||b->showing_info||row>=b->count)return false;b->selected=row;return true;}
void plz_file_browser_move(PlzFileBrowser*b,int d){if(!b||b->showing_info||!b->count)return;if(d<0&&b->selected)b->selected--;else if(d>0&&b->selected+1<b->count)b->selected++;}
void plz_file_browser_page(PlzFileBrowser*b,int d){if(!b||b->showing_info||!b->count)return;if(d<0)b->selected=b->selected>=PLZ_FILE_BROWSER_PAGE_ROWS?b->selected-PLZ_FILE_BROWSER_PAGE_ROWS:0;else if(d>0)b->selected=b->selected+PLZ_FILE_BROWSER_PAGE_ROWS<b->count?b->selected+PLZ_FILE_BROWSER_PAGE_ROWS:b->count-1;}
PlzBrowserAction plz_file_browser_accept(PlzFileBrowser*b){if(!b)return PLZ_BROWSER_STAY;if(b->showing_info){b->showing_info=false;return PLZ_BROWSER_STAY;}const PlzBrowserRow*r=plz_file_browser_row(b,b->selected);if(!r)return PLZ_BROWSER_STAY;
 if(r->kind==PLZ_BROWSER_PROTECTED){snprintf(b->notice,sizeof b->notice,"Protected folder: contents not inspected");return PLZ_BROWSER_BLOCKED;}
 if(r->kind==PLZ_BROWSER_FILE){b->info=*r;b->showing_info=true;b->notice[0]=0;b->discovery[0]=0;b->discovery_action=false;return PLZ_BROWSER_INFO;}
 char next[PLZ_PATH_CAP];if(!combine(next,sizeof next,b->relative,r->name)||!navigate(b,next)){snprintf(b->notice,sizeof b->notice,"Folder unavailable or protected");return PLZ_BROWSER_BLOCKED;}return PLZ_BROWSER_ENTERED;
}
bool plz_file_browser_back(PlzFileBrowser*b){if(!b)return false;if(b->showing_info){b->showing_info=false;return true;}if(!b->relative[0])return false;char parent[PLZ_PATH_CAP];strcpy(parent,b->relative);char*slash=strrchr(parent,'/');if(slash)*slash=0;else parent[0]=0;return navigate(b,parent);}
bool plz_file_browser_refresh(PlzFileBrowser*b){if(!b)return false;char rel[PLZ_PATH_CAP];strcpy(rel,b->relative);return navigate(b,rel);}
