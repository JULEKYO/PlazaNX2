/* SPDX-License-Identifier: ISC — isolated own-UI native background fast-path experiment. */
#define _POSIX_C_SOURCE 200809L
#include "gpu_paint.h"
#include "home_toolbar.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define W 1920
#define H 1080
static PlzVisualEntry entries[15];
static PlzHomeToolbar toolbar;
static uint8_t icon[16]={230,80,40,255,40,170,230,255,120,190,70,255,230,210,90,255};
static uint8_t wallpaper[16]={5,80,40,90,40,170,230,190,120,190,70,230,230,210,90,150};
static const char*names[]={"File Manager","Audio Studio","Workshop","Clock","Retro Library","System Tools","Puzzle Lab","Photo Gallery","Network Tools","Calculator","Diagnostics","Controller Test","Sandbox","Offline Notes","Theme Preview"};
static PlzGpuStats frame(PlzGpuPaint*p,PlzStyle st,bool fast,int w,int h,unsigned tick,bool bg,const PlzCustomColors*colors,bool custom_layout){
 assert(fast?plz_gpu_begin_menu(p,w,h,0x14202c):plz_gpu_begin(p,w,h,0x14202c));
 PlzPaint paint=plz_gpu_paint_callbacks(p);
 PlzMenuLayout layout;PlzLayoutSpec custom={0};if(custom_layout){plz_layout_defaults(&custom);custom.enabled=true;custom.cols=4;custom.rows=2;assert(plz_menu_layout_config(st,15,tick%15,&custom,&layout));plz_menu_apply_accessibility(&layout,125,110,110,120,true,true);}else assert(plz_menu_layout(st,15,tick%15,&layout));
 PlzToolbarPresentation dock;plz_home_toolbar_present(&toolbar,st,NULL,&dock);layout.toolbar=&dock;
 plz_menu_background_phase(&layout,tick*21u,true);
 if(bg){layout.background_rgba=wallpaper;layout.background_w=2;layout.background_h=2;}
 plz_menu_paint_status(&layout,colors,entries,15,&paint,"21:05","Fri Jan 1","Battery 78%");plz_gpu_overlay_rect(p,(PlzRect){42,86,170,28},0x152333,128);
 PlzGpuStats stats=plz_gpu_end(p);assert(!stats.error&&!stats.dropped);assert(stats.fused_clears==(unsigned)(fast&&(int64_t)w*720==(int64_t)h*1280));return stats;
}
static uint8_t* pixels(int w,int h){uint8_t*b=malloc((size_t)w*h*4);assert(b);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,b);assert(glGetError()==GL_NO_ERROR);return b;}
static double ms(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec*1000.+t.tv_nsec/1000000.;}
static int cmp(const void*a,const void*b){double x=*(const double*)a,y=*(const double*)b;return (x>y)-(x<y);}
static void compare(PlzGpuPaint*p, int w,int h){for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)for(unsigned bg=0;bg<3;bg++){
 PlzCustomColors c={{0x382944,0,0,0,0},1u<<PLZ_BG};const PlzCustomColors*colors=bg?&c:NULL;
 PlzGpuStats a=frame(p,(PlzStyle)style,false,w,h,42,bg!=0,colors,bg==2);uint8_t*baseline=pixels(w,h);
 PlzGpuStats b=frame(p,(PlzStyle)style,true,w,h,42,bg!=0,colors,bg==2);uint8_t*opt=pixels(w,h);
 bool match=!memcmp(baseline,opt,(size_t)w*h*4);unsigned delta=0;for(size_t i=0;i<(size_t)w*h*4;i++)if(baseline[i]!=opt[i])delta++;
 printf("pixels style=%u %dx%d wallpaper=%u diff_channels=%u quads=%u->%u draws=%u->%u\n",style,w,h,bg,delta,a.quads,b.quads,a.draws,b.draws);fflush(stdout);assert(match);if((int64_t)w*720==(int64_t)h*1280)assert(b.quads+1==a.quads);else assert(b.quads==a.quads);free(baseline);free(opt);
 }}
int main(int argc,char**argv){assert(argc==1||(argc==2&&!strcmp(argv[1],"--verify-only")));
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);const EGLint surf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface e=eglCreatePbufferSurface(d,cfg,surf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);assert(e!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,e,e,c));printf("Host GLES renderer: %s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));PlzGpuPaint*p=plz_gpu_paint_new();assert(p);plz_home_toolbar_defaults(&toolbar);assert(plz_gpu_image_register(p,icon,2,2,1));assert(plz_gpu_image_register(p,wallpaper,2,2,1));for(unsigned i=0;i<15;i++)entries[i]=(PlzVisualEntry){names[i],"Synthetic local sample",0x7393b0,"GPU",false,icon,2,2,0};
 const int sizes[][2]={{1920,1080},{1280,720},{1280,960},{1920,900}};for(unsigned i=0;i<4;i++){const EGLint size[]={EGL_WIDTH,sizes[i][0],EGL_HEIGHT,sizes[i][1],EGL_NONE};EGLSurface next=eglCreatePbufferSurface(d,cfg,size);assert(next!=EGL_NO_SURFACE&&eglMakeCurrent(d,next,next,c));assert(eglDestroySurface(d,e));e=next;compare(p,sizes[i][0],sizes[i][1]);}
 {const EGLint size[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE};EGLSurface next=eglCreatePbufferSurface(d,cfg,size);assert(next!=EGL_NO_SURFACE&&eglMakeCurrent(d,next,next,c));assert(eglDestroySurface(d,e));e=next;}
 /* Explicit fallback tests: first text/image/partial/rounded/translucent
    overlay and no drawing. Compare full RGBA output with baseline. */
 for(unsigned kind=0;kind<6;kind++){
  uint8_t*base=NULL;
  for(unsigned fast=0;fast<2;fast++){
   assert(fast?plz_gpu_begin_menu(p,W,H,0x14202c):plz_gpu_begin(p,W,H,0x14202c));PlzPaint q=plz_gpu_paint_callbacks(p);
   if(kind==0)q.text(q.ctx,(PlzRect){20,20,250,42},24,0xffffff,PLZ_TEXT_LEFT,"Unexpected first text");
   if(kind==1)q.image(q.ctx,(PlzRect){20,20,250,100},0,wallpaper,2,2);
   if(kind==2)q.rect(q.ctx,(PlzRect){20,20,250,42},0,0x223344);
   if(kind==3)q.rect(q.ctx,(PlzRect){0,0,1280,720},12,0x223344);
   if(kind==4)plz_gpu_overlay_rect(p,(PlzRect){0,0,1280,720},0xff0000,128);
   if(kind<5){q.rect(q.ctx,(PlzRect){200,200,120,120},0,0x15df70);q.rect(q.ctx,(PlzRect){0,0,1280,720},0,0x334455);plz_gpu_overlay_rect(p,(PlzRect){200,200,120,120},0x15df70,128);}
   PlzGpuStats stats=plz_gpu_end(p);assert(!stats.error&&!stats.fused_clears);uint8_t*now=pixels(W,H);
   if(!fast)base=now;else{assert(!memcmp(base,now,(size_t)W*H*4));free(base);free(now);}
  }
 }
 puts("PASS six unexpected-first/empty fallbacks");
 if(argc==1)for(unsigned style=0;style<PLZ_STYLE_COUNT;style++){
  double rounds[2][5];
  for(unsigned r=0;r<5;r++)for(unsigned order=0;order<2;order++){
   unsigned fast=(r+order)%2;for(unsigned i=0;i<3;i++)frame(p,(PlzStyle)style,fast,W,H,i,false,NULL,false);glFinish();double start=ms();for(unsigned i=0;i<24;i++)frame(p,(PlzStyle)style,fast,W,H,i,false,NULL,false);glFinish();rounds[fast][r]=(ms()-start)/24.;
  }
  qsort(rounds[0],5,sizeof(double),cmp);qsort(rounds[1],5,sizeof(double),cmp);
  printf("timing style=%u baseline median %.3f ms [%.3f,%.3f] fast median %.3f ms [%.3f,%.3f] delta %.1f%%\n",style,rounds[0][2],rounds[0][0],rounds[0][4],rounds[1][2],rounds[1][0],rounds[1][4],100*(rounds[1][2]/rounds[0][2]-1));fflush(stdout);
 }
 plz_gpu_paint_free(p);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,e);eglTerminate(d);puts("PASS production own UI clear fusion: exact pixels, fallback bars, no resampling");
}
