/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "file_ops_panel.h"
#include "file_browser_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __SWITCH__
#include <switch.h>
typedef Thread PanelThread;typedef Mutex PanelMutex;
static void lock_init(PanelMutex*m){mutexInit(m);}static void lock(PanelMutex*m){mutexLock(m);}static void unlock(PanelMutex*m){mutexUnlock(m);}
static void lock_drop(PanelMutex*m){(void)m;}
static void pause_worker(void){svcSleepThread(1000000);}
#else
#include <pthread.h>
#include <time.h>
typedef pthread_t PanelThread;typedef pthread_mutex_t PanelMutex;
static void lock_init(PanelMutex*m){(void)pthread_mutex_init(m,NULL);}static void lock(PanelMutex*m){(void)pthread_mutex_lock(m);}static void unlock(PanelMutex*m){(void)pthread_mutex_unlock(m);}
static void lock_drop(PanelMutex*m){(void)pthread_mutex_destroy(m);}
static void pause_worker(void){struct timespec t={0,1000000};nanosleep(&t,NULL);}
#endif
#define ROOT_CAP 1024u
#define TRASH_ROWS 128u
typedef struct {unsigned id;uint64_t bytes;char destination[PLZ_FILEOPS_PATH_CAP];} TrashRow;
#define KEY_COLS 10u
static const char keys[]="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-.";
struct PlzFileOpsPanel {
 PlzFileOps*ops;PlzFileBrowser*dest;PlzFileOpsPanelStage stage;PlzFileOpKind action;PlzFilePlan plan;
 char root[ROOT_CAP],source[PLZ_FILEOPS_PATH_CAP],name[PLZ_FILE_BROWSER_NAME_CAP],edit[PLZ_FILE_BROWSER_NAME_CAP],notice[128];
 unsigned selected,key;TrashRow trash_rows[TRASH_ROWS];unsigned trash_count,trash_next;bool trash_truncated;
 PanelThread worker;PanelMutex mutex;bool running,started,cancel;
 PlzFileOpProgress progress;
};
static const char*operation(PlzFileOpKind a){static const char*n[]={"Copy","Move","Rename","Move to Plaza trash","Restore from Plaza trash"};return (unsigned)a<sizeof n/sizeof n[0]?n[a]:"Operation";}
static const char*result(PlzFileOpResult r){
 static const char*text[]={"Completed","Invalid or declined plan","Restricted path or file type","File or folder unavailable","Destination already exists","Source or verified copy changed","Storage operation failed; inspect source/destination","Operation limit reached","Operation already running","Cancelled"};
 return (unsigned)r<sizeof text/sizeof text[0]?text[r]:"Unknown result";
}
static bool combine(char*out,size_t cap,const char*dir,const char*name){int n=snprintf(out,cap,"%s%s%s",dir,dir[strlen(dir)-1]=='/'?"":"/",name);return n>0&&(size_t)n<cap;}
static void destination_close(PlzFileOpsPanel*p){plz_file_browser_close(p->dest);p->dest=NULL;}
static void worker_main(void*arg){
 PlzFileOpsPanel*p=arg;PlzFileOpResult r=plz_fileops_confirm(p->ops,p->plan.token,true);
 while(r==PLZ_FILE_OK){
  lock(&p->mutex);bool cancel=p->cancel;unlock(&p->mutex);if(cancel)plz_fileops_cancel(p->ops);
  PlzFileOpProgress progress=plz_fileops_step(p->ops);lock(&p->mutex);p->progress=progress;unlock(&p->mutex);
  if(progress.stage==PLZ_FILE_FINISHED||progress.stage==PLZ_FILE_FAILED||progress.stage==PLZ_FILE_CANCELED)break;
  pause_worker();
 }
 lock(&p->mutex);p->progress=plz_fileops_progress(p->ops);if(r!=PLZ_FILE_OK&&p->progress.stage!=PLZ_FILE_FAILED&&p->progress.stage!=PLZ_FILE_CANCELED)p->progress=(PlzFileOpProgress){.stage=PLZ_FILE_FAILED,.result=r};p->running=false;unlock(&p->mutex);
}
#ifndef __SWITCH__
static void*host_worker(void*arg){worker_main(arg);return NULL;}
#endif
static bool launch(PlzFileOpsPanel*p){
 lock(&p->mutex);p->cancel=false;p->running=true;p->progress=plz_fileops_progress(p->ops);unlock(&p->mutex);
#ifdef __SWITCH__
 Result r=threadCreate(&p->worker,worker_main,p,NULL,0x20000,0x2d,-2);
 if(R_SUCCEEDED(r)){r=threadStart(&p->worker);if(R_SUCCEEDED(r)){p->started=true;return true;}threadClose(&p->worker);}
#else
 if(!pthread_create(&p->worker,NULL,host_worker,p)){p->started=true;return true;}
#endif
 lock(&p->mutex);p->running=false;unlock(&p->mutex);return false;
}
static bool reap(PlzFileOpsPanel*p){
 lock(&p->mutex);bool running=p->running;unlock(&p->mutex);if(running)return false;
 if(p->started){
#ifdef __SWITCH__
  if(R_FAILED(threadWaitForExit(&p->worker))||R_FAILED(threadClose(&p->worker)))return false;
#else
  if(pthread_join(p->worker,NULL))return false;
#endif
  p->started=false;
 }
 return true;
}
PlzFileOpsPanel*plz_fileops_panel_new(const char*root){
 if(!root||!*root||strlen(root)>=ROOT_CAP)return NULL;
 PlzFileOpsPanel*p=calloc(1,sizeof*p);if(!p)return NULL;p->ops=plz_fileops_new(root);if(!p->ops){free(p);return NULL;}
 strcpy(p->root,root);lock_init(&p->mutex);return p;
}
bool plz_fileops_panel_free(PlzFileOpsPanel*p){
 if(!p)return true;
 if(!reap(p)){lock(&p->mutex);p->cancel=true;unlock(&p->mutex);return false;}
 destination_close(p);plz_fileops_free(p->ops);lock_drop(&p->mutex);free(p);return true;
}
PlzFileOpsPanelStage plz_fileops_panel_stage(const PlzFileOpsPanel*p){return p?p->stage:PLZ_FOP_CLOSED;}
bool plz_fileops_panel_open(PlzFileOpsPanel*p,const PlzFileBrowser*b){
 if(!p||!b||p->stage!=PLZ_FOP_CLOSED||!reap(p))return false;
 const PlzBrowserRow*r=plz_file_browser_info(b);if(!r)r=plz_file_browser_row(b,plz_file_browser_selected(b));
 if(!r||r->kind!=PLZ_BROWSER_FILE||!combine(p->source,sizeof p->source,plz_file_browser_path(b),r->name)||!plz_fileops_user_path(p->source)){
  p->progress=(PlzFileOpProgress){.stage=PLZ_FILE_FAILED,.result=PLZ_FILE_PROTECTED};p->stage=PLZ_FOP_RESULT;
  snprintf(p->notice,sizeof p->notice,"Only approved ordinary user files can be changed");return true;
 }
 strcpy(p->name,r->name);p->selected=0;p->notice[0]=0;p->stage=PLZ_FOP_MENU;return true;
}
bool plz_fileops_panel_open_trash(PlzFileOpsPanel*p){
 if(!p||p->stage!=PLZ_FOP_CLOSED||!reap(p))return false;
 p->trash_count=0;p->trash_next=1;p->trash_truncated=false;p->selected=0;p->notice[0]=0;p->stage=PLZ_FOP_TRASH;return true;
}
PlzFileOpProgress plz_fileops_panel_progress(PlzFileOpsPanel*p){
 if(!p)return(PlzFileOpProgress){.stage=PLZ_FILE_FAILED,.result=PLZ_FILE_INVALID};
 lock(&p->mutex);PlzFileOpProgress s=p->progress;unlock(&p->mutex);return s;
}
void plz_fileops_panel_tick(PlzFileOpsPanel*p){
 if(!p)return;
 if(p->stage==PLZ_FOP_WORKING&&reap(p)){p->stage=PLZ_FOP_RESULT;snprintf(p->notice,sizeof p->notice,"%s",result(p->progress.result));}
 if(p->stage==PLZ_FOP_DESTINATION)plz_file_browser_tick(p->dest,16);
 if(p->stage==PLZ_FOP_TRASH)for(unsigned i=0;i<4&&p->trash_next<=PLZ_FILEOPS_TRASH_LIMIT;i++,p->trash_next++){
  PlzFilePlan info;if(plz_fileops_trash_info(p->ops,p->trash_next,&info)){if(p->trash_count<TRASH_ROWS){TrashRow*r=&p->trash_rows[p->trash_count++];r->id=p->trash_next;r->bytes=info.bytes;strcpy(r->destination,info.destination);}else p->trash_truncated=true;}
 }
}
static bool prepare(PlzFileOpsPanel*p,const char*destination){
 PlzFileOpResult r=plz_fileops_plan(p->ops,p->action,p->source,destination,&p->plan);
 if(r!=PLZ_FILE_OK){snprintf(p->notice,sizeof p->notice,"%s",result(r));return false;}
 p->notice[0]=0;p->stage=PLZ_FOP_CONFIRM;return true;
}
static void choose_destination(PlzFileOpsPanel*p){
 char path[PLZ_FILEOPS_PATH_CAP];if(!combine(path,sizeof path,plz_file_browser_path(p->dest),p->name)){snprintf(p->notice,sizeof p->notice,"Destination too long");return;}
 if(prepare(p,path))destination_close(p);
}
static void remove_char(char*s){size_t n=strlen(s);if(!n)return;do n--;while(n&&((unsigned char)s[n]&0xc0)==0x80);s[n]=0;}
void plz_fileops_panel_command(PlzFileOpsPanel*p,PlzFileOpsCommand c){
 if(!p)return;
 if(p->stage==PLZ_FOP_MENU){
  if(c==PLZ_FOP_BACK)p->stage=PLZ_FOP_CLOSED;
  else if(c==PLZ_FOP_UP)p->selected=(p->selected+3)%4;
  else if(c==PLZ_FOP_DOWN)p->selected=(p->selected+1)%4;
  else if(c==PLZ_FOP_ACCEPT){p->action=(PlzFileOpKind)p->selected;p->notice[0]=0;
   if(p->action==PLZ_FILE_COPY||p->action==PLZ_FILE_MOVE){p->dest=plz_file_browser_open(p->root);if(p->dest)p->stage=PLZ_FOP_DESTINATION;else snprintf(p->notice,sizeof p->notice,"Destination browser unavailable");}
   else if(p->action==PLZ_FILE_RENAME){strcpy(p->edit,p->name);p->key=0;p->stage=PLZ_FOP_RENAME;}
   else (void)prepare(p,NULL);
  }
  return;
 }
 if(p->stage==PLZ_FOP_DESTINATION){
  if(c==PLZ_FOP_BACK){if(!plz_file_browser_back(p->dest)){destination_close(p);p->stage=PLZ_FOP_MENU;}}
  else if(c==PLZ_FOP_UP)plz_file_browser_move(p->dest,-1);
  else if(c==PLZ_FOP_DOWN)plz_file_browser_move(p->dest,1);
  else if(c==PLZ_FOP_PREV_PAGE)plz_file_browser_page(p->dest,-1);
  else if(c==PLZ_FOP_NEXT_PAGE)plz_file_browser_page(p->dest,1);
  else if(c==PLZ_FOP_ACCEPT){const PlzBrowserRow*r=plz_file_browser_row(p->dest,plz_file_browser_selected(p->dest));if(r&&r->kind==PLZ_BROWSER_FOLDER)(void)plz_file_browser_accept(p->dest);}
  else if(c==PLZ_FOP_EXTRA||c==PLZ_FOP_FINISH)choose_destination(p);
  return;
 }
 if(p->stage==PLZ_FOP_RENAME){
  size_t count=sizeof keys-1;
  if(c==PLZ_FOP_BACK){p->stage=PLZ_FOP_MENU;return;}
  if(c==PLZ_FOP_LEFT)p->key=(p->key+(unsigned)count-1)%count;
  if(c==PLZ_FOP_RIGHT)p->key=(p->key+1)%count;
  if(c==PLZ_FOP_UP)p->key=(p->key+(unsigned)count-KEY_COLS)%count;
  if(c==PLZ_FOP_DOWN)p->key=(p->key+KEY_COLS)%count;
  if(c==PLZ_FOP_EXTRA)remove_char(p->edit);
  if(c==PLZ_FOP_ACCEPT){size_t n=strlen(p->edit);if(n+1<sizeof p->edit){p->edit[n]=keys[p->key];p->edit[n+1]=0;}}
  if(c==PLZ_FOP_FINISH){char parent[PLZ_FILEOPS_PATH_CAP],path[PLZ_FILEOPS_PATH_CAP];strcpy(parent,p->source);char*slash=strrchr(parent,'/');if(!slash)return;*slash=0;if(!combine(path,sizeof path,parent,p->edit)){snprintf(p->notice,sizeof p->notice,"Name too long");return;} (void)prepare(p,path);}
  return;
 }
 if(p->stage==PLZ_FOP_TRASH){
  if(c==PLZ_FOP_BACK){p->stage=PLZ_FOP_CLOSED;return;}
  if(c==PLZ_FOP_UP&&p->selected)p->selected--;
  if(c==PLZ_FOP_DOWN&&p->selected+1<p->trash_count)p->selected++;
  if(c==PLZ_FOP_PREV_PAGE)p->selected=p->selected>=7?p->selected-7:0;
  if(c==PLZ_FOP_NEXT_PAGE&&p->trash_count)p->selected=p->selected+7<p->trash_count?p->selected+7:p->trash_count-1;
  if(c==PLZ_FOP_ACCEPT&&p->selected<p->trash_count){PlzFileOpResult r=plz_fileops_plan_restore(p->ops,p->trash_rows[p->selected].id,&p->plan);if(r==PLZ_FILE_OK){p->action=PLZ_FILE_RESTORE;p->stage=PLZ_FOP_CONFIRM;}else snprintf(p->notice,sizeof p->notice,"%s",result(r));}
  return;
 }
 if(p->stage==PLZ_FOP_CONFIRM){
  if(c==PLZ_FOP_BACK){plz_fileops_cancel(p->ops);p->stage=PLZ_FOP_CLOSED;return;}
  if(c==PLZ_FOP_ACCEPT){if(launch(p))p->stage=PLZ_FOP_WORKING;else{plz_fileops_cancel(p->ops);p->stage=PLZ_FOP_RESULT;p->progress=(PlzFileOpProgress){.stage=PLZ_FILE_FAILED,.result=PLZ_FILE_IO};snprintf(p->notice,sizeof p->notice,"Worker unavailable; no operation performed");}}
  return;
 }
 if(p->stage==PLZ_FOP_WORKING&&c==PLZ_FOP_BACK){lock(&p->mutex);p->cancel=true;unlock(&p->mutex);return;}
 if(p->stage==PLZ_FOP_RESULT&&(c==PLZ_FOP_BACK||c==PLZ_FOP_ACCEPT))p->stage=PLZ_FOP_CLOSED;
}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_fileops_panel_touch(PlzFileOpsPanel*p,int x,int y){
 if(!p)return;
 if(p->stage==PLZ_FOP_DESTINATION){
  if(y>=655){plz_fileops_panel_command(p,x<640?PLZ_FOP_EXTRA:PLZ_FOP_BACK);return;}
  PlzBrowserTouch a=plz_file_browser_touch(p->dest,x,y);
  if(a==PLZ_BROWSER_TOUCH_ACCEPT)plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);else if(a==PLZ_BROWSER_TOUCH_BACK)plz_fileops_panel_command(p,PLZ_FOP_BACK);else if(a==PLZ_BROWSER_TOUCH_PREV)plz_fileops_panel_command(p,PLZ_FOP_PREV_PAGE);else if(a==PLZ_BROWSER_TOUCH_NEXT)plz_fileops_panel_command(p,PLZ_FOP_NEXT_PAGE);else if(a==PLZ_BROWSER_TOUCH_REFRESH)(void)plz_file_browser_refresh(p->dest);return;
 }
 if(y>=620){PlzFileOpsCommand c=x>=850?PLZ_FOP_BACK:p->stage==PLZ_FOP_RENAME?(x<430?PLZ_FOP_EXTRA:PLZ_FOP_FINISH):PLZ_FOP_ACCEPT;plz_fileops_panel_command(p,c);return;}
 if(p->stage==PLZ_FOP_MENU){for(unsigned i=0;i<4;i++)if(inside((PlzRect){65,150+(int)i*85,1150,72},x,y)){p->selected=i;plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);return;}}
 if(p->stage==PLZ_FOP_RENAME){for(unsigned i=0;i<sizeof keys-1;i++)if(inside((PlzRect){52+(int)(i%KEY_COLS)*118,158+(int)(i/KEY_COLS)*65,108,58},x,y)){p->key=i;plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);return;}}
 if(p->stage==PLZ_FOP_TRASH){unsigned first=p->selected/7*7;for(unsigned i=0;i<7&&first+i<p->trash_count;i++)if(inside((PlzRect){50,100+(int)i*70,1180,64},x,y)){bool same=p->selected==first+i;p->selected=first+i;if(same)plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);return;}}
}
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t c,const char*s){p->text(p->ctx,r,size,c,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,12,bg);p->text(p->ctx,r,22,fg,PLZ_TEXT_CENTER,s);}
void plz_fileops_panel_paint(const PlzFileOpsPanel*p,const PlzPaint*paint,PlzStyle st,const PlzCustomColors*pal){
 if(!p||!paint||!paint->rect||!paint->text||p->stage==PLZ_FOP_CLOSED)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 if(p->stage==PLZ_FOP_DESTINATION){plz_file_browser_paint(p->dest,paint,st,pal);paint->rect(paint->ctx,(PlzRect){0,655,1280,65},0,bg);button(paint,(PlzRect){30,660,600,54},accent,card,"Y Choose this folder");button(paint,(PlzRect){650,660,600,54},card,fg,"B Parent / Cancel");if(p->notice[0])text(paint,(PlzRect){240,615,800,38},19,fg,p->notice);return;}
 paint->rect(paint->ctx,(PlzRect){0,0,1280,720},0,bg);text(paint,(PlzRect){45,20,1190,58},30,fg,"Plaza / Optional user-file operations");
 if(p->stage==PLZ_FOP_MENU){text(paint,(PlzRect){65,82,1150,50},21,fg,p->source);for(unsigned i=0;i<4;i++){PlzRect r={65,150+(int)i*85,1150,72};paint->rect(paint->ctx,r,12,p->selected==i?accent:card);text(paint,(PlzRect){r.x+20,r.y+4,r.w-40,r.h-8},26,p->selected==i?card:fg,operation((PlzFileOpKind)i));}text(paint,(PlzRect){65,505,1150,50},19,fg,"Only approved user-data files. No system files, games, saves or execution.");}
 else if(p->stage==PLZ_FOP_RENAME){text(paint,(PlzRect){50,90,1180,55},26,fg,p->edit);for(unsigned i=0;i<sizeof keys-1;i++){char s[2]={keys[i],0};button(paint,(PlzRect){52+(int)(i%KEY_COLS)*118,158+(int)(i/KEY_COLS)*65,108,58},i==p->key?accent:card,i==p->key?card:fg,s);} }
 else if(p->stage==PLZ_FOP_TRASH){unsigned first=p->selected/7*7;char line[160];for(unsigned i=0;i<7&&first+i<p->trash_count;i++){
  const TrashRow*info=&p->trash_rows[first+i];unsigned id=info->id;
  PlzRect r={50,100+(int)i*70,1180,64};paint->rect(paint->ctx,r,10,p->selected==first+i?accent:card);snprintf(line,sizeof line,"Item %04u | %llu bytes",id,(unsigned long long)info->bytes);text(paint,(PlzRect){r.x+12,r.y+1,r.w-24,28},18,p->selected==first+i?card:fg,line);text(paint,(PlzRect){r.x+12,r.y+29,r.w-24,32},20,p->selected==first+i?card:fg,info->destination);
 }snprintf(line,sizeof line,"%u recoverable files%s | No permanent purge",p->trash_count,p->trash_next<=PLZ_FILEOPS_TRASH_LIMIT?" (checking)":p->trash_truncated?" (first 128)":"");text(paint,(PlzRect){50,590,1180,26},17,fg,line);}
 else if(p->stage==PLZ_FOP_CONFIRM){
  text(paint,(PlzRect){65,95,1150,50},29,fg,operation(p->plan.kind));text(paint,(PlzRect){65,160,1150,34},19,fg,"Exact source:");text(paint,(PlzRect){65,195,1150,60},24,fg,p->plan.source);
  text(paint,(PlzRect){65,270,1150,34},19,fg,"Destination:");text(paint,(PlzRect){65,305,1150,60},24,fg,p->plan.destination[0]?p->plan.destination:"Unique reversible Plaza trash item");
  char bytes[96];snprintf(bytes,sizeof bytes,"%llu bytes | SHA-256 verification before commit",(unsigned long long)p->plan.bytes);text(paint,(PlzRect){65,400,1150,60},21,fg,bytes);
  text(paint,(PlzRect){65,480,1150,60},19,fg,"No overwrite. Cancel leaves original file in place.");
 }
 else if(p->stage==PLZ_FOP_WORKING||p->stage==PLZ_FOP_RESULT){
  PlzFileOpProgress s=plz_fileops_panel_progress((PlzFileOpsPanel*)p);char line[160];const char*ph=s.stage==PLZ_FILE_COPYING?"Copying":s.stage==PLZ_FILE_HASHING?"Hashing":s.stage==PLZ_FILE_VERIFYING?"Verifying SHA-256":s.stage==PLZ_FILE_COMMITTING?"Committing":result(s.result);
  text(paint,(PlzRect){65,120,1150,65},30,fg,ph);snprintf(line,sizeof line,"%llu / %llu bytes",(unsigned long long)s.processed,(unsigned long long)s.total);text(paint,(PlzRect){65,210,1150,50},22,fg,line);
  unsigned width=s.total?(unsigned)(s.processed*1000/s.total):0;if(width>1000)width=1000;paint->rect(paint->ctx,(PlzRect){65,290,1000,30},10,card);if(width)paint->rect(paint->ctx,(PlzRect){65,290,(int)width,30},10,accent);
  if(s.trash_id){snprintf(line,sizeof line,"Recoverable trash item %04u",s.trash_id);text(paint,(PlzRect){65,360,1150,50},21,fg,line);}
  if(s.staged_retained)text(paint,(PlzRect){65,425,1150,55},19,fg,"Uncertain temporary file retained; no unsafe cleanup.");
 }
 if(p->notice[0])text(paint,(PlzRect){65,562,1150,48},19,fg,p->notice);
 if(p->stage==PLZ_FOP_RENAME){button(paint,(PlzRect){45,630,360,65},card,fg,"X Backspace");button(paint,(PlzRect){445,630,360,65},accent,card,"+ Review name");}
 else if(p->stage!=PLZ_FOP_WORKING)button(paint,(PlzRect){45,630,760,65},accent,card,p->stage==PLZ_FOP_CONFIRM?"A Confirm exact operation":p->stage==PLZ_FOP_TRASH?"A Review restore":p->stage==PLZ_FOP_RESULT?"A Done":"A Select");
 button(paint,(PlzRect){850,630,385,65},card,fg,p->stage==PLZ_FOP_WORKING?"B Request cancel":"B Back / Cancel");
}
