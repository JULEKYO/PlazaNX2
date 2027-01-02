/* SPDX-License-Identifier: ISC — host real GLES3 FBO proof, no device capture. */
#define _POSIX_C_SOURCE 200809L
#include "frame_interp_lab.h"
#include <EGL/egl.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define W 1280
#define H 720
#define PIXELS ((size_t)W*H)
static uint8_t*read_target(const PlzFrameTarget*t,bool mask){uint8_t*b=malloc(PIXELS*4);assert(b);glBindFramebuffer(GL_READ_FRAMEBUFFER,t->fbo);glReadBuffer(mask?GL_COLOR_ATTACHMENT1:GL_COLOR_ATTACHMENT0);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,b);assert(glGetError()==GL_NO_ERROR);return b;}
typedef struct {double mae,moving_mae;size_t changed,moving,flags,wrong_unflagged;} Metrics;
static Metrics metrics(const uint8_t*reference,const uint8_t*out,const uint8_t*a,const uint8_t*b,const uint8_t*flag){uint64_t total=0,moving=0;Metrics m={0};for(size_t i=0;i<PIXELS;i++){size_t q=i*4;unsigned delta=0;assert(reference[q+3]==255&&out[q+3]==255);for(unsigned c=0;c<3;c++)delta+=(unsigned)abs((int)reference[q+c]-(int)out[q+c]);bool moving_pixel=memcmp(a+q,b+q,3)!=0;bool flagged=flag&&flag[q]>127;if(delta)m.changed++;if(flagged)m.flags++;if(delta&&!flagged)m.wrong_unflagged++;total+=delta;if(moving_pixel){moving+=delta;m.moving++;}}m.mae=(double)total/(3*PIXELS);m.moving_mae=m.moving?(double)moving/(3*m.moving):0;return m;}
static double ms(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec*1000.0+t.tv_nsec/1000000.0;}
static void present_check(PlzFrameLab*l,const PlzFrameTarget*t,const uint8_t*expected,EGLDisplay d,EGLSurface e){assert(plz_frame_lab_present(l,t,false,W,H));uint8_t*b=malloc(PIXELS*4);assert(b);glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,b);assert(glGetError()==GL_NO_ERROR&&!memcmp(b,expected,PIXELS*4));free(b);assert(eglSwapBuffers(d,e));}
int main(void){EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);const EGLint surf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface e=eglCreatePbufferSurface(d,cfg,surf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);assert(e!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,e,e,c));printf("Host GLES: %s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));PlzFrameLab l={0};assert(!plz_frame_lab_init(&l,4096,H)&&plz_frame_lab_init(&l,W,H));assert(!plz_frame_lab_blend(&l)&&!plz_frame_lab_compensate(&l,0,0,true));

 for(unsigned d=2;d<=3;d++)for(unsigned case_i=0;case_i<3;case_i++){
  const int dx=case_i==2?-636:300,dy=case_i==1?0:96;const bool slab=case_i==1;
  assert(plz_frame_lab_scene(&l,dx,dy,slab));uint8_t*a=read_target(&l.a,false),*b=read_target(&l.b,false);unsigned generated=0;uint8_t*previous=a;present_check(&l,&l.a,a,eglGetCurrentDisplay(),e);
  for(unsigned n=1;n<d;n++){
   assert(plz_frame_lab_fraction_reference(&l,n,d)&&plz_frame_lab_fraction_blend(&l,n,d)&&plz_frame_lab_fraction_compensate(&l,dx,dy,true,n,d));
   uint8_t*r=read_target(&l.reference,false),*blend=read_target(&l.blend,false),*mc=read_target(&l.compensated,false),*flag=read_target(&l.compensated,true);
   Metrics x=metrics(r,blend,a,b,NULL),y=metrics(r,mc,a,b,flag);
   printf("cadence=%ux t=%u/%u case=%u rendered=0 generated=1 blend MAE=%.5f compensated MAE=%.5f fallback=%zu wrong outside=%zu\n",d,n,d,case_i,x.mae,y.mae,y.flags,y.wrong_unflagged);
   present_check(&l,&l.compensated,mc,eglGetCurrentDisplay(),e);if(case_i==0){assert(memcmp(previous,mc,PIXELS*4));assert(memcmp(mc,b,PIXELS*4));}
   if(case_i==0)assert(y.mae==0&&y.changed==0&&y.flags==0);
   else {assert(y.flags>0);assert(y.wrong_unflagged==0);for(size_t q=0;q<PIXELS*4;q+=4)if(flag[q]>127)assert(!memcmp(mc+q,a+q,4));}
   if(previous!=a){free(previous);}previous=mc;free(r);free(blend);free(flag);generated++;
  }
  present_check(&l,&l.b,b,eglGetCurrentDisplay(),e);printf("pbuffer-presented sequence endpoints rendered=2, intermediate generated=%u; %u display intervals per source-frame interval (timestamps logical, no physical refresh)\n",generated,d);assert(generated==d-1);free(previous);free(a);free(b);
 }
 assert(plz_frame_lab_scene(&l,301,96,false));assert(!plz_frame_lab_fraction_reference(&l,1,3));assert(plz_frame_lab_fraction_compensate(&l,301,96,true,1,3));uint8_t*a=read_target(&l.a,false),*mc=read_target(&l.compensated,false),*flags=read_target(&l.compensated,true);assert(!memcmp(a,mc,PIXELS*4));for(size_t i=0;i<PIXELS;i++)assert(flags[4*i]==255);free(a);free(mc);free(flags);assert(!plz_frame_lab_fraction_compensate(&l,0,0,false,3,3));
 assert(plz_frame_lab_scene(&l,300,96,false));for(unsigned d=2;d<=3;d++){
  for(unsigned n=1;n<d;n++){assert(plz_frame_lab_fraction_reference(&l,n,d)&&plz_frame_lab_fraction_compensate(&l,300,96,true,n,d));}glFinish();
  double start=ms();for(unsigned i=0;i<30;i++)for(unsigned n=1;n<d;n++)assert(plz_frame_lab_fraction_reference(&l,n,d));glFinish();double native=(ms()-start)/30.;
  start=ms();for(unsigned i=0;i<30;i++)for(unsigned n=1;n<d;n++)assert(plz_frame_lab_fraction_compensate(&l,300,96,true,n,d));glFinish();double gen=(ms()-start)/30.;
  printf("720p %ux: direct render of %u intermediate(s) %.3f ms/source interval; generation %.3f ms/source interval; endpoints already present (excluded)\n",d,d-1,native,gen);
 }
 plz_frame_lab_close(&l);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,e);eglTerminate(d);puts("PASS exact 1/2,1/3,2/3 known-motion fractions and flagged fallback; no display refresh or external frame claim");}
