/* SPDX-License-Identifier: ISC — host recording adapter control/lifecycle, real painters. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "lab_benchmark.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef PLZ_LAB_RECORD_GPU
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
static NWindow win;static unsigned frames,scene_calls,result_calls,cancelled,unavailable,swaps,width,height,begins,ends,fixture_calls;
static bool fail_fixture(void){return getenv("PLZ_LAB_RECORD_FAIL")!=NULL;}
NWindow*nwindowGetDefault(void){return &win;}
Result nwindowSetDimensions(NWindow*w,u32 x,u32 y){assert(w==&win&&x>0&&y>0);width=x;height=y;return 0;}
void padConfigureInput(unsigned n,unsigned styles){assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtonsDown(PadState*p){switch(p->frame){case 2:case 8:return HidNpadButton_A;case 5:case 6:return HidNpadButton_B;case 10:return HidNpadButton_Plus;default:return 0;}}
bool appletMainLoop(void){return ++frames<=20;}
u64 armGetSystemTick(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (u64)t.tv_sec*1000000000u+(u64)t.tv_nsec;}
u64 armTicksToNs(u64 t){return t;}
bool __real_plz_lab_scene_paint(const PlzLabFixture*,const PlzLabBenchmark*,const PlzPaint*,const char*,int,int);
bool __wrap_plz_lab_scene_paint(const PlzLabFixture*f,const PlzLabBenchmark*b,const PlzPaint*p,const char*name,int w,int h){static const unsigned expected[]={0,1,2,0,1};bool fail=fail_fixture();assert(scene_calls<(fail?2u:5u)&&b->phase==PLZ_LAB_WARMUP&&b->style==0&&b->frame==(fail?scene_calls:expected[scene_calls]));scene_calls++;return __real_plz_lab_scene_paint(f,b,p,name,w,h);}
void __real_plz_lab_result_paint(const PlzLabBenchmark*,const PlzPaint*,const char*,int,int);
void __wrap_plz_lab_result_paint(const PlzLabBenchmark*b,const PlzPaint*p,const char*name,int w,int h){result_calls++;if(b->phase==PLZ_LAB_UNAVAILABLE)unavailable++;if(b->phase==PLZ_LAB_CANCELLED){cancelled++;assert(!b->result[6].count);}__real_plz_lab_result_paint(b,p,name,w,h);}
#ifdef PLZ_LAB_RECORD_GPU
PlzLabFixture*__real_plz_lab_fixture_new(void);
PlzLabFixture*__wrap_plz_lab_fixture_new(void){fixture_calls++;assert(frames==2||frames==8);if(fail_fixture()&&fixture_calls==1)return NULL;return __real_plz_lab_fixture_new();}
EGLBoolean __real_eglChooseConfig(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*);
EGLBoolean __wrap_eglChooseConfig(EGLDisplay d,const EGLint*a,EGLConfig*c,EGLint size,EGLint*n){EGLint attrs[128];unsigned i=0;for(;a[i]!=EGL_NONE;i+=2){assert(i+2<128);attrs[i]=a[i];attrs[i+1]=a[i]==EGL_SURFACE_TYPE?EGL_PBUFFER_BIT:a[i+1];}attrs[i]=EGL_NONE;return __real_eglChooseConfig(d,attrs,c,size,n);}
EGLSurface __wrap_eglCreateWindowSurface(EGLDisplay d,EGLConfig c,EGLNativeWindowType w,const EGLint*a){(void)w;(void)a;assert(width==1920&&height==1080);EGLint attrs[]={EGL_WIDTH,1280,EGL_HEIGHT,720,EGL_NONE};return eglCreatePbufferSurface(d,c,attrs);}
EGLBoolean __real_eglSwapBuffers(EGLDisplay,EGLSurface);
EGLBoolean __wrap_eglSwapBuffers(EGLDisplay d,EGLSurface s){uint8_t pixel[4]={0};glReadPixels(20,700,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(glGetError()==GL_NO_ERROR&&pixel[3]==255);swaps++;return __real_eglSwapBuffers(d,s);}
#else
Result framebufferCreate(Framebuffer*f,NWindow*w,u32 x,u32 y,u32 format,u32 n){assert(w==&win&&x==1920&&y==1080&&format==PIXEL_FORMAT_RGBA_8888&&n==2);width=x;height=y;f->width=x;f->height=y;f->stride=x*4+32;f->ready=true;return 0;}
Result framebufferMakeLinear(Framebuffer*f){assert(f->ready);f->pixels=malloc((size_t)f->stride*f->height);assert(f->pixels);f->linear=true;return 0;}
void*framebufferBegin(Framebuffer*f,u32*s){assert(f->ready&&f->linear&&!f->in_frame);f->in_frame=true;*s=f->stride;begins++;return f->pixels;}
void framebufferEnd(Framebuffer*f){assert(f->in_frame);f->in_frame=false;ends++;uint8_t*p=f->pixels;assert(p[3]==255);}
void framebufferClose(Framebuffer*f){assert(f->ready&&!f->in_frame&&begins==ends);free(f->pixels);f->ready=false;}
#endif
__attribute__((destructor)) static void proof(void){if(fail_fixture()){assert(scene_calls==2&&!cancelled&&unavailable==3&&swaps==9&&fixture_calls==2);}else{assert(scene_calls==5&&cancelled==1&&!unavailable);if(swaps)assert(swaps==9&&result_calls==1&&fixture_calls==1);else assert(begins==9&&ends==9&&result_calls==4);}printf("Native host control recording: scenes=%u cancel=%u result=%u presents=%u\n",scene_calls,cancelled,result_calls,swaps?swaps:ends);}
