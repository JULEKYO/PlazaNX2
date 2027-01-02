/* SPDX-License-Identifier: ISC — host renderer/hitbox acceptance only. */
#include "menu_view.h"
#include "home_toolbar.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef PLZ_TEST_GPU_FOCUS
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
static const char*names[]={"Music Player","Time Capsule","Homebrew Apps","System Monitor","File Manager","Homebrew Store","Theme Studio","Controller Manager","Update Center","Add-on Manager","Switch Games","Switch 2 Games"};
static const char*symbols[]={"MUSIC","HISTORY","F","MONITOR","FILES","STORE","THEMES","CONTROLLER","UPDATES","ADDONS","F","F"};
static PlzVisualEntry entries[500];static uint8_t*pixels;
static uint8_t horizontal[80*40*4],vertical[40*80*4],square[64*64*4];
static uint32_t rgb(unsigned x,unsigned y){
#ifdef PLZ_TEST_GPU_FOCUS
 y=H-1-y;
#endif
 const uint8_t*q=pixels+4u*((size_t)y*W+x);return((uint32_t)q[0]<<16)|((uint32_t)q[1]<<8)|q[2];
}
static uint64_t hash(void){uint64_t v=UINT64_C(14695981039346656037);for(size_t i=0;i<W*H*4u;i++)v=(v^pixels[i])*UINT64_C(1099511628211);return v;}
static void save(const char*dir,unsigned st,unsigned count,unsigned dark,unsigned toolbar){
 if(!dir)return;
 char path[512];snprintf(path,sizeof path,"%s/dock-%u-%u-%u-%u.ppm",dir,st,count,dark,toolbar);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);
 for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
#ifdef PLZ_TEST_GPU_FOCUS
  unsigned row=H-1-y;
#else
  unsigned row=y;
#endif
  assert(fwrite(pixels+((size_t)row*W+x)*4,1,3,f)==3);
 }assert(!fclose(f));
}
int main(int argc,char**argv){
 pixels=malloc(W*H*4u);assert(pixels);
#ifdef PLZ_TEST_GPU_FOCUS
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cf;EGLint n=0;
 const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,attr,&cf,1,&n)&&n);
 const EGLint dims[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface surf=eglCreatePbufferSurface(d,cf,dims);EGLContext c=eglCreateContext(d,cf,EGL_NO_CONTEXT,ctx);assert(surf!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,surf,surf,c));PlzGpuPaint*g=plz_gpu_paint_new();assert(g);PlzPaint paint=plz_gpu_paint_callbacks(g);
#else
 PlzRaster raster;assert(plz_raster_init(&raster,pixels,W*4,W,H));PlzPaint paint=plz_raster_paint(&raster);
#endif
 for(unsigned i=0;i<500;i++){unsigned k=i%12;entries[i]=(PlzVisualEntry){.name=names[k],.kind=k==2||k>=10?"Virtual folder":"Built-in app",.symbol=symbols[k],.icon_color=0x337ce5+i*1303,.folder_shape=k==2||k>=10?1:0,.favourite=i==0};}
 /* Non-proprietary synthetic covers with strong color boundaries: assert
  * actual source samples and undistorted centered letterboxing. */
 for(unsigned y=0;y<40;y++)for(unsigned x=0;x<80;x++){uint8_t*q=horizontal+4*(80*y+x);q[0]=x<40?255:0;q[1]=x<40?0:255;q[2]=0;q[3]=255;}
 for(unsigned y=0;y<80;y++)for(unsigned x=0;x<40;x++){uint8_t*q=vertical+4*(40*y+x);q[0]=0;q[1]=y<40?0:255;q[2]=255;q[3]=255;}
 for(unsigned n=0;n<64*64;n++){uint8_t*q=square+4*n;q[0]=255;q[1]=165;q[2]=0;q[3]=255;}
 entries[0]=(PlzVisualEntry){.name="Landscape fixture",.kind="Synthetic image",.icon_color=0x304050,.icon_rgba=horizontal,.icon_w=80,.icon_h=40};
 entries[1]=(PlzVisualEntry){.name="Portrait fixture",.kind="Synthetic image",.icon_color=0x304050,.icon_rgba=vertical,.icon_w=40,.icon_h=80};
 entries[3]=(PlzVisualEntry){.name="Square fixture",.kind="Synthetic image",.icon_color=0x304050,.icon_rgba=square,.icon_w=64,.icon_h=64};
#ifdef PLZ_TEST_GPU_FOCUS
 assert(plz_gpu_image_register(g,horizontal,80,40,1)&&plz_gpu_image_register(g,vertical,40,80,2)&&plz_gpu_image_register(g,square,64,64,3));
#endif
 PlzHomeToolbar tb;plz_home_toolbar_defaults(&tb);PlzLibrary*lib=plz_library_new(32);assert(lib);
 assert(plz_entry_discover(lib,"sdmc:/switch/demo.nro","My custom Homebrew app",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_home_toolbar_app(&tb,PLZ_SWITCH_2,7,lib,"sdmc:/switch/demo.nro")==PLZ_OK);
 assert(plz_home_toolbar_icon(&tb,PLZ_SWITCH_2,7,PLZ_SYS_STAR)==PLZ_OK);
 assert(plz_home_toolbar_move(&tb,PLZ_SWITCH_2,7,-1)==PLZ_OK);
 const unsigned counts[]={1,10,500};unsigned cases=0;
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned dark=0;dark<2;dark++)for(unsigned k=0;k<3;k++)for(unsigned toolbar=0;toolbar<2;toolbar++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,counts[k],k==2?498:0,&l));PlzToolbarPresentation t;
  if(toolbar){plz_home_toolbar_present(&tb,(PlzStyle)st,lib,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;for(unsigned i=0;i<t.count;i++){PlzRect r=t.slot[i].rect;assert(plz_home_toolbar_hit_layout(&tb,&l,r.x+r.w/2,r.y+r.h/2)==(int)i);bool back=false;assert(plz_home_toolbar_step_layout(&tb,&l,i,st==PLZ_3DS?0:1,st==PLZ_3DS?1:0,&back)==(i+1)%t.count&&!back);}}
  l.dock_focus=k!=0;l.dock_selected=toolbar?t.count-1:plz_dock_count((PlzStyle)st)-1;l.category="Home";
  int dir;assert(plz_menu_page_touch(&l,l.page_next.x+2,l.page_next.y+2,W,H,&dir)==(l.start+l.visible<l.count));if(l.start+l.visible<l.count)assert(dir==1);assert(plz_menu_page_touch(&l,l.page_prev.x+2,l.page_prev.y+2,W,H,&dir)==(l.start>0));if(l.start)assert(dir==-1);size_t item;assert(plz_menu_touch(&l,l.tiles[0].x+20,l.tiles[0].y+20,W,H,&item)&&item==l.start);
  PlzCustomColors pal={0};if(dark){pal.mask=(1u<<PLZ_COLOR_COUNT)-1;pal.color[PLZ_BG]=0x202126;pal.color[PLZ_SURFACE]=0x32353e;pal.color[PLZ_TEXT]=0xf4f5f7;pal.color[PLZ_MUTED]=0x9ca7b7;pal.color[PLZ_ACCENT]=0x5ca7ff;}
#ifdef PLZ_TEST_GPU_FOCUS
  assert(plz_gpu_begin(g,W,H,0));
#else
  plz_raster_clear(&raster,0);
#endif
  plz_menu_paint_status(&l,&pal,entries,counts[k],&paint,"21:05","Fri Jan 1","Battery 78%");
#ifdef PLZ_TEST_GPU_FOCUS
  PlzGpuStats stats=plz_gpu_end(g);assert(!stats.error&&!stats.dropped&&!stats.glyph_deferred);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);
#endif
  if(st==PLZ_SWITCH_2&&k==1){PlzRect a=l.tiles[0],b=l.tiles[1],z=l.tiles[3];unsigned ax=a.x+a.w/2,ay=a.y+a.h/2,bx=b.x+b.w/2,by=b.y+b.h/2,zx=z.x+z.w/2,zy=z.y+z.h/2;
   assert(rgb(ax-40,ay)==0xff0000&&rgb(ax+40,ay)==0x00ff00&&rgb(ax,ay-65)==0x304050);
   assert(rgb(bx,by-40)==0x0000ff&&rgb(bx,by+40)==0x00ffff&&rgb(bx-65,by)==0x304050);
   assert(rgb(zx-70,zy)==0xffa500&&rgb(zx+70,zy)==0xffa500);
  }
  printf("%u %u %u %u %016llx\n",st,dark,counts[k],toolbar,(unsigned long long)hash());
  if(argc>1&&st==PLZ_SWITCH_2)save(argv[1],st,counts[k],dark,toolbar);
  cases++;
 }
 printf("PASS %u real menu layouts / hitboxes / page controls\n",cases);
#ifdef PLZ_TEST_GPU_FOCUS
 plz_gpu_paint_free(g);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,surf);eglTerminate(d);
#endif
 plz_library_free(lib);free(pixels);return 0;
}
