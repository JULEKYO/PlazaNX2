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
#include <stdlib.h>
#include <time.h>
static NWindow win;static unsigned frames,width,height,mode_counts[PLZ_SCALE_PROFILE_COUNT],presented,actual_w,actual_h,mismatches,exact_active;
NWindow*nwindowGetDefault(void){return &win;}
Result nwindowSetDimensions(NWindow*w,u32 x,u32 y){assert(w==&win&&x>0&&y>0);width=x;height=y;return 0;}
void padConfigureInput(unsigned n,unsigned styles){(void)styles;assert(n==1);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtonsDown(PadState*p){switch(p->frame){case 2:case 3:case 4:case 5:case 6:return HidNpadButton_A;case 8:return HidNpadButton_B;case 9:return HidNpadButton_X;case 11:return HidNpadButton_Plus;default:return 0;}}
bool appletMainLoop(void){if(++frames>20)return false;return true;}
u64 armGetSystemTick(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (u64)t.tv_sec*1000000000u+(u64)t.tv_nsec;}
u64 armTicksToNs(u64 t){return t;}
EGLBoolean __real_eglChooseConfig(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*);
EGLBoolean __wrap_eglChooseConfig(EGLDisplay d,const EGLint*a,EGLConfig*c,EGLint size,EGLint*n){EGLint attrs[128];unsigned i=0;for(;a[i]!=EGL_NONE;i+=2){assert(i+2<128);attrs[i]=a[i];attrs[i+1]=a[i]==EGL_SURFACE_TYPE?EGL_PBUFFER_BIT:a[i+1];}attrs[i]=EGL_NONE;return __real_eglChooseConfig(d,attrs,c,size,n);}
EGLSurface __wrap_eglCreateWindowSurface(EGLDisplay d,EGLConfig c,EGLNativeWindowType w,const EGLint*a){(void)w;(void)a;assert(width==1920&&height==1080);const char*mode=getenv("PLZ_TEST_SURFACE");actual_w=mode?(unsigned)atoi(mode):1920;actual_h=actual_w*9/16;assert(actual_w==1280||actual_w==1920||actual_w==2560||actual_w==3840);EGLint attrs[]={EGL_WIDTH,(EGLint)actual_w,EGL_HEIGHT,(EGLint)actual_h,EGL_NONE};return eglCreatePbufferSurface(d,c,attrs);}
bool __real_plz_gpu_scale_begin_profile(PlzGpuScale*,PlzGpuScaleProfile,int,int,uint32_t,PlzGpuScaleInfo*,bool*);
bool __wrap_plz_gpu_scale_begin_profile(PlzGpuScale*s,PlzGpuScaleProfile profile,int w,int h,uint32_t clear,PlzGpuScaleInfo*out,bool*mismatch){
 bool ok=__real_plz_gpu_scale_begin_profile(s,profile,w,h,clear,out,mismatch);
 assert(ok&&out->output_w==(int)actual_w&&out->output_h==(int)actual_h);mode_counts[profile]++;
 if(profile<=PLZ_SCALE_PROFILE_TRAVEL){assert(!*mismatch&&out->requested==(PlzGpuScaleMode)profile);}
 else{unsigned expected=profile==PLZ_SCALE_PROFILE_720_1080?1920:profile==PLZ_SCALE_PROFILE_1080_1440?2560:3840;if(expected==actual_w){assert(!*mismatch&&!out->fallback&&out->active==PLZ_GPU_SCALE_EXPLICIT);assert(out->render_w==(profile==PLZ_SCALE_PROFILE_720_1080?1280:1920));exact_active++;}
 else{assert(*mismatch&&out->fallback&&out->active==PLZ_GPU_SCALE_NATIVE&&out->render_w==(int)actual_w);mismatches++;}}
 return ok;
}
EGLBoolean __real_eglSwapBuffers(EGLDisplay,EGLSurface);
EGLBoolean __wrap_eglSwapBuffers(EGLDisplay d,EGLSurface s){uint8_t pixel[4]={0};glReadPixels(40,(GLint)actual_h-30,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(glGetError()==GL_NO_ERROR&&pixel[3]==255);presented++;return __real_eglSwapBuffers(d,s);}
__attribute__((destructor)) static void proof(void){printf("Standalone actual %ux%u lab host: native=%u quality=%u travel=%u exact=%u mismatch=%u presents=%u\n",actual_w,actual_h,mode_counts[0],mode_counts[1],mode_counts[2],exact_active,mismatches,presented);assert(mode_counts[0]==4&&mode_counts[1]==1&&mode_counts[2]==1&&mode_counts[3]==1&&mode_counts[4]==1&&mode_counts[5]==2&&presented==10);assert(exact_active==(actual_w==1280?0:actual_w==3840?2:1)&&mismatches+exact_active==4);}
