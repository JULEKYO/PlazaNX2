/* SPDX-License-Identifier: ISC */
#include "controller_status_view.h"
#include "../ui/showcase/controller.inc"
#include "../ui/showcase/paint.h"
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
 uint32_t ink=s->state==PLZ_CTRL_CONNECTED?ac:muted;
 fill(p,84,y+18,80,80,26,shade(surface,ink,32));
 symbol(p,ART_DEVICE_GAMEPAD_2,95,y+29,58,ink);
 if(s->state==PLZ_CTRL_CONNECTED){
  fill(p,150,y+18,16,16,8,ac);
  if(s->wired)symbol(p,ART_PLUG,470,y+12,27,ac);
 }
 text(p,(PlzRect){185,y+7,280,40},27,fg,PLZ_TEXT_LEFT,title);
 text(p,(PlzRect){510,y+7,686,40},24,fg,PLZ_TEXT_RIGHT,plz_controller_state_name(s->state));
 if(s->state==PLZ_CTRL_CONNECTED){
  snprintf(detail,sizeof detail,"%s | %s",plz_controller_style_name(s->style),s->wired?"Wired (HID flag)":"No wired flag");
  if(s->style==PLZ_CTRL_DUAL||s->style==PLZ_CTRL_HANDHELD){power_text(l,sizeof l,s->left);power_text(r,sizeof r,s->right);snprintf(battery,sizeof battery,"L: %s (%s)  R: %s (%s)",s->left_connected?l:"Not reported",s->left_wired?"wired":"no wired flag",s->right_connected?r:"Not reported",s->right_wired?"wired":"no wired flag");}
  else{power_text(l,sizeof l,s->main);snprintf(battery,sizeof battery,"Battery level: %s",l);}
 }else if(s->state==PLZ_CTRL_NO_SAMPLE){snprintf(detail,sizeof detail,"%s | 0x%08x",plz_controller_style_name(s->style),(unsigned)s->style_bits);snprintf(battery,sizeof battery,"Battery: N/A");}
 else{snprintf(detail,sizeof detail,"No confirmed connected input sample");snprintf(battery,sizeof battery,"Battery: N/A");}
 text(p,(PlzRect){185,y+47,1010,31},22,fg,PLZ_TEXT_LEFT,detail);
 text(p,(PlzRect){185,y+80,1010,31},21,muted,PLZ_TEXT_LEFT,battery);
}
/* Original logical controller schematic (not a device model). Every lit
 * control corresponds to an actual supported HID sample bit. */
typedef struct {const char*name;uint64_t bit;} Control;
static const Control controls[]={{"A",HidNpadButton_A},{"B",HidNpadButton_B},{"X",HidNpadButton_X},{"Y",HidNpadButton_Y},{"L",HidNpadButton_L},{"R",HidNpadButton_R},{"ZL",HidNpadButton_ZL},{"ZR",HidNpadButton_ZR},{"Left",HidNpadButton_Left},{"Up",HidNpadButton_Up},{"Right",HidNpadButton_Right},{"Down",HidNpadButton_Down},{"+",HidNpadButton_Plus},{"-",HidNpadButton_Minus},{"L stick",HidNpadButton_StickL},{"R stick",HidNpadButton_StickR}};
static bool supported(const PlzControllerInput*i,unsigned n){
 if(!i->available||n>=sizeof controls/sizeof *controls)return false;
 bool left=n==4||n==6||(n>=8&&n<12)||n==13||n==14;
 bool right=n<4||n==5||n==7||n==12||n==15;
 switch(i->style){
 case PLZ_CTRL_LEFT:return left;
 case PLZ_CTRL_RIGHT:return right;
 case PLZ_CTRL_DUAL:case PLZ_CTRL_HANDHELD:return left?i->left_known:right&&i->right_known;
 case PLZ_CTRL_FULL:return true;
 /* These reported style tags do not establish the model or physical
  * button arrangement. Display only conservative common bits. */
 case PLZ_CTRL_GC:case PLZ_CTRL_EXTERNAL:case PLZ_CTRL_GENERIC:return n<6||(n>=8&&n<12)||(i->style==PLZ_CTRL_GC&&(n==14||n==15));
 default:return false;
 }
}
static uint32_t mix(uint32_t a,uint32_t b,unsigned k){
 unsigned r=(((a>>16)&255u)*(256-k)+((b>>16)&255u)*k)>>8;
 unsigned g=(((a>>8)&255u)*(256-k)+((b>>8)&255u)*k)>>8;
 unsigned z=((a&255u)*(256-k)+(b&255u)*k)>>8;return(r<<16)|(g<<8)|z;
}
static uint32_t ink(uint32_t color){return 299*((color>>16)&255u)+587*((color>>8)&255u)+114*(color&255u)>140000?0x111827u:0xffffffu;}
static void rounded(const PlzPaint*p,PlzRect r,int radius,uint32_t col){p->rect(p->ctx,r,-radius,col);}
static void key(const PlzPaint*p,const PlzControllerInput*i,unsigned n,PlzRect r,const char*short_name,uint32_t fg,uint32_t muted,uint32_t ac,uint32_t surface,bool compact){
 bool known=supported(i,n),pressed=known&&(i->buttons&controls[n].bit);char label[36];
 snprintf(label,sizeof label,"%s%s",short_name,known?(pressed?" +":""):(compact?" ?":" N/A"));
 uint32_t fill=pressed?ac:surface;rounded(p,r,r.h/2,known?muted:mix(muted,surface,170));rounded(p,(PlzRect){r.x+2,r.y+2,r.w-4,r.h-4},r.h/2-2,fill);
 text(p,r,compact?17:19,pressed?ink(fill):fg,PLZ_TEXT_CENTER,label);
}
static int axis_pixel(int32_t value){if(value>32767)value=32767;if(value<-32768)value=-32768;return (int)((int64_t)value*28/32768);}
static void stick(const PlzPaint*p,const PlzControllerInput*i,bool left,int x,int y,uint32_t fg,uint32_t muted,uint32_t ac,uint32_t surface){
 bool known=i->available&&(left?i->left_known:i->right_known);int32_t ax=left?i->lx:i->rx,ay=left?i->ly:i->ry;
 rounded(p,(PlzRect){x-43,y-43,86,86},43,muted);rounded(p,(PlzRect){x-40,y-40,80,80},40,mix(surface,muted,34));
 if(known){int dx=axis_pixel(ax),dy=axis_pixel(ay);rounded(p,(PlzRect){x+dx-12,y-dy-12,24,24},12,ac);if(supported(i,left?14:15)&&(i->buttons&controls[left?14:15].bit))rounded(p,(PlzRect){x+dx-6,y-dy-6,12,12},6,ink(ac));}
 else text(p,(PlzRect){x-38,y-20,76,40},18,fg,PLZ_TEXT_CENTER,"N/A");
}
static void group(const PlzPaint*p,const PlzControllerInput*i,int x,const char*title,const unsigned ids[6],bool left,uint32_t surface,uint32_t fg,uint32_t muted,uint32_t ac){
 rounded(p,(PlzRect){x,138,270,334},16,surface);text(p,(PlzRect){x+12,148,246,30},24,fg,PLZ_TEXT_CENTER,title);
 for(unsigned n=0;n<6;n++)key(p,i,ids[n],(PlzRect){x+12+(int)(n%2)*125,187+(int)(n/2)*45,121,39},controls[ids[n]].name,fg,muted,ac,surface,false);
 char line[64];bool known=i->available&&(left?i->left_known:i->right_known);
 text(p,(PlzRect){x+12,330,246,31},22,fg,PLZ_TEXT_CENTER,left?"Left stick":"Right stick");
 if(known)snprintf(line,sizeof line,"X %" PRId32 "  Y %" PRId32,left?i->lx:i->rx,left?i->ly:i->ry);else snprintf(line,sizeof line,"N/A - no reliable axis");
 text(p,(PlzRect){x+8,371,254,34},19,fg,PLZ_TEXT_CENTER,line);
 key(p,i,left?13:12,(PlzRect){x+12,418,121,39},left?"Minus":"Plus",fg,muted,ac,surface,false);key(p,i,left?14:15,(PlzRect){x+137,418,121,39},"Click",fg,muted,ac,surface,false);
}
static void schematic(const PlzPaint*p,const PlzControllerInput*i,uint32_t fg,uint32_t muted,uint32_t ac,uint32_t surface){
 uint32_t body=mix(surface,muted,56),edge=mix(surface,muted,153),seat=mix(surface,muted,22);
 bool split=i->style==PLZ_CTRL_DUAL||i->style==PLZ_CTRL_HANDHELD;
 bool left_only=i->style==PLZ_CTRL_LEFT,right_only=i->style==PLZ_CTRL_RIGHT;
 bool full=i->style==PLZ_CTRL_FULL,physical=i->available&&(split||left_only||right_only||full);
 if(!physical){
  rounded(p,(PlzRect){376,138,528,334},22,body);
  text(p,(PlzRect){392,153,496,40},23,fg,PLZ_TEXT_CENTER,"Logical HID controls");
  for(unsigned n=0;n<16;n++)key(p,i,n,(PlzRect){394+(int)(n%4)*123,204+(int)(n/4)*51,120,44},controls[n].name,fg,muted,ac,seat,false);
  text(p,(PlzRect){392,415,496,38},19,fg,PLZ_TEXT_CENTER,"Device layout not verified");return;
 }
 /* Distinct shared drawing for full pad, split/handheld and a single half.
  * Detached sides are visually omitted rather than shown as functioning. */
 int lx=split?444:left_only?640:478,rx=split?836:right_only?640:802;
 if(full){
  rounded(p,(PlzRect){407,191,466,224},70,edge);rounded(p,(PlzRect){411,195,458,216},66,body);
  rounded(p,(PlzRect){408,310,148,148},70,edge);rounded(p,(PlzRect){412,310,140,144},66,body);rounded(p,(PlzRect){724,310,148,148},70,edge);rounded(p,(PlzRect){728,310,140,144},66,body);
 }else if(split){
  if(i->style==PLZ_CTRL_HANDHELD){rounded(p,(PlzRect){451,186,378,268},18,edge);rounded(p,(PlzRect){471,204,338,232},12,seat);rounded(p,(PlzRect){497,229,286,182},6,mix(surface,muted,12));text(p,(PlzRect){502,296,276,40},23,fg,PLZ_TEXT_CENTER,"Handheld display");}
  else {rounded(p,(PlzRect){473,219,334,202},29,edge);rounded(p,(PlzRect){477,223,326,194},25,body);text(p,(PlzRect){496,295,288,40},22,fg,PLZ_TEXT_CENTER,"Dual input");}
 }
 if(!right_only){
  if(!full){rounded(p,(PlzRect){lx-72,180,144,278},50,edge);rounded(p,(PlzRect){lx-68,184,136,270},46,body);}
  key(p,i,4,(PlzRect){lx-64,177,62,28},"L",fg,muted,ac,seat,true);key(p,i,6,(PlzRect){lx+3,177,61,28},"ZL",fg,muted,ac,seat,true);
  stick(p,i,true,lx,263,fg,muted,ac,seat);
  static const unsigned d[4]={8,9,10,11};static const int dx[4]={-31,0,31,0},dy[4]={0,-31,0,31};static const char*names[4]={"<","^",">","v"};
  for(unsigned n=0;n<4;n++)key(p,i,d[n],(PlzRect){lx+dx[n]-19,370+dy[n]-19,38,38},names[n],fg,muted,ac,seat,true);
  key(p,i,13,(PlzRect){lx-32,419,64,28},"-",fg,muted,ac,seat,true);
 }
 if(!left_only){
  if(!full){rounded(p,(PlzRect){rx-72,180,144,278},50,edge);rounded(p,(PlzRect){rx-68,184,136,270},46,body);}
  key(p,i,5,(PlzRect){rx-64,177,62,28},"R",fg,muted,ac,seat,true);key(p,i,7,(PlzRect){rx+3,177,61,28},"ZR",fg,muted,ac,seat,true);
  static const unsigned face[4]={3,2,0,1};static const int dx[4]={-31,0,31,0},dy[4]={0,-31,0,31};
  for(unsigned n=0;n<4;n++)key(p,i,face[n],(PlzRect){rx+dx[n]-19,263+dy[n]-19,38,38},controls[face[n]].name,fg,muted,ac,seat,true);
  stick(p,i,false,rx,370,fg,muted,ac,seat);key(p,i,12,(PlzRect){rx-32,419,64,28},"+",fg,muted,ac,seat,true);
 }
 if(full)text(p,(PlzRect){555,288,170,45},22,fg,PLZ_TEXT_CENTER,"Full pad");
}
static void test_paint(const PlzControllerStatusView*v,const PlzControllerStatus*s,const PlzPaint*p,uint32_t surface,uint32_t fg,uint32_t muted,uint32_t ac){
 const PlzControllerInput*i=&v->input;unsigned slot=v->page*3+v->row;
 button(p,back,surface,fg,"Exit test");
 char title[80];if(slot==8)snprintf(title,sizeof title,"Input test / Handheld");else snprintf(title,sizeof title,"Input test / Player %u",slot+1);
 text(p,(PlzRect){205,20,782,50},31,fg,PLZ_TEXT_CENTER,title);
 text(p,(PlzRect){64,76,1152,36},23,fg,PLZ_TEXT_CENTER,i->available?plz_controller_style_name(i->style):"No connected input sample");
 const unsigned left[]={4,6,8,9,10,11},right[]={0,1,2,3,5,7};
 group(p,i,64,"Left controls",left,true,surface,fg,muted,ac);group(p,i,946,"Right controls",right,false,surface,fg,muted,ac);
 schematic(p,i,fg,muted,ac,surface);
 char power[128]="Battery: N/A";if(slot<PLZ_CONTROLLER_SLOTS&&i->available){const PlzControllerSlot*t=&s->slot[slot];if(t->state==PLZ_CTRL_CONNECTED&&t->style==i->style){char a[32],b[32];if(i->style==PLZ_CTRL_DUAL||i->style==PLZ_CTRL_HANDHELD){power_text(a,sizeof a,t->left);power_text(b,sizeof b,t->right);snprintf(power,sizeof power,"Battery L: %s    R: %s",a,b);}else{power_text(a,sizeof a,t->main);snprintf(power,sizeof power,"Battery: %s | %s",a,t->wired?"Wired flag":"No wired flag");}}}
 text(p,(PlzRect){64,480,1152,38},22,fg,PLZ_TEXT_CENTER,power);
 char data[100];if(i->available)snprintf(data,sizeof data,"Sample %" PRIu64 " | raw button bits 0x%016" PRIx64,i->sample_number,i->buttons);else snprintf(data,sizeof data,"Sample N/A | raw button bits N/A");
 text(p,(PlzRect){64,527,1152,40},22,fg,PLZ_TEXT_CENTER,data);
 text(p,(PlzRect){64,575,1152,40},22,fg,PLZ_TEXT_CENTER,"Press Plus + Minus together, or tap Exit test, to return.");
 text(p,(PlzRect){44,666,1192,36},20,fg,PLZ_TEXT_CENTER,"Read-only HID schematic; no pairing, mapping or calibration changes.");
}
void plz_controller_view_paint(const PlzControllerStatusView*v,const PlzControllerStatus*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!s||!p||!p->rect||!p->text)return;
 unsigned page=v->page<PLZ_CONTROLLER_PAGES?v->page:0;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),muted=plz_theme_color(st,pal,PLZ_MUTED),ac=plz_theme_color(st,pal,PLZ_ACCENT);
 if(!pal||!pal->mask){bg=0xeff4f7;surface=0xffffff;fg=0x152634;muted=0x496074;ac=0x006f81;}
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);if(v->testing){test_paint(v,s,p,surface,fg,muted,ac);return;}button(p,back,surface,fg,"Back");button(p,refresh,surface,fg,"Refresh");text(p,(PlzRect){205,20,782,50},31,fg,PLZ_TEXT_CENTER,"Controller Manager");
 text(p,(PlzRect){64,78,1152,34},22,fg,PLZ_TEXT_LEFT,s->available?"HID input slots exposed to Plaza (not all paired devices)":"HID status unavailable");
 if(s->available){for(unsigned row=0;row<3;row++){unsigned i=page*3+row;slot_paint(p,&s->slot[i],i,120+(int)row*124,surface,fg,muted,ac,row==v->row);}}
 else text(p,(PlzRect){64,150,1152,70},24,fg,PLZ_TEXT_CENTER,"No readings available. Refresh to try again.");
 text(p,(PlzRect){64,505,1152,34},20,fg,PLZ_TEXT_LEFT,"Battery levels are 0-4, not percentages; N/A means no reliable value.");
 button(p,test_open,ac,surface,"A Test selected slot");
 char label[32];snprintf(label,sizeof label,"Page %u / %u",page+1,PLZ_CONTROLLER_PAGES);button(p,prev,surface,fg,page?"< Previous":"First page");button(p,next,surface,fg,page+1<PLZ_CONTROLLER_PAGES?"Next >":"Last page");text(p,(PlzRect){240,604,800,48},22,fg,PLZ_TEXT_CENTER,label);
 text(p,(PlzRect){44,666,1192,36},20,fg,PLZ_TEXT_CENTER,"B Back   X Refresh   L/R Page   Up/Down Select   A Input test   |   Read-only");
}
