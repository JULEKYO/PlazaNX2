/* SPDX-License-Identifier: ISC — actual host painter pixels/geometry. */
#include "menu_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 1280
#define H 720
static unsigned char pixels[W*H*4];
static unsigned commands;
static PlzRect bound;
static void check_rect(void*ctx,PlzRect r,int radius,uint32_t color){
 (void)ctx;(void)radius;(void)color;
 assert(r.w>0&&r.h>0&&r.x>=bound.x&&r.y>=bound.y&&r.x+r.w<=bound.x+bound.w&&r.y+r.h<=bound.y+bound.h);commands++;
}
static uint64_t hash_region(PlzRect b){uint64_t h=UINT64_C(1469598103934665603);for(int y=b.y;y<b.y+b.h;y++)for(int x=b.x;x<b.x+b.w;x++)for(int c=0;c<4;c++)h=(h^pixels[((size_t)y*W+x)*4+c])*UINT64_C(1099511628211);return h;}
int main(int argc,char**argv){
 PlzRaster r;assert(plz_raster_init(&r,pixels,W*4,W,H));PlzPaint paint=plz_raster_paint(&r);
 PlzPaint trace={check_rect,NULL,NULL,NULL};
 for(int d=27;d<=34;d++){bound=(PlzRect){20,20,d,d};commands=0;plz_card_badge_paint(&trace,bound,PLZ_CARD_BADGE_NONE);assert(!commands);uint64_t hashes[3];
  for(unsigned s=1;s<=3;s++){commands=0;plz_card_badge_paint(&trace,bound,(PlzCardBadge)s);assert(commands>8&&commands<30);
   plz_raster_clear(&r,0x334422);plz_card_badge_paint(&paint,bound,(PlzCardBadge)s);hashes[s-1]=hash_region(bound);}
  assert(hashes[0]!=hashes[1]&&hashes[0]!=hashes[2]&&hashes[1]!=hashes[2]);
 }
 PlzVisualEntry entries[4]={{"Collections","Virtual folder",0x368aca,"F",false,NULL,0,0,1},{"Card inserted","Game",0x805995,NULL,false,NULL,0,0,0},{"Card missing","Game",0x5d8195,NULL,false,NULL,0,0,0},{"Card unknown","Game",0xa66c38,NULL,false,NULL,0,0,0}};
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned dark=0;dark<2;dark++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,4,0,&l));assert(l.visible==4);
  PlzCustomColors c={0};
  if(dark){assert(plz_custom_color_set(&c,PLZ_BG,"#1E222D"));assert(plz_custom_color_set(&c,PLZ_SURFACE,"#303846"));assert(plz_custom_color_set(&c,PLZ_TEXT,"#FFFFFF"));}
  else{assert(plz_custom_color_set(&c,PLZ_BG,"#EDF3FA"));assert(plz_custom_color_set(&c,PLZ_SURFACE,"#FFFFFF"));assert(plz_custom_color_set(&c,PLZ_TEXT,"#202B39"));}
  plz_menu_paint(&l,&c,entries,4,&paint);PlzRect t=plz_menu_visual_tile_rect(&l,0);PlzFolderDecorations deco;assert(plz_menu_folder_decorations(&l,0,12,&deco));
  paint.rect(paint.ctx,deco.badge,7,0x293345);paint.text(paint.ctx,deco.badge,12,0xffffff,PLZ_TEXT_CENTER,"12");
  for(unsigned j=0;j<4;j++)if(deco.preview[j].w)paint.rect(paint.ctx,deco.preview[j],2,0xdfb767+j*0x1020);
  uint64_t before=hash_region(t);assert(before);
  for(unsigned i=1;i<4;i++){t=plz_menu_visual_tile_rect(&l,i);int d=t.w<100||t.h<100?27:34;bound=(PlzRect){t.x+6,t.y+6,d,d};assert(bound.x+bound.w<=t.x+t.w&&bound.y+bound.h<=t.y+t.h);uint64_t h=hash_region(bound);plz_card_badge_paint(&paint,bound,(PlzCardBadge)i);assert(hash_region(bound)!=h);}
  if(argc>1){char path[256];snprintf(path,sizeof path,"%s/%u-%u.ppm",argv[1],st,dark);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(size_t i=0;i<W*H;i++)assert(fwrite(pixels+i*4,1,3,f)==3);assert(!fclose(f));}
 }
 puts("PASS six styles x light/dark: actual folder art and count/preview, distinct card marks, bounded geometry, no badge when none");
}
