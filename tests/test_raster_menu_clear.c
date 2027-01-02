/* SPDX-License-Identifier: ISC — deferred own-menu clear correctness, host only. */
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void operation(PlzRaster*r,PlzPaint*p,unsigned op){
 static const uint8_t translucent[]={255,0,0,128,0,0,255,255,0,255,0,0,255,255,0,255};
 switch(op){
 case 0:p->rect(p->ctx,(PlzRect){0,0,1280,720},0,0x557799);break;
 case 1:p->rect(p->ctx,(PlzRect){0,0,1280,720},10,0x557799);break;
 case 2:p->rect(p->ctx,(PlzRect){0,0,1280,720},-10,0x557799);break;
 case 3:p->rect(p->ctx,(PlzRect){10,10,1200,700},0,0x557799);break;
 case 4:p->text(p->ctx,(PlzRect){10,10,400,40},24,0xffffff,PLZ_TEXT_LEFT,"Plaza 日本語");break;
 case 5:p->image(p->ctx,(PlzRect){0,0,1280,720},0,translucent,2,2);break;
 case 6:plz_raster_overlay_rect(r,(PlzRect){10,10,100,100},0x33aafb,128);break;
 case 7:p->rect(p->ctx,(PlzRect){999999,999999,0,0},0,0);break;
 case 8:break;
 case 9:plz_raster_clear(r,0x883322);break;
 }
}
int main(void){
 const int dims[][2]={{1920,1080},{1280,720},{1920,1200},{1280,800},{719,720},{1281,721},{1,1}};unsigned cases=0;
 for(unsigned d=0;d<sizeof dims/sizeof*dims;d++){
  int w=dims[d][0],h=dims[d][1];if(w==1)continue;size_t stride=(size_t)w*4+13,bytes=stride*(size_t)h;uint8_t*a=malloc(bytes),*b=malloc(bytes);assert(a&&b);PlzRaster old,new;assert(plz_raster_init(&old,a,stride,w,h)&&plz_raster_init(&new,b,stride,w,h));
  PlzPaint pa=plz_raster_paint(&old),pb=plz_raster_paint(&new);
  for(unsigned op=0;op<10;op++){
   /* Different stale frame contents prove fallback really initializes. */
   memset(a,0x5a,bytes);memset(b,0x5a,bytes);for(int y=0;y<h;y++)memset(b+(size_t)y*stride,0x37,(size_t)w*4);
   plz_raster_clear(&old,0x112233);plz_raster_begin_menu(&new,0x112233);
   bool exact=new.view_w==w&&new.view_h==h;
   assert(new.menu_clear_pending==exact);
   operation(&old,&pa,op);operation(&new,&pb,op);
   if(op<7||op==9)assert(!new.menu_clear_pending);
   plz_raster_finish_menu(&new);assert(!new.menu_clear_pending&&memcmp(a,b,bytes)==0);
   for(int y=0;y<h;y++)for(size_t x=(size_t)w*4;x<stride;x++)assert(b[(size_t)y*stride+x]==0x5a);
   cases++;
  }
  free(a);free(b);
 }
 printf("PASS %u exact raster clear/fallback/letterbox/stride cases\n",cases);
}
