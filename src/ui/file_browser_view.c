/* SPDX-License-Identifier: ISC */
#include "file_browser_view.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
static PlzRect row_rect(size_t i){return (PlzRect){44,154+(int)i*54,1192,49};}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static const PlzRect discovery={70,476,370,54};
static const PlzRect parent={44,90,160,50},refresh={1076,90,160,50},prev={44,602,180,48},next={1056,602,180,48};
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){p->text(p->ctx,r,size,color,align,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,8,bg);text(p,(PlzRect){r.x+6,r.y+2,r.w-12,r.h-4},21,fg,PLZ_TEXT_CENTER,s);}
static const char*kind(PlzBrowserKind k){return k==PLZ_BROWSER_FOLDER?"Folder":k==PLZ_BROWSER_PROTECTED?"Protected folder":"File";}
static const char*state_text(PlzBrowserState s){return s==PLZ_BROWSER_LOADING?"Loading directory...":s==PLZ_BROWSER_TRUNCATED?"Listing limit reached; choose another folder":s==PLZ_BROWSER_UNAVAILABLE?"Directory unavailable or protected":"Read-only SD card";}
static void path_label(const char*s,char*out,size_t cap){size_t n=strlen(s);if(n<cap){memcpy(out,s,n+1);return;}size_t tail=cap-12;const char*p=s+n-tail;while(*p&&((unsigned char)*p&0xc0)==0x80)p++;snprintf(out,cap,"sdmc:/.../%s",p);}
void plz_file_browser_paint_mode(const PlzFileBrowser*b,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,bool read_only_app){
 if(!b||!p||!p->rect||!p->text)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);text(p,(PlzRect){44,17,1192,56},31,fg,PLZ_TEXT_LEFT,read_only_app?"File Manager / Read-only SD":"Plaza-NX2 / SD File Browser");
 char path[128],line[160];path_label(plz_file_browser_path(b),path,sizeof path);
 if(plz_file_browser_info(b)){
  const PlzBrowserRow*r=plz_file_browser_info(b);p->rect(p->ctx,(PlzRect){44,90,1192,500},14,surface);
  text(p,(PlzRect){70,110,1140,48},27,fg,PLZ_TEXT_LEFT,r->display);text(p,(PlzRect){70,169,1140,40},20,fg,PLZ_TEXT_LEFT,path);
  snprintf(line,sizeof line,"Type: %s",kind(r->kind));text(p,(PlzRect){70,220,1140,42},22,fg,PLZ_TEXT_LEFT,line);
  snprintf(line,sizeof line,"Size: %" PRIu64 " bytes",r->bytes);text(p,(PlzRect){70,270,1140,42},22,fg,PLZ_TEXT_LEFT,line);
  text(p,(PlzRect){70,346,1140,42},21,fg,PLZ_TEXT_LEFT,read_only_app?"File details from directory listing. No file contents opened.":"File details from directory listing. NRO refresh explicitly checks its header.");
  text(p,(PlzRect){70,390,1140,42},21,fg,PLZ_TEXT_LEFT,read_only_app?"Read-only inspection. No file modification or launch.":"Read-only default. Optional actions only for approved user files.");
  const char*reason=plz_file_browser_discovery_status(b);
  if(*reason)text(p,(PlzRect){70,432,1140,42},21,fg,PLZ_TEXT_LEFT,reason);
  if(!read_only_app&&plz_file_browser_discovery_action(b))button(p,discovery,accent,fg,"X Refresh this NRO");
  button(p,prev,surface,fg,"Back");text(p,(PlzRect){44,666,700,36},20,fg,PLZ_TEXT_LEFT,"A / B Back to directory");if(!read_only_app){button(p,(PlzRect){760,660,235,54},surface,fg,"Y File actions");button(p,(PlzRect){1000,660,236,54},surface,fg,"+ Trash restore");}return;
 }
 button(p,parent,surface,fg,"Parent / Back");button(p,refresh,surface,fg,"Refresh");text(p,(PlzRect){216,90,848,50},24,fg,PLZ_TEXT_CENTER,path);
 size_t count=plz_file_browser_count(b),selected=plz_file_browser_selected(b),start=(selected/PLZ_FILE_BROWSER_PAGE_ROWS)*PLZ_FILE_BROWSER_PAGE_ROWS;
 for(size_t i=0;i<PLZ_FILE_BROWSER_PAGE_ROWS&&start+i<count;i++){
  const PlzBrowserRow*r=plz_file_browser_row(b,start+i);PlzRect rr=row_rect(i);bool active=start+i==selected;
  p->rect(p->ctx,rr,8,active?accent:surface);if(active)p->rect(p->ctx,(PlzRect){rr.x+3,rr.y+3,rr.w-6,rr.h-6},6,surface);
  text(p,(PlzRect){rr.x+12,rr.y+3,52,rr.h-6},22,fg,PLZ_TEXT_CENTER,active?">":" ");
  text(p,(PlzRect){rr.x+68,rr.y+3,188,rr.h-6},19,fg,PLZ_TEXT_LEFT,kind(r->kind));
  text(p,(PlzRect){rr.x+265,rr.y+3,685,rr.h-6},21,fg,PLZ_TEXT_LEFT,r->display);
  if(r->kind==PLZ_BROWSER_FILE){snprintf(line,sizeof line,"%" PRIu64 " B",r->bytes);text(p,(PlzRect){rr.x+956,rr.y+3,220,rr.h-6},18,fg,PLZ_TEXT_RIGHT,line);}
  else text(p,(PlzRect){rr.x+956,rr.y+3,220,rr.h-6},18,fg,PLZ_TEXT_RIGHT,r->kind==PLZ_BROWSER_PROTECTED?"Locked":"Open >");
 }
 if(!count){p->rect(p->ctx,(PlzRect){44,154,1192,430},12,surface);text(p,(PlzRect){64,290,1152,58},26,fg,PLZ_TEXT_CENTER,plz_file_browser_state(b)==PLZ_BROWSER_READY?"Empty directory":state_text(plz_file_browser_state(b)));}
 size_t pages=(count+PLZ_FILE_BROWSER_PAGE_ROWS-1)/PLZ_FILE_BROWSER_PAGE_ROWS;snprintf(line,sizeof line,"Page %zu of %zu  |  %zu items",count?start/PLZ_FILE_BROWSER_PAGE_ROWS+1:0,pages,count);text(p,(PlzRect){236,598,808,25},20,fg,PLZ_TEXT_CENTER,line);
 const char*notice=plz_file_browser_notice(b);text(p,(PlzRect){236,625,808,24},17,fg,PLZ_TEXT_CENTER,*notice?notice:state_text(plz_file_browser_state(b)));
 button(p,prev,surface,fg,start?"< Previous":"First page");button(p,next,surface,fg,start+PLZ_FILE_BROWSER_PAGE_ROWS<count?"Next >":"Last page");
 text(p,(PlzRect){44,666,700,36},18,fg,PLZ_TEXT_LEFT,"A Info  B Back  X Refresh  L/R Page  | Read-only default");if(!read_only_app){button(p,(PlzRect){760,660,235,54},surface,fg,"Y File actions");button(p,(PlzRect){1000,660,236,54},surface,fg,"+ Trash restore");}
}
void plz_file_browser_paint(const PlzFileBrowser*b,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){plz_file_browser_paint_mode(b,p,st,pal,false);}
PlzBrowserTouch plz_file_browser_touch(PlzFileBrowser*b,int x,int y){
 if(!b)return PLZ_BROWSER_TOUCH_NONE;
 if(plz_file_browser_info(b)){if(plz_file_browser_discovery_action(b)&&inside(discovery,x,y))return PLZ_BROWSER_TOUCH_REFRESH;return inside(prev,x,y)?PLZ_BROWSER_TOUCH_BACK:PLZ_BROWSER_TOUCH_NONE;}
 if(inside(parent,x,y))return PLZ_BROWSER_TOUCH_BACK;
 if(inside(refresh,x,y))return PLZ_BROWSER_TOUCH_REFRESH;
 if(inside(prev,x,y))return PLZ_BROWSER_TOUCH_PREV;
 if(inside(next,x,y))return PLZ_BROWSER_TOUCH_NEXT;
 size_t selected=plz_file_browser_selected(b),start=(selected/PLZ_FILE_BROWSER_PAGE_ROWS)*PLZ_FILE_BROWSER_PAGE_ROWS;
 for(size_t i=0;i<PLZ_FILE_BROWSER_PAGE_ROWS&&start+i<plz_file_browser_count(b);i++)if(inside(row_rect(i),x,y)){bool same=selected==start+i;(void)plz_file_browser_choose(b,start+i);return same?PLZ_BROWSER_TOUCH_ACCEPT:PLZ_BROWSER_TOUCH_SELECTED;}
 return PLZ_BROWSER_TOUCH_NONE;
}
