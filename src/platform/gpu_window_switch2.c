/* SPDX-License-Identifier: ISC */
#include "gpu_window_switch2.h"
#include <switch.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdlib.h>
#include <stdio.h>
struct PlzGpuWindow {EGLDisplay display;EGLContext context;EGLSurface surface;PlzGpuPaint*paint;PlzGpuTimer*timer;char renderer[128];};
void plz_gpu_window_close(PlzGpuWindow*w){if(!w)return;plz_gpu_timer_close(w->timer);if(w->paint)plz_gpu_paint_free(w->paint);if(w->display!=EGL_NO_DISPLAY){eglMakeCurrent(w->display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(w->context!=EGL_NO_CONTEXT)eglDestroyContext(w->display,w->context);if(w->surface!=EGL_NO_SURFACE)eglDestroySurface(w->display,w->surface);eglTerminate(w->display);}free(w);}
static PlzGpuWindow* open_size(int*width,int*height){PlzGpuWindow*w=calloc(1,sizeof*w);if(!w)return NULL;w->display=EGL_NO_DISPLAY;w->context=EGL_NO_CONTEXT;w->surface=EGL_NO_SURFACE;NWindow*window=nwindowGetDefault();if(!window||R_FAILED(nwindowSetDimensions(window,(u32)*width,(u32)*height)))goto fail;w->display=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(w->display==EGL_NO_DISPLAY||!eglInitialize(w->display,NULL,NULL)||!eglBindAPI(EGL_OPENGL_ES_API))goto fail;EGLConfig config;EGLint count=0;const EGLint cfg[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};if(!eglChooseConfig(w->display,cfg,&config,1,&count)||count<1)goto fail;w->surface=eglCreateWindowSurface(w->display,config,window,NULL);if(w->surface==EGL_NO_SURFACE)goto fail;const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_NONE};w->context=eglCreateContext(w->display,config,EGL_NO_CONTEXT,attr);if(w->context==EGL_NO_CONTEXT||!eglMakeCurrent(w->display,w->surface,w->surface,w->context)||!eglSwapInterval(w->display,1))goto fail;EGLint x=0,y=0;if(!eglQuerySurface(w->display,w->surface,EGL_WIDTH,&x)||!eglQuerySurface(w->display,w->surface,EGL_HEIGHT,&y)||x<1||y<1||x>4096||y>4096)goto fail;const char*renderer=(const char*)glGetString(GL_RENDERER);if(!renderer)goto fail;snprintf(w->renderer,sizeof w->renderer,"%s",renderer);w->paint=plz_gpu_paint_new();if(!w->paint)goto fail;w->timer=plz_gpu_timer_open();*width=x;*height=y;return w;
fail:plz_gpu_window_close(w);return NULL;}
PlzGpuWindow*plz_gpu_window_open(int*width,int*height){if(!width||!height||*width<1||*height<1)return NULL;/* Do not reopen an initialized GPU after a failed context. Separate CPU fallback NRO remains available. */return open_size(width,height);}
PlzGpuPaint*plz_gpu_window_paint(PlzGpuWindow*w){return w?w->paint:NULL;}
bool plz_gpu_window_present(PlzGpuWindow*w){return w&&eglSwapBuffers(w->display,w->surface);}
const char*plz_gpu_window_renderer(const PlzGpuWindow*w){return w?w->renderer:"Unavailable";}

void plz_gpu_window_timer_begin(PlzGpuWindow*w,bool enabled){if(w)plz_gpu_timer_begin(w->timer,enabled);}
void plz_gpu_window_timer_end(PlzGpuWindow*w){if(w)plz_gpu_timer_end(w->timer);}
PlzGpuTiming plz_gpu_window_timing(const PlzGpuWindow*w){return plz_gpu_timer_read(w?w->timer:NULL);}
