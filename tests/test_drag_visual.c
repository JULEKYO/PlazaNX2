/* SPDX-License-Identifier: ISC — real raster or Mesa pixels for lifted virtual tiles. */
#define _POSIX_C_SOURCE 200809L
#include "direct_drag.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef PLZ_TEST_GPU_DRAG
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
#define BYTES ((size_t)W*H*4)
static uint8_t icon[64*64*4];static uint8_t*pixels;
static PlzVisualEntry entries[24];
#ifdef PLZ_TEST_GPU_DRAG
static PlzGpuPaint*gpu;static EGLDisplay display;static EGLContext context;static EGLSurface surface;
#else
static PlzRaster raster;
#endif
static uint64_t cpu(void){struct timespec t;assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static unsigned render(PlzDirectDrag*d,const PlzMenuLayout*l,uint64_t time,bool reduce,bool read){
#ifdef PLZ_TEST_GPU_DRAG
 assert(plz_gpu_begin(gpu,W,H,0x141d2a));PlzPaint paint=plz_gpu_paint_callbacks(gpu);
#else
 plz_raster_clear(&raster,0x141d2a);PlzPaint paint=plz_raster_paint(&raster);(void)read;
#endif
 plz_menu_paint_status(l,NULL,entries,24,&paint,"21:05","Fri Jan 1","Battery 78%");
 if(d)plz_direct_drag_paint(d,l,entries,24,&paint,l->style,NULL,time,160,reduce);
#ifdef PLZ_TEST_GPU_DRAG
 PlzGpuStats stats=plz_gpu_end(gpu);assert(!stats.error&&!stats.dropped&&!stats.glyph_deferred);
 if(read){glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);}
 return stats.draws;
#else
 return 0;
#endif
}
static const uint8_t*at(int x,int y){
#ifdef PLZ_TEST_GPU_DRAG
 y=H-1-y;
#endif
 return pixels+((size_t)y*W+x)*4;
}
static void save(const char*path){
 if(!path)return;
 FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++)assert(fwrite(at(x,y),1,3,f)==3);assert(!fclose(f));
}
static void valid(PlzRect r){assert(r.w>=76&&r.h>=100&&r.x>=12&&r.y>=12&&r.x+r.w+10<=1280-12&&r.y+r.h+10<=642);}
static void assert_art(PlzRect r){const uint8_t*q=at(r.x+r.w/2,r.y+20);assert(q[0]==230&&q[1]==31&&q[2]==150&&q[3]==255);}
static int first_art_y(PlzRect tile){for(int y=tile.y;y<tile.y+tile.h;y++)for(int x=tile.x;x<tile.x+tile.w;x++){const uint8_t*q=at(x,y);if(q[0]==230&&q[1]==31&&q[2]==150)return y;}return -1;}
static void timing(PlzMenuLayout*l){
 PlzDirectDrag d;plz_direct_drag_init(&d);d.stage=PLZ_DRAG_HELD;d.source=PLZ_DRAG_TOUCH;d.from=0;d.to=0;d.lift_ms=1000;d.pointer_known=true;d.pointer_x=950;d.pointer_y=340;
 uint64_t base=0,held=0;unsigned bd=0,hd=0;
 for(unsigned i=0;i<36;i++)for(unsigned j=0;j<2;j++){
  bool lifted=(i+j)%2;d.pointer_x=950+(int)(i%5)*8;uint64_t a=cpu();unsigned count=render(lifted?&d:NULL,l,1200u+i*16u,false,false);uint64_t b=cpu();
  if(lifted){held+=b-a;hd+=count;}else{base+=b-a;bd+=count;}
#ifdef PLZ_TEST_GPU_DRAG
  glFinish();
#endif
 }
 printf("style %u host caller CPU base %.3f ms drag %.3f ms draws/frame %.1f -> %.1f\n",l->style,(double)base/36e6,(double)held/36e6,(double)bd/36,(double)hd/36);
}
int main(int argc,char**argv){
 pixels=malloc(BYTES);uint8_t*a=malloc(BYTES),*b=malloc(BYTES);assert(pixels&&a&&b);
#ifdef PLZ_TEST_GPU_DRAG
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(display!=EGL_NO_DISPLAY&&eglInitialize(display,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(display,attr,&cfg,1,&n)&&n);
 const EGLint sa[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};surface=eglCreatePbufferSurface(display,cfg,sa);context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ca);assert(surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context));gpu=plz_gpu_paint_new();assert(gpu);
#else
 assert(plz_raster_init(&raster,pixels,W*4,W,H));
#endif
 for(size_t i=0;i<sizeof icon;i+=4){icon[i]=230;icon[i+1]=31;icon[i+2]=150;icon[i+3]=255;}
#ifdef PLZ_TEST_GPU_DRAG
 assert(plz_gpu_image_register(gpu,icon,64,64,1));
#endif
 for(unsigned i=0;i<24;i++)entries[i]=(PlzVisualEntry){i?"Other application":"Actual synthetic art","Homebrew NRO",0x497db0,"HB",false,i?NULL:icon,i?0:64,i?0:64,0};
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,24,0,&l));
  PlzRect hit=l.tiles[0];
  if(st==PLZ_WII_U){
   /* Freeze the cell's selection geometry to isolate art-only hover lift. */
   l.motion_permille=0;l.motion_direction=0;render(NULL,&l,1000,false,true);int start=first_art_y(hit);assert(start>=0);
   l.motion_permille=1000;render(NULL,&l,1160,false,true);int end=first_art_y(hit);
   assert(end==start-1&&!memcmp(&hit,&l.tiles[0],sizeof hit));
  }
  PlzDirectDrag d;plz_direct_drag_init(&d);d.stage=PLZ_DRAG_HELD;d.source=PLZ_DRAG_TOUCH;d.from=0;d.to=0;d.lift_ms=1000;d.pointer_known=true;d.pointer_x=940;d.pointer_y=350;
  PlzRect r0,r1,r2;unsigned lift;
  assert(plz_direct_drag_preview_rect(&d,&l,1000,160,false,&r0,&lift)&&lift==0);valid(r0);render(&d,&l,1000,false,true);assert_art(r0);memcpy(a,pixels,BYTES);
  assert(plz_direct_drag_preview_rect(&d,&l,1080,160,false,&r1,&lift)&&lift==875);valid(r1);render(&d,&l,1080,false,true);assert_art(r1);memcpy(b,pixels,BYTES);
  assert(plz_direct_drag_preview_rect(&d,&l,1160,160,false,&r2,&lift)&&lift==1000);valid(r2);render(&d,&l,1160,false,true);assert_art(r2);
  assert(r0.y>r1.y&&r1.y>=r2.y&&r0.w<r2.w&&memcmp(a,b,BYTES)&&memcmp(b,pixels,BYTES));assert(!memcmp(&hit,&l.tiles[0],sizeof hit)&&d.from==0&&d.to==0&&d.stage==PLZ_DRAG_HELD);
  if(st==PLZ_WII_U&&argc>1)save(argv[1]);
  d.pointer_x=0;d.pointer_y=0;assert(plz_direct_drag_preview_rect(&d,&l,1170,160,false,&r2,&lift));valid(r2);assert(r2.x==12&&r2.y==12);
  d.pointer_x=1279;d.pointer_y=719;assert(plz_direct_drag_preview_rect(&d,&l,1180,160,false,&r2,&lift));valid(r2);assert(r2.x>1000&&r2.y>400);
  plz_direct_drag_init(&d);d.stage=PLZ_DRAG_HELD;d.source=PLZ_DRAG_CONTROLLER;d.from=0;d.to=0;d.lift_ms=2000;
  assert(plz_direct_drag_preview_rect(&d,&l,2000,160,false,&r0,&lift)&&lift==0);
  /* Reduced motion settles without replay even when turned off. */
  assert(plz_direct_drag_preview_rect(&d,&l,2001,160,true,&r1,&lift)&&lift==1000);
  assert(plz_direct_drag_preview_rect(&d,&l,2002,160,false,&r2,&lift)&&lift==1000&&!memcmp(&r1,&r2,sizeof r1));
  assert(plz_menu_layout((PlzStyle)st,24,1,&l));d.to=1;
  assert(plz_direct_drag_preview_rect(&d,&l,2010,160,false,&r0,&lift));assert(plz_direct_drag_preview_rect(&d,&l,2090,160,false,&r1,&lift));assert(plz_direct_drag_preview_rect(&d,&l,2170,160,false,&r2,&lift));
  if(d.motion.from_x!=d.motion.target_x||d.motion.from_y!=d.motion.target_y){assert(memcmp(&r0,&r1,sizeof r0)&&memcmp(&r0,&r2,sizeof r0));}valid(r0);valid(r1);valid(r2);
  assert(plz_direct_drag_preview_rect(&d,&l,2000,160,false,&r0,&lift)&&lift==1000);valid(r0);
  plz_direct_drag_cancel(&d);assert(!plz_direct_drag_preview_rect(&d,&l,2200,160,false,&r0,&lift));
  timing(&l);
 }
#ifdef PLZ_TEST_GPU_DRAG
 plz_gpu_paint_free(gpu);eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
#endif
 free(pixels);free(a);free(b);puts("PASS six real layouts: lifted art, pointer bounds, controller easing, reduced motion and time reversal; gesture/slot unchanged");return 0;
}
