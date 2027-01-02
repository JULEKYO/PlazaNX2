/* SPDX-License-Identifier: ISC — host-only real own-scene sequence proof. */
#include "frame_interp_lab.h"
#include <EGL/egl.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define W 1280
#define H 720
static void read_rgba(const PlzFrameTarget*t,uint8_t*p){glBindFramebuffer(GL_READ_FRAMEBUFFER,t->fbo);glReadBuffer(GL_COLOR_ATTACHMENT0);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,p);assert(glGetError()==GL_NO_ERROR);}
int main(void){
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);
 const EGLint size[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface e=eglCreatePbufferSurface(d,cfg,size);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);assert(e!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,e,e,c));
 PlzFrameLab lab={0};assert(plz_frame_lab_init(&lab,W,H));uint8_t*a=malloc((size_t)W*H*4),*b=malloc((size_t)W*H*4);assert(a&&b);PlzFrameCadence cadence;assert(!plz_frame_cadence_reset(&cadence,4,true,false));
 for(unsigned factor=1;factor<=3;factor++){
  assert(plz_frame_cadence_reset(&cadence,factor,true,false));unsigned rendered=0,generated=0;
  for(unsigned i=0;i<1+factor*4;i++){
   PlzFrameCadenceFrame f;assert(plz_frame_cadence_step(&lab,&cadence,&f));
   if(f.generated){assert(f.numerator==i%factor&&f.denominator==factor);generated++;read_rgba(f.target,a);assert(plz_frame_lab_fraction_reference(&lab,f.numerator,f.denominator));read_rgba(&lab.reference,b);assert(!memcmp(a,b,(size_t)W*H*4));}else rendered++;
   assert(plz_frame_lab_present(&lab,f.target,false,W,H));assert(eglSwapBuffers(d,e));
  }
  assert(rendered==5&&generated==4*(factor-1)&&cadence.rendered==5&&cadence.attempted==generated);
  printf("Own sequential cadence %ux: actual source draws=%llu generated attempts=%llu source presents=%u generated presents=%u\n",factor,(unsigned long long)cadence.rendered,(unsigned long long)cadence.attempted,rendered,generated);
 }
 assert(plz_frame_cadence_reset(&cadence,3,false,false));PlzFrameCadenceFrame f;assert(plz_frame_cadence_step(&lab,&cadence,&f)&&!f.generated);read_rgba(f.target,a);assert(plz_frame_cadence_step(&lab,&cadence,&f)&&f.generated);read_rgba(f.target,b);assert(!memcmp(a,b,(size_t)W*H*4));glReadBuffer(GL_COLOR_ATTACHMENT1);uint8_t mask[4];glReadPixels(20,20,1,1,GL_RGBA,GL_UNSIGNED_BYTE,mask);assert(mask[0]==255);
 free(a);free(b);plz_frame_lab_close(&lab);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,e);eglTerminate(d);puts("PASS own sequence actual GLES exact clean reference, shared endpoints, unknown fallback flagged; no physical cadence or game claim");
}
