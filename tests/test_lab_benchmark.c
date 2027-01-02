/* SPDX-License-Identifier: ISC — host exact math and real GLES/CPU render benchmark. */
#define _POSIX_C_SOURCE 200809L
#include "lab_benchmark.h"
#include "gpu_paint.h"
#include "raster.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define W 1280
#define H 720
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+t.tv_nsec;}
static void math_test(void){
 uint64_t ns[PLZ_LAB_SAMPLES];for(unsigned i=0;i<PLZ_LAB_SAMPLES;i++)ns[i]=(i+1)*UINT64_C(1000000);PlzLabSummary s;
 assert(plz_lab_summary(ns,PLZ_LAB_SAMPLES,&s)&&s.count==120&&s.p50_ns==60000000&&s.p95_ns==114000000&&s.p99_ns==119000000&&s.max_ns==120000000&&s.mean_ns==60500000&&s.slow60==104&&s.slow30==87&&fabs(s.low1_fps-1e9/119500000.0)<1e-10);
 uint64_t bounds[]={16666666,16666667,33333333,33333334};assert(plz_lab_summary(bounds,4,&s)&&s.slow60==3&&s.slow30==1&&s.p50_ns==16666667&&s.p95_ns==33333334&&s.p99_ns==33333334);
 assert(!plz_lab_summary(NULL,4,&s)&&!s.count&&!plz_lab_summary(ns,0,&s));ns[0]=0;assert(!plz_lab_summary(ns,120,&s));ns[0]=UINT64_C(10000000001);assert(!plz_lab_summary(ns,120,&s));
 PlzLabBenchmark b={0};assert(!plz_lab_presented(&b,1));plz_lab_start(&b);uint64_t t=10;unsigned count=0;
 while(plz_lab_running(&b)){assert(b.style<6&&b.frame<120&&plz_lab_selection(b.frame)<500);t+=b.phase==PLZ_LAB_WARMUP?UINT64_C(10000000001):(UINT64_C(10000000)+b.style*2000000u);assert(plz_lab_presented(&b,t));count++;}
 assert(count==6*240&&b.phase==PLZ_LAB_DONE&&b.result[6].count==720&&b.result[6].mean_ns==15000000&&b.result[6].p50_ns==14000000&&b.result[6].p99_ns==20000000);
 for(unsigned i=0;i<6;i++)assert(b.result[i].count==120&&b.result[i].p50_ns==(10000000+i*2000000u));
 assert(!plz_lab_presented(&b,t+1));plz_lab_start(&b);assert(plz_lab_presented(&b,1));assert(!plz_lab_presented(&b,1)&&b.phase==PLZ_LAB_INVALID);plz_lab_start(&b);for(unsigned i=0;i<120;i++)assert(plz_lab_presented(&b,i+1));assert(!plz_lab_presented(&b,UINT64_C(10000000121))&&b.phase==PLZ_LAB_INVALID);plz_lab_cancel(&b);assert(b.phase==PLZ_LAB_CANCELLED&&!b.result[6].count);
 bool final=false;for(unsigned i=0;i<120;i++){size_t selection=plz_lab_selection(i);if(selection==499)final=true;for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,PLZ_LAB_ENTRIES,selection,&l)&&l.selected==selection&&l.count==500&&l.visible>0&&selection>=l.start&&selection<l.start+l.visible);}}assert(final);
 puts("PASS exact percentile/1%-low/threshold math, 720 complete samples only, warm-up exclusion, invalid/cancel, bounds and final entry across all six styles");
}
static uint64_t hash(const uint8_t*p,size_t n){uint64_t v=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)v=(v^p[i])*UINT64_C(1099511628211);return v;}
static void print_results(const char*backend,const PlzLabBenchmark*b){assert(b->phase==PLZ_LAB_DONE);for(unsigned i=0;i<=6;i++){PlzLabSummary s=b->result[i];printf("HOST %s style %u n=%u fps=%.3f 1%%low=%.3f p50=%.3f p95=%.3f p99=%.3f ms slow60/30=%u/%u\n",backend,i,s.count,s.fps,s.low1_fps,s.p50_ns/1e6,s.p95_ns/1e6,s.p99_ns/1e6,s.slow60,s.slow30);}}
static void write_ppm(const char*path,const uint8_t*b,bool flipped){if(!path)return;FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t i=(size_t)(flipped?H-1-y:y)*W+x;assert(fwrite(b+i*4,1,3,f)==3);}assert(!fclose(f));}
int main(int argc,char**argv){math_test();bool limited=argc>1&&!strcmp(argv[1],"--limited");const char*prefix=argc>1&&!limited?argv[1]:NULL;
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);const EGLint surf[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface e=eglCreatePbufferSurface(d,cfg,surf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);assert(e!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,e,e,c));printf("Host GLES: %s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
 PlzLabFixture*f=plz_lab_fixture_new();PlzGpuPaint*g=plz_gpu_paint_new();assert(f&&g);for(unsigned i=0;i<PLZ_LAB_ART;i++){unsigned w,h;const uint8_t*p=plz_lab_fixture_art(f,i,&w,&h);assert(p&&plz_gpu_image_register(g,p,w,h,100+i));}unsigned ww,wh;const uint8_t*wall=plz_lab_fixture_wall(f,&ww,&wh);assert(wall&&plz_gpu_image_register(g,wall,ww,wh,200));
 uint8_t*pixels=malloc((size_t)W*H*4);assert(pixels);PlzRaster r;assert(plz_raster_init(&r,pixels,W*4,W,H));PlzPaint cp=plz_raster_paint(&r),gp=plz_gpu_paint_callbacks(g);
 /* Verify every style can produce distinct real pixels at both first and last
  * indexed page. No full-size screenshots inside measured loops. */
 for(unsigned st=0;st<6;st++){
  uint64_t hashes[2][2];for(unsigned pass=0;pass<2;pass++){PlzLabBenchmark b={.phase=PLZ_LAB_MEASURE,.style=st,.frame=pass?50u:0u};
   plz_raster_clear(&r,0x101010);assert(plz_lab_scene_paint(f,&b,&cp,"CPU raster serial",W,H));hashes[0][pass]=hash(pixels,(size_t)W*H*4);
   assert(plz_gpu_begin(g,W,H,0x101010)&&plz_lab_scene_paint(f,&b,&gp,"GLES GPU",W,H));PlzGpuStats gs=plz_gpu_end(g);assert(!gs.error&&!gs.dropped);glFinish();glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);hashes[1][pass]=hash(pixels,(size_t)W*H*4);
  }assert(hashes[0][0]!=hashes[0][1]&&hashes[1][0]!=hashes[1][1]);printf("PASS real both painters style %u first/last page distinct\n",st);
 }
 for(unsigned backend=0;backend<2;backend++){
  PlzLabBenchmark b={0};plz_lab_start(&b);uint64_t fake=1;while(plz_lab_running(&b)){
   if(!limited||b.frame%30==0){if(backend){assert(plz_gpu_begin(g,W,H,0x101010)&&plz_lab_scene_paint(f,&b,&gp,"GLES GPU",W,H));PlzGpuStats s=plz_gpu_end(g);assert(!s.error&&!s.dropped&&eglSwapBuffers(d,e));glFinish();}else{plz_raster_clear(&r,0x101010);assert(plz_lab_scene_paint(f,&b,&cp,"CPU raster serial",W,H));}}
   assert(plz_lab_presented(&b,limited?(fake+=10000000):now()));
  }
  assert(b.phase==PLZ_LAB_DONE);if(!limited)print_results(backend?"GLES pbuffer + glFinish":"CPU raster memory (no display)",&b);
  if(backend){assert(plz_gpu_begin(g,W,H,0x101010));plz_lab_result_paint(&b,&gp,"HOST GLES llvmpipe",W,H);PlzGpuStats s=plz_gpu_end(g);assert(!s.error&&!s.dropped);glFinish();glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);}else{plz_raster_clear(&r,0x101010);plz_lab_result_paint(&b,&cp,"HOST CPU memory (no display)",W,H);}
  if(prefix){char path[512];int n2=snprintf(path,sizeof path,"%s-%s.ppm",prefix,backend?"GPU":"CPU");assert(n2>0&&n2<(int)sizeof path);write_ppm(path,pixels,backend!=0);}
 }
 free(pixels);plz_gpu_paint_free(g);plz_lab_fixture_free(f);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,e);eglTerminate(d);
 puts(limited?"PASS limited real dual-painter sanitizer exercise + full synthetic timing state":"PASS full 1,440-frame per backend deterministic workload, actual host measurements only");return 0;
}
