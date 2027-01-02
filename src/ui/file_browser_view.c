/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "file_browser_view.h"
#include "../ui/showcase/files.inc"
#include "../ui/showcase/paint.h"
#include <inttypes.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
static PlzRect row_rect(size_t i){return (PlzRect){44,154+(int)i*54,1192,49};}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static const PlzRect discovery={70,476,370,54};
static const PlzRect parent={44,90,160,50},refresh={1076,90,160,50},prev={44,602,180,48},next={1056,602,180,48};
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){p->text(p->ctx,r,size,color,align,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,8,bg);text(p,(PlzRect){r.x+6,r.y+2,r.w-12,r.h-4},21,fg,PLZ_TEXT_CENTER,s);}
static void date_label(const PlzBrowserRow*r,char*out,size_t cap){
 time_t t=(time_t)r->modified;
 if(r->timestamp_known&&(int64_t)t==r->modified){struct tm utc;if(gmtime_r(&t,&utc)&&strftime(out,cap,"%Y-%m-%d",&utc))return;}
 snprintf(out,cap,"Date N/A");
}
static const char*kind(PlzBrowserKind k){return k==PLZ_BROWSER_FOLDER?"Folder":k==PLZ_BROWSER_PROTECTED?"Protected folder":"File";}
static const char*state_text(PlzBrowserState s){return s==PLZ_BROWSER_LOADING?"Loading directory...":s==PLZ_BROWSER_TRUNCATED?"Listing limit reached; choose another folder":s==PLZ_BROWSER_UNAVAILABLE?"Directory unavailable or protected":"Read-only SD card";}
static void path_label(const char*s,char*out,size_t cap){size_t n=strlen(s);if(n<cap){memcpy(out,s,n+1);return;}size_t tail=cap-12;const char*p=s+n-tail;while(*p&&((unsigned char)*p&0xc0)==0x80)p++;snprintf(out,cap,"sdmc:/.../%s",p);}
static const PlzRect search_button={480,20,236,48},filter_button={728,20,236,48},sort_button={976,20,260,48},root_button={216,90,120,50},workspace_button={348,90,212,50},rename_button={954,660,282,54};
static PlzRect key_rect(size_t k){return (PlzRect){64+(int)(k%PLZ_BROWSER_KEY_COLS)*146,194+(int)(k/PLZ_BROWSER_KEY_COLS)*67,136,57};}
static void search_paint(const PlzFileBrowser*b,const PlzPaint*p,uint32_t bg,uint32_t surface,uint32_t fg,uint32_t accent){
 const bool creating=plz_file_browser_creating(b),confirming=plz_file_browser_create_confirming(b),renaming=plz_file_browser_renaming(b);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);text(p,(PlzRect){44,20,1192,48},31,fg,PLZ_TEXT_LEFT,renaming?"File Manager / Rename workspace folder":creating?"File Manager / Create workspace folder":"File Manager / Find a filename");
 const char*q=plz_file_browser_search_draft(b);
 if(confirming){
  char path[128];path_label(plz_file_browser_path(b),path,sizeof path);
  p->rect(p->ctx,(PlzRect){64,110,1152,450},14,surface);
  text(p,(PlzRect){92,142,1096,52},28,fg,PLZ_TEXT_LEFT,renaming?"Rename this folder?":"Create this empty folder?");
  char names[160];snprintf(names,sizeof names,"%s  >  %s",plz_file_browser_rename_source(b),q);
  text(p,(PlzRect){92,210,1096,55},26,fg,PLZ_TEXT_LEFT,renaming?names:q);
  text(p,(PlzRect){92,280,1096,34},20,fg,PLZ_TEXT_LEFT,"Inside:");
  text(p,(PlzRect){92,324,1096,46},23,fg,PLZ_TEXT_LEFT,path);
  text(p,(PlzRect){92,398,1096,48},23,fg,PLZ_TEXT_LEFT,"Only Plaza's workspace can be changed. Existing names never overwritten.");
  text(p,(PlzRect){92,460,1096,38},19,fg,PLZ_TEXT_LEFT,renaming?"Ordinary contents stay intact. Protected or unverified contents block rename.":"No existing files or game saves are changed.");
  button(p,(PlzRect){64,608,260,48},surface,fg,"B Cancel");button(p,(PlzRect){956,608,260,48},accent,fg,renaming?"A / + Rename folder":"A / + Create folder");
  text(p,(PlzRect){64,666,1152,36},20,fg,PLZ_TEXT_CENTER,renaming?"Review old name, new name and destination before renaming":"Review the name and destination before creating");return;
 }
 p->rect(p->ctx,(PlzRect){64,85,1152,64},12,surface);text(p,(PlzRect){80,90,1120,54},25,fg,PLZ_TEXT_LEFT,*q?q:renaming?"Enter a new folder name":creating?"Enter a folder name":"Type part of a filename (A-Z, digits, symbols)");
 char name_notice[160];if(renaming)snprintf(name_notice,sizeof name_notice,"Rename %s: %s",plz_file_browser_rename_source(b),plz_file_browser_create_name_valid(b)?"ready to review":"choose a new, unused ordinary folder name");
 text(p,(PlzRect){64,154,1152,30},18,fg,PLZ_TEXT_LEFT,renaming?name_notice:creating?(plz_file_browser_create_name_valid(b)?"Name ready for review. Only this workspace may be changed.":"Use A-Z, digits, spaces, - or _. Protected names are not allowed."):"This folder only. Partial name match, ASCII case-insensitive; no file contents read.");
 for(size_t k=0;k<PLZ_BROWSER_KEY_COUNT;k++){PlzRect r=key_rect(k);bool focus=plz_file_browser_search_key(b)==k;p->rect(p->ctx,r,9,focus?accent:surface);if(focus)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},7,surface);text(p,(PlzRect){r.x+5,r.y+3,r.w-10,r.h-6},21,fg,PLZ_TEXT_CENTER,plz_file_browser_key_name(k));}
 button(p,(PlzRect){64,608,260,48},surface,fg,"B Cancel");p->rect(p->ctx,(PlzRect){956,608,260,48},8,accent);button(p,(PlzRect){959,611,254,42},surface,fg,creating?"+ Review name":"+ Apply search");
 text(p,(PlzRect){64,666,1152,36},20,fg,PLZ_TEXT_CENTER,creating?"D-pad / Stick Move   A Type   X Erase   + Review   B Cancel":"D-pad / Stick Move   A Type   X Erase   + Apply   B Cancel");
}
void plz_file_browser_paint_mode(const PlzFileBrowser*b,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,bool read_only_app){
 if(!b||!p||!p->rect||!p->text)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 if(!pal||!pal->mask){bg=0x101923;surface=0x1e3042;fg=0xf0f6ff;accent=0x70ccff;}
 if(read_only_app&&plz_file_browser_search_active(b)){search_paint(b,p,bg,surface,fg,accent);return;}
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);fill(p,0,0,1280,5,0,accent);
 symbol(p,ART_DEVICE_SD_CARD,46,26,38,accent);
 text(p,(PlzRect){96,17,read_only_app&&!plz_file_browser_info(b)?378:1140,56},29,fg,PLZ_TEXT_LEFT,read_only_app?(plz_file_browser_info(b)?"File Manager / Read-only SD":"File Manager / SD"):"Plaza-NX2 / SD File Browser");
 char path[128],line[160];path_label(plz_file_browser_path(b),path,sizeof path);
 if(plz_file_browser_info(b)){
  const PlzBrowserRow*r=plz_file_browser_info(b);p->rect(p->ctx,(PlzRect){44,90,1192,500},14,surface);
  text(p,(PlzRect){70,110,1140,48},27,fg,PLZ_TEXT_LEFT,r->display);text(p,(PlzRect){70,169,1140,40},20,fg,PLZ_TEXT_LEFT,path);
  snprintf(line,sizeof line,"Type: %s",kind(r->kind));text(p,(PlzRect){70,220,1140,42},22,fg,PLZ_TEXT_LEFT,line);
  snprintf(line,sizeof line,"Size: %" PRIu64 " bytes",r->bytes);text(p,(PlzRect){70,270,1140,42},22,fg,PLZ_TEXT_LEFT,line);
  if(read_only_app){char date[48];date_label(r,date,sizeof date);snprintf(line,sizeof line,"Modified (UTC): %s",date);text(p,(PlzRect){70,310,1140,32},20,fg,PLZ_TEXT_LEFT,line);}
  text(p,(PlzRect){70,346,1140,42},21,fg,PLZ_TEXT_LEFT,read_only_app?"File details from directory listing. No file contents opened.":"File details from directory listing. NRO refresh explicitly checks its header.");
  text(p,(PlzRect){70,390,1140,42},21,fg,PLZ_TEXT_LEFT,read_only_app?"Read-only inspection. No file modification or launch.":"Read-only default. Optional actions only for approved user files.");
  const char*reason=plz_file_browser_discovery_status(b);
  if(*reason)text(p,(PlzRect){70,432,1140,42},21,fg,PLZ_TEXT_LEFT,reason);
  if(!read_only_app&&plz_file_browser_discovery_action(b))button(p,discovery,accent,fg,"X Refresh this NRO");
  button(p,prev,surface,fg,"Back");text(p,(PlzRect){44,666,700,36},20,fg,PLZ_TEXT_LEFT,"A / B Back to directory");if(!read_only_app){button(p,(PlzRect){760,660,235,54},surface,fg,"Y File actions");button(p,(PlzRect){1000,660,236,54},surface,fg,"+ Trash restore");}return;
 }
 button(p,parent,surface,fg,"Parent / Back");button(p,refresh,surface,fg,"Refresh");
 if(read_only_app){const char*q=plz_file_browser_query(b);button(p,search_button,surface,fg,*q?"Y Edit search":"Y Find filename");snprintf(line,sizeof line,"< > %s",plz_file_browser_filter_name(plz_file_browser_filter(b)));button(p,filter_button,surface,fg,line);snprintf(line,sizeof line,"ZL/ZR %s",plz_file_browser_sort_name(plz_file_browser_sort(b)));button(p,sort_button,surface,fg,line);button(p,root_button,surface,fg,"- SD root");
  bool workspace=plz_file_browser_workspace_here(b);button(p,workspace_button,surface,fg,workspace?(strlen(plz_file_browser_path(b))==strlen("sdmc:/switch/Plaza-NX2")?(plz_file_browser_workspace_exists(b)?"+ Workspace":"+ Create workspace"):"+ New folder"):"+ Plaza files");
  char compact[64];path_label(plz_file_browser_path(b),compact,sizeof compact);text(p,(PlzRect){572,88,492,27},19,fg,PLZ_TEXT_CENTER,compact);snprintf(line,sizeof line,"Filename filter: %s",*q?q:"None");text(p,(PlzRect){572,115,492,25},17,fg,PLZ_TEXT_CENTER,line);}
 else text(p,(PlzRect){216,90,848,50},24,fg,PLZ_TEXT_CENTER,path);
 size_t count=plz_file_browser_count(b),selected=plz_file_browser_selected(b),start=(selected/PLZ_FILE_BROWSER_PAGE_ROWS)*PLZ_FILE_BROWSER_PAGE_ROWS;
 for(size_t i=0;i<PLZ_FILE_BROWSER_PAGE_ROWS&&start+i<count;i++){
  const PlzBrowserRow*r=plz_file_browser_row(b,start+i);PlzRect rr=row_rect(i);bool active=start+i==selected;
  uint32_t paper=active?shade(surface,accent,45):i%2?shade(bg,surface,125):bg;
  p->rect(p->ctx,rr,7,paper);
  if(active)fill(p,rr.x,rr.y,5,rr.h,2,accent);
  if(p->image)symbol(p,r->kind==PLZ_BROWSER_FILE?ART_FILE:ART_FOLDER,rr.x+17,rr.y+10,29,
                     r->kind==PLZ_BROWSER_FILE|| (pal&&pal->mask)?accent:0xffcb70);
  else
  text(p,(PlzRect){rr.x+12,rr.y+3,52,rr.h-6},22,fg,PLZ_TEXT_CENTER,active?">":" ");
  text(p,(PlzRect){rr.x+746,rr.y+3,185,rr.h-6},18,accent,PLZ_TEXT_LEFT,kind(r->kind));
  text(p,(PlzRect){rr.x+65,rr.y+3,670,rr.h-6},21,fg,PLZ_TEXT_LEFT,r->display);
  if(read_only_app&&plz_file_browser_sort(b)==PLZ_BROWSER_SORT_MODIFIED&&r->kind!=PLZ_BROWSER_PROTECTED){date_label(r,line,sizeof line);text(p,(PlzRect){rr.x+956,rr.y+3,220,rr.h-6},18,fg,PLZ_TEXT_RIGHT,line);}
  else if(r->kind==PLZ_BROWSER_FILE){snprintf(line,sizeof line,"%" PRIu64 " B",r->bytes);text(p,(PlzRect){rr.x+956,rr.y+3,220,rr.h-6},18,fg,PLZ_TEXT_RIGHT,line);}
  else text(p,(PlzRect){rr.x+956,rr.y+3,220,rr.h-6},18,fg,PLZ_TEXT_RIGHT,r->kind==PLZ_BROWSER_PROTECTED?"Locked":"Open >");
 }
 if(!count){p->rect(p->ctx,(PlzRect){44,154,1192,430},12,surface);text(p,(PlzRect){64,290,1152,58},26,fg,PLZ_TEXT_CENTER,plz_file_browser_state(b)==PLZ_BROWSER_READY?(read_only_app&&plz_file_browser_listed(b)?"No matching filenames or item type":"Empty directory"):state_text(plz_file_browser_state(b)));}
 size_t pages=(count+PLZ_FILE_BROWSER_PAGE_ROWS-1)/PLZ_FILE_BROWSER_PAGE_ROWS;if(read_only_app)snprintf(line,sizeof line,"Page %zu of %zu  |  %zu of %zu items listed",count?start/PLZ_FILE_BROWSER_PAGE_ROWS+1:0,pages,count,plz_file_browser_listed(b));else snprintf(line,sizeof line,"Page %zu of %zu  |  %zu items",count?start/PLZ_FILE_BROWSER_PAGE_ROWS+1:0,pages,count);text(p,(PlzRect){236,598,808,25},20,fg,PLZ_TEXT_CENTER,line);
 const char*notice=plz_file_browser_notice(b);text(p,(PlzRect){236,625,808,24},17,fg,PLZ_TEXT_CENTER,*notice?notice:read_only_app&&plz_file_browser_workspace_here(b)&&plz_file_browser_state(b)==PLZ_BROWSER_READY?"Workspace: create or rename ordinary folders":state_text(plz_file_browser_state(b)));
 button(p,prev,surface,fg,start?"< Previous":"First page");button(p,next,surface,fg,start+PLZ_FILE_BROWSER_PAGE_ROWS<count?"Next >":"Last page");
 bool rename=read_only_app&&plz_file_browser_rename_available(b);text(p,(PlzRect){44,666,rename?898:read_only_app?1192:700,36},18,fg,PLZ_TEXT_LEFT,read_only_app?(rename?"A Open   B Back   X Refresh   L/R Page   Y Search   < > Filter   ZL/ZR Sort":"+ Plaza files    A Open   B Back   X Refresh   L/R Page   Y Search   < > Filter   ZL/ZR Sort   - Root"):"A Info  B Back  X Refresh  L/R Page  | Read-only default");if(rename)button(p,rename_button,accent,fg,"R stick Rename folder");if(!read_only_app){button(p,(PlzRect){760,660,235,54},surface,fg,"Y File actions");button(p,(PlzRect){1000,660,236,54},surface,fg,"+ Trash restore");}
}
void plz_file_browser_paint(const PlzFileBrowser*b,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){plz_file_browser_paint_mode(b,p,st,pal,false);}
PlzBrowserTouch plz_file_browser_touch_mode(PlzFileBrowser*b,int x,int y,bool read_only_app){
 if(!b)return PLZ_BROWSER_TOUCH_NONE;
 if(read_only_app&&plz_file_browser_workspace_pending(b))return PLZ_BROWSER_TOUCH_NONE;
 if(read_only_app&&plz_file_browser_create_confirming(b)){
  if(inside((PlzRect){64,608,260,48},x,y)){plz_file_browser_search_done(b,false);return PLZ_BROWSER_TOUCH_SELECTED;}
  if(inside((PlzRect){956,608,260,48},x,y)){plz_file_browser_search_done(b,true);return PLZ_BROWSER_TOUCH_SELECTED;}
  return PLZ_BROWSER_TOUCH_NONE;
 }
 if(read_only_app&&plz_file_browser_search_active(b)){for(size_t k=0;k<PLZ_BROWSER_KEY_COUNT;k++)if(inside(key_rect(k),x,y)){plz_file_browser_search_press(b,k);return PLZ_BROWSER_TOUCH_SELECTED;}if(inside((PlzRect){64,608,260,48},x,y)){plz_file_browser_search_done(b,false);return PLZ_BROWSER_TOUCH_SELECTED;}if(inside((PlzRect){956,608,260,48},x,y)){plz_file_browser_search_done(b,true);return PLZ_BROWSER_TOUCH_SELECTED;}return PLZ_BROWSER_TOUCH_NONE;}
 if(plz_file_browser_info(b)){if(plz_file_browser_discovery_action(b)&&inside(discovery,x,y))return PLZ_BROWSER_TOUCH_REFRESH;return inside(prev,x,y)?PLZ_BROWSER_TOUCH_BACK:PLZ_BROWSER_TOUCH_NONE;}
 if(read_only_app){if(plz_file_browser_rename_available(b)&&inside(rename_button,x,y)){(void)plz_file_browser_rename_open(b);return PLZ_BROWSER_TOUCH_SELECTED;}if(inside(workspace_button,x,y)){(void)plz_file_browser_workspace_open(b);return PLZ_BROWSER_TOUCH_SELECTED;}if(inside(search_button,x,y)){(void)plz_file_browser_search_open(b);return PLZ_BROWSER_TOUCH_SELECTED;}if(inside(filter_button,x,y)){plz_file_browser_filter_step(b,1);return PLZ_BROWSER_TOUCH_SELECTED;}if(inside(sort_button,x,y)){plz_file_browser_sort_step(b,1);return PLZ_BROWSER_TOUCH_SELECTED;}if(inside(root_button,x,y)){(void)plz_file_browser_root(b);return PLZ_BROWSER_TOUCH_SELECTED;}}
 if(inside(parent,x,y))return PLZ_BROWSER_TOUCH_BACK;
 if(inside(refresh,x,y))return PLZ_BROWSER_TOUCH_REFRESH;
 if(inside(prev,x,y))return PLZ_BROWSER_TOUCH_PREV;
 if(inside(next,x,y))return PLZ_BROWSER_TOUCH_NEXT;
 size_t selected=plz_file_browser_selected(b),start=(selected/PLZ_FILE_BROWSER_PAGE_ROWS)*PLZ_FILE_BROWSER_PAGE_ROWS;
 for(size_t i=0;i<PLZ_FILE_BROWSER_PAGE_ROWS&&start+i<plz_file_browser_count(b);i++)if(inside(row_rect(i),x,y)){bool same=selected==start+i;(void)plz_file_browser_choose(b,start+i);return same?PLZ_BROWSER_TOUCH_ACCEPT:PLZ_BROWSER_TOUCH_SELECTED;}
 return PLZ_BROWSER_TOUCH_NONE;
}

PlzBrowserTouch plz_file_browser_touch(PlzFileBrowser*b,int x,int y){return plz_file_browser_touch_mode(b,x,y,false);}
