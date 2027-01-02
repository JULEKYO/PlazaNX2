/* SPDX-License-Identifier: ISC — actual host raster, not console results. */
#include "menu_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define W 1280
#define H 720
static unsigned char pixels[W*H*4];
static PlzRect box,modules[9];static unsigned calls,labels;
static uint32_t wanted;
static void check_rect(void*c,PlzRect r,int radius,uint32_t color){
 (void)c;assert(r.w>0&&r.h>0&&r.x>=box.x&&r.y>=box.y&&r.x+r.w<=box.x+box.w&&r.y+r.h<=box.y+box.h);
 if(color==wanted){assert(calls<9&&radius<=-1);modules[calls++]=r;}
}
static void check_text(void*c,PlzRect r,int px,uint32_t color,PlzTextAlign a,const char*s){
 (void)c;(void)color;assert(px>0&&r.h>0&&r.w>0&&r.x>=box.x&&r.y>=box.y&&r.x+r.w<=box.x+box.w&&r.y+r.h<=box.y+box.h);
 assert(a==PLZ_TEXT_CENTER&&!strcmp(s,"Apps"));labels++;
}
static uint32_t mix_white(uint32_t color){uint32_t v=0;for(unsigned i=0;i<3;i++)v|=(((color>>(8*i)&255u)*230+255u*25)/255)<<(8*i);return v;}
int main(int argc,char**argv){
 PlzRaster rb;assert(plz_raster_init(&rb,pixels,W*4,W,H));PlzPaint paint=plz_raster_paint(&rb);
 const uint32_t colors[]={0xe4b827,0x27b646,0x1dadd2,0xd9474c,0x925bca};
 PlzPaint trace={check_rect,check_text,NULL,NULL};
 for(int d=32;d<=230;d+=3)for(unsigned j=0;j<5;j++){
  box=(PlzRect){50,50,d,d};calls=labels=0;wanted=mix_white(colors[j]);plz_folder_grid_paint(&trace,box,colors[j],"Apps");assert(calls==9&&labels==1);
  int stride=modules[1].x-modules[0].x;assert(stride>modules[0].w);
  for(unsigned i=0;i<9;i++){assert(modules[i].w==modules[0].w&&modules[i].h==modules[0].h);assert(modules[i].x==modules[0].x+(int)(i%3)*stride&&modules[i].y==modules[0].y+(int)(i/3)*stride);}
 }
 const char*names[]={"Apps","Downloads","Retail","NES","SNES"};PlzVisualEntry e[5];
 for(unsigned i=0;i<5;i++)e[i]=(PlzVisualEntry){names[i],"Virtual folder",colors[i],"F",false,NULL,0,0,1};
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned dark=0;dark<2;dark++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,5,0,&l));
  PlzCustomColors c={0};
  assert(plz_custom_color_set(&c,PLZ_BG,dark?"#202631":"#EDF3FA"));
  assert(plz_custom_color_set(&c,PLZ_SURFACE,dark?"#303846":"#FFFFFF"));
  assert(plz_custom_color_set(&c,PLZ_TEXT,dark?"#FFFFFF":"#202B39"));
  plz_menu_paint(&l,&c,e,5,&paint);
  for(unsigned j=0;j<l.visible;j++){
   PlzRect tile=plz_menu_visual_tile_rect(&l,j);wanted=mix_white(colors[j]);unsigned n=0;
   for(int y=tile.y;y<tile.y+tile.h;y++)for(int x=tile.x;x<tile.x+tile.w;x++){
    unsigned char*q=pixels+((size_t)y*W+x)*4;uint32_t rgb=(uint32_t)q[0]<<16|(uint32_t)q[1]<<8|q[2];if(rgb==wanted)n++;
   }
   assert(n>45);PlzFolderDecorations deco;assert(plz_menu_folder_decorations(&l,j,12,&deco));
   paint.rect(paint.ctx,deco.badge,7,0x293345);paint.text(paint.ctx,deco.badge,12,0xffffff,PLZ_TEXT_CENTER,"12");
  }
  if(argc>1){char path[256];snprintf(path,sizeof path,"%s/%u-%u.ppm",argv[1],st,dark);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(size_t i=0;i<W*H;i++)assert(fwrite(pixels+i*4,1,3,f)==3);assert(!fclose(f));}
 }
 puts("PASS 335 nine-block geometry/painter cases plus 12 actual host raster styles and light/dark, custom colors and counts");
}
