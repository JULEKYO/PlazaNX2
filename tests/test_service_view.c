/* SPDX-License-Identifier: ISC */
#include "service_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {unsigned rect,text,unavailable,qr;bool not_connected;} Capture;
static void bounds(PlzRect r){assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void rect(void*ctx,PlzRect r,int rad,uint32_t color){Capture*c=ctx;bounds(r);assert(rad>=0);c->rect++;if(color==0xff000000u||color==0xffffffffu)c->qr++;}
static void text(void*ctx,PlzRect r,int px,uint32_t color,PlzTextAlign align,const char*s){Capture*c=ctx;(void)color;(void)align;bounds(r);assert(px>0&&px<=r.h&&s&&*s);c->text++;if(strstr(s,"unavailable")||strstr(s,"not installed")||strstr(s,"not available"))c->unavailable++;if(!strcmp(s,"Not connected"))c->not_connected=true;}
int main(void){
 Capture c={0};PlzPaint p={rect,text,&c,NULL};PlzServiceView v={0};
 for(unsigned k=PLZ_SERVICE_SPOTIFY;k<=PLZ_SERVICE_TRANSFER;k++){
  plz_service_open(&v,(PlzServiceKind)k);assert(v.kind==k&&v.tab==0);
  for(unsigned i=0;i<plz_service_tabs(v.kind);i++){
   assert(v.tab==i);for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)plz_service_paint(&v,&p,(PlzStyle)st,NULL);
   plz_service_command(&v,1,false,false);
  }
  assert(v.tab==0);plz_service_command(&v,-1,false,false);assert(v.tab==plz_service_tabs(v.kind)-1);
  if(k==PLZ_SERVICE_SPOTIFY){plz_service_command(&v,0,true,false);assert(v.official_page);plz_service_paint(&v,&p,PLZ_SWITCH_2,NULL);assert(c.qr>100);plz_service_command(&v,0,false,true);assert(!v.official_page&&v.tab==4);plz_service_touch(&v,500,518);assert(v.official_page);plz_service_touch(&v,1140,680);assert(!v.official_page);}
  if(k==PLZ_SERVICE_DISCORD){PlzRect r=plz_service_tab_rect(v.kind,2);plz_service_touch(&v,r.x+10,r.y+10);assert(v.tab==2);plz_service_command(&v,0,true,false);assert(v.tab==4);}
  plz_service_touch(&v,1100,675);assert(v.kind==PLZ_SERVICE_CLOSED);
 }
 assert(c.rect>100&&c.text>100&&c.not_connected&&c.unavailable>0);
 puts("PASS service frontend tabs, controller/touch, honest offline states, official QR/back and in-bounds geometry across all styles");
}
