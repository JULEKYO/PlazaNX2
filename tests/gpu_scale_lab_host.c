/* SPDX-License-Identifier: ISC — host-only native entry recording + GLES pbuffer.
 * Link wrappers convert the window request into a host EGL pbuffer; no device
 * behavior or timing is emulated as real hardware. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "gpu_scale.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static NWindow win;static unsigned frames,width,height,mode_counts[PLZ_GPU_SCALE_COUNT],presented;
NWindow*nwindowGetDefault(void){return &win;}
Result nwindowSetDimensions(NWindow*w,u32 x,u32 y){assert(w==&win&&x>0&&y>0);width=x;height=y;return 0;}
void padConfigureInput(unsigned n,unsigned styles){(void)styles;assert(n==1);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtonsDown(PadState*p){switch(p->frame){case 2:case 5:return HidNpadButton_A;case 8:return HidNpadButton_B;case 9:return HidNpadButton_X;case 11:return HidNpadButton_Plus;default:return 0;}}
bool appletMainLoop(void){if(++frames>20)return false;return true;}
u64 armGetSystemTick(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (u64)t.tv_sec*1000000000u+(u64)t.tv_nsec;}
u64 armTicksToNs(u64 t){return t;}
EGLBoolean __real_eglChooseConfig(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*);
EGLBoolean __wrap_eglChooseConfig(EGLDisplay d,const EGLint*a,EGLConfig*c,EGLint size,EGLint*n){EGLint attrs[128];unsigned i=0;for(;a[i]!=EGL_NONE;i+=2){assert(i+2<128);attrs[i]=a[i];attrs[i+1]=a[i]==EGL_SURFACE_TYPE?EGL_PBUFFER_BIT:a[i+1];}attrs[i]=EGL_NONE;return __real_eglChooseConfig(d,attrs,c,size,n);}
EGLSurface __wrap_eglCreateWindowSurface(EGLDisplay d,EGLConfig c,EGLNativeWindowType w,const EGLint*a){(void)w;(void)a;assert(width==1920&&height==1080);EGLint attrs[]={EGL_WIDTH,(EGLint)width,EGL_HEIGHT,(EGLint)height,EGL_NONE};return eglCreatePbufferSurface(d,c,attrs);}
bool __real_plz_gpu_scale_begin(PlzGpuScale*,PlzGpuScaleMode,int,int,uint32_t,PlzGpuScaleInfo*);
bool __wrap_plz_gpu_scale_begin(PlzGpuScale*s,PlzGpuScaleMode mode,int w,int h,uint32_t clear,PlzGpuScaleInfo*out){bool ok=__real_plz_gpu_scale_begin(s,mode,w,h,clear,out);assert(ok&&out->active==mode&&out->output_w==1920&&out->output_h==1080);mode_counts[mode]++;return ok;}
EGLBoolean __real_eglSwapBuffers(EGLDisplay,EGLSurface);
EGLBoolean __wrap_eglSwapBuffers(EGLDisplay d,EGLSurface s){uint8_t pixel[4]={0};glReadPixels(40,1050,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(glGetError()==GL_NO_ERROR&&pixel[3]==255);presented++;return __real_eglSwapBuffers(d,s);}
__attribute__((destructor)) static void proof(void){printf("Standalone lab host: native=%u quality=%u travel=%u present=%u\n",mode_counts[0],mode_counts[1],mode_counts[2],presented);assert(mode_counts[0]==4&&mode_counts[1]==3&&mode_counts[2]==3&&presented==10);}
