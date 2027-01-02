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
static void save(const char*prefix,const char*name,const uint8_t*b){if(!prefix)return;char path[512];int n=snprintf(path,sizeof path,"%s-%s.ppm",prefix,name);assert(n>0&&n<(int)sizeof path);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=H-1;y>=0;y--)for(int x=0;x<W;x++)assert(fwrite(b+((size_t)y*W+x)*4,1,3,f)==3);assert(!fclose(f));}
typedef struct {double mae,moving_mae;size_t changed,moving,flags,wrong_unflagged;} Metrics;
static Metrics metrics(const uint8_t*reference,const uint8_t*out,const uint8_t*a,const uint8_t*b,const uint8_t*flag){uint64_t total=0,moving=0;Metrics m={0};for(size_t i=0;i<PIXELS;i++){size_t q=i*4;unsigned delta=0;assert(reference[q+3]==255&&out[q+3]==255);for(unsigned c=0;c<3;c++)delta+=(unsigned)abs((int)reference[q+c]-(int)out[q+c]);bool moving_pixel=memcmp(a+q,b+q,3)!=0;bool flagged=flag&&flag[q]>127;if(delta)m.changed++;if(flagged)m.flags++;if(delta&&!flagged)m.wrong_unflagged++;total+=delta;if(moving_pixel){moving+=delta;m.moving++;}}m.mae=(double)total/(3*PIXELS);m.moving_mae=m.moving?(double)moving/(3*m.moving):0;return m;}
static double ms(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec*1000.0+t.tv_nsec/1000000.0;}
static void test_scene(PlzFrameLab*l,int dx,int dy,bool slab,const char*prefix){assert(plz_frame_lab_scene(l,dx,dy,slab)&&plz_frame_lab_blend(l)&&plz_frame_lab_compensate(l,dx,dy,true));uint8_t*a=read_target(&l->a,false),*b=read_target(&l->b,false),*r=read_target(&l->reference,false),*blend=read_target(&l->blend,false),*mc=read_target(&l->compensated,false),*flag=read_target(&l->compensated,true);Metrics x=metrics(r,blend,a,b,NULL),y=metrics(r,mc,a,b,flag);printf("scene dx=%d dy=%d slab=%d | blend MAE=%.5f moving=%.5f changed=%zu | compensated MAE=%.5f moving=%.5f changed=%zu fallback=%zu wrong-unflagged=%zu\n",dx,dy,slab,x.mae,x.moving_mae,x.changed,y.mae,y.moving_mae,y.changed,y.flags,y.wrong_unflagged);
 if(!slab&&dx>-W/4&&dx<W/2){assert((dx||dy)?x.mae>0:true);assert(y.mae==0&&y.changed==0&&y.flags==0);}
 else {assert(y.flags>0&&y.mae<x.mae);assert(y.wrong_unflagged==0);for(size_t q=0;q<PIXELS*4;q+=4)if(flag[q]>127)assert(!memcmp(mc+q,a+q,4));}
 if(prefix){save(prefix,"endpoint-A",a);save(prefix,"endpoint-B",b);save(prefix,"reference",r);save(prefix,"blend",blend);save(prefix,"compensated",mc);save(prefix,"fallback-mask",flag);}
 free(a);free(b);free(r);free(blend);free(mc);free(flag);
}
int main(int argc,char**argv){EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);const EGLint surf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface e=eglCreatePbufferSurface(d,cfg,surf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);assert(e!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,e,e,c));printf("Host GLES: %s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));PlzFrameLab l={0};assert(!plz_frame_lab_init(&l,4096,H)&&plz_frame_lab_init(&l,W,H));assert(!plz_frame_lab_blend(&l)&&!plz_frame_lab_compensate(&l,0,0,true));
 char clean[512],occluded[512];const char*prefix=argc>1?argv[1]:NULL;if(prefix){int n=snprintf(clean,sizeof clean,"%s-clean",prefix);assert(n>0&&n<(int)sizeof clean);n=snprintf(occluded,sizeof occluded,"%s-occluded",prefix);assert(n>0&&n<(int)sizeof occluded);}
 test_scene(&l,0,0,false,NULL);test_scene(&l,320,0,false,prefix?clean:NULL);test_scene(&l,-180,96,false,NULL);test_scene(&l,320,0,true,prefix?occluded:NULL);test_scene(&l,-W/2,0,false,NULL);
 /* Invalid metadata and odd shifts must not synthesize a misleading result. */
 for(unsigned mode=0;mode<3;mode++){assert(plz_frame_lab_scene(&l,mode==2?31:320,0,false));assert(plz_frame_lab_compensate(&l,mode==1?322:mode==2?31:320,0,mode!=0));uint8_t*a=read_target(&l.a,false),*b=read_target(&l.compensated,false),*f=read_target(&l.compensated,true);assert(!memcmp(a,b,PIXELS*4));for(size_t i=0;i<PIXELS*4;i+=4)assert(f[i]==255);free(a);free(b);free(f);}
 /* Compare warmed interpolation-only submission + explicit host synchronization.
  * Endpoints already rendered; no readback in timed loops; not target GPU FPS. */
 assert(plz_frame_lab_scene(&l,320,0,false));for(unsigned k=0;k<2;k++){for(unsigned i=0;i<4;i++)assert(k?plz_frame_lab_compensate(&l,320,0,true):plz_frame_lab_blend(&l));glFinish();double t=ms();for(unsigned i=0;i<24;i++)assert(k?plz_frame_lab_compensate(&l,320,0,true):plz_frame_lab_blend(&l));glFinish();printf("Host %s interpolation draw %.4f ms/frame (24, endpoints pre-rendered)\n",k?"motion-compensated":"blend",(ms()-t)/24.0);}
 assert(plz_frame_lab_present(&l,&l.compensated,false,W,H));uint8_t*expected=read_target(&l.compensated,false);uint8_t*out=malloc(PIXELS*4);assert(out);glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,out);assert(glGetError()==GL_NO_ERROR&&!memcmp(expected,out,PIXELS*4));free(expected);free(out);assert(plz_frame_lab_present_grid(&l,W,H));
 plz_frame_lab_close(&l);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,e);eglTerminate(d);puts("PASS actual GLES midpoint reference, motion compensation, flagged occlusion, invalid-motion fallback, FBO present");return 0;}
