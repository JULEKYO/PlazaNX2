/* SPDX-License-Identifier: ISC — optional real Mesa, no device claims. */
#define _POSIX_C_SOURCE 200809L
#include "menu_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef PLZ_TEST_GPU_AA
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
static uint8_t bytes[W*H*4];
static uint64_t ns(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return UINT64_C(1000000000)*t.tv_sec+t.tv_nsec;}
static PlzPaint base;
static void hard_rect(void*c,PlzRect r,int radius,uint32_t color){(void)c;base.rect(base.ctx,r,radius<0?-radius:radius,color);}
static void same_text(void*c,PlzRect r,int f,uint32_t color,PlzTextAlign a,const char*s){(void)c;base.text(base.ctx,r,f,color,a,s);}
static void draw(const PlzPaint*p){for(int i=0;i<15;i++)plz_folder_grid_paint(p,(PlzRect){40+(i%5)*220,20+(i/5)*205,156,156},0xe4b827+(i%5)*0x1000,"Apps");}
static unsigned partial_count(unsigned ox,unsigned oy,unsigned w,unsigned h){unsigned n=0;for(unsigned y=oy;y<oy+h;y++)for(unsigned x=ox;x<ox+w;x++){uint8_t*q=bytes+((size_t)y*W+x)*4;if(q[0]>0&&q[0]<255&&q[0]==q[1]&&q[0]==q[2])n++;assert(q[3]==255);}return n;}
static void save(const char*path){FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(size_t i=0;i<W*H;i++)assert(fwrite(bytes+i*4,1,3,f)==3);assert(!fclose(f));}
int main(int argc,char**argv){
 PlzRaster rb;assert(plz_raster_init(&rb,bytes,W*4,W,H));base=plz_raster_paint(&rb);
 PlzPaint hard={hard_rect,same_text,NULL,NULL};
 plz_raster_clear(&rb,0);base.rect(base.ctx,(PlzRect){60,50,45,45},-12,0xffffff);assert(bytes[((size_t)72*W+82)*4]==255);assert(partial_count(60,50,45,45)>10);assert(partial_count(0,0,50,50)==0);
 plz_raster_clear(&rb,0);base.rect(base.ctx,(PlzRect){60,50,45,45},12,0xffffff);assert(partial_count(60,50,45,45)==0);
 double elapsed[2];
 for(unsigned mode=0;mode<2;mode++){uint64_t t=ns();for(unsigned i=0;i<150;i++){plz_raster_clear(&rb,0x293345);draw(mode?&base:&hard);}elapsed[mode]=(double)(ns()-t)/150.e6;}
 printf("CPU host 15-folder frames hard=%.3f ms antialias=%.3f ms, corner coverage exact, no heap surface\n",elapsed[0],elapsed[1]);
 if(argc>1)save(argv[1]);
#ifdef PLZ_TEST_GPU_AA
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL));assert(eglBindAPI(EGL_OPENGL_ES_API));
 EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);
 const EGLint sf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
 EGLSurface s=eglCreatePbufferSurface(d,cfg,sf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,cx);assert(s!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,s,s,c));PlzGpuPaint*p=plz_gpu_paint_new();assert(p);
 base=plz_gpu_paint_callbacks(p);assert(plz_gpu_begin(p,W,H,0));base.rect(base.ctx,(PlzRect){60,50,45,45},-12,0xffffff);PlzGpuStats st=plz_gpu_end(p);assert(!st.error&&st.quads==1&&!st.uploads);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,bytes);assert(partial_count(60,H-95,45,45)>10);
 assert(plz_gpu_begin(p,W,H,0));base.rect(base.ctx,(PlzRect){60,50,45,45},12,0xffffff);st=plz_gpu_end(p);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,bytes);assert(partial_count(60,H-95,45,45)==0);
 unsigned quads[2],draws[2];
 for(unsigned mode=0;mode<2;mode++){uint64_t t=ns();for(unsigned i=0;i<80;i++){assert(plz_gpu_begin(p,W,H,0x293345));draw(mode?&base:&hard);st=plz_gpu_end(p);glFinish();assert(!st.error&&!st.uploads&&!st.dropped);}elapsed[mode]=(double)(ns()-t)/80.e6;quads[mode]=st.quads;draws[mode]=st.draws;}
 assert(quads[0]==quads[1]&&draws[0]==draws[1]);printf("Mesa host 15-folder frames hard=%.3f ms antialias=%.3f ms, equal %u quads/%u draws, 0 uploads\n",elapsed[0],elapsed[1],quads[1],draws[1]);
 if(argc>2){glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,bytes);uint8_t row[W*4];for(unsigned y=0;y<H/2;y++){memcpy(row,bytes+y*W*4,sizeof row);memcpy(bytes+y*W*4,bytes+(H-1-y)*W*4,sizeof row);memcpy(bytes+(H-1-y)*W*4,row,sizeof row);}save(argv[2]);}
 plz_gpu_paint_free(p);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,s);eglTerminate(d);
#endif
 puts("PASS actual rounded-edge coverage; old hard rect unchanged; opaque interior and bounds preserved");
}
