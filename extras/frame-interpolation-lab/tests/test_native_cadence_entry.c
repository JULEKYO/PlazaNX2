/* SPDX-License-Identifier: ISC — host ABI recording, actual GLES pbuffer. */
#include <switch.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "frame_interp_lab.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static NWindow win;static unsigned width,height,actual_w,actual_h,presented,grid_draws,source[4],generated[4],frames;
NWindow*nwindowGetDefault(void){return &win;}
Result nwindowSetDimensions(NWindow*w,u32 x,u32 y){assert(w==&win&&x==1280&&y==720);width=x;height=y;return 0;}
void padConfigureInput(unsigned n,unsigned styles){(void)styles;assert(n==1);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtonsDown(PadState*p){switch(p->frame){case 4:case 11:return HidNpadButton_A;case 18:return HidNpadButton_Y;case 22:return HidNpadButton_ZL;case 24:return HidNpadButton_B;case 27:return HidNpadButton_Plus;default:return 0;}}
bool appletMainLoop(void){return ++frames<=32;}
u64 armGetSystemTick(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (u64)t.tv_sec*1000000000u+(u64)t.tv_nsec;}
u64 armTicksToNs(u64 t){return t;}
EGLBoolean __real_eglChooseConfig(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*);
EGLBoolean __wrap_eglChooseConfig(EGLDisplay d,const EGLint*a,EGLConfig*c,EGLint size,EGLint*n){EGLint attrs[128];unsigned i=0;for(;a[i]!=EGL_NONE;i+=2){assert(i+2<128);attrs[i]=a[i];attrs[i+1]=a[i]==EGL_SURFACE_TYPE?EGL_PBUFFER_BIT:a[i+1];}attrs[i]=EGL_NONE;return __real_eglChooseConfig(d,attrs,c,size,n);}
EGLSurface __wrap_eglCreateWindowSurface(EGLDisplay d,EGLConfig c,EGLNativeWindowType w,const EGLint*a){(void)w;(void)a;assert(width==1280&&height==720);actual_w=getenv("PLZ_TEST_MISMATCH")?1920:1280;actual_h=actual_w*9/16;const EGLint size[]={EGL_WIDTH,(EGLint)actual_w,EGL_HEIGHT,(EGLint)actual_h,EGL_NONE};return eglCreatePbufferSurface(d,c,size);}
bool __real_plz_frame_cadence_step(PlzFrameLab*,PlzFrameCadence*,PlzFrameCadenceFrame*);
bool __wrap_plz_frame_cadence_step(PlzFrameLab*l,PlzFrameCadence*c,PlzFrameCadenceFrame*f){assert(actual_w==1280);bool ok=__real_plz_frame_cadence_step(l,c,f);assert(ok&&c->factor>=1&&c->factor<=3);if(f->generated){assert(c->factor>1&&f->denominator==c->factor);generated[c->factor]++;}else source[c->factor]++;return ok;}
bool __real_plz_frame_lab_present_grid(const PlzFrameLab*,int,int);
bool __wrap_plz_frame_lab_present_grid(const PlzFrameLab*l,int w,int h){grid_draws++;return __real_plz_frame_lab_present_grid(l,w,h);}
EGLBoolean __real_eglSwapBuffers(EGLDisplay,EGLSurface);
EGLBoolean __wrap_eglSwapBuffers(EGLDisplay d,EGLSurface s){uint8_t pixel[4]={0};glReadPixels(0,(GLint)actual_h-1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(glGetError()==GL_NO_ERROR&&pixel[0]==16&&pixel[1]==26&&pixel[2]==42&&pixel[3]==255);presented++;return __real_eglSwapBuffers(d,s);}
__attribute__((destructor)) static void proof(void){printf("Native cadence entry actual EGL %ux%u presents=%u | 1x sources=%u | 2x sources=%u generated=%u | 3x sources=%u generated=%u | static=%u\n",actual_w,actual_h,presented,source[1],source[2],generated[2],source[3],generated[3],grid_draws);assert(presented==26);if(actual_w==1280)assert(source[1]&&source[2]&&source[3]&&generated[2]&&generated[3]&&grid_draws==2);else assert(grid_draws==26&&!source[1]&&!source[2]&&!source[3]&&!generated[2]&&!generated[3]);}
