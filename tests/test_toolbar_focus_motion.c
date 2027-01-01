/* SPDX-License-Identifier: ISC — real software raster or Mesa focus frames. */
#define _POSIX_C_SOURCE 200809L
#include "menu_view.h"
#include "home_toolbar.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef PLZ_TEST_GPU_FOCUS
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
#define BYTES ((size_t)W*H*4)
static uint8_t sample[128*128*4];static PlzVisualEntry entries[30];
static uint8_t *pixels;
#ifdef PLZ_TEST_GPU_FOCUS
static PlzGpuPaint*gpu;static EGLDisplay display;static EGLContext context;static EGLSurface surface;
#else
static PlzRaster raster;
#endif
static uint64_t cpu(void){struct timespec t;assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static unsigned render(const PlzMenuLayout*l,bool read){
#ifdef PLZ_TEST_GPU_FOCUS
 assert(plz_gpu_begin(gpu,W,H,0x141d2a));PlzPaint paint=plz_gpu_paint_callbacks(gpu);
#else
 plz_raster_clear(&raster,0x141d2a);PlzPaint paint=plz_raster_paint(&raster);(void)read;
#endif
 plz_menu_paint_status(l,NULL,entries,30,&paint,"21:05","Fri Jan 1","Battery 78%");
#ifdef PLZ_TEST_GPU_FOCUS
 PlzGpuStats stats=plz_gpu_end(gpu);assert(!stats.error&&!stats.dropped&&!stats.glyph_deferred);
 if(read){glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);}
 return stats.draws;
#else
 return 0;
#endif
}
static const uint8_t*at(const uint8_t*p,int x,int y){
#ifdef PLZ_TEST_GPU_FOCUS
 y=H-1-y;
#endif
 return p+((size_t)y*W+x)*4;
}
static void save(const char*dir,unsigned st,const char*phase){
 if(!dir)return;
 char path[512];assert(snprintf(path,sizeof path,"%s/style-%u-%s.ppm",dir,st,phase)>0);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++)assert(fwrite(at(pixels,x,y),1,3,f)==3);assert(!fclose(f));
}
static void timing(const PlzMenuLayout*l){
 PlzMenuLayout test=*l;const unsigned runs=120;uint64_t steady=0,motion=0;unsigned steady_draws=0,motion_draws=0;
 for(unsigned i=0;i<runs;i++){
  /* Alternate order each run; no readback in CPU timed path. */
  for(unsigned j=0;j<2;j++){bool animated=(i+j)%2==0;test.toolbar_focus_permille=animated?(i*17)%1000:1000;uint64_t a=cpu();unsigned count=render(&test,false);uint64_t b=cpu();if(animated){motion+=b-a;motion_draws+=count;}else{steady+=b-a;steady_draws+=count;}
#ifdef PLZ_TEST_GPU_FOCUS
   glFinish();
#endif
  }
 }
 assert(steady_draws==motion_draws);
 printf("style %u custom %d caller CPU steady %.3f ms animated %.3f ms draws/frame %.1f\n",l->style,l->custom,(double)steady/(runs*1e6),(double)motion/(runs*1e6),(double)steady_draws/runs);
}
int main(int argc,char**argv){
 (void)argc;const char*dir=argc>1?argv[1]:NULL;
 pixels=malloc(BYTES);uint8_t*start=malloc(BYTES),*mid=malloc(BYTES);assert(pixels&&start&&mid);
#ifdef PLZ_TEST_GPU_FOCUS
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(display!=EGL_NO_DISPLAY&&eglInitialize(display,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(display,attr,&cfg,1,&n)&&n);
 const EGLint sa[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};surface=eglCreatePbufferSurface(display,cfg,sa);context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ca);assert(surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context));gpu=plz_gpu_paint_new();assert(gpu);
#else
 assert(plz_raster_init(&raster,pixels,W*4,W,H));
#endif
 for(unsigned i=0;i<sizeof sample;i++)sample[i]=i%4==3?255:(uint8_t)(i*13+i/411);
#ifdef PLZ_TEST_GPU_FOCUS
 assert(plz_gpu_image_register(gpu,sample,128,128,1));
#endif
 for(unsigned i=0;i<30;i++)entries[i]=(PlzVisualEntry){i%3?"Application name":"長い名前のフォルダ","Synthetic fixture",0x497db0,"F",false,sample,128,128,0};
 PlzHomeToolbar tb;plz_home_toolbar_defaults(&tb);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned custom=0;custom<2;custom++)for(unsigned high=0;high<2;high++){
  PlzMenuLayout l;PlzLayoutSpec spec;plz_layout_defaults(&spec);spec.enabled=custom!=0;assert(plz_menu_layout_config((PlzStyle)st,30,4,&spec,&l));if(high)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  PlzToolbarPresentation t;plz_home_toolbar_present(&tb,(PlzStyle)st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.dock_focus=true;l.dock_selected=0;l.category="Home";
  PlzRect hit=t.slot[0].rect;PlzToolbarFocusMotion m={0};size_t selected=l.selected;PlzRect first=l.tiles[0];
  plz_menu_toolbar_focus_step(&m,&l,1000,140,false);assert(l.toolbar_focus_permille==0);render(&l,true);memcpy(start,pixels,BYTES);if(!custom&&!high)save(dir,st,"start");
  plz_menu_toolbar_focus_step(&m,&l,1070,140,false);assert(l.toolbar_focus_permille==500);render(&l,true);memcpy(mid,pixels,BYTES);if(!custom&&!high)save(dir,st,"mid");
  plz_menu_toolbar_focus_step(&m,&l,1140,140,false);assert(l.toolbar_focus_permille==1000);render(&l,true);if(!custom&&!high)save(dir,st,"settled");
  assert(memcmp(start,pixels,BYTES)&&memcmp(mid,pixels,BYTES));
  unsigned changes=0,accent=0;uint32_t c=plz_theme_color((PlzStyle)st,NULL,PLZ_ACCENT);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){const uint8_t*a=at(start,x,y),*b=at(pixels,x,y);if(memcmp(a,b,4)){assert(x>=hit.x&&x<hit.x+hit.w&&y>=hit.y&&y<hit.y+hit.h);changes++;}if(x>=hit.x&&x<hit.x+hit.w&&y>=hit.y&&y<hit.y+hit.h&&a[0]==(uint8_t)(c>>16)&&a[1]==(uint8_t)(c>>8)&&a[2]==(uint8_t)c)accent++;}
  assert(changes>8&&accent>8);memcpy(mid,pixels,BYTES);assert(l.selected==selected&&!memcmp(&first,&l.tiles[0],sizeof first));assert(plz_home_toolbar_hit_layout(&tb,&l,hit.x+hit.w/2,hit.y+hit.h/2)==0);
  /* Focus changes immediately; accessibility and a clock reversal settle
     permanently without replaying on the same focus or on layout rebuild. */
  l.dock_selected=1;plz_menu_toolbar_focus_step(&m,&l,1150,140,false);assert(l.toolbar_focus_permille==0);
  plz_menu_toolbar_focus_step(&m,&l,1151,140,true);assert(l.toolbar_focus_permille==1000);
  plz_menu_toolbar_focus_step(&m,&l,1152,140,false);assert(l.toolbar_focus_permille==1000);
  l.dock_focus=false;plz_menu_toolbar_focus_step(&m,&l,1153,140,false);assert(!m.active&&l.toolbar_focus_permille==1000);
  l.dock_focus=true;l.dock_selected=0;plz_menu_toolbar_focus_step(&m,&l,1154,140,false);assert(l.toolbar_focus_permille==0);
  plz_menu_toolbar_focus_step(&m,&l,1100,140,false);assert(l.toolbar_focus_permille==1000);
  plz_menu_toolbar_focus_step(&m,&l,1101,140,false);assert(l.toolbar_focus_permille==1000);
  plz_menu_toolbar_focus_step(&m,NULL,0,0,true);assert(!m.active);
  plz_menu_toolbar_focus_step(&m,&l,0,0,true);assert(l.toolbar_focus_permille==1000);
  plz_menu_toolbar_focus_step(&m,&l,1,140,false);assert(l.toolbar_focus_permille==1000);render(&l,true);assert(!memcmp(mid,pixels,BYTES));
  if(!custom&&!high)timing(&l);
 }
#ifdef PLZ_TEST_GPU_FOCUS
 plz_gpu_paint_free(gpu);eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
#endif
 free(pixels);free(start);free(mid);puts("PASS 24 real layouts (normal/large text), focus-only pixels bounded to exact active slot, all six styles and custom, settled/reduced/time reversal, unchanged hitboxes and draw counts");
}
