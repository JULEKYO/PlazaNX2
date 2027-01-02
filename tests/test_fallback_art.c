/* SPDX-License-Identifier: ISC — original generic no-art category visuals. */
#define _POSIX_C_SOURCE 200809L
#include "menu_view.h"
#include "home_toolbar.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef PLZ_TEST_GPU_ART
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
#define BYTES ((size_t)W*H*4)
static uint8_t sample[128*128*4];static uint8_t*pixels;static PlzHomeToolbar tb;
#ifdef PLZ_TEST_GPU_ART
static PlzGpuPaint*gpu;static EGLDisplay display;static EGLContext context;static EGLSurface surface;
#else
static PlzRaster raster;
#endif
static const char*const tags[]={"HB","TITLE","NUP","ROM","CACHED","NUPDATA","ARCH","UNKNOWN"};
static const char*const captions[]={"NRO","TITLE","NUP","ROM","CACHED","NUP DATA","ARCHIVE","UNKNOWN"};
static const char*const names[]={"Terminal Toolkit","Local System Title","Game Package Inventory","Sample ROM Shortcut","Cached Title Record","Package Content Only","Offline Archive","Unknown Entry"};
static uint64_t cpu(void){struct timespec t;assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static uint64_t hash(const uint8_t*p,size_t n){uint64_t h=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static unsigned render(const PlzMenuLayout*l,const PlzVisualEntry*entries,size_t n,bool read){
#ifdef PLZ_TEST_GPU_ART
 assert(plz_gpu_begin(gpu,W,H,0x141d2a));PlzPaint paint=plz_gpu_paint_callbacks(gpu);
#else
 plz_raster_clear(&raster,0x141d2a);PlzPaint paint=plz_raster_paint(&raster);(void)read;
#endif
 plz_menu_paint_status(l,NULL,entries,n,&paint,"21:05","Fri Jan 1","Battery 78%");
#ifdef PLZ_TEST_GPU_ART
 PlzGpuStats s=plz_gpu_end(gpu);assert(!s.error&&!s.dropped&&!s.glyph_deferred);
 if(read){glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);}return s.draws;
#else
 return 0;
#endif
}
static const uint8_t*at(const uint8_t*p,int x,int y){
#ifdef PLZ_TEST_GPU_ART
 y=H-1-y;
#endif
 return p+((size_t)y*W+x)*4;
}
static void save(const char*dir,unsigned st,unsigned high){
 if(!dir)return;
 char path[512];assert(snprintf(path,sizeof path,"%s/style-%u-high-%u.ppm",dir,st,high)>0);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++)assert(fwrite(at(pixels,x,y),1,3,f)==3);assert(!fclose(f));
}
static bool within(PlzRect a,PlzRect b){return a.w>0&&a.h>0&&a.x>=b.x&&a.y>=b.y&&a.x+a.w<=b.x+b.w&&a.y+a.h<=b.y+b.h;}
static bool contains(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
typedef struct {PlzRect tile,preview;const char*caption;bool seen;} Trace;
static void rec_rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)ctx;(void)radius;(void)color;assert(within(r,(PlzRect){0,0,W,H}));}
static void rec_text(void*ctx,PlzRect r,int px,uint32_t color,PlzTextAlign a,const char*s){(void)px;(void)color;(void)a;Trace*t=ctx;
 if(!strcmp(s,t->caption)||(!strcmp(t->caption,"NUP DATA")&&!strcmp(s,"DATA"))||!strcmp(s,"NO ART")){assert(within(r,t->tile)||within(r,t->preview));t->seen=true;}
}
static void timing(PlzMenuLayout*l,const PlzVisualEntry*entries,size_t n){
 const unsigned runs=120;uint64_t begin=cpu();unsigned draws=0;
 for(unsigned i=0;i<runs;i++){draws+=render(l,entries,n,false);
#ifdef PLZ_TEST_GPU_ART
 glFinish();
#endif
 }
 printf("style %u missing-art caller CPU %.3f ms draws/frame %.1f\n",l->style,(double)(cpu()-begin)/(runs*1e6),(double)draws/runs);
}
int main(int argc,char**argv){
 const char*dir=argc>1?argv[1]:NULL;bool baseline=getenv("PLZ_BASELINE_ART")!=NULL;pixels=malloc(BYTES);uint8_t*other=malloc(BYTES);assert(pixels&&other);
#ifdef PLZ_TEST_GPU_ART
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(display!=EGL_NO_DISPLAY&&eglInitialize(display,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint a[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(display,a,&cfg,1,&n)&&n);
 const EGLint sa[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};surface=eglCreatePbufferSurface(display,cfg,sa);context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ca);assert(surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context));gpu=plz_gpu_paint_new();assert(gpu);
#else
 assert(plz_raster_init(&raster,pixels,W*4,W,H));
#endif
 /* Synthetic original local sample: simple abstract two-color artwork. */
 for(unsigned y=0;y<128;y++)for(unsigned x=0;x<128;x++){uint8_t*p=sample+(y*128+x)*4;bool mark=(x>24&&x<104&&y>24&&y<104)&&((x+y)%23<10);p[0]=mark?220:40;p[1]=mark?210:105;p[2]=mark?95:125;p[3]=(x+y)%17?255:170;}
#ifdef PLZ_TEST_GPU_ART
 assert(plz_gpu_image_register(gpu,sample,128,128,1));
#endif
 plz_home_toolbar_defaults(&tb);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned high=0;high<2;high++)for(unsigned custom=0;custom<2;custom++){
  PlzMenuLayout l;PlzLayoutSpec spec;plz_layout_defaults(&spec);spec.enabled=custom!=0;assert(plz_menu_layout_config((PlzStyle)st,1,0,&spec,&l));if(high)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  PlzToolbarPresentation t;plz_home_toolbar_present(&tb,(PlzStyle)st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Synthetic local library";
  uint64_t hashes[8]={0};PlzRect tile=plz_menu_visual_tile_rect(&l,0),preview=(!custom&&st==PLZ_3DS)?(PlzRect){369,43,118,118}:(PlzRect){0};
  for(unsigned k=0;!baseline&&k<8;k++){
   PlzVisualEntry e={"Same generic item","Artwork not available",0x497db0,tags[k],false,NULL,0,0,0};
   render(&l,&e,1,true);hashes[k]=hash(pixels,BYTES);for(unsigned j=0;j<k;j++)assert(hashes[j]!=hashes[k]);
   if(!k)memcpy(other,pixels,BYTES);else for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(memcmp(at(other,x,y),at(pixels,x,y),4))assert(contains(tile,x,y)||contains(preview,x,y));
   Trace trace={tile,preview,captions[k],false};PlzPaint rec={rec_rect,rec_text,&trace,NULL};plz_menu_paint_status(&l,NULL,&e,1,&rec,"21:05","Fri Jan 1","Battery 78%");
   /* At very dense custom sizes label may be intentionally omitted. */
   assert(trace.seen||custom);
  }
  /* Existing supplied image path must not use fallback tag at all. */
  PlzVisualEntry e={"Same generic item","Artwork available",0x497db0,tags[0],false,sample,128,128,0};
  render(&l,&e,1,true);uint64_t h=hash(pixels,BYTES);for(unsigned k=1;k<8;k++){e.symbol=tags[k];render(&l,&e,1,true);assert(hash(pixels,BYTES)==h);}
  printf("unchanged supplied-art style %u high %u custom %u hash %016llx\n",st,high,custom,(unsigned long long)h);
 }
 /* Representative first page; names and one supplied abstract image are synthetic. */
 PlzVisualEntry e[12];for(unsigned k=0;k<8;k++)e[k]=(PlzVisualEntry){names[k],"Artwork unknown / generic category",0x497db0,tags[k],false,NULL,0,0,0};
 e[4]=(PlzVisualEntry){"Local tools","Virtual folder",0x8c8549,"T",false,NULL,0,0,1};
 e[5]=(PlzVisualEntry){"Color Lab","Synthetic local original artwork",0x497db0,"HB",false,sample,128,128,0};
 e[8]=(PlzVisualEntry){"Cached title","Artwork unknown",0x497db0,"CACHED",false,NULL,0,0,0};
 e[9]=(PlzVisualEntry){"NUP content only","Artwork unknown",0x497db0,"NUPDATA",false,NULL,0,0,0};
 e[10]=(PlzVisualEntry){"Media folder","Virtual folder",0x497db0,"M",false,NULL,0,0,2};
 e[11]=(PlzVisualEntry){"Notes","Synthetic local original artwork",0x497db0,"HB",true,sample,128,128,0};
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned high=0;high<2;high++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,12,0,&l));if(high)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  PlzToolbarPresentation t;plz_home_toolbar_present(&tb,(PlzStyle)st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Synthetic demo library";
  render(&l,e,12,true);save(dir,st,high);if(!high)timing(&l,e,12);
 }
#ifdef PLZ_TEST_GPU_ART
 plz_gpu_paint_free(gpu);eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
#endif
 free(pixels);free(other);puts(baseline?"BASELINE 24 supplied-art hashes":"PASS 24 real stock/custom normal/large layouts, 8 distinct fallback categories, bounded labels and pixels, exact supplied-art independence");
}
