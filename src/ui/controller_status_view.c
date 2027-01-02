/* SPDX-License-Identifier: ISC */
#include "controller_status_view.h"
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <switch.h>
static const PlzRect back={44,22,150,46},refresh={1000,22,236,46},prev={44,604,180,48},next={1056,604,180,48};
static const PlzRect test_open={486,548,308,46};
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_controller_view_page(PlzControllerStatusView*v,int direction){if(!v||v->testing)return;if(v->page>=PLZ_CONTROLLER_PAGES)v->page=0;if(direction<0&&v->page)v->page--;else if(direction>0&&v->page+1<PLZ_CONTROLLER_PAGES)v->page++;}
void plz_controller_view_move(PlzControllerStatusView*v,int direction){if(!v||v->testing||!direction)return;if(direction<0){if(v->row)v->row--;else if(v->page){v->page--;v->row=2;}}else{if(v->row<2)v->row++;else if(v->page+1<PLZ_CONTROLLER_PAGES){v->page++;v->row=0;}}}
void plz_controller_view_test(PlzControllerStatusView*v,bool enabled){if(!v)return;v->testing=enabled;memset(&v->input,0,sizeof v->input);}
void plz_controller_view_sample(PlzControllerStatusView*v){if(v&&v->testing)plz_controller_input_read(&v->input,v->page*3+v->row);}
PlzControllerViewAction plz_controller_view_touch(PlzControllerStatusView*v,int x,int y){if(!v)return PLZ_CTRL_VIEW_NONE;if(v->testing)return inside(back,x,y)?PLZ_CTRL_VIEW_TEST_EXIT:PLZ_CTRL_VIEW_NONE;if(inside(back,x,y))return PLZ_CTRL_VIEW_BACK;if(inside(refresh,x,y))return PLZ_CTRL_VIEW_REFRESH;if(inside(test_open,x,y))return PLZ_CTRL_VIEW_TEST;for(unsigned i=0;i<3;i++)if(inside((PlzRect){64,120+(int)i*124,1152,116},x,y)){v->row=i;return PLZ_CTRL_VIEW_NONE;}if(inside(prev,x,y))plz_controller_view_page(v,-1);else if(inside(next,x,y))plz_controller_view_page(v,1);return PLZ_CTRL_VIEW_NONE;}
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t fg,PlzTextAlign alignment,const char*s){p->text(p->ctx,r,size,fg,alignment,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,8,bg);text(p,r,22,fg,PLZ_TEXT_CENTER,s);}
static void power_text(char*b,size_t n,PlzControllerPower p){if(p.known)snprintf(b,n,"%u/4%s",p.level,p.charging?" charging":"");else snprintf(b,n,"N/A");}
static void slot_paint(const PlzPaint*p,const PlzControllerSlot*s,unsigned i,int y,uint32_t surface,uint32_t fg,uint32_t muted,uint32_t ac,bool selected){
 char title[48],detail[100],battery[128],l[32],r[32];if(i==8)snprintf(title,sizeof title,"Handheld slot");else snprintf(title,sizeof title,"Player %u slot",i+1);
 p->rect(p->ctx,(PlzRect){64,y,1152,116},10,selected?ac:surface);if(selected)p->rect(p->ctx,(PlzRect){68,y+4,1144,108},8,surface);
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
static int visual_axis(int32_t value){if(value>32767)value=32767;if(value<-32768)value=-32768;return (int)((int64_t)value*85/32768);}
static void axes(const PlzPaint*p,int x,const char*name,bool known,int32_t dx,int32_t dy,uint32_t surface,uint32_t fg,uint32_t muted,uint32_t ac){
 p->rect(p->ctx,(PlzRect){x,126,272,312},18,surface);
 text(p,(PlzRect){x+12,135,248,35},22,fg,PLZ_TEXT_CENTER,name);
 p->rect(p->ctx,(PlzRect){x+39,183,194,194},12,muted);
 p->rect(p->ctx,(PlzRect){x+42,186,188,188},10,surface);
 p->rect(p->ctx,(PlzRect){x+135,193,2,174},0,muted);
 p->rect(p->ctx,(PlzRect){x+49,279,174,2},0,muted);
 if(known)p->rect(p->ctx,(PlzRect){x+128+visual_axis(dx),272-visual_axis(dy),16,16},8,ac);
 char line[64];if(known)snprintf(line,sizeof line,"X %" PRId32 "  Y %" PRId32,dx,dy);else snprintf(line,sizeof line,"N/A - no reliable axis");
 text(p,(PlzRect){x+10,389,252,37},19,fg,PLZ_TEXT_CENTER,line);
}
static void test_paint(const PlzControllerStatusView*v,const PlzPaint*p,uint32_t bg,uint32_t surface,uint32_t fg,uint32_t muted,uint32_t ac){
 const PlzControllerInput*i=&v->input;
 button(p,back,surface,fg,"Exit test");
 char title[80];if(v->page*3+v->row==8)snprintf(title,sizeof title,"Input test / Handheld");else snprintf(title,sizeof title,"Input test / Player %u",v->page*3+v->row+1);
 text(p,(PlzRect){205,20,782,50},31,fg,PLZ_TEXT_CENTER,title);
 text(p,(PlzRect){64,76,1152,36},23,fg,PLZ_TEXT_CENTER,i->available?plz_controller_style_name(i->style):"No connected input sample");
 axes(p,64,"Left stick",i->available&&i->left_known,i->lx,i->ly,surface,fg,muted,ac);
 axes(p,352,"Right stick",i->available&&i->right_known,i->rx,i->ry,surface,fg,muted,ac);
 p->rect(p->ctx,(PlzRect){640,126,576,312},18,surface);
 text(p,(PlzRect){650,135,556,35},22,fg,PLZ_TEXT_CENTER,"Live button bits");
 static const struct {const char*name;uint64_t bit;} keys[]={{"A",HidNpadButton_A},{"B",HidNpadButton_B},{"X",HidNpadButton_X},{"Y",HidNpadButton_Y},{"L",HidNpadButton_L},{"R",HidNpadButton_R},{"ZL",HidNpadButton_ZL},{"ZR",HidNpadButton_ZR},{"Left",HidNpadButton_Left},{"Up",HidNpadButton_Up},{"Right",HidNpadButton_Right},{"Down",HidNpadButton_Down},{"+",HidNpadButton_Plus},{"-",HidNpadButton_Minus},{"L stick",HidNpadButton_StickL},{"R stick",HidNpadButton_StickR}};
 for(unsigned n=0;n<sizeof keys/sizeof *keys;n++){
  bool pressed=i->available&&(i->buttons&keys[n].bit);bool report=i->available&&(i->style!=PLZ_CTRL_GENERIC||(n<6||(n>=8&&n<12)));
  char b[32];snprintf(b,sizeof b,"%s%s",keys[n].name,report?(pressed?" +":""):" N/A");
  PlzRect r={654+(int)(n%4)*140,180+(int)(n/4)*60,128,50};
  unsigned luminance=299*((ac>>16)&255u)+587*((ac>>8)&255u)+114*(ac&255u);
  button(p,r,pressed?ac:bg,pressed?(luminance>140000?0x111827u:0xffffffu):fg,b);
 }
 char data[100];if(i->available)snprintf(data,sizeof data,"Sample %" PRIu64 " | raw button bits 0x%016" PRIx64,i->sample_number,i->buttons);else snprintf(data,sizeof data,"Sample N/A | raw button bits N/A");
 text(p,(PlzRect){64,456,1152,44},22,fg,PLZ_TEXT_CENTER,data);
 text(p,(PlzRect){64,506,1152,42},21,fg,PLZ_TEXT_CENTER,"Raw SDK values; no calibration or controller settings are changed.");
 text(p,(PlzRect){64,565,1152,48},23,fg,PLZ_TEXT_CENTER,"Press Plus + Minus together, or tap Exit test, to return.");
 text(p,(PlzRect){44,666,1192,36},20,fg,PLZ_TEXT_CENTER,"All individual buttons can be tested. Unsupported controls show N/A when known.");
}
void plz_controller_view_paint(const PlzControllerStatusView*v,const PlzControllerStatus*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!s||!p||!p->rect||!p->text)return;
 unsigned page=v->page<PLZ_CONTROLLER_PAGES?v->page:0;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),muted=plz_theme_color(st,pal,PLZ_MUTED),ac=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);if(v->testing){test_paint(v,p,bg,surface,fg,muted,ac);return;}button(p,back,surface,fg,"Back");button(p,refresh,surface,fg,"Refresh");text(p,(PlzRect){205,20,782,50},31,fg,PLZ_TEXT_CENTER,"Controller Manager");
 text(p,(PlzRect){64,78,1152,34},22,fg,PLZ_TEXT_LEFT,s->available?"HID input slots exposed to Plaza (not all paired devices)":"HID status unavailable");
 if(s->available){for(unsigned row=0;row<3;row++){unsigned i=page*3+row;slot_paint(p,&s->slot[i],i,120+(int)row*124,surface,fg,muted,ac,row==v->row);}}
 else text(p,(PlzRect){64,150,1152,70},24,fg,PLZ_TEXT_CENTER,"No readings available. Refresh to try again.");
 text(p,(PlzRect){64,505,1152,34},20,fg,PLZ_TEXT_LEFT,"Battery levels are 0-4, not percentages; N/A means no reliable value.");
 button(p,test_open,surface,fg,"A Test selected slot");
 char label[32];snprintf(label,sizeof label,"Page %u / %u",page+1,PLZ_CONTROLLER_PAGES);button(p,prev,surface,fg,page?"< Previous":"First page");button(p,next,surface,fg,page+1<PLZ_CONTROLLER_PAGES?"Next >":"Last page");text(p,(PlzRect){240,604,800,48},22,fg,PLZ_TEXT_CENTER,label);
 text(p,(PlzRect){44,666,1192,36},20,fg,PLZ_TEXT_CENTER,"B Back   X Refresh   L/R Page   Up/Down Select   A Input test   |   Read-only");
}
