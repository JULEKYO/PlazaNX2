/* SPDX-License-Identifier: ISC */
#define _GNU_SOURCE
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
#if defined(__linux__) && !defined(__SWITCH__)
#include <sys/syscall.h>
#include <linux/fs.h>
#endif
#if defined(__SWITCH__) || defined(PLZ_BROWSER_ASYNC_HOST_TEST)
#define PLZ_BROWSER_ASYNC 1
#include <switch.h>
#endif
#define ROOT_CAP 1024u
#define LOCAL_CAP (ROOT_CAP+PLZ_PATH_CAP)
#define VISIT_LIMIT 4096u
#define STEP_CAP 32u
#define QUEUE_CAP 32u
#define PLAZA_ROOT "switch/Plaza-NX2"
#define WORKSPACE_ROOT PLAZA_ROOT "/workspace"
typedef enum {MK_NONE,MK_OK,MK_EXISTS,MK_DENIED,MK_IO,MK_RENAMED,MK_UNSAFE,MK_CHANGED} MkResult;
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
/* Only explicit folder creation and guarded rename inside Plaza's own workspace.
 * No general SD mutation or overwrite; no file payload is opened. */
static bool workspace_leaf(const char*name){
 if(!safe_name(name)||strlen(name)>=PLZ_BROWSER_QUERY_CAP||name[0]==' '||plz_inventory_private_relative(name)||plz_inventory_reserved_relative(name))return false;
 static const char*const blocked[]={"switch","roms","games","keys","nx2-brerun","nx2-relink","iz2s",NULL};
 for(size_t i=0;blocked[i];i++)if(prefix(name,blocked[i]))return false;
 for(const unsigned char*p=(const unsigned char*)name;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p==' '||*p=='_'||*p=='-'))return false;
 return true;
}
static bool workspace_parent(const char*rel){
 if(prefix(rel,PLAZA_ROOT)&&strlen(rel)==strlen(PLAZA_ROOT))return true;
 if(!prefix(rel,WORKSPACE_ROOT)||protected_path(rel))return false;
 const char*part=rel+strlen(WORKSPACE_ROOT);
 while(*part){
  if(*part++!='/')return false;
  const char*slash=strchr(part,'/');size_t n=slash?(size_t)(slash-part):strlen(part);
  char name[PLZ_BROWSER_QUERY_CAP];if(!n||n>=sizeof name)return false;
  memcpy(name,part,n);name[n]=0;if(!workspace_leaf(name))return false;
  if(!slash)break;
  part=slash;
 }
 return true;
}
static bool workspace_name(const char*rel,const char*name){
 if(!workspace_parent(rel))return false;
 if(strlen(rel)==strlen(PLAZA_ROOT))return !strcmp(name,"workspace");
 char child[PLZ_PATH_CAP];
 return workspace_leaf(name)&&combine(child,sizeof child,rel,name)&&!protected_path(child);
}
static bool folder_same(const PlzBrowserRow*row,const struct stat*st){
 return row&&S_ISDIR(st->st_mode)&&!S_ISLNK(st->st_mode)&&
 (!row->inode||(row->inode==(uint64_t)st->st_ino&&row->device==(uint64_t)st->st_dev))&&
 (!row->timestamp_known||row->modified==(int64_t)st->st_mtime);
}
static bool ordinary_document(const char*name){
 if(!safe_name(name)||name[0]=='.'||plz_inventory_private_relative(name)||plz_inventory_reserved_relative(name))return false;
 static const char*const extensions[]={".txt",".md",".csv",".pdf",".png",".jpg",".jpeg",".webp",".bmp",".gif",".wav",".ogg",".flac",".mp3",".m4a",".mp4",".webm",".mov",NULL};
 for(size_t i=0;extensions[i];i++){size_t n=strlen(name),m=strlen(extensions[i]);if(n>m&&prefix(name+n-m,extensions[i]))return true;}
 return false;
}
#define RENAME_DEPTH 8u
#define RENAME_VISITS 512u
#if defined(__linux__) && defined(O_DIRECTORY) && defined(O_NOFOLLOW) && !defined(__SWITCH__)
#define WORKSPACE_ANCHORED 1
/* Walk and anchor each ancestor, never following symlinks. Strip a trailing
 * slash before opening a host root so O_NOFOLLOW cannot be bypassed by it. */
static int workspace_parent_fd(const char*root,const char*rel){
 char root_path[ROOT_CAP];size_t root_n=strlen(root);if(!root_n||root_n>=sizeof root_path)return -1;
 strcpy(root_path,root);while(root_n>1&&root_path[root_n-1]=='/')root_path[--root_n]=0;
 int fd=open(root_path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
 if(fd<0)return -1;
 const char*part=rel;
 while(*part){
  const char*slash=strchr(part,'/');size_t n=slash?(size_t)(slash-part):strlen(part);
  char component[PLZ_FILE_BROWSER_NAME_CAP];if(!n||n>=sizeof component){close(fd);return -1;}
  memcpy(component,part,n);component[n]=0;
  if(!safe_name(component)){close(fd);return -1;}
  int next=openat(fd,component,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
  close(fd);if(next<0)return -1;fd=next;
  if(!slash)break;
  part=slash+1;
 }
 return fd;
}
static bool workspace_tree_fd(int fd,unsigned depth,unsigned*visits){
 if(depth>RENAME_DEPTH){close(fd);return false;}
 DIR*dir=fdopendir(fd);if(!dir){close(fd);return false;}
 bool safe=true;
 while(safe){
  errno=0;struct dirent*d=readdir(dir);if(!d){safe=errno==0;break;}
  if(!strcmp(d->d_name,".")||!strcmp(d->d_name,".."))continue;
  if(++*visits>RENAME_VISITS){safe=false;break;}
  struct stat st;if(fstatat(fd,d->d_name,&st,AT_SYMLINK_NOFOLLOW)||S_ISLNK(st.st_mode)){safe=false;break;}
  if(S_ISDIR(st.st_mode)){
   if(!workspace_leaf(d->d_name)){safe=false;break;}
   int child=openat(fd,d->d_name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
   safe=child>=0&&workspace_tree_fd(child,depth+1,visits);
  }else safe=S_ISREG(st.st_mode)&&st.st_nlink<=1&&ordinary_document(d->d_name);
 }
 closedir(dir);return safe;
}
#else
/* The pinned native SD fsdev exposes ordinary directories and no symlinks.
 * Metadata-only bounded traversal; a missing/unknown entry fails closed. */
static bool workspace_tree_path(const char*path,unsigned depth,unsigned*visits){
 if(depth>RENAME_DEPTH)return false;
 DIR*dir=opendir(path);if(!dir)return false;bool safe=true;
 while(safe){
  errno=0;struct dirent*d=readdir(dir);if(!d){safe=errno==0;break;}
  if(!strcmp(d->d_name,".")||!strcmp(d->d_name,".."))continue;
  if(++*visits>RENAME_VISITS){safe=false;break;}
  char child[LOCAL_CAP];struct stat st;
  if(!safe_name(d->d_name)||!combine(child,sizeof child,path,d->d_name)||lstat(child,&st)||S_ISLNK(st.st_mode)){safe=false;break;}
  if(S_ISDIR(st.st_mode))safe=workspace_leaf(d->d_name)&&workspace_tree_path(child,depth+1,visits);
  else safe=S_ISREG(st.st_mode)&&ordinary_document(d->d_name);
 }
 closedir(dir);return safe;
}
#endif
static MkResult workspace_mkdir(const char*root,const char*rel,const char*name){
 if(!workspace_name(rel,name))return MK_DENIED;
#ifdef WORKSPACE_ANCHORED
 int fd=workspace_parent_fd(root,rel);if(fd<0)return MK_DENIED;
 int result=mkdirat(fd,name,0700),err=errno;close(fd);
#else
 char parent[LOCAL_CAP],child[LOCAL_CAP];
 if(!resolve_dir(root,rel,parent)||!combine(child,sizeof child,parent,name))return MK_DENIED;
 int result=mkdir(child,0700),err=errno;
#endif
 return result==0?MK_OK:err==EEXIST?MK_EXISTS:MK_IO;
}
static MkResult workspace_rename(const char*root,const char*rel,const PlzBrowserRow*old,const char*name){
 if(!prefix(rel,WORKSPACE_ROOT)||!workspace_parent(rel)||!old||old->kind!=PLZ_BROWSER_FOLDER||!workspace_name(rel,old->name)||!workspace_name(rel,name)||prefix(old->name,name))return MK_DENIED;
 unsigned visits=0;struct stat st;
#ifdef WORKSPACE_ANCHORED
 int fd=workspace_parent_fd(root,rel);if(fd<0)return MK_DENIED;
 MkResult result=MK_IO;
 if(fstatat(fd,old->name,&st,AT_SYMLINK_NOFOLLOW)||!folder_same(old,&st)){result=MK_CHANGED;goto done;}
 if(!fstatat(fd,name,&st,AT_SYMLINK_NOFOLLOW)){result=MK_EXISTS;goto done;}
 if(errno!=ENOENT)goto done;
 int child=openat(fd,old->name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
 if(child<0){result=MK_CHANGED;goto done;}
 if(!workspace_tree_fd(child,0,&visits)){result=MK_UNSAFE;goto done;}
 if(fstatat(fd,old->name,&st,AT_SYMLINK_NOFOLLOW)||!folder_same(old,&st)){result=MK_CHANGED;goto done;}
 /* No general POSIX rename fallback: the syscall guarantees a name
    collision cannot remove or overwrite another directory. */
 if(syscall(SYS_renameat2,fd,old->name,fd,name,RENAME_NOREPLACE)==0)result=MK_RENAMED;
 else if(errno==EEXIST)result=MK_EXISTS;
done: close(fd);return result;
#elif defined(__SWITCH__)
 char parent[LOCAL_CAP],source[LOCAL_CAP],target[LOCAL_CAP];
 if(!resolve_dir(root,rel,parent)||!combine(source,sizeof source,parent,old->name)||!combine(target,sizeof target,parent,name))return MK_DENIED;
 if(lstat(source,&st)||!folder_same(old,&st))return MK_CHANGED;
 if(!lstat(target,&st))return MK_EXISTS;
 if(errno!=ENOENT)return MK_IO;
 if(!workspace_tree_path(source,0,&visits))return MK_UNSAFE;
 if(lstat(source,&st)||!folder_same(old,&st))return MK_CHANGED;
 if(!lstat(target,&st))return MK_EXISTS;
 if(errno!=ENOENT)return MK_IO;
 /* Pinned libounce 20261127 fsdev_rename dispatches ordinary SD directories
    to fsFsRenameDirectory (rather than POSIX overwrite/delete emulation). */
 if(rename(source,target)==0)return MK_RENAMED;
 return errno==EEXIST?MK_EXISTS:MK_IO;
#else
 (void)root;(void)visits;(void)st;return MK_DENIED;
#endif
}
static const char*workspace_result(MkResult r){
 return r==MK_OK?"Workspace folder created":r==MK_EXISTS?"Name already exists; nothing overwritten":r==MK_DENIED?"Workspace path unavailable or protected":r==MK_RENAMED?"Workspace folder renamed":r==MK_UNSAFE?"Folder has protected or unsupported contents; unchanged":r==MK_CHANGED?"Source changed or unavailable; refresh first":r==MK_IO?"Could not change workspace folder":"Working on workspace folder...";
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
 out->inode=(uint64_t)st.st_ino;out->device=(uint64_t)st.st_dev;
 out->kind=S_ISDIR(st.st_mode)?(protected_path(rel)?PLZ_BROWSER_PROTECTED:PLZ_BROWSER_FOLDER):PLZ_BROWSER_FILE;
 if(out->kind==PLZ_BROWSER_FILE&&st.st_size>=0)out->bytes=(uint64_t)st.st_size;
 if(st.st_mtime>0){out->timestamp_known=true;out->modified=(int64_t)st.st_mtime;}
 i->stats.listed++;return true;
}
#ifdef PLZ_BROWSER_ASYNC
typedef struct {Thread thread;Mutex lock;bool stop;uint64_t generation;char root[ROOT_CAP],desired[PLZ_PATH_CAP],mkdir_name[PLZ_BROWSER_QUERY_CAP];PlzBrowserRow rename_source;bool renaming;MkResult mkdir_result;PlzBrowserRow queue[QUEUE_CAP];size_t head,count;PlzBrowserState state;PlzBrowserStats stats;} Worker;
static void worker_main(void*arg){
 Worker*w=arg;Iterator it={0};uint64_t current=0;unsigned steps=0;
 for(;;){char rel[PLZ_PATH_CAP],name[PLZ_BROWSER_QUERY_CAP];PlzBrowserRow old;bool renaming=false;mutexLock(&w->lock);bool stop=w->stop;uint64_t generation=w->generation;size_t queued=w->count;if(generation!=current){strcpy(rel,w->desired);strcpy(name,w->mkdir_name);renaming=w->renaming;if(renaming)old=w->rename_source;}mutexUnlock(&w->lock);
  if(stop)break;
  if(generation!=current){iter_close(&it);current=generation;MkResult made=renaming?workspace_rename(w->root,rel,&old,name):*name?workspace_mkdir(w->root,rel,name):MK_NONE;iter_open(&it,w->root,rel);steps=0;mutexLock(&w->lock);if(w->generation==current&&!w->stop){w->state=it.state;w->stats=it.stats;w->mkdir_result=made;}mutexUnlock(&w->lock);continue;}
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
static void worker_request_operation(Worker*w,const char*rel,const char*name,const PlzBrowserRow*old){mutexLock(&w->lock);if(++w->generation==0)w->generation=1;strcpy(w->desired,rel);strcpy(w->mkdir_name,name?name:"");w->renaming=old!=NULL;if(old)w->rename_source=*old;w->mkdir_result=MK_NONE;w->head=w->count=0;w->state=PLZ_BROWSER_LOADING;w->stats=(PlzBrowserStats){0};mutexUnlock(&w->lock);}
static void worker_request(Worker*w,const char*rel){worker_request_operation(w,rel,NULL,NULL);}
static MkResult worker_mkdir_result(Worker*w){mutexLock(&w->lock);MkResult result=w->mkdir_result;mutexUnlock(&w->lock);return result;}
static bool worker_pop(Worker*w,PlzBrowserRow*out){mutexLock(&w->lock);bool found=w->count!=0;if(found){*out=w->queue[w->head];w->head=(w->head+1)%QUEUE_CAP;w->count--;}mutexUnlock(&w->lock);return found;}
static void worker_status(Worker*w,PlzBrowserState*state,PlzBrowserStats*stats){mutexLock(&w->lock);*state=w->count?PLZ_BROWSER_LOADING:w->state;*stats=w->stats;mutexUnlock(&w->lock);}
static void worker_close(Worker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;w->head=w->count=0;mutexUnlock(&w->lock);(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);free(w);}
#endif
struct PlzFileBrowser{
 char root[ROOT_CAP],relative[PLZ_PATH_CAP],shown_path[PLZ_PATH_CAP+6],notice[128],discovery[160];bool discovery_action;PlzBrowserRow*rows,info;bool showing_info,sorted,editing,creating,confirming,mkdir_pending,renaming;PlzBrowserRow rename_source;size_t count,selected,view_count,key;uint16_t visible[PLZ_FILE_BROWSER_LIMIT];
 char query[PLZ_BROWSER_QUERY_CAP],draft[PLZ_BROWSER_QUERY_CAP],pending_selection[PLZ_BROWSER_QUERY_CAP],rename_target[PLZ_BROWSER_QUERY_CAP];PlzBrowserFilter filter;PlzBrowserSort sort;PlzBrowserState state;PlzBrowserStats stats;
#ifdef PLZ_BROWSER_ASYNC
 Worker*worker;
#else
 Iterator iter;
#endif
};
static int name_compare(const PlzBrowserRow*x,const PlzBrowserRow*y){const unsigned char*p=(const unsigned char*)x->name,*q=(const unsigned char*)y->name;while(*p&&*q){unsigned char u=fold(*p++),v=fold(*q++);if(u!=v)return u<v?-1:1;}int r=(*p!=0)-(*q!=0);return r?r:strcmp(x->name,y->name);}
static int folders_first(const PlzBrowserRow*x,const PlzBrowserRow*y){bool xf=x->kind==PLZ_BROWSER_FILE,yf=y->kind==PLZ_BROWSER_FILE;return xf!=yf?(xf?1:-1):0;}
static int compare(const void*a,const void*b){const PlzBrowserRow*x=a,*y=b;int r=folders_first(x,y);return r?r:name_compare(x,y);}
static int compare_desc(const void*a,const void*b){const PlzBrowserRow*x=a,*y=b;int r=folders_first(x,y);return r?r:name_compare(y,x);}
static int compare_size(const void*a,const void*b){const PlzBrowserRow*x=a,*y=b;int r=folders_first(x,y);if(r)return r;if(x->kind==PLZ_BROWSER_FILE&&x->bytes!=y->bytes)return x->bytes>y->bytes?-1:1;return name_compare(x,y);}
static int compare_modified(const void*a,const void*b){const PlzBrowserRow*x=a,*y=b;int r=folders_first(x,y);if(r)return r;if(x->timestamp_known!=y->timestamp_known)return x->timestamp_known?-1:1;if(x->timestamp_known&&x->modified!=y->modified)return x->modified>y->modified?-1:1;return name_compare(x,y);}
static bool contains_fold(const char*name,const char*query){if(!*query)return true;for(const char*p=name;*p;p++){const char*a=p,*q=query;while(*a&&*q&&fold((unsigned char)*a)==fold((unsigned char)*q)){a++;q++;}if(!*q)return true;}return false;}
static bool matches(const PlzFileBrowser*b,const PlzBrowserRow*r){return (b->filter==PLZ_BROWSER_FILTER_ALL||(b->filter==PLZ_BROWSER_FILTER_FILES)==(r->kind==PLZ_BROWSER_FILE))&&contains_fold(r->name,b->query);}
static void selected_name(const PlzFileBrowser*b,char name[PLZ_FILE_BROWSER_NAME_CAP]){name[0]=0;if(b->selected<b->view_count)strcpy(name,b->rows[b->visible[b->selected]].name);}
static void rebuild(PlzFileBrowser*b,const char*selected){b->view_count=b->selected=0;for(size_t i=0;i<b->count;i++)if(matches(b,&b->rows[i])){if(*selected&&!strcmp(selected,b->rows[i].name))b->selected=b->view_count;b->visible[b->view_count++]=(uint16_t)i;}}
static void sort_rows(PlzFileBrowser*b){char selected[PLZ_FILE_BROWSER_NAME_CAP];selected_name(b,selected);int(*cmp)(const void*,const void*)=compare;if(b->sort==PLZ_BROWSER_SORT_NAME_DESC)cmp=compare_desc;else if(b->sort==PLZ_BROWSER_SORT_SIZE)cmp=compare_size;else if(b->sort==PLZ_BROWSER_SORT_MODIFIED)cmp=compare_modified;qsort(b->rows,b->count,sizeof*b->rows,cmp);rebuild(b,selected);}
static void finalize(PlzFileBrowser*b){if(b->sorted||b->state==PLZ_BROWSER_LOADING)return;b->sorted=true;sort_rows(b);if(*b->pending_selection){rebuild(b,b->pending_selection);b->pending_selection[0]=0;}}
static void append_row(PlzFileBrowser*b,const PlzBrowserRow*r){if(b->count>=PLZ_FILE_BROWSER_LIMIT)return;size_t i=b->count++;b->rows[i]=*r;if(matches(b,r))b->visible[b->view_count++]=(uint16_t)i;}
static bool navigate(PlzFileBrowser*b,const char*rel){
 if(!b||b->mkdir_pending||!rel||strlen(rel)>=PLZ_PATH_CAP||protected_path(rel))return false;
 strcpy(b->relative,rel);snprintf(b->shown_path,sizeof b->shown_path,"sdmc:/%s",rel);b->notice[0]=0;b->showing_info=b->sorted=false;b->count=b->view_count=b->selected=0;b->query[0]=b->draft[0]=0;b->editing=b->creating=b->confirming=b->renaming=false;b->pending_selection[0]=0;b->filter=PLZ_BROWSER_FILTER_ALL;b->stats=(PlzBrowserStats){0};b->state=PLZ_BROWSER_LOADING;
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
 PlzBrowserRow row;while(budget--&&worker_pop(b->worker,&row))append_row(b,&row);
 worker_status(b->worker,&b->state,&b->stats);
 if(b->mkdir_pending){MkResult made=worker_mkdir_result(b->worker);if(made!=MK_NONE){b->mkdir_pending=false;if(made==MK_RENAMED)strcpy(b->pending_selection,b->rename_target);else if(b->rename_target[0])strcpy(b->pending_selection,b->rename_source.name);b->rename_target[0]=0;snprintf(b->notice,sizeof b->notice,"%s",workspace_result(made));}}
#else
 while(budget--&&b->iter.state==PLZ_BROWSER_LOADING){PlzBrowserRow row;if(iter_step(&b->iter,&row))append_row(b,&row);}
 b->state=b->iter.state;b->stats=b->iter.stats;
#endif
 b->stats.listed=b->count;finalize(b);
}
PlzBrowserState plz_file_browser_state(const PlzFileBrowser*b){return b?b->state:PLZ_BROWSER_UNAVAILABLE;}
PlzBrowserStats plz_file_browser_stats(const PlzFileBrowser*b){return b?b->stats:(PlzBrowserStats){0};}
const char*plz_file_browser_path(const PlzFileBrowser*b){return b?b->shown_path:"sdmc:/";}
const char*plz_file_browser_notice(const PlzFileBrowser*b){return b?b->notice:"";}
size_t plz_file_browser_count(const PlzFileBrowser*b){return b?b->view_count:0;}
size_t plz_file_browser_selected(const PlzFileBrowser*b){return b?b->selected:0;}
const PlzBrowserRow*plz_file_browser_row(const PlzFileBrowser*b,size_t row){return b&&row<b->view_count?&b->rows[b->visible[row]]:NULL;}
const PlzBrowserRow*plz_file_browser_info(const PlzFileBrowser*b){return b&&b->showing_info?&b->info:NULL;}
bool plz_file_browser_info_path(const PlzFileBrowser*b,char*out,size_t cap){
 if(!b||!b->showing_info||!out||!cap||!safe_name(b->info.name))return false;
 char relative[PLZ_PATH_CAP];if(!combine(relative,sizeof relative,b->relative,b->info.name)||protected_path(relative))return false;
 int n=snprintf(out,cap,"sdmc:/%s",relative);return n>0&&(size_t)n<cap;
}
void plz_file_browser_discovery(PlzFileBrowser*b,const char*status,bool action){if(b&&b->showing_info){snprintf(b->discovery,sizeof b->discovery,"%s",status?status:"");b->discovery_action=action;}}
const char*plz_file_browser_discovery_status(const PlzFileBrowser*b){return b&&b->showing_info?b->discovery:"";}
bool plz_file_browser_discovery_action(const PlzFileBrowser*b){return b&&b->showing_info&&b->discovery_action;}
bool plz_file_browser_choose(PlzFileBrowser*b,size_t row){if(!b||b->showing_info||row>=b->view_count)return false;b->selected=row;return true;}
void plz_file_browser_move(PlzFileBrowser*b,int d){if(!b||b->showing_info||!b->view_count)return;if(d<0&&b->selected)b->selected--;else if(d>0&&b->selected+1<b->view_count)b->selected++;}
void plz_file_browser_page(PlzFileBrowser*b,int d){if(!b||b->showing_info||!b->view_count)return;if(d<0)b->selected=b->selected>=PLZ_FILE_BROWSER_PAGE_ROWS?b->selected-PLZ_FILE_BROWSER_PAGE_ROWS:0;else if(d>0)b->selected=b->selected+PLZ_FILE_BROWSER_PAGE_ROWS<b->view_count?b->selected+PLZ_FILE_BROWSER_PAGE_ROWS:b->view_count-1;}
PlzBrowserAction plz_file_browser_accept(PlzFileBrowser*b){if(!b)return PLZ_BROWSER_STAY;if(b->showing_info){b->showing_info=false;return PLZ_BROWSER_STAY;}const PlzBrowserRow*r=plz_file_browser_row(b,b->selected);if(!r)return PLZ_BROWSER_STAY;
 if(r->kind==PLZ_BROWSER_PROTECTED){snprintf(b->notice,sizeof b->notice,"Protected folder: contents not inspected");return PLZ_BROWSER_BLOCKED;}
 if(r->kind==PLZ_BROWSER_FILE){b->info=*r;b->showing_info=true;b->notice[0]=0;b->discovery[0]=0;b->discovery_action=false;return PLZ_BROWSER_INFO;}
 char next[PLZ_PATH_CAP];if(!combine(next,sizeof next,b->relative,r->name)||!navigate(b,next)){snprintf(b->notice,sizeof b->notice,"Folder unavailable or protected");return PLZ_BROWSER_BLOCKED;}return PLZ_BROWSER_ENTERED;
}
bool plz_file_browser_back(PlzFileBrowser*b){if(!b)return false;if(b->showing_info){b->showing_info=false;return true;}if(!b->relative[0])return false;char parent[PLZ_PATH_CAP];strcpy(parent,b->relative);char*slash=strrchr(parent,'/');if(slash)*slash=0;else parent[0]=0;return navigate(b,parent);}
bool plz_file_browser_refresh(PlzFileBrowser*b){if(!b)return false;char rel[PLZ_PATH_CAP],query[PLZ_BROWSER_QUERY_CAP];strcpy(rel,b->relative);strcpy(query,b->query);PlzBrowserFilter f=b->filter;bool ok=navigate(b,rel);strcpy(b->query,query);b->filter=f;return ok;}
bool plz_file_browser_root(PlzFileBrowser*b){return b&&!b->showing_info&&navigate(b,"");}
size_t plz_file_browser_listed(const PlzFileBrowser*b){return b?b->count:0;}
const char*plz_file_browser_query(const PlzFileBrowser*b){return b?b->query:"";}
bool plz_file_browser_set_query(PlzFileBrowser*b,const char*q){if(!b||!q||b->showing_info||strlen(q)>=PLZ_BROWSER_QUERY_CAP)return false;for(const unsigned char*p=(const unsigned char*)q;*p;p++)if(*p<32||*p==127)return false;char selected[PLZ_FILE_BROWSER_NAME_CAP];selected_name(b,selected);strcpy(b->query,q);rebuild(b,selected);return true;}
PlzBrowserFilter plz_file_browser_filter(const PlzFileBrowser*b){return b?b->filter:PLZ_BROWSER_FILTER_ALL;}
PlzBrowserSort plz_file_browser_sort(const PlzFileBrowser*b){return b?b->sort:PLZ_BROWSER_SORT_NAME_ASC;}
void plz_file_browser_filter_step(PlzFileBrowser*b,int d){if(!b||!d||b->showing_info)return;char selected[PLZ_FILE_BROWSER_NAME_CAP];selected_name(b,selected);b->filter=(PlzBrowserFilter)(((unsigned)b->filter+(d<0?PLZ_BROWSER_FILTER_COUNT-1:1))%PLZ_BROWSER_FILTER_COUNT);rebuild(b,selected);}
void plz_file_browser_sort_step(PlzFileBrowser*b,int d){if(!b||!d||b->showing_info)return;b->sort=(PlzBrowserSort)(((unsigned)b->sort+(d<0?PLZ_BROWSER_SORT_COUNT-1:1))%PLZ_BROWSER_SORT_COUNT);sort_rows(b);}
const char*plz_file_browser_filter_name(PlzBrowserFilter f){static const char*const n[]={"All items","Folders","Files"};return (unsigned)f<PLZ_BROWSER_FILTER_COUNT?n[f]:n[0];}
const char*plz_file_browser_sort_name(PlzBrowserSort f){static const char*const n[]={"Name A-Z","Name Z-A","Largest first","Newest first"};return (unsigned)f<PLZ_BROWSER_SORT_COUNT?n[f]:n[0];}
static const char*const keys[PLZ_BROWSER_KEY_COUNT]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9",".","_","-","Space","(",")","[","]","'","Clear","Erase","Done"};
bool plz_file_browser_search_open(PlzFileBrowser*b){if(!b||b->showing_info||b->editing||b->mkdir_pending)return false;b->editing=true;b->key=0;strcpy(b->draft,b->query);return true;}
bool plz_file_browser_search_active(const PlzFileBrowser*b){return b&&b->editing;}
size_t plz_file_browser_search_key(const PlzFileBrowser*b){return b?b->key:0;}
const char*plz_file_browser_search_draft(const PlzFileBrowser*b){return b?b->draft:"";}
const char*plz_file_browser_key_name(size_t key){return key<PLZ_BROWSER_KEY_COUNT?keys[key]:"";}
void plz_file_browser_search_move(PlzFileBrowser*b,int dx,int dy){if(!b||!b->editing||b->confirming)return;size_t k=b->key;if(dx<0&&k%PLZ_BROWSER_KEY_COLS)k--;else if(dx>0&&k%PLZ_BROWSER_KEY_COLS+1<PLZ_BROWSER_KEY_COLS)k++;if(dy<0&&k>=PLZ_BROWSER_KEY_COLS)k-=PLZ_BROWSER_KEY_COLS;else if(dy>0&&k+PLZ_BROWSER_KEY_COLS<PLZ_BROWSER_KEY_COUNT)k+=PLZ_BROWSER_KEY_COLS;b->key=k;}
void plz_file_browser_search_backspace(PlzFileBrowser*b){if(b&&b->editing&&!b->confirming){size_t n=strlen(b->draft);if(n){do n--;while(n&&((unsigned char)b->draft[n]&0xc0)==0x80);b->draft[n]=0;}}}
bool plz_file_browser_workspace_here(const PlzFileBrowser*b){return b&&workspace_parent(b->relative);}
bool plz_file_browser_workspace_exists(const PlzFileBrowser*b){
 if(!b||strlen(b->relative)!=strlen(PLAZA_ROOT)||!workspace_parent(b->relative))return false;
 for(size_t i=0;i<b->count;i++)if(b->rows[i].kind==PLZ_BROWSER_FOLDER&&prefix(b->rows[i].name,"workspace"))return true;
 return false;
}
bool plz_file_browser_workspace_pending(const PlzFileBrowser*b){return b&&b->mkdir_pending;}
bool plz_file_browser_creating(const PlzFileBrowser*b){return b&&b->editing&&b->creating;}
bool plz_file_browser_create_confirming(const PlzFileBrowser*b){return plz_file_browser_creating(b)&&b->confirming;}
bool plz_file_browser_renaming(const PlzFileBrowser*b){return plz_file_browser_creating(b)&&b->renaming;}
const char*plz_file_browser_rename_source(const PlzFileBrowser*b){return plz_file_browser_renaming(b)?b->rename_source.name:"";}
bool plz_file_browser_rename_available(const PlzFileBrowser*b){
 if(!b||b->editing||b->showing_info||b->mkdir_pending||b->state!=PLZ_BROWSER_READY||!prefix(b->relative,WORKSPACE_ROOT)||!workspace_parent(b->relative))return false;
 const PlzBrowserRow*r=plz_file_browser_row(b,b->selected);
 return r&&r->kind==PLZ_BROWSER_FOLDER&&workspace_name(b->relative,r->name);
}
bool plz_file_browser_rename_open(PlzFileBrowser*b){
 if(!plz_file_browser_rename_available(b))return false;
 b->rename_source=*plz_file_browser_row(b,b->selected);
 b->editing=b->creating=b->renaming=true;b->confirming=false;b->key=0;b->draft[0]=0;return true;
}
bool plz_file_browser_create_name_valid(const PlzFileBrowser*b){
 if(!plz_file_browser_creating(b)||!workspace_name(b->relative,b->draft))return false;
 if(b->renaming){for(size_t i=0;i<b->count;i++)if(prefix(b->rows[i].name,b->draft))return false;}
 return true;
}
bool plz_file_browser_workspace_open(PlzFileBrowser*b){
 if(!b||b->showing_info||b->editing||b->mkdir_pending)return false;
 if(!workspace_parent(b->relative))return navigate(b,PLAZA_ROOT);
 if(b->state!=PLZ_BROWSER_READY&&b->state!=PLZ_BROWSER_TRUNCATED)return false;
 if(plz_file_browser_workspace_exists(b)){
  for(size_t i=0;i<b->count;i++)if(b->rows[i].kind==PLZ_BROWSER_FOLDER&&prefix(b->rows[i].name,"workspace")){
   char next[PLZ_PATH_CAP];return combine(next,sizeof next,b->relative,b->rows[i].name)&&navigate(b,next);
  }
 }
 b->editing=b->creating=true;b->confirming=b->renaming=false;b->key=0;b->draft[0]=0;
 if(strlen(b->relative)==strlen(PLAZA_ROOT)){strcpy(b->draft,"workspace");b->confirming=true;}
 return true;
}
static void workspace_commit(PlzFileBrowser*b){
 char name[PLZ_BROWSER_QUERY_CAP];strcpy(name,b->draft);
 const bool rename=b->renaming;b->editing=b->creating=b->confirming=b->renaming=false;
#ifdef PLZ_BROWSER_ASYNC
 if(!b->worker){snprintf(b->notice,sizeof b->notice,"Workspace worker unavailable");return;}
 b->mkdir_pending=true;b->state=PLZ_BROWSER_LOADING;b->count=b->selected=b->view_count=0;b->sorted=false;
 b->query[0]=0;b->filter=PLZ_BROWSER_FILTER_ALL;b->stats=(PlzBrowserStats){0};
 strcpy(b->rename_target,rename?name:"");snprintf(b->notice,sizeof b->notice,"%s",workspace_result(MK_NONE));worker_request_operation(b->worker,b->relative,name,rename?&b->rename_source:NULL);
#else
 MkResult result=rename?workspace_rename(b->root,b->relative,&b->rename_source,name):workspace_mkdir(b->root,b->relative,name);
 char rel[PLZ_PATH_CAP];strcpy(rel,b->relative);(void)navigate(b,rel);if(rename)strcpy(b->pending_selection,result==MK_RENAMED?name:b->rename_source.name);
 snprintf(b->notice,sizeof b->notice,"%s",workspace_result(result));
#endif
}
void plz_file_browser_search_done(PlzFileBrowser*b,bool apply){
 if(!b||!b->editing)return;
 if(b->creating){
  if(!apply){b->editing=b->creating=b->confirming=b->renaming=false;return;}
  if(!plz_file_browser_create_name_valid(b))return;
  if(!b->confirming){b->confirming=true;return;}
  workspace_commit(b);return;
 }
 if(apply)(void)plz_file_browser_set_query(b,b->draft);
 b->editing=false;
}
void plz_file_browser_search_press(PlzFileBrowser*b,size_t key){if(!b||!b->editing||key>=PLZ_BROWSER_KEY_COUNT)return;if(b->confirming){plz_file_browser_search_done(b,true);return;}b->key=key;if(key==45)b->draft[0]=0;else if(key==46)plz_file_browser_search_backspace(b);else if(key==47)plz_file_browser_search_done(b,true);else{size_t n=strlen(b->draft);if(n+1<sizeof b->draft){b->draft[n]=key==39?' ':keys[key][0];b->draft[n+1]=0;}}}
