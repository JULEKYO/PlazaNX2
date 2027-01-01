/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "file_ops_panel.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
static void mkdirp(const char*root,const char*leaf){char p[512];snprintf(p,sizeof p,"%s/%s",root,leaf);assert(!mkdir(p,0700));}
static void file(const char*root,const char*leaf){char p[512];snprintf(p,sizeof p,"%s/%s",root,leaf);FILE*f=fopen(p,"wb");assert(f&&fputs("hello user file",f)>=0&&!fclose(f));}
static bool exists(const char*root,const char*leaf){char p[512];struct stat st;snprintf(p,sizeof p,"%s/%s",root,leaf);return !lstat(p,&st);}
static void unfile(const char*root,const char*leaf){char p[512];snprintf(p,sizeof p,"%s/%s",root,leaf);assert(!unlink(p));}
static void undirectory(const char*root,const char*leaf){char p[512];snprintf(p,sizeof p,"%s/%s",root,leaf);assert(!rmdir(p));}
static void tick_browser(PlzFileBrowser*b){for(unsigned i=0;i<1000&&plz_file_browser_state(b)==PLZ_BROWSER_LOADING;i++)plz_file_browser_tick(b,16);}
static void choose(PlzFileBrowser*b,const char*name){tick_browser(b);for(size_t i=0;i<plz_file_browser_count(b);i++)if(!strcmp(plz_file_browser_row(b,i)->name,name)){assert(plz_file_browser_choose(b,i));return;}assert(0);}
static void wait_result(PlzFileOpsPanel*p){for(unsigned i=0;i<2000&&plz_fileops_panel_stage(p)==PLZ_FOP_WORKING;i++){plz_fileops_panel_tick(p);struct timespec t={0,1000000};nanosleep(&t,NULL);}assert(plz_fileops_panel_stage(p)==PLZ_FOP_RESULT);}
static unsigned painted;
static void rect(void*c,PlzRect r,int radius,uint32_t color){(void)c;(void)radius;(void)color;assert(r.w>0&&r.h>0);painted++;}
static void text(void*c,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){(void)c;(void)size;(void)color;(void)align;assert(s&&r.w>0&&r.h>0);painted++;}
int main(void){
 char root[]="/tmp/plz-fop-panel-XXXXXX";assert(mkdtemp(root));mkdirp(root,"Documents");mkdirp(root,"Downloads");mkdirp(root,"switch");mkdirp(root,"switch/Plaza-NX2");file(root,"Documents/note.txt");
 PlzFileBrowser*b=plz_file_browser_open(root);assert(b);choose(b,"Documents");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);choose(b,"note.txt");
 PlzFileOpsPanel*p=plz_fileops_panel_new(root);assert(p&&plz_fileops_panel_stage(p)==PLZ_FOP_CLOSED);PlzPaint paint={rect,text,NULL,NULL};
 assert(plz_fileops_panel_open(p,b));assert(plz_fileops_panel_stage(p)==PLZ_FOP_MENU);
 plz_fileops_panel_paint(p,&paint,PLZ_DS,NULL);assert(painted>8);
 plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);assert(plz_fileops_panel_stage(p)==PLZ_FOP_DESTINATION);
 for(unsigned i=0;i<40;i++)plz_fileops_panel_tick(p);
 plz_fileops_panel_touch(p,400,225); /* root sorted: Documents, Downloads, switch */
 plz_fileops_panel_touch(p,400,225);for(unsigned i=0;i<20;i++)plz_fileops_panel_tick(p);
 plz_fileops_panel_command(p,PLZ_FOP_EXTRA);assert(plz_fileops_panel_stage(p)==PLZ_FOP_CONFIRM&&!exists(root,"Downloads/note.txt"));
 plz_fileops_panel_command(p,PLZ_FOP_BACK);assert(plz_fileops_panel_stage(p)==PLZ_FOP_CLOSED&&!exists(root,"Downloads/note.txt"));
 assert(plz_fileops_panel_open(p,b));plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);for(unsigned i=0;i<40;i++)plz_fileops_panel_tick(p);plz_fileops_panel_touch(p,400,225);plz_fileops_panel_touch(p,400,225);for(unsigned i=0;i<20;i++)plz_fileops_panel_tick(p);plz_fileops_panel_command(p,PLZ_FOP_EXTRA);
 assert(plz_fileops_panel_stage(p)==PLZ_FOP_CONFIRM);plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);wait_result(p);assert(plz_fileops_panel_progress(p).result==PLZ_FILE_OK&&exists(root,"Downloads/note.txt")&&exists(root,"Documents/note.txt"));plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);
 assert(plz_fileops_panel_open(p,b));plz_fileops_panel_command(p,PLZ_FOP_UP);plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);assert(plz_fileops_panel_stage(p)==PLZ_FOP_CONFIRM&&exists(root,"Documents/note.txt"));
 plz_fileops_panel_touch(p,200,660);wait_result(p);assert(plz_fileops_panel_progress(p).result==PLZ_FILE_OK&&!exists(root,"Documents/note.txt"));plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);
 assert(plz_fileops_panel_open_trash(p));for(unsigned i=0;i<20;i++)plz_fileops_panel_tick(p);painted=0;plz_fileops_panel_paint(p,&paint,PLZ_DS,NULL);assert(painted>5);
 plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);assert(plz_fileops_panel_stage(p)==PLZ_FOP_CONFIRM&&!exists(root,"Documents/note.txt"));plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);wait_result(p);assert(plz_fileops_panel_progress(p).result==PLZ_FILE_OK&&exists(root,"Documents/note.txt"));plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);
 assert(plz_file_browser_back(b));choose(b,"Downloads");assert(plz_file_browser_accept(b)==PLZ_BROWSER_ENTERED);choose(b,"note.txt");
 assert(plz_fileops_panel_open(p,b));plz_fileops_panel_command(p,PLZ_FOP_DOWN);plz_fileops_panel_command(p,PLZ_FOP_DOWN);plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);assert(plz_fileops_panel_stage(p)==PLZ_FOP_RENAME);
 for(unsigned i=0;i<8;i++)plz_fileops_panel_command(p,PLZ_FOP_EXTRA);
 const unsigned letters[]={0,65,19,23,19};for(unsigned i=0;i<5;i++)plz_fileops_panel_touch(p,52+(letters[i]%10)*118+8,158+(letters[i]/10)*65+8);
 plz_fileops_panel_command(p,PLZ_FOP_FINISH);assert(plz_fileops_panel_stage(p)==PLZ_FOP_CONFIRM&&!exists(root,"Downloads/a.txt"));plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);wait_result(p);assert(plz_fileops_panel_progress(p).result==PLZ_FILE_OK&&exists(root,"Downloads/a.txt")&&!exists(root,"Downloads/note.txt"));plz_fileops_panel_command(p,PLZ_FOP_ACCEPT);
 assert(plz_fileops_panel_free(p));plz_file_browser_close(b);unfile(root,"Documents/note.txt");unfile(root,"Downloads/a.txt");unfile(root,"switch/Plaza-NX2/trash/item-0001/manifest");undirectory(root,"switch/Plaza-NX2/trash/item-0001");undirectory(root,"switch/Plaza-NX2/trash");undirectory(root,"switch/Plaza-NX2");undirectory(root,"switch");undirectory(root,"Documents");undirectory(root,"Downloads");assert(!rmdir(root));
 puts("PASS actual optional browser panel: read-only default, cancel exact copy, destination picker confirmed copy, touch confirmed trash, restore list, rename keyboard, async progress, painter");
}
