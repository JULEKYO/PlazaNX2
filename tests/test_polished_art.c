/* SPDX-License-Identifier: ISC — host raster and optional actual Mesa. */
#define _POSIX_C_SOURCE 200809L
#include "menu_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#ifdef PLZ_TEST_GPU_ART
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
static uint8_t bytes[W*H*4];
static unsigned seen, fallback;
static void nr(void*c,PlzRect r,int radius,uint32_t color){(void)c;(void)r;(void)radius;(void)color;}
static void nt(void*c,PlzRect r,int f,uint32_t color,PlzTextAlign align,const char*t){(void)c;(void)r;(void)f;(void)color;(void)align;(void)t;}
static void ni(void*c,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){(void)c;(void)r;(void)radius;int id=plz_polished_art_index(rgba,w,h);if(id<0){fallback++;return;}assert((unsigned)id<PLZ_POLISHED_ART_COUNT&&w==96&&h==96);seen|=1u<<id;}
static const PlzSystemIcon icons[]={PLZ_SYS_SETTINGS,PLZ_SYS_LIBRARY,PLZ_SYS_SEARCH,PLZ_SYS_FOLDER,PLZ_SYS_FAVOURITE,PLZ_SYS_AUDIO,PLZ_SYS_MUSEUM,PLZ_SYS_GAMES,PLZ_SYS_LAYOUT,PLZ_SYS_STORAGE,PLZ_SYS_REFRESH,PLZ_SYS_THEME};
static void draw_icons(const PlzPaint*p){for(unsigned i=0;i<sizeof icons/sizeof icons[0];i++)plz_system_icon_paint(p,icons[i],(PlzRect){48+(int)(i%6)*180,50+(int)(i/6)*180,128,128},0x337ce5,0xffffff,PLZ_SYS_NORMAL);}
static void save(const char*path){FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(size_t i=0;i<W*H;i++)assert(fwrite(bytes+i*4,1,3,f)==3);assert(!fclose(f));}
int main(int argc,char**argv){
 PlzPaint rec={nr,NULL,NULL,ni};draw_icons(&rec);assert(seen==(1u<<PLZ_POLISHED_ART_COUNT)-1u&&fallback==0);
 seen=fallback=0;plz_system_icon_paint(&rec,PLZ_SYS_SETTINGS,(PlzRect){0,0,40,40},0xffdd44,0x202020,PLZ_SYS_NORMAL);assert(!seen&&fallback==1);
 seen=fallback=0;plz_system_icon_paint(&rec,PLZ_SYS_SETTINGS,(PlzRect){0,0,40,40},0x337ce5,0xffffff,PLZ_SYS_DISABLED);assert(!seen&&fallback==1);
 PlzVisualEntry builtins[]={{"Music Player","Built-in app",0x4666a7,"MUSIC",false,NULL,0,0,0},{"Time Capsule","Built-in app",0x8e6e45,"HISTORY",false,NULL,0,0,0},{"File Manager","Built-in app",0x267d77,"FILES",false,NULL,0,0,0},{"System Monitor","Built-in app",0x61549c,"MONITOR",false,NULL,0,0,0}};
 PlzMenuLayout builtin_layout;assert(plz_menu_layout(PLZ_SWITCH_2,4,0,&builtin_layout));rec.text=nt;seen=fallback=0;plz_menu_paint(&builtin_layout,NULL,builtins,4,&rec);
 const unsigned builtin_art=(1u<<3)|(1u<<5)|(1u<<6)|(1u<<8);assert((seen&builtin_art)==builtin_art);
 PlzRaster rb;assert(plz_raster_init(&rb,bytes,W*4,W,H));PlzPaint paint=plz_raster_paint(&rb);
 PlzVisualEntry e[4]={{"Music Player","Built-in app",0x4666a7,"MUSIC",false,NULL,0,0,0},{"Time Capsule","Built-in app",0x8e6e45,"HISTORY",false,NULL,0,0,0},{"Apps","Folder",0xe4b827,"F",false,NULL,0,0,1},{"Game collection","Folder",0x1dadd2,"F",false,NULL,0,0,1}};
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned dark=0;dark<2;dark++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,4,0,&l));PlzCustomColors c={0};
  assert(plz_custom_color_set(&c,PLZ_BG,dark?"#202631":"#EDF3FA"));assert(plz_custom_color_set(&c,PLZ_SURFACE,dark?"#303846":"#FFFFFF"));assert(plz_custom_color_set(&c,PLZ_TEXT,dark?"#FFFFFF":"#202B39"));
  plz_menu_paint(&l,&c,e,4,&paint);
  if(argc>1){char path[256];snprintf(path,sizeof path,"%s/%u-%u.ppm",argv[1],st,dark);save(path);}
 }
#ifdef PLZ_TEST_GPU_ART
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL));assert(eglBindAPI(EGL_OPENGL_ES_API));
 EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);
 const EGLint sf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface s=eglCreatePbufferSurface(d,cfg,sf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,cx);assert(s!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,s,s,c));PlzGpuPaint*p=plz_gpu_paint_new();assert(p);
 paint=plz_gpu_paint_callbacks(p);assert(plz_gpu_begin(p,W,H,0x202631));draw_icons(&paint);PlzGpuStats cold=plz_gpu_end(p);assert(!cold.error&&!cold.dropped&&cold.uploads==12&&cold.quads==12);
 assert(plz_gpu_begin(p,W,H,0x202631));draw_icons(&paint);PlzGpuStats warm=plz_gpu_end(p);assert(!warm.error&&!warm.dropped&&!warm.uploads&&warm.quads==12);
 printf("Actual Mesa: cold %u static texture uploads; warm %u uploads, %u draw calls; 432 KiB maximum dedicated cache\n",cold.uploads,warm.uploads,warm.draws);
 if(argc>2){glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,bytes);uint8_t row[W*4];for(unsigned y=0;y<H/2;y++){memcpy(row,bytes+y*W*4,sizeof row);memcpy(bytes+y*W*4,bytes+(H-1-y)*W*4,sizeof row);memcpy(bytes+(H-1-y)*W*4,row,sizeof row);}save(argv[2]);}
 plz_gpu_paint_free(p);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,s);eglTerminate(d);
#endif
 puts("PASS 12 immutable polished icons, high contrast and disabled fallback, six real host light/dark menus");
}
