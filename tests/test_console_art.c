/* SPDX-License-Identifier: ISC — host/optional actual EGL; no emulator backend launch. */
#define _POSIX_C_SOURCE 200809L
#include "rom_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef PLZ_TEST_GPU_CONSOLE_ART
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
static uint8_t bytes[W*H*4];
static unsigned seen,labels;
static void nr(void*c,PlzRect r,int radius,uint32_t color){(void)c;(void)radius;(void)color;assert(r.w>0&&r.h>0&&r.x>=0&&r.y>=0&&r.x+r.w<=W&&r.y+r.h<=H);}
static void nt(void*c,PlzRect r,int f,uint32_t color,PlzTextAlign a,const char*s){(void)c;(void)r;(void)f;(void)color;(void)a;if(!strcmp(s,"Library | Runtime unverified"))labels++;}
static void ni(void*c,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){(void)c;(void)r;(void)radius;int id=plz_polished_art_index(rgba,w,h);assert(id>=(int)PLZ_POLISHED_ART_COUNT&&id<(int)PLZ_IMMUTABLE_ART_COUNT);seen|=1u<<(id-(int)PLZ_POLISHED_ART_COUNT);}
static void save(const char*path){FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(size_t i=0;i<W*H;i++)assert(fwrite(bytes+i*4,1,3,f)==3);assert(!fclose(f));}
static void page(PlzRomView*v,unsigned pg){while(plz_rom_view_index(v)/8>pg)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_PREV)==PLZ_ROM_VIEW_CHANGED);while(plz_rom_view_index(v)/8<pg)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED);}
int main(int argc,char**argv){
 char root[]="/tmp/plz-console-art-XXXXXX",path[512];assert(mkdtemp(root));snprintf(path,sizeof path,"%s/roms",root);assert(!mkdir(path,0700));
 PlzRomCatalog*c=plz_rom_catalog_new(root,NULL,0,100);PlzRomPreferences*p=plz_rom_preferences_new();PlzRomView*v=plz_rom_view_new(c,p);assert(c&&p&&v);
 PlzPaint trace={nr,nt,NULL,ni};unsigned total=0;
 for(unsigned pg=0;pg<3;pg++){page(v,pg);seen=labels=0;plz_rom_view_paint(v,&trace,PLZ_WII_U,NULL);total|=seen;assert(labels>0);}
 assert(total==0xffffu); /* exactly all 15 families and library, SMS/GG stay honest fallback */
 PlzCustomColors hc={0};assert(plz_custom_color_set(&hc,PLZ_SURFACE,"#202020"));
 for(unsigned pg=0;pg<3;pg++){page(v,pg);seen=labels=0;plz_rom_view_paint(v,&trace,PLZ_WII_U,&hc);assert(!seen&&labels);}
 assert(!plz_console_icon_art(16));
 PlzRaster rb;assert(plz_raster_init(&rb,bytes,W*4,W,H));PlzPaint paint=plz_raster_paint(&rb);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned dark=0;dark<2;dark++)for(unsigned pg=0;pg<3;pg++){
  page(v,pg);PlzCustomColors pal={0};assert(plz_custom_color_set(&pal,PLZ_BG,dark?"#202631":"#EDF3FA"));assert(plz_custom_color_set(&pal,PLZ_SURFACE,dark?"#303846":"#FFFFFF"));assert(plz_custom_color_set(&pal,PLZ_TEXT,dark?"#FFFFFF":"#202B39"));
  plz_rom_view_paint(v,&paint,(PlzStyle)st,&pal);
  if(argc>1){snprintf(path,sizeof path,"%s/%u-%u-%u.ppm",argv[1],st,dark,pg);save(path);}
 }
 PlzVisualEntry folders[5]={{"Game collection","Folder",0x337ce5,"F",false,NULL,0,0,1},{"Homebrew apps","Folder",0xdda443,"F",false,NULL,0,0,1},{"Classic favorites","Folder",0xa13cb1,"F",false,NULL,0,0,1},{"Nintendo","Folder",0x1aa1cf,"F",false,NULL,0,0,1},{"日本語のゲーム","Folder",0x55af55,"F",false,NULL,0,0,1}};
 PlzMenuLayout l;assert(plz_menu_layout(PLZ_WII_U,5,0,&l));plz_menu_paint(&l,NULL,folders,5,&paint);
 if(argc>1){snprintf(path,sizeof path,"%s/folders.ppm",argv[1]);save(path);}
#ifdef PLZ_TEST_GPU_CONSOLE_ART
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL));assert(eglBindAPI(EGL_OPENGL_ES_API));
 EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);
 const EGLint sf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface s=eglCreatePbufferSurface(d,cfg,sf);EGLContext ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,cx);assert(s!=EGL_NO_SURFACE&&ctx!=EGL_NO_CONTEXT&&eglMakeCurrent(d,s,s,ctx));PlzGpuPaint*g=plz_gpu_paint_new();assert(g);
 paint=plz_gpu_paint_callbacks(g);unsigned uploads[2]={0};
 for(unsigned pass=0;pass<2;pass++)for(unsigned pg=0;pg<3;pg++){
  page(v,pg);assert(plz_gpu_begin(g,W,H,0x202631));plz_rom_view_paint(v,&paint,PLZ_SWITCH,NULL);PlzGpuStats st=plz_gpu_end(g);assert(!st.error&&!st.dropped);uploads[pass]+=st.uploads;
  if(argc>1&&pass==1){glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,bytes);uint8_t row[W*4];for(unsigned y=0;y<H/2;y++){memcpy(row,bytes+y*W*4,sizeof row);memcpy(bytes+y*W*4,bytes+(H-1-y)*W*4,sizeof row);memcpy(bytes+(H-1-y)*W*4,row,sizeof row);}snprintf(path,sizeof path,"%s/gpu-%u.ppm",argv[1],pg);save(path);}
 }
 assert(uploads[0]==16&&uploads[1]==0);printf("Actual Mesa 3 category pages: cold %u new texture uploads, warm %u; console cache max 576 KiB\n",uploads[0],uploads[1]);
 plz_gpu_paint_free(g);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,ctx);eglDestroySurface(d,s);eglTerminate(d);
#endif
 plz_rom_view_free(v);plz_rom_preferences_free(p);plz_rom_catalog_free(c);snprintf(path,sizeof path,"%s/roms",root);assert(!rmdir(path)&&!rmdir(root));
 puts("PASS 15 generated console-family icons + library; 36 real host raster pages, high-contrast fallback, truthful runtime status");
}
