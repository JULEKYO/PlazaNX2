/* SPDX-License-Identifier: ISC */
#include "raster.h"
#include "appearance.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void guard(const uint8_t*p,size_t stride,int w,int h){
 for(int y=0;y<h;y++)for(size_t i=(size_t)w*4;i<stride;i++)assert(p[(size_t)y*stride+i]==0x5a);
}
static uint64_t hash(const uint8_t*p,size_t stride,int w,int h){uint64_t x=UINT64_C(14695981039346656037);for(int y=0;y<h;y++)for(int i=0;i<w*4;i++)x=(x^p[(size_t)y*stride+i])*UINT64_C(1099511628211);return x;}
static unsigned rgb(const uint8_t*p,size_t s,int x,int y){p+=(size_t)y*s+(size_t)x*4;return((unsigned)p[0]<<16)|((unsigned)p[1]<<8)|p[2];}
static void check_alpha(const uint8_t*p,size_t s,int w,int h){for(int y=0;y<h;y++)for(int x=0;x<w;x++)assert(p[(size_t)y*s+x*4+3]==255);}
int main(int argc,char**argv){
 const int w=1280,h=800;const size_t stride=w*4+13;
 uint8_t *allocation=malloc(stride*h+32);assert(allocation);memset(allocation,0x5a,stride*h+32);uint8_t*pixels=allocation+16;
 PlzRaster r;assert(!plz_raster_init(&r,pixels,4,w,h));
 assert(plz_raster_init(&r,pixels,stride,w,h)&&r.offset_y==40&&r.offset_x==0);
 PlzPaint p=plz_raster_paint(&r);
 plz_raster_clear(&r,0x112233);
 p.rect(p.ctx,(PlzRect){100,100,100,100},20,0xff8844);
 assert(rgb(pixels,stride,150,190)==0xff8844);
 assert(rgb(pixels,stride,100,140)==0x112233); /* rounded corner */
 p.rect(p.ctx,(PlzRect){-30,-30,40,40},0,0xcc4422);
 assert(rgb(pixels,stride,0,40)==0xcc4422&&rgb(pixels,stride,0,39)==0x112233);
 plz_raster_overlay_rect(&r,(PlzRect){1000,100,100,100},0xffffff,128);assert(rgb(pixels,stride,1050,190)==0x889199);guard(pixels,stride,w,h);p.rect(p.ctx,(PlzRect){1000,100,100,100},0,0x112233);
 p.rect(p.ctx,(PlzRect){-2147483647,0,2147483647,200},100,0xabcdef);
 p.text(p.ctx,(PlzRect){200,200,60,32},24,0xffffff,PLZ_TEXT_LEFT,"Ąę Very long title \\ malformed \xff tail");
 size_t changed=0,blended=0;
 for(int y=40;y<760;y++)for(int x=0;x<w;x++){
  unsigned c=rgb(pixels,stride,x,y);
  if(c!=0x112233&&c!=0xff8844&&c!=0xcc4422){assert(x>=200&&x<260&&y>=240&&y<272);changed++;if(c!=0xffffff)blended++;}
 }
 assert(changed>30&&blended>10);guard(pixels,stride,w,h);check_alpha(pixels,stride,w,h);
 PlzVisualEntry entries[32];
 for(unsigned i=0;i<32;i++)entries[i]=(PlzVisualEntry){"Test entry with a very long display name","Ordinary test NRO",0x4578aa,i%2?"HB":"NUP",i%3==0,NULL,0,0,i%3};
 uint64_t hashes[PLZ_STYLE_COUNT];
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)s,32,1,&l));
  plz_raster_clear(&r,0x010203);plz_menu_paint(&l,NULL,entries,32,&p);
  hashes[s]=hash(pixels,stride,w,h);
  /* Gold mark is real pixels, not text, restricted to the favourite tile corner. */
  PlzRect marker=l.tiles[0];unsigned gold=0;
  for(int y=marker.y;y<marker.y+34&&y<marker.y+marker.h;y++)
   for(int x=marker.x+marker.w-36;x<marker.x+marker.w;x++)
    if(rgb(pixels,stride,x,y+40)==0xffd36b)gold++;
  assert(gold>10);
  entries[0].favourite=false;plz_menu_paint(&l,NULL,entries,32,&p);
  for(int y=marker.y;y<marker.y+34&&y<marker.y+marker.h;y++)
   for(int x=marker.x+marker.w-36;x<marker.x+marker.w;x++)
    assert(rgb(pixels,stride,x,y+40)!=0xffd36b);
  entries[0].favourite=true;plz_menu_paint(&l,NULL,entries,32,&p);

  for(unsigned j=0;j<s;j++)assert(hashes[j]!=hashes[s]);
  guard(pixels,stride,w,h);check_alpha(pixels,stride,w,h);
  for(int x=0;x<w;x++){assert(rgb(pixels,stride,x,0)==0x010203);assert(rgb(pixels,stride,x,799)==0x010203);}
  if(argc>1){
   char file[512];assert(snprintf(file,sizeof file,"%s/style-%u.ppm",argv[1],s)>0);FILE*f=fopen(file,"wb");assert(f);
   fprintf(f,"P6\n%d %d\n255\n",w,h);
   for(int y=0;y<h;y++)for(int x=0;x<w;x++)assert(fwrite(pixels+(size_t)y*stride+x*4,1,3,f)==3);
   assert(fclose(f)==0);
  }
  printf("style %u pixels %016llx\n",s,(unsigned long long)hashes[s]);
 }
 PlzAppearance a;PlzColorEditor e;plz_appearance_defaults(&a);plz_color_editor_start(&e);
 plz_raster_clear(&r,0x010203);plz_color_editor_paint(&a,&e,&p);
 uint64_t old=hash(pixels,stride,w,h);assert(plz_color_editor_adjust(&a,&e,-25));
 plz_raster_clear(&r,0x010203);plz_color_editor_paint(&a,&e,&p);assert(hash(pixels,stride,w,h)!=old);
 guard(pixels,stride,w,h);
 for(int i=0;i<16;i++){assert(allocation[i]==0x5a);assert(allocation[16+stride*h+i]==0x5a);}
 free(allocation);
 const int hw=1920,hh=1080;const size_t hs=(size_t)hw*4+32;
 uint8_t*hd=malloc(hs*hh);assert(hd);memset(hd,0x5a,hs*hh);
 assert(plz_raster_init(&r,hd,hs,hw,hh)&&r.view_w==hw&&r.view_h==hh);
 p=plz_raster_paint(&r);PlzMenuLayout l;assert(plz_menu_layout(PLZ_SWITCH_2,32,1,&l));
 plz_raster_clear(&r,0);plz_menu_paint(&l,NULL,entries,32,&p);
 assert(rgb(hd,hs,0,0)==plz_theme_color(PLZ_SWITCH_2,NULL,PLZ_BG));guard(hd,hs,hw,hh);check_alpha(hd,hs,hw,hh);
 free(hd);
 puts("PASS actual RGBA pixels: stride/padding guards, aspect bounds, rounded clipping, antialiased clipped glyphs, six distinct layouts and real color editor");
 return 0;
}
