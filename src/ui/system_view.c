/* SPDX-License-Identifier: ISC */
#include "system_view.h"
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},r,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int sz,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},sz,c,PLZ_TEXT_LEFT,s);}
void plz_system_paint(const PlzSystemStatus*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!s||!p||!p->text||!p->rect)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT);
 rect(p,0,0,1280,720,0,bg);txt(p,65,30,1150,52,32,text,"Plaza-NX2 / System information");
 char time[32],date[32],battery[64],internal[100],sd[100];plz_status_time(s,time,sizeof time);plz_status_date(s,date,sizeof date);plz_status_battery_text(s,battery,sizeof battery);plz_status_space(&s->internal,internal,sizeof internal);plz_status_space(&s->sd,sd,sizeof sd);
 const char*names[]={"Local time","Date","Battery","Console storage","microSD"};const char*values[]={time,date,battery,internal,sd};
 for(unsigned i=0;i<5;i++){int y=110+96*(int)i;rect(p,65,y,1150,86,14,surface);txt(p,85,y+8,430,68,24,text,names[i]);txt(p,540,y+8,650,68,22,text,values[i]);}
 txt(p,65,640,1150,42,19,text,"X Refresh storage    Y Browse SD    B Back");
}
