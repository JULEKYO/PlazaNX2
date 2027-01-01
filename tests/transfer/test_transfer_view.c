/* SPDX-License-Identifier: ISC */
#include "transfer_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {PlzRect text[32];size_t n;bool found,stopping;} Capture;
static void bounds(PlzRect b){assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
static void rect(void*ctx,PlzRect b,int radius,uint32_t color){(void)ctx;(void)radius;(void)color;bounds(b);}
static void text(void*ctx,PlzRect b,int size,uint32_t color,PlzTextAlign align,const char*s){(void)color;(void)align;Capture*c=ctx;bounds(b);assert(size>0&&s&&c->n<32);for(size_t i=0;i<c->n;i++){PlzRect a=c->text[i];assert(b.x+b.w<=a.x||a.x+a.w<=b.x||b.y+b.h<=a.y||a.y+a.h<=b.y);}c->text[c->n++]=b;if(strstr(s,"SECRET123"))c->found=true;if(!strcmp(s,"Stopping..."))c->stopping=true;}
int main(void){
 assert(plz_transfer_view_touch(70,638)==PLZ_TRANSFER_VIEW_ACT);assert(plz_transfer_view_touch(465,638)==PLZ_TRANSFER_VIEW_REVEAL);assert(plz_transfer_view_touch(860,638)==PLZ_TRANSFER_VIEW_BACK);assert(plz_transfer_view_touch(420,638)==PLZ_TRANSFER_VIEW_NONE);assert(plz_transfer_view_touch(860,700)==PLZ_TRANSFER_VIEW_NONE);
 for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)for(unsigned state=0;state<=PLZ_TRANSFER_LISTENER_UNAVAILABLE;state++)for(unsigned reveal=0;reveal<2;reveal++){
  PlzNativeTransferSnapshot s={.state=(PlzNativeTransferState)state};strcpy(s.password,"SECRET123");strcpy(s.ipv4,"192.168.10.2");s.progress.port=12345;s.progress.total=1000;s.progress.bytes=500;
  Capture c={0};PlzPaint p={rect,text,&c,NULL};plz_transfer_view_paint(&p,(PlzStyle)style,NULL,&s,reveal,"Synthetic notice");assert(c.found==(state==PLZ_TRANSFER_ACTIVE&&reveal));if(state==PLZ_TRANSFER_STOPPING)assert(c.stopping);
 }
 puts("PASS all six styles, seven transfer states, nonoverlapping labels, password hidden unless active+explicit reveal, touch bounds");
}
