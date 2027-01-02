/* SPDX-License-Identifier: ISC */
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void){
 const int w=1280,h=720;unsigned char*pix=malloc((size_t)w*h*4);assert(pix);PlzRaster r;assert(plz_raster_init(&r,pix,w*4,w,h));PlzPaint p=plz_raster_paint(&r);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){
  uint32_t bg=plz_theme_color((PlzStyle)st,NULL,PLZ_BG),fg=plz_theme_color((PlzStyle)st,NULL,PLZ_TEXT);
  for(unsigned i=0;i<=PLZ_SYS_STORE;i++)for(unsigned state=0;state<4;state++){
   if(i==PLZ_SYS_ICON_COUNT)continue;
   plz_raster_clear(&r,bg);PlzRect box={10,10,64,64};
   plz_system_icon_paint(&p,(PlzSystemIcon)i,box,fg,bg,(PlzSystemIconState)state);
   size_t changed=0;for(int y=10;y<74;y++)for(int x=10;x<74;x++){const unsigned char*q=pix+((size_t)y*w+x)*4;unsigned c=(q[0]<<16)|(q[1]<<8)|q[2];if(c!=bg)changed++;}
   assert(changed>8);
  }
  for(unsigned i=0;i<plz_dock_count((PlzStyle)st);i++){PlzRect a;PlzDockAction icon;assert(plz_dock_item((PlzStyle)st,i,&a,&icon));assert(a.x>=0&&a.y>=0&&a.x+a.w<=1280&&a.y+a.h<=720);for(unsigned j=0;j<i;j++){PlzRect b;PlzDockAction other;assert(plz_dock_item((PlzStyle)st,j,&b,&other));assert(a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h);}}
 }
 free(pix);puts("PASS 27 selectable system glyphs plus original presentation-only museum/monitor/store glyphs, four states, six palettes and nonoverlapping toolbar targets");
}
