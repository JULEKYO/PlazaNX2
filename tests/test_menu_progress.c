/* SPDX-License-Identifier: ISC — real software raster/optional Mesa evidence. */
#define _POSIX_C_SOURCE 200809L
#include "menu_view.h"
#include "home_toolbar.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef PLZ_TEST_GPU_PROGRESS
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
#define BYTES ((size_t)W*H*4)
static uint8_t sample[128*128*4];static PlzVisualEntry entries[30];static uint8_t*pixels;
#ifdef PLZ_TEST_GPU_PROGRESS
static PlzGpuPaint*gpu;static EGLDisplay display;static EGLContext context;static EGLSurface surface;
#else
static PlzRaster raster;
#endif
static uint64_t cpu(void){struct timespec t;assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static unsigned render(const PlzMenuLayout*l,bool read){
#ifdef PLZ_TEST_GPU_PROGRESS
 assert(plz_gpu_begin(gpu,W,H,0x141d2a));PlzPaint paint=plz_gpu_paint_callbacks(gpu);
#else
 plz_raster_clear(&raster,0x141d2a);PlzPaint paint=plz_raster_paint(&raster);(void)read;
#endif
 plz_menu_paint_status(l,NULL,entries,30,&paint,"21:05","Fri Jan 1","Battery 78%");
#ifdef PLZ_TEST_GPU_PROGRESS
 PlzGpuStats s=plz_gpu_end(gpu);assert(!s.error&&!s.dropped&&!s.glyph_deferred);
 if(read){glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);}return s.draws;
#else
 return 0;
#endif
}
static const uint8_t*at(const uint8_t*p,int x,int y){
#ifdef PLZ_TEST_GPU_PROGRESS
 y=H-1-y;
#endif
 return p+((size_t)y*W+x)*4;
}
static void save(const char*dir,unsigned st,unsigned high){
 if(!dir)return;
 char path[512];assert(snprintf(path,sizeof path,"%s/style-%u-high-%u.ppm",dir,st,high)>0);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++)assert(fwrite(at(pixels,x,y),1,3,f)==3);assert(!fclose(f));
}
static bool apart(PlzRect a,PlzRect b){return a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h;}
static bool within(PlzRect a,PlzRect b){return a.w>0&&a.h>0&&a.x>=b.x&&a.y>=b.y&&a.x+a.w<=b.x+b.w&&a.y+a.h<=b.y+b.h;}
static bool contains(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
typedef struct {PlzRect bound;bool scan,art,notice,hint,partial,gpu;} Trace;
static void rec_rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)ctx;(void)radius;(void)color;assert(within(r,(PlzRect){0,0,W,H}));}
static void rec_text(void*ctx,PlzRect r,int px,uint32_t color,PlzTextAlign a,const char*s){(void)px;(void)color;(void)a;Trace*t=ctx;assert(within(r,(PlzRect){0,0,W,H}));
 if(strstr(s,"visited")&&strstr(s,"candidates")){assert(within(r,t->bound));t->scan=true;}
 if(strstr(s,"Visible app art:")&&strstr(s,"4 ready")&&strstr(s,"2 queued")&&strstr(s,"1 loading")&&strstr(s,"3 failed")&&strstr(s,"5 not requested")){assert(within(r,t->bound));t->art=true;}
 if(strstr(s,"Partial scan"))t->partial=true;
 if(strstr(s,"GPU last"))t->gpu=true;
 if(!strcmp(s,"Existing user notice"))t->notice=true;
 if(strstr(s,"Pages")&&strstr(s,"Search")){assert(apart(r,t->bound));t->hint=true;}
}
static void timing(PlzMenuLayout l,const PlzMenuProgress*m){
 const unsigned runs=48;uint64_t base=0,status=0;unsigned bd=0,sd=0;
 for(unsigned i=0;i<runs;i++)for(unsigned j=0;j<2;j++){bool active=(i+j)%2==0;l.progress=active?m:NULL;uint64_t a=cpu();unsigned count=render(&l,false);uint64_t b=cpu();if(active){status+=b-a;sd+=count;}else{base+=b-a;bd+=count;}
#ifdef PLZ_TEST_GPU_PROGRESS
 glFinish();
#endif
 }
 printf("style %u caller CPU base %.3f ms status %.3f ms draws/frame %.1f->%.1f\n",l.style,(double)base/(runs*1e6),(double)status/(runs*1e6),(double)bd/runs,(double)sd/runs);
}
int main(int argc,char**argv){
 const char*dir=argc>1?argv[1]:NULL;pixels=malloc(BYTES);uint8_t*base=malloc(BYTES);assert(pixels&&base);
#ifdef PLZ_TEST_GPU_PROGRESS
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(display!=EGL_NO_DISPLAY&&eglInitialize(display,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint a[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(display,a,&cfg,1,&n)&&n);
 const EGLint sa[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};surface=eglCreatePbufferSurface(display,cfg,sa);context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ca);assert(surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context));gpu=plz_gpu_paint_new();assert(gpu);
#else
 assert(plz_raster_init(&raster,pixels,W*4,W,H));
#endif
 for(unsigned i=0;i<sizeof sample;i++)sample[i]=i%4==3?255:(uint8_t)(i*13+i/411);
#ifdef PLZ_TEST_GPU_PROGRESS
 assert(plz_gpu_image_register(gpu,sample,128,128,1));
#endif
 for(unsigned i=0;i<30;i++)entries[i]=(PlzVisualEntry){i%3?"Application name":"長い名前のフォルダ","Synthetic fixture",0x497db0,"F",false,sample,128,128,0};
 PlzHomeToolbar tb;plz_home_toolbar_defaults(&tb);
 PlzMenuProgress m={.scan=PLZ_PROGRESS_SCAN_BACKGROUND,.visited=12345,.candidates=678,.art_known=true,.ready=4,.queued=2,.loading=1,.failed=3,.not_requested=5};
 assert(plz_menu_progress_visible(&m)&&!plz_menu_progress_visible(NULL)&&!plz_menu_progress_visible(&(PlzMenuProgress){0}));
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned high=0;high<2;high++)for(unsigned custom=0;custom<2;custom++){
  PlzMenuLayout l;PlzLayoutSpec spec;plz_layout_defaults(&spec);spec.enabled=custom!=0;assert(plz_menu_layout_config((PlzStyle)st,30,4,&spec,&l));if(high)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  PlzToolbarPresentation t;plz_home_toolbar_present(&tb,(PlzStyle)st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Home > Long named folder";l.notice="Existing user notice";
  render(&l,true);memcpy(base,pixels,BYTES);l.progress=&m;PlzRect bounds=plz_menu_progress_bounds(&l);assert(within(bounds,(PlzRect){0,0,W,H}));
  for(unsigned i=0;i<l.capacity;i++)assert(apart(bounds,l.tiles[i]));
  for(unsigned i=0;i<t.count;i++)assert(apart(bounds,t.slot[i].rect));
  assert(apart(bounds,l.page_prev)&&apart(bounds,l.page_next)&&apart(bounds,l.page_label));
  render(&l,true);if(!custom)save(dir,st,high);unsigned changes=0;
  PlzRect alternate={930,149,294,30};
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(memcmp(at(base,x,y),at(pixels,x,y),4)){
   assert(contains(bounds,x,y)||(!custom&&st==PLZ_3DS&&(contains(l.page_hint,x,y)||contains(alternate,x,y))));changes++;
  }
  assert(changes>100);
  if(!custom){Trace trace={.bound=bounds};PlzPaint rec={rec_rect,rec_text,&trace,NULL};plz_menu_paint_status(&l,NULL,entries,30,&rec,"21:05","Fri Jan 1","Battery 78%");assert(trace.scan&&trace.art&&trace.hint);if(st>=PLZ_SWITCH)assert(trace.notice);}
  if(!high&&!custom)timing(l,&m);
 }
 PlzMenuLayout l;PlzLayoutSpec spec;plz_layout_original_grid(&spec);assert(plz_menu_layout_config(PLZ_SWITCH_2,30,4,&spec,&l));PlzToolbarPresentation t;plz_home_toolbar_present(&tb,PLZ_SWITCH_2,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.progress=&m;PlzRect bounds=plz_menu_progress_bounds(&l);assert(bounds.y>=628&&apart(bounds,l.page_prev)&&apart(bounds,t.slot[0].rect));
 m.scan=PLZ_PROGRESS_SCAN_PARTIAL;m.gpu_dropped=2;m.gpu_glyph_deferred=3;Trace trace={.bound=bounds};PlzPaint rec={rec_rect,rec_text,&trace,NULL};plz_menu_paint_status(&l,NULL,entries,30,&rec,NULL,NULL,NULL);assert(trace.partial&&trace.gpu&&trace.art);
#ifdef PLZ_TEST_GPU_PROGRESS
 plz_gpu_paint_free(gpu);eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
#endif
 free(pixels);free(base);puts("PASS 24 real stock/custom layouts, six styles, large accessibility, truthful exact scan/art/GPU counters, unchanged actionable tile/toolbar/notice/hint regions");
}
