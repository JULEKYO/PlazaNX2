/* SPDX-License-Identifier: ISC
 * Standalone GPU laboratory. No SD writes, no library, no game launch. */
#include <switch.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdio.h>
#include <stdint.h>
#include "gpu_paint.h"
int main(void){
 int rc=1;EGLDisplay d=EGL_NO_DISPLAY;EGLContext c=EGL_NO_CONTEXT;EGLSurface surface=EGL_NO_SURFACE;PlzGpuPaint*p=NULL;
 NWindow*window=nwindowGetDefault();if(!window)return 1;
 /* Match the production preference; only use the actual EGL surface size. */
 if(R_FAILED(nwindowSetDimensions(window,1920,1080))&&R_FAILED(nwindowSetDimensions(window,1280,720)))return 2;
 d=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(d==EGL_NO_DISPLAY||!eglInitialize(d,NULL,NULL)||!eglBindAPI(EGL_OPENGL_ES_API))goto done;
 EGLConfig config;EGLint count=0;const EGLint cfg[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 if(!eglChooseConfig(d,cfg,&config,1,&count)||count<1)goto done;
 surface=eglCreateWindowSurface(d,config,window,NULL);if(surface==EGL_NO_SURFACE)goto done;
 const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_NONE};c=eglCreateContext(d,config,EGL_NO_CONTEXT,attr);if(c==EGL_NO_CONTEXT||!eglMakeCurrent(d,surface,surface,c))goto done;
 if(!eglSwapInterval(d,1))goto done;
 EGLint w=0,h=0;if(!eglQuerySurface(d,surface,EGL_WIDTH,&w)||!eglQuerySurface(d,surface,EGL_HEIGHT,&h)||w<1||h<1||w>4096||h>4096)goto done;
 const char*renderer=(const char*)glGetString(GL_RENDERER);if(!renderer)goto done;
 p=plz_gpu_paint_new();if(!p)goto done;
 static uint8_t fixture[64*64*4];for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){size_t n=(y*64+x)*4;fixture[n]=(uint8_t)(x*4);fixture[n+1]=(uint8_t)(y*4);fixture[n+2]=180;fixture[n+3]=255;}
 if(!plz_gpu_image_register(p,fixture,64,64,1))goto done;
 PlzVisualEntry entries[24];for(unsigned i=0;i<24;i++)entries[i]=(PlzVisualEntry){i%3==0?"日本語 Plaza Łódź":"GPU sample","Synthetic texture",0x6985a2,"GPU",i==0,fixture,64,64,0};
 PlzPaint paint=plz_gpu_paint_callbacks(p);PlzStyle style=PLZ_SWITCH_2;size_t selected=0;PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 uint64_t last=armGetSystemTick(),period=last;unsigned frames=0;uint64_t total=0,worst=0;char stats[160]="Measuring actual frame intervals...";rc=0;
 while(appletMainLoop()){
  padUpdate(&pad);u64 keys=padGetButtonsDown(&pad);if(keys&HidNpadButton_Plus)break;
  if(keys&HidNpadButton_ZR)style=(PlzStyle)((style+1)%PLZ_STYLE_COUNT);
  if(keys&HidNpadButton_ZL)style=(PlzStyle)((style+PLZ_STYLE_COUNT-1)%PLZ_STYLE_COUNT);
  int x=!!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft),y=!!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp),page=!!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L);
  selected=plz_menu_move(style,24,selected,x,y,page);PlzMenuLayout layout;if(!plz_menu_layout(style,24,selected,&layout)||!plz_gpu_begin(p,w,h,0x101010)){rc=3;break;}
  plz_menu_paint(&layout,NULL,entries,24,&paint);paint.rect(paint.ctx,(PlzRect){16,4,1248,82},5,0x172431);
  char name[256];snprintf(name,sizeof name,"GPU LAB | %s | %dx%d | ZL/ZR styles | + Exit",renderer,w,h);
  paint.text(paint.ctx,(PlzRect){24,8,1232,32},18,0xffffff,PLZ_TEXT_LEFT,name);
  paint.text(paint.ctx,(PlzRect){24,42,1232,32},18,0xffffff,PLZ_TEXT_LEFT,stats);
  PlzGpuStats gs=plz_gpu_end(p);if(gs.error||gs.dropped||!eglSwapBuffers(d,surface)){rc=4;break;}
  uint64_t now=armGetSystemTick(),ns=armTicksToNs(now-last);last=now;total+=ns;frames++;if(ns>worst)worst=ns;
  if(armTicksToNs(now-period)>=1000000000u&&frames&&total){snprintf(stats,sizeof stats,"%.1f FPS mean %.2f ms worst %.2f ms | quads %u draws %u uploads %u JP %u/%u",(double)frames*1e9/total,(double)total/frames/1e6,(double)worst/1e6,gs.quads,gs.draws,gs.uploads,gs.glyph_uploads,gs.glyph_deferred);period=now;frames=0;total=worst=0;}
 }
done:
 if(p)plz_gpu_paint_free(p);
 if(d!=EGL_NO_DISPLAY){eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(c!=EGL_NO_CONTEXT)eglDestroyContext(d,c);if(surface!=EGL_NO_SURFACE)eglDestroySurface(d,surface);eglTerminate(d);}
 return rc;
}
