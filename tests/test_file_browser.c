/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "file_browser_view.h"
#include "raster.h"
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef PLZ_BROWSER_ASYNC_HOST_TEST
#include <switch.h>
#include <pthread.h>
#include <stdatomic.h>
static pthread_t main_thread;static atomic_uint dirs,joins;
DIR*__real_opendir(const char*);DIR*__real_fdopendir(int);
DIR*__wrap_opendir(const char*p){assert(!pthread_equal(pthread_self(),main_thread));atomic_fetch_add(&dirs,1);return __real_opendir(p);}
DIR*__wrap_fdopendir(int fd){assert(!pthread_equal(pthread_self(),main_thread));atomic_fetch_add(&dirs,1);return __real_fdopendir(fd);}
int __real_open(const char*,int,...);
int __wrap_open(const char*p,int flags,...){assert(!pthread_equal(pthread_self(),main_thread));assert((flags&O_DIRECTORY)&&!(flags&O_WRONLY)&&!(flags&O_RDWR)&&!(flags&O_CREAT));return __real_open(p,flags);}
static void*start(void*arg){Thread*t=arg;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*stack,size_t bytes,int priority,int cpu){(void)stack;(void)bytes;(void)priority;(void)cpu;t->entry=fn;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}Result threadWaitForExit(Thread*t){Result r=(Result)pthread_join(t->id,NULL);atomic_fetch_add(&joins,1);return r;}Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t ns){if(ns>0){struct timespec t={ns/1000000000,ns%1000000000};nanosleep(&t,NULL);}}
#endif
static void path(char*out,const char*a,const char*b){assert(snprintf(out,2048,"%s/%s",a,b)>0);}
static void put(const char*p,const void*d,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(d,1,n,f)==n&&!fclose(f));}
static void files(const char*dir,unsigned n,bool remove_files){char name[64],p[2048];for(unsigned i=0;i<n;i++){snprintf(name,sizeof name,"item%04u.bin",i);path(p,dir,name);if(remove_files)assert(!unlink(p));else put(p,"fixture",7);}}
static void complete(PlzFileBrowser*b){for(unsigned n=0;n<10000;n++){plz_file_browser_tick(b,16);if(plz_file_browser_state(b)!=PLZ_BROWSER_LOADING)return;
#ifdef PLZ_BROWSER_ASYNC_HOST_TEST
 svcSleepThread(1000000);
#endif
 }assert(!"browser timeout");}
static size_t find(PlzFileBrowser*b,const char*name){for(size_t i=0;i<plz_file_browser_count(b);i++)if(!strcmp(plz_file_browser_row(b,i)->name,name))return i;return SIZE_MAX;}
static void choose(PlzFileBrowser*b,const char*name){size_t i=find(b,name);assert(i!=SIZE_MAX&&plz_file_browser_choose(b,i));}
static void paint(PlzFileBrowser*b){size_t n=1280*720*4;unsigned char*pix=malloc(n+16);assert(pix);memset(pix,0xab,n+16);PlzRaster r;assert(plz_raster_init(&r,pix,1280*4,1280,720));PlzPaint p=plz_raster_paint(&r);for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){plz_file_browser_paint(b,&p,(PlzStyle)i,NULL);plz_file_browser_paint_mode(b,&p,(PlzStyle)i,NULL,true);}for(size_t i=n;i<n+16;i++)assert(pix[i]==0xab);free(pix);}
int main(void){
#ifdef PLZ_BROWSER_ASYNC_HOST_TEST
 main_thread=pthread_self();
#endif
 char root[]="/tmp/plz-browser-XXXXXX";assert(mkdtemp(root));char games[2048],big[2048],nintendo[2048],sw[2048],plaza[2048],themes[2048],saves[2048],file[2048],secret[2048],link[2048],moved[2048];
 path(games,root,"Games");path(big,root,"Big");path(nintendo,root,"Nintendo");path(sw,root,"switch");assert(!mkdir(games,0700)&&!mkdir(big,0700)&&!mkdir(nintendo,0700)&&!mkdir(sw,0700));
 path(plaza,sw,"Plaza-NX2");assert(!mkdir(plaza,0700));path(themes,plaza,"themes");assert(!mkdir(themes,0700));path(saves,games,"saves");assert(!mkdir(saves,0700));path(secret,saves,"private.sav");put(secret,"DO NOT READ",11);path(file,games,"ordinary.nsp");put(file,"original file",13);path(link,root,"symlink");assert(!symlink(games,link));files(games,20,false);files(big,1100,false);
 PlzFileBrowser*b=plz_file_browser_open(root);assert(b&&plz_file_browser_state(b)==PLZ_BROWSER_LOADING);complete(b);assert(plz_file_browser_state(b)==PLZ_BROWSER_READY&&!strcmp(plz_file_browser_path(b),"sdmc:/")&&plz_file_browser_count(b)==4&&find(b,"symlink")==SIZE_MAX);
 choose(b,"Nintendo");assert(plz_file_browser_row(b,plz_file_browser_selected(b))->kind==PLZ_BROWSER_PROTECTED&&plz_file_browser_accept(b)==PLZ_BROWSER_BLOCKED&&!strcmp(plz_file_browser_path(b),"sdmc:/"));
 choose(b,"Games");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);complete(b);assert(!strcmp(plz_file_browser_path(b),"sdmc:/Games")&&plz_file_browser_count(b)==22&&find(b,"private.sav")==SIZE_MAX);paint(b);
 /* Query/filter/sort are only local indexed rows. No recursive traversal.
    Preserve selected identity while sorting; protected rows stay locked. */
 size_t visited=plz_file_browser_stats(b).visited;assert(plz_file_browser_set_query(b,"ITEM000")&&plz_file_browser_count(b)==10&&plz_file_browser_listed(b)==22&&plz_file_browser_stats(b).visited==visited);choose(b,"item0003.bin");plz_file_browser_sort_step(b,1);assert(!strcmp(plz_file_browser_row(b,0)->name,"item0009.bin")&&!strcmp(plz_file_browser_row(b,plz_file_browser_selected(b))->name,"item0003.bin"));
 plz_file_browser_filter_step(b,1);assert(plz_file_browser_count(b)==0);paint(b);plz_file_browser_filter_step(b,1);assert(plz_file_browser_count(b)==10);plz_file_browser_filter_step(b,1);
 assert(plz_file_browser_search_open(b));paint(b);plz_file_browser_search_press(b,45);plz_file_browser_search_press(b,14);plz_file_browser_search_done(b,false);assert(!strcmp(plz_file_browser_query(b),"ITEM000"));
 assert(plz_file_browser_touch_mode(b,500,40,true)==PLZ_BROWSER_TOUCH_SELECTED&&plz_file_browser_search_active(b));plz_file_browser_search_press(b,45);plz_file_browser_search_move(b,-1,0);assert(plz_file_browser_touch_mode(b,64+6*146+20,194+67+20,true)==PLZ_BROWSER_TOUCH_SELECTED);plz_file_browser_search_press(b,17);plz_file_browser_search_press(b,3);plz_file_browser_search_press(b,8);plz_file_browser_search_press(b,13);assert(plz_file_browser_touch_mode(b,1000,620,true)==PLZ_BROWSER_TOUCH_SELECTED);assert(!plz_file_browser_search_active(b)&&!strcmp(plz_file_browser_query(b),"ORDIN")&&plz_file_browser_count(b)==1&&!strcmp(plz_file_browser_row(b,0)->name,"ordinary.nsp"));paint(b);
 assert(plz_file_browser_refresh(b));complete(b);assert(plz_file_browser_count(b)==1&&!strcmp(plz_file_browser_query(b),"ORDIN"));
 assert(plz_file_browser_set_query(b,"")&&plz_file_browser_count(b)==22);plz_file_browser_sort_step(b,1);assert(plz_file_browser_sort(b)==PLZ_BROWSER_SORT_SIZE&&plz_file_browser_row(b,1)->bytes==13);plz_file_browser_sort_step(b,1);assert(plz_file_browser_sort(b)==PLZ_BROWSER_SORT_MODIFIED);plz_file_browser_sort_step(b,1);assert(plz_file_browser_sort(b)==PLZ_BROWSER_SORT_NAME_ASC);
 assert(plz_file_browser_touch_mode(b,270,115,true)==PLZ_BROWSER_TOUCH_SELECTED);complete(b);assert(!strcmp(plz_file_browser_path(b),"sdmc:/")&&plz_file_browser_count(b)==4);choose(b,"Games");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);complete(b);
 assert(plz_file_browser_choose(b,0));plz_file_browser_page(b,1);assert(plz_file_browser_selected(b)==8);plz_file_browser_page(b,-1);assert(plz_file_browser_selected(b)==0);plz_file_browser_move(b,1);assert(plz_file_browser_selected(b)==1);plz_file_browser_move(b,-1);assert(plz_file_browser_selected(b)==0);
 choose(b,"saves");assert(plz_file_browser_accept(b)==PLZ_BROWSER_BLOCKED);choose(b,"ordinary.nsp");assert(plz_file_browser_accept(b)==PLZ_BROWSER_INFO);const PlzBrowserRow*info=plz_file_browser_info(b);assert(info&&info->kind==PLZ_BROWSER_FILE&&info->bytes==13&&!strcmp(info->name,"ordinary.nsp"));char canonical[PLZ_PATH_CAP];assert(plz_file_browser_info_path(b,canonical,sizeof canonical)&&!strcmp(canonical,"sdmc:/Games/ordinary.nsp"));assert(!plz_file_browser_discovery_action(b));plz_file_browser_discovery(b,"Synthetic selected-file status",true);assert(plz_file_browser_discovery_action(b)&&plz_file_browser_touch(b,80,480)==PLZ_BROWSER_TOUCH_REFRESH);paint(b);plz_file_browser_discovery(b,"Scan busy",false);assert(plz_file_browser_touch(b,80,480)==PLZ_BROWSER_TOUCH_NONE);paint(b);assert(plz_file_browser_touch(b,60,620)==PLZ_BROWSER_TOUCH_BACK);assert(plz_file_browser_back(b)&&!plz_file_browser_info(b));assert(plz_file_browser_back(b));complete(b);
 choose(b,"Big");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);
#ifdef PLZ_BROWSER_ASYNC_HOST_TEST
 for(unsigned i=0;i<1000&&plz_file_browser_stats(b).visited<32;i++){plz_file_browser_tick(b,0);svcSleepThread(1000000);}assert(plz_file_browser_stats(b).visited>=32&&plz_file_browser_stats(b).visited<=34&&!plz_file_browser_count(b));
#else
 plz_file_browser_tick(b,16);assert(plz_file_browser_count(b)<=16);
#endif
 /* Navigate away while old enumeration is queued; stale Big results cannot
    leak into root. Then enumerate Big to its explicit hard limit. */
 assert(plz_file_browser_back(b));complete(b);assert(plz_file_browser_count(b)==4&&find(b,"item0000.bin")==SIZE_MAX);
 choose(b,"Big");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);complete(b);assert(plz_file_browser_state(b)==PLZ_BROWSER_TRUNCATED&&plz_file_browser_count(b)==PLZ_FILE_BROWSER_LIMIT&&plz_file_browser_stats(b).visited<=4096);paint(b);
 assert(plz_file_browser_choose(b,PLZ_FILE_BROWSER_LIMIT-1));plz_file_browser_page(b,1);assert(plz_file_browser_selected(b)==PLZ_FILE_BROWSER_LIMIT-1);assert(plz_file_browser_touch(b,60,620)==PLZ_BROWSER_TOUCH_PREV);assert(plz_file_browser_back(b));complete(b);
 choose(b,"switch");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);complete(b);choose(b,"Plaza-NX2");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);complete(b);assert(find(b,"themes")!=SIZE_MAX&&plz_file_browser_back(b));complete(b);assert(plz_file_browser_back(b));complete(b);
 /* Dedicated workspace: a visible shortcut from anywhere does not create
    anything until a second explicit confirmation. No existing files touched. */
 char workspace[2048],nested[2048],collision[2048],protected[2048],relocate[2048],foreign[2048];
 path(workspace,plaza,"workspace");path(nested,workspace,"AB");path(collision,workspace,"EXISTS");path(protected,workspace,"SAVES");path(relocate,plaza,"workspace-relocated");path(foreign,root,"AB");
 assert(plz_file_browser_touch_mode(b,450,115,true)==PLZ_BROWSER_TOUCH_SELECTED);complete(b);assert(!strcmp(plz_file_browser_path(b),"sdmc:/switch/Plaza-NX2")&&!plz_file_browser_workspace_exists(b));
 assert(plz_file_browser_workspace_open(b)&&plz_file_browser_create_confirming(b)&&!strcmp(plz_file_browser_search_draft(b),"workspace"));paint(b);
 assert(access(workspace,F_OK)!=0);assert(plz_file_browser_touch_mode(b,100,620,true)==PLZ_BROWSER_TOUCH_SELECTED&&!plz_file_browser_creating(b)&&access(workspace,F_OK)!=0);
 assert(plz_file_browser_workspace_open(b)&&plz_file_browser_create_confirming(b));assert(plz_file_browser_touch_mode(b,1000,620,true)==PLZ_BROWSER_TOUCH_SELECTED);complete(b);
 assert(!strcmp(plz_file_browser_notice(b),"Workspace folder created")&&find(b,"workspace")!=SIZE_MAX&&plz_file_browser_workspace_exists(b));
 assert(plz_file_browser_workspace_open(b));complete(b);assert(!strcmp(plz_file_browser_path(b),"sdmc:/switch/Plaza-NX2/workspace"));
 put(collision,"leave me alone",14);assert(!mkdir(protected,0700));assert(plz_file_browser_refresh(b));complete(b);
 assert(plz_file_browser_workspace_open(b)&&plz_file_browser_creating(b)&&!plz_file_browser_create_confirming(b));paint(b);
 plz_file_browser_search_press(b,0);plz_file_browser_search_press(b,1);assert(plz_file_browser_create_name_valid(b));plz_file_browser_search_done(b,true);assert(plz_file_browser_create_confirming(b)&&access(nested,F_OK)!=0);
 plz_file_browser_search_done(b,false);assert(!plz_file_browser_search_active(b)&&access(nested,F_OK)!=0);
 assert(plz_file_browser_workspace_open(b));plz_file_browser_search_press(b,0);plz_file_browser_search_press(b,1);plz_file_browser_search_done(b,true);plz_file_browser_search_press(b,0);complete(b);
 assert(find(b,"AB")!=SIZE_MAX&&access(nested,F_OK)==0&&!strcmp(plz_file_browser_notice(b),"Workspace folder created"));
 assert(plz_file_browser_workspace_open(b));plz_file_browser_search_press(b,4);plz_file_browser_search_press(b,23);plz_file_browser_search_press(b,8);plz_file_browser_search_press(b,18);plz_file_browser_search_press(b,19);plz_file_browser_search_press(b,18);plz_file_browser_search_done(b,true);assert(plz_file_browser_create_confirming(b));plz_file_browser_search_done(b,true);complete(b);assert(!strcmp(plz_file_browser_notice(b),"Name already exists; nothing overwritten"));
 assert(plz_file_browser_workspace_open(b));plz_file_browser_search_press(b,18);plz_file_browser_search_press(b,0);plz_file_browser_search_press(b,21);plz_file_browser_search_press(b,4);plz_file_browser_search_press(b,18);assert(!plz_file_browser_create_name_valid(b));plz_file_browser_search_done(b,true);assert(!plz_file_browser_create_confirming(b));plz_file_browser_search_done(b,false);
 assert(plz_file_browser_workspace_open(b));plz_file_browser_search_press(b,36);plz_file_browser_search_press(b,36);assert(!plz_file_browser_create_name_valid(b));plz_file_browser_search_done(b,true);assert(!plz_file_browser_create_confirming(b));plz_file_browser_search_done(b,false);
 choose(b,"SAVES");assert(plz_file_browser_accept(b)==PLZ_BROWSER_BLOCKED);
 /* Rename is confined to ordinary folders in the dedicated workspace:
    no file writes, recursive metadata-only validation, and no existing target. */
 char doc[2048],renamed[2048],renamed_doc[2048],late_target[2048],nested_protected[2048],payload[2048],nested_old[2048];
 path(doc,nested,"note.txt");path(renamed,workspace,"C");path(renamed_doc,renamed,"note.txt");path(late_target,workspace,"D");path(nested_protected,nested,"SAVES");path(payload,nested,"game.nro");path(nested_old,workspace,"AB-old");
 put(doc,"workspace document",18);assert(plz_file_browser_refresh(b));complete(b);choose(b,"AB");assert(plz_file_browser_rename_available(b)&&plz_file_browser_rename_open(b)&&plz_file_browser_renaming(b)&&!strcmp(plz_file_browser_rename_source(b),"AB"));paint(b);
 plz_file_browser_search_press(b,0);plz_file_browser_search_press(b,1);assert(!plz_file_browser_create_name_valid(b));plz_file_browser_search_done(b,false);
 assert(plz_file_browser_rename_open(b));plz_file_browser_search_press(b,2);plz_file_browser_search_done(b,true);assert(plz_file_browser_create_confirming(b));paint(b);assert(plz_file_browser_touch_mode(b,100,620,true)==PLZ_BROWSER_TOUCH_SELECTED&&access(renamed,F_OK)!=0&&access(doc,F_OK)==0);
 choose(b,"SAVES");assert(!plz_file_browser_rename_available(b));choose(b,"EXISTS");assert(!plz_file_browser_rename_available(b));choose(b,"AB");
 assert(plz_file_browser_rename_open(b));plz_file_browser_search_press(b,36);assert(!plz_file_browser_create_name_valid(b));plz_file_browser_search_done(b,false);
 assert(plz_file_browser_rename_open(b));plz_file_browser_search_press(b,3);plz_file_browser_search_done(b,true);assert(plz_file_browser_create_confirming(b));put(late_target,"collision",9);plz_file_browser_search_done(b,true);complete(b);assert(!strcmp(plz_file_browser_notice(b),"Name already exists; nothing overwritten")&&access(doc,F_OK)==0);
 FILE*collision_check=fopen(late_target,"rb");char collision_bytes[10]={0};assert(collision_check&&fread(collision_bytes,1,9,collision_check)==9&&!fclose(collision_check)&&!strcmp(collision_bytes,"collision"));assert(!unlink(late_target));
 assert(!mkdir(nested_protected,0700));assert(plz_file_browser_refresh(b));complete(b);choose(b,"AB");assert(plz_file_browser_rename_open(b));plz_file_browser_search_press(b,2);plz_file_browser_search_done(b,true);plz_file_browser_search_done(b,true);complete(b);assert(!strcmp(plz_file_browser_notice(b),"Folder has protected or unsupported contents; unchanged")&&access(nested_protected,F_OK)==0&&access(renamed,F_OK)!=0);assert(!rmdir(nested_protected));
 put(payload,"EXEC TEST",9);assert(plz_file_browser_refresh(b));complete(b);choose(b,"AB");assert(plz_file_browser_rename_open(b));plz_file_browser_search_press(b,2);plz_file_browser_search_done(b,true);plz_file_browser_search_done(b,true);complete(b);assert(!strcmp(plz_file_browser_notice(b),"Folder has protected or unsupported contents; unchanged")&&access(payload,F_OK)==0);assert(!unlink(payload));
 assert(plz_file_browser_refresh(b));complete(b);choose(b,"AB");assert(plz_file_browser_rename_open(b));plz_file_browser_search_press(b,2);plz_file_browser_search_done(b,true);assert(!rename(nested,nested_old)&&!symlink(root,nested));plz_file_browser_search_done(b,true);complete(b);assert(!strcmp(plz_file_browser_notice(b),"Source changed or unavailable; refresh first")&&access(renamed,F_OK)!=0);assert(!unlink(nested)&&!rename(nested_old,nested));
 assert(plz_file_browser_refresh(b));complete(b);choose(b,"AB");assert(plz_file_browser_touch_mode(b,1100,680,true)==PLZ_BROWSER_TOUCH_SELECTED&&plz_file_browser_renaming(b));plz_file_browser_search_press(b,2);plz_file_browser_search_done(b,true);assert(plz_file_browser_touch_mode(b,1000,620,true)==PLZ_BROWSER_TOUCH_SELECTED);complete(b);
 assert(!strcmp(plz_file_browser_notice(b),"Workspace folder renamed")&&find(b,"AB")==SIZE_MAX&&find(b,"C")!=SIZE_MAX&&!strcmp(plz_file_browser_row(b,plz_file_browser_selected(b))->name,"C")&&access(doc,F_OK)!=0);
 FILE*renamed_file=fopen(renamed_doc,"rb");char doc_bytes[19]={0};assert(renamed_file&&fread(doc_bytes,1,18,renamed_file)==18&&!fclose(renamed_file)&&!strcmp(doc_bytes,"workspace document"));
 assert(!unlink(renamed_doc));assert(plz_file_browser_refresh(b));complete(b);choose(b,"C");assert(plz_file_browser_rename_open(b));plz_file_browser_search_press(b,0);plz_file_browser_search_press(b,1);plz_file_browser_search_done(b,true);plz_file_browser_search_done(b,true);complete(b);assert(access(nested,F_OK)==0&&access(renamed,F_OK)!=0);
 /* Replace a directory after reviewing an otherwise valid new folder. The
    confirmed mkdir must reject the symlink and never create at its target. */
 assert(plz_file_browser_workspace_open(b));plz_file_browser_search_press(b,0);plz_file_browser_search_press(b,1);plz_file_browser_search_done(b,true);assert(plz_file_browser_create_confirming(b));
 assert(!rename(workspace,relocate)&&!symlink(root,workspace));plz_file_browser_search_done(b,true);complete(b);assert(!strcmp(plz_file_browser_notice(b),"Workspace path unavailable or protected")&&access(foreign,F_OK)!=0);
 assert(!unlink(workspace)&&!rename(relocate,workspace));assert(plz_file_browser_root(b));complete(b);
 char contents[20]={0};FILE*check=fopen(collision,"rb");assert(check&&fread(contents,1,14,check)==14&&!fclose(check)&&!strcmp(contents,"leave me alone"));
 assert(!unlink(collision)&&!rmdir(protected)&&!rmdir(nested)&&!rmdir(workspace));
 /* A listed directory replaced by symlink before navigation is rejected. */
 choose(b,"Games");path(moved,root,"Games-old");assert(!rename(games,moved)&&!symlink(moved,games));assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);complete(b);assert(plz_file_browser_state(b)==PLZ_BROWSER_UNAVAILABLE&&!plz_file_browser_count(b));assert(plz_file_browser_back(b));complete(b);assert(!unlink(games)&&!rename(moved,games));assert(!plz_file_browser_back(b));
 plz_file_browser_close(b);
#ifdef PLZ_BROWSER_ASYNC_HOST_TEST
 assert(atomic_load(&dirs)>0&&atomic_load(&joins)==1);
#endif
 FILE*f=fopen(file,"rb");char readback[16]={0};assert(f&&fread(readback,1,13,f)==13&&!strcmp(readback,"original file")&&!fclose(f));f=fopen(secret,"rb");memset(readback,0,sizeof readback);assert(f&&fread(readback,1,11,f)==11&&!strcmp(readback,"DO NOT READ")&&!fclose(f));
 files(games,20,true);files(big,1100,true);assert(!unlink(file)&&!unlink(secret)&&!unlink(link)&&!rmdir(saves)&&!rmdir(games)&&!rmdir(big)&&!rmdir(nintendo)&&!rmdir(themes)&&!rmdir(plaza)&&!rmdir(sw)&&!rmdir(root));
 puts("PASS SD browser read-only browsing, workspace create and guarded folder rename/confirmation/cancel/collision/protected/symlink guard, stale-generation cancellation, paging/touch/info and all theme rendering");
}
