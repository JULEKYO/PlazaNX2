/* SPDX-License-Identifier: ISC */
#include "controller_status_view.h"
#include <stdio.h>
static const PlzRect back={44,22,150,46},refresh={1000,22,236,46},prev={44,604,180,48},next={1056,604,180,48};
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_controller_view_page(PlzControllerStatusView*v,int direction){if(!v)return;if(v->page>=PLZ_CONTROLLER_PAGES)v->page=0;if(direction<0&&v->page)v->page--;else if(direction>0&&v->page+1<PLZ_CONTROLLER_PAGES)v->page++;}
PlzControllerViewAction plz_controller_view_touch(PlzControllerStatusView*v,int x,int y){if(!v)return PLZ_CTRL_VIEW_NONE;if(inside(back,x,y))return PLZ_CTRL_VIEW_BACK;if(inside(refresh,x,y))return PLZ_CTRL_VIEW_REFRESH;if(inside(prev,x,y))plz_controller_view_page(v,-1);else if(inside(next,x,y))plz_controller_view_page(v,1);return PLZ_CTRL_VIEW_NONE;}
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t fg,PlzTextAlign alignment,const char*s){p->text(p->ctx,r,size,fg,alignment,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,8,bg);text(p,r,22,fg,PLZ_TEXT_CENTER,s);}
static void power_text(char*b,size_t n,PlzControllerPower p){if(p.known)snprintf(b,n,"%u/4%s",p.level,p.charging?" charging":"");else snprintf(b,n,"N/A");}
static void slot_paint(const PlzPaint*p,const PlzControllerSlot*s,unsigned i,int y,uint32_t surface,uint32_t fg,uint32_t muted){
 char title[48],detail[100],battery[128],l[32],r[32];if(i==8)snprintf(title,sizeof title,"Handheld slot");else snprintf(title,sizeof title,"Player %u slot",i+1);
 p->rect(p->ctx,(PlzRect){64,y,1152,116},8,surface);
 text(p,(PlzRect){84,y+7,410,40},27,fg,PLZ_TEXT_LEFT,title);
 text(p,(PlzRect){510,y+7,686,40},24,fg,PLZ_TEXT_RIGHT,plz_controller_state_name(s->state));
 if(s->state==PLZ_CTRL_CONNECTED){
  snprintf(detail,sizeof detail,"%s | %s",plz_controller_style_name(s->style),s->wired?"Wired (HID flag)":"No wired flag");
  if(s->style==PLZ_CTRL_DUAL||s->style==PLZ_CTRL_HANDHELD){power_text(l,sizeof l,s->left);power_text(r,sizeof r,s->right);snprintf(battery,sizeof battery,"L: %s (%s)  R: %s (%s)",s->left_connected?l:"Not reported",s->left_wired?"wired":"no wired flag",s->right_connected?r:"Not reported",s->right_wired?"wired":"no wired flag");}
  else{power_text(l,sizeof l,s->main);snprintf(battery,sizeof battery,"Battery level: %s",l);}
 }else if(s->state==PLZ_CTRL_NO_SAMPLE){snprintf(detail,sizeof detail,"%s | 0x%08x",plz_controller_style_name(s->style),(unsigned)s->style_bits);snprintf(battery,sizeof battery,"Battery: N/A");}
 else{snprintf(detail,sizeof detail,"No confirmed connected input sample");snprintf(battery,sizeof battery,"Battery: N/A");}
 text(p,(PlzRect){84,y+47,1110,31},22,fg,PLZ_TEXT_LEFT,detail);
 text(p,(PlzRect){84,y+80,1110,31},21,muted,PLZ_TEXT_LEFT,battery);
}
void plz_controller_view_paint(const PlzControllerStatusView*v,const PlzControllerStatus*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!s||!p||!p->rect||!p->text)return;
 unsigned page=v->page<PLZ_CONTROLLER_PAGES?v->page:0;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),muted=plz_theme_color(st,pal,PLZ_MUTED);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);button(p,back,surface,fg,"Back");button(p,refresh,surface,fg,"Refresh");text(p,(PlzRect){205,20,782,50},31,fg,PLZ_TEXT_CENTER,"Controllers / Read-only");
 text(p,(PlzRect){64,78,1152,34},22,fg,PLZ_TEXT_LEFT,s->available?"HID input slots exposed to Plaza (not all paired devices)":"HID status unavailable");
 if(s->available){for(unsigned row=0;row<3;row++){unsigned i=page*3+row;slot_paint(p,&s->slot[i],i,120+(int)row*124,surface,fg,muted);}}
 else text(p,(PlzRect){64,150,1152,70},24,fg,PLZ_TEXT_CENTER,"No readings available. Refresh to try again.");
 text(p,(PlzRect){64,505,1152,34},20,fg,PLZ_TEXT_LEFT,"Battery levels are 0-4, not percentages; N/A means no reliable value.");
 text(p,(PlzRect){64,547,1152,36},20,fg,PLZ_TEXT_LEFT,"Pair or change grip/order in the official HOME > Controllers menu.");
 char label[32];snprintf(label,sizeof label,"Page %u / %u",page+1,PLZ_CONTROLLER_PAGES);button(p,prev,surface,fg,page?"< Previous":"First page");button(p,next,surface,fg,page+1<PLZ_CONTROLLER_PAGES?"Next >":"Last page");text(p,(PlzRect){240,604,800,48},22,fg,PLZ_TEXT_CENTER,label);
 text(p,(PlzRect){44,666,1192,36},20,fg,PLZ_TEXT_CENTER,"B Back    X Refresh    L/R Page    Read-only, no pairing or Bluetooth changes");
}
