/* SPDX-License-Identifier: ISC
 * Host-only EGL pbuffer stand-in for native NWindow, real GLES renderer. */
#include "gpu_window_switch2.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
extern unsigned plz_test_gpu_loads(void);
struct PlzGpuWindow{EGLDisplay d;EGLContext c;EGLSurface s;PlzGpuPaint*p;PlzGpuTimer*timer;unsigned frames,changed,nonflat;uint32_t last_hash;uint8_t *pixels;};
void plz_gpu_window_close(PlzGpuWindow*w){if(!w)return;plz_gpu_timer_close(w->timer);if(w->p)plz_gpu_paint_free(w->p);if(w->d!=EGL_NO_DISPLAY){eglMakeCurrent(w->d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(w->c!=EGL_NO_CONTEXT)eglDestroyContext(w->d,w->c);if(w->s!=EGL_NO_SURFACE)eglDestroySurface(w->d,w->s);eglTerminate(w->d);}printf("HOST_GPU_CLOSE frames=%u changed=%u nonflat=%u hash=%08" PRIx32 " loads=%u\n",w->frames,w->changed,w->nonflat,w->last_hash,plz_test_gpu_loads());free(w->pixels);free(w);}
PlzGpuWindow*plz_gpu_window_open(int*w,int*h){PlzGpuWindow*g=calloc(1,sizeof*g);if(!g)return NULL;g->d=eglGetDisplay(EGL_DEFAULT_DISPLAY);g->s=EGL_NO_SURFACE;g->c=EGL_NO_CONTEXT;if(g->d==EGL_NO_DISPLAY||!eglInitialize(g->d,NULL,NULL)||!eglBindAPI(EGL_OPENGL_ES_API))goto fail;EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};if(!eglChooseConfig(g->d,conf,&cfg,1,&n)||n<1)goto fail;*w=1280;*h=720;const EGLint surface[]={EGL_WIDTH,*w,EGL_HEIGHT,*h,EGL_NONE};g->s=eglCreatePbufferSurface(g->d,cfg,surface);const EGLint context[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};g->c=eglCreateContext(g->d,cfg,EGL_NO_CONTEXT,context);if(g->s==EGL_NO_SURFACE||g->c==EGL_NO_CONTEXT||!eglMakeCurrent(g->d,g->s,g->s,g->c))goto fail;g->p=plz_gpu_paint_new();g->pixels=malloc(1280*720*4u);if(!g->p||!g->pixels)goto fail;g->timer=plz_gpu_timer_open();return g;fail:plz_gpu_window_close(g);return NULL;}
PlzGpuPaint*plz_gpu_window_paint(PlzGpuWindow*w){return w?w->p:NULL;}
bool plz_gpu_window_present(PlzGpuWindow*w){if(!w)return false;glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,w->pixels);if(glGetError()!=GL_NO_ERROR)return false;uint32_t hash=2166136261u;unsigned different=0;uint32_t initial=0;for(unsigned y=10;y<720;y+=20)for(unsigned x=10;x<1280;x+=20){size_t i=(y*1280u+x)*4u;uint32_t rgb=(uint32_t)w->pixels[i]<<16|(uint32_t)w->pixels[i+1]<<8|w->pixels[i+2];if(x==10&&y==10)initial=rgb;else if(rgb!=initial)different++;hash=(hash^rgb)*16777619u;}if(different)w->nonflat++;if(!w->frames||hash!=w->last_hash)w->changed++;w->last_hash=hash;if(!eglSwapBuffers(w->d,w->s))return false;w->frames++;return true;}
const char*plz_gpu_window_renderer(const PlzGpuWindow*w){(void)w;return(const char*)glGetString(GL_RENDERER);}

void plz_gpu_window_timer_begin(PlzGpuWindow*w,bool enabled){if(w)plz_gpu_timer_begin(w->timer,enabled);}
void plz_gpu_window_timer_end(PlzGpuWindow*w){if(w)plz_gpu_timer_end(w->timer);}
PlzGpuTiming plz_gpu_window_timing(const PlzGpuWindow*w){return plz_gpu_timer_read(w?w->timer:NULL);}
