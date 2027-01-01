/* SPDX-License-Identifier: ISC — host Mesa renderer, synthetic artwork. */
#define _POSIX_C_SOURCE 200809L
#include "gpu_paint.h"
#include "home_toolbar.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define W 1920
#define H 1080
#define N 500
#define A 12
static uint8_t art[A][128*128*4],wall[640*360*4];
static PlzVisualEntry entries[N];static PlzHomeToolbar toolbar;static char names[N][96];
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static uint64_t thread_cpu(void){struct timespec t;assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static uint64_t hash(const uint8_t*p,size_t n){uint64_t h=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static PlzGpuStats frame(PlzGpuPaint*p,PlzStyle st,bool high,size_t selected){PlzMenuLayout l;assert(plz_menu_layout(st,N,selected,&l));PlzToolbarPresentation t;plz_home_toolbar_present(&toolbar,st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Home / All applications";l.background_rgba=wall;l.background_w=640;l.background_h=360;if(high)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);assert(plz_gpu_begin(p,W,H,0x141d2a));PlzPaint paint=plz_gpu_paint_callbacks(p);plz_menu_paint_status(&l,NULL,entries,N,&paint,"21:05","Fri Jan 1","Battery 78%");plz_gpu_overlay_rect(p,(PlzRect){42,86,170,28},0x152333,128);paint.text(paint.ctx,(PlzRect){48,86,158,28},14,0xffffff,PLZ_TEXT_LEFT,"Preview synthetic");PlzGpuStats s=plz_gpu_end(p);assert(!s.error&&!s.dropped&&!s.glyph_deferred);return s;}
int main(void){
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;
 const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,attr,&cfg,1,&n)&&n);
 const EGLint surf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface e=eglCreatePbufferSurface(d,cfg,surf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);assert(e!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,e,e,c));
 printf("Renderer: %s\n",glGetString(GL_RENDERER));PlzGpuPaint*p=plz_gpu_paint_new();assert(p);plz_home_toolbar_defaults(&toolbar);
 for(unsigned k=0;k<A;k++){for(unsigned i=0;i<sizeof art[k];i++)art[k][i]=i%4==3?(k%3?255:200):(uint8_t)(i*97+k*41+i/103);assert(plz_gpu_image_register(p,art[k],128,128,k+1));}
 for(unsigned i=0;i<sizeof wall;i++)wall[i]=i%4==3?255:(uint8_t)(i*13+i/411);
 assert(plz_gpu_image_register(p,wall,640,360,A+1));
 for(unsigned i=0;i<N;i++){snprintf(names[i],sizeof names[i],"%s %u",i%3?"Application name":"長い名前のフォルダ 日本語",i);entries[i]=(PlzVisualEntry){names[i],"Synthetic fixture",0x497db0,"F",i%5==0,i%9==0?NULL:art[i%A],128,128,i%9==0?1u:0u};}
 const unsigned runs=24;const size_t bytes=(size_t)W*H*4;uint8_t*buf=malloc(bytes);assert(buf);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned high=0;high<2;high++){
  PlzGpuStats s=frame(p,(PlzStyle)st,high!=0,53);s=frame(p,(PlzStyle)st,high!=0,53);glFinish();assert(!s.uploads&&!s.glyph_uploads);
  glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,buf);assert(glGetError()==GL_NO_ERROR);
  uint64_t h=hash(buf,bytes),draws=0,quads=0,submit=0,total=0,cpu=0;
  for(unsigned i=0;i<runs;i++){uint64_t a=now(),cpu_a=thread_cpu();s=frame(p,(PlzStyle)st,high!=0,53);uint64_t cpu_b=thread_cpu(),b=now();cpu+=cpu_b-cpu_a;glFinish();uint64_t end=now();submit+=b-a;total+=end-a;draws+=s.draws;quads+=s.quads;}
  glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,buf);assert(hash(buf,bytes)==h);
  printf("style %u high %u draws %.1f quads %.1f submit %.3f ms total %.3f ms callerCPU %.3f ms hash %016llx\n",st,high,(double)draws/runs,(double)quads/runs,(double)submit/(runs*1e6),(double)total/(runs*1e6),(double)cpu/(runs*1e6),(unsigned long long)h);
 }
 /* Warmed repeated tab transitions, no readback in timed path. */
 uint64_t begin=now(),draws=0;for(unsigned i=0;i<runs;i++)draws+=frame(p,(PlzStyle)(i%PLZ_STYLE_COUNT),false,53+i).draws;glFinish();printf("tabs %u frames %.3f ms/frame, draws %.1f/frame\n",runs,(double)(now()-begin)/(runs*1e6),(double)draws/runs);
 free(buf);plz_gpu_paint_free(p);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,e);eglTerminate(d);
}
