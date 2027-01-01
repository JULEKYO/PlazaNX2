/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "background.h"
#include "raster.h"
#include "icon_fixtures.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void assert_blend(const uint8_t*pixel,const uint8_t*src,uint32_t bg){
 for(unsigned i=0;i<3;i++){unsigned c=(bg>>(16-8*i))&255;assert(pixel[i]==(src[i]*src[3]+c*(255-src[3])+127)/255);}
 assert(pixel[3]==255);
}
static void write_file(const char*path,const void*data,size_t n){
 FILE*f=fopen(path,"wb");assert(f);assert(fwrite(data,1,n,f)==n);assert(!fclose(f));
}
int main(void){
 char d[]="/tmp/plz-bg-XXXXXX";assert(mkdtemp(d));
 char file[128];snprintf(file,sizeof file,"%s/background.png",d);
 write_file(file,png,sizeof png);
 PlzBackground b={0};assert(plz_background_load(&b,file,1280,720));
 assert(b.w==240&&b.h==720&&b.rgba);
 uint8_t expected[4];memcpy(expected,b.rgba,4);
 assert(expected[0]==12&&expected[1]==99&&expected[2]==220);
 uint8_t*old=b.rgba;assert(!plz_background_load(&b,"/no/such/bg",1280,720));assert(b.rgba==old);
 write_file(file,"invalid",7);assert(!plz_background_load(&b,file,1280,720));assert(b.rgba==old);
 assert(!plz_background_load(&b,file,2049,720));
 unsigned char *pixels=calloc(1280*720,4);assert(pixels);
 PlzRaster r;assert(plz_raster_init(&r,pixels,1280*4,1280,720));PlzPaint p=plz_raster_paint(&r);
 p.rect(p.ctx,(PlzRect){0,0,1280,720},0,0x010203);
 p.image(p.ctx,(PlzRect){0,0,1280,720},0,b.rgba,b.w,b.h);
 assert_blend(pixels+((size_t)360*1280+640)*4,expected,0x010203);
 assert(pixels[0]==1&&pixels[1]==2&&pixels[2]==3);
 PlzMenuLayout l;assert(plz_menu_layout(PLZ_SWITCH_2,0,0,&l));l.background_rgba=b.rgba;l.background_w=b.w;l.background_h=b.h;plz_menu_paint(&l,NULL,NULL,0,&p);
 assert_blend(pixels+((size_t)100*1280+640)*4,expected,plz_theme_color(PLZ_SWITCH_2,NULL,PLZ_BG));
 write_file(file,jpeg,sizeof jpeg);assert(plz_background_load(&b,file,300,300));assert(b.w&&b.h&&b.w<=300&&b.h<=300);
 plz_background_free(&b);assert(!b.rgba&&!b.w&&!b.h);free(pixels);unlink(file);rmdir(d);
 puts("Background: PNG/JPEG, aspect-fit, invalid fallback, actual painted pixels PASS");return 0;
}
