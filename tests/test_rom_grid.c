/* SPDX-License-Identifier: ISC — host-only synthetic metadata browsing. */
#define _POSIX_C_SOURCE 200809L
#include "rom_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef PLZ_TEST_GPU_CONSOLE_ART
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
static uint8_t bytes[W*H*4];static unsigned cover,mark,layouts,other;static char detail[PLZ_ROM_TITLE_CAP+1];
static void nr(void*c,PlzRect r,int radius,uint32_t color){(void)c;(void)radius;(void)color;assert(r.w>0&&r.h>0&&r.x>=0&&r.y>=0&&r.x+r.w<=W&&r.y+r.h<=H);}
static void nt(void*c,PlzRect r,int f,uint32_t color,PlzTextAlign a,const char*s){(void)c;(void)color;(void)a;assert(r.w>0&&r.h>0&&r.x>=0&&r.y>=0&&r.x+r.w<=W&&r.y+r.h<=H&&f>0&&f<=r.h);if(!strcmp(s,"Cover unavailable"))cover++;if(!strcmp(s,"ZL List view"))layouts++;if(r.x==814&&r.y>=126&&r.y<210){size_t n=strlen(detail),k=strlen(s);assert(n+k+2<sizeof detail);if(n)detail[n++]=' ';memcpy(detail+n,s,k+1);}if(!strcmp(s,"Header recognized")||!strcmp(s,"Recognized"))other++;}
static void ni(void*c,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){(void)c;(void)r;(void)radius;assert(plz_polished_art_index(rgba,w,h)>=(int)PLZ_POLISHED_ART_COUNT);mark++;}
typedef struct{PlzPaint base;unsigned pct;} ScaledPaint;
static void ar(void*c,PlzRect r,int radius,uint32_t color){ScaledPaint*v=c;v->base.rect(v->base.ctx,r,radius,color);}
static void at(void*c,PlzRect r,int font,uint32_t color,PlzTextAlign a,const char*t){ScaledPaint*v=c;int px=font*(int)v->pct/100;if(px>r.h)px=r.h;v->base.text(v->base.ctx,r,px,color,a,t);}
static void ai(void*c,PlzRect r,int radius,const uint8_t*data,unsigned w,unsigned h){ScaledPaint*v=c;v->base.image(v->base.ctx,r,radius,data,w,h);}
static uint64_t hash(void){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<sizeof bytes;i++)h=(h^bytes[i])*UINT64_C(1099511628211);return h;}
static void write_ppm(const char*dir,const char*renderer,unsigned st,unsigned dark,unsigned large){if(!dir)return;char p[512];snprintf(p,sizeof p,"%s/%s-%u-%u-%u.ppm",dir,renderer,st,dark,large);FILE*f=fopen(p,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){unsigned row=!strcmp(renderer,"gpu")?H-1-y:y;assert(fwrite(bytes+4u*((size_t)row*W+x),1,3,f)==3);}assert(!fclose(f));}
static void fixture(const char*root,const char*name){char path[512];snprintf(path,sizeof path,"%s/roms/%s.nes",root,name);FILE*f=fopen(path,"wb");assert(f);uint8_t h[16]={0};memcpy(h,"NES\x1a",4);h[4]=1;assert(fwrite(h,1,sizeof h,f)==sizeof h&&fseeko(f,16399,SEEK_SET)==0&&fputc(0,f)!=EOF&&fclose(f)==0);}
int main(int argc,char**argv){
 char root[]="/tmp/plz-rom-grid-XXXXXX",path[512];assert(mkdtemp(root));snprintf(path,sizeof path,"%s/roms",root);assert(!mkdir(path,0700));
 const char*names[]={"A Synthetic collection of original test metadata","B Demo","C Example","D Sample","E Fixture","F Library","G Preview","H Archive","I 日本語のゲームコレクション"};for(unsigned i=0;i<sizeof names/sizeof*names;i++)fixture(root,names[i]);
 PlzRomCatalog*c=plz_rom_catalog_new(root,NULL,0,100);PlzRomPreferences*p=plz_rom_preferences_new();PlzRomView*v=plz_rom_view_new(c,p);assert(c&&p&&v);PlzRomScanState state;while((state=plz_rom_catalog_step(c,3))==PLZ_ROMSCAN_ACTIVE)assert(plz_rom_view_sync(v,state));assert(plz_rom_view_sync(v,state)&&state==PLZ_ROMSCAN_DONE);
 assert(plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_count(v)==9);
 assert(plz_rom_view_command(v,PLZ_ROM_VIEW_LAYOUT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_grid(v));
 PlzPaint trace={nr,nt,NULL,ni};plz_rom_view_paint(v,&trace,PLZ_SWITCH_2,NULL);assert(cover==6&&mark==6&&layouts==1&&other>=6&&!strcmp(detail,names[0]));
 assert(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==6);
 assert(plz_rom_view_touch(v,540,130)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==8);assert(plz_rom_view_command(v,PLZ_ROM_VIEW_RIGHT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==8);
 assert(plz_rom_view_touch(v,900,640)==PLZ_ROM_VIEW_CHANGED&&!plz_rom_view_grid(v)&&plz_rom_view_index(v)==8);
 assert(plz_rom_view_touch(v,900,640)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_grid(v)&&plz_rom_view_index(v)==8);
 assert(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_PREV)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==2);assert(plz_rom_view_touch(v,45,130)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==0);
 PlzRaster rb;assert(plz_raster_init(&rb,bytes,W*4,W,H));PlzPaint paint=plz_raster_paint(&rb);
#ifdef PLZ_TEST_GPU_CONSOLE_ART
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cf;EGLint n=0;
 const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,attr,&cf,1,&n)&&n);
 const EGLint dims[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface surf=eglCreatePbufferSurface(d,cf,dims);EGLContext cx=eglCreateContext(d,cf,EGL_NO_CONTEXT,ctx);assert(surf!=EGL_NO_SURFACE&&cx!=EGL_NO_CONTEXT&&eglMakeCurrent(d,surf,surf,cx));PlzGpuPaint*g=plz_gpu_paint_new();assert(g);PlzPaint gp=plz_gpu_paint_callbacks(g);unsigned uploads=0;
#endif
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned dark=0;dark<2;dark++)for(unsigned large=0;large<2;large++){
  PlzCustomColors pal={0};assert(plz_custom_color_set(&pal,PLZ_BG,dark?"#202631":"#EDF3FA"));assert(plz_custom_color_set(&pal,PLZ_SURFACE,dark?"#303846":"#FFFFFF"));assert(plz_custom_color_set(&pal,PLZ_TEXT,dark?"#FFFFFF":"#202B39"));
  ScaledPaint sc={paint,large?140u:100u};PlzPaint cp={ar,at,&sc,ai};plz_rom_view_paint(v,&cp,(PlzStyle)st,&pal);uint64_t before=hash();write_ppm(argc>1?argv[1]:NULL,"cpu",st,dark,large);
#ifdef PLZ_TEST_GPU_CONSOLE_ART
  ScaledPaint sg={gp,large?140u:100u};PlzPaint gpu_p={ar,at,&sg,ai};assert(plz_gpu_begin(g,W,H,0));plz_rom_view_paint(v,&gpu_p,(PlzStyle)st,&pal);PlzGpuStats gs=plz_gpu_end(g);assert(!gs.error&&!gs.dropped&&!gs.glyph_deferred);uploads+=gs.uploads;glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,bytes);assert(glGetError()==GL_NO_ERROR);uint64_t gb=hash();write_ppm(argc>1?argv[1]:NULL,"gpu",st,dark,large);
#endif
  assert(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==6);plz_rom_view_paint(v,&cp,(PlzStyle)st,&pal);assert(hash()!=before);
#ifdef PLZ_TEST_GPU_CONSOLE_ART
  assert(plz_gpu_begin(g,W,H,0));plz_rom_view_paint(v,&gpu_p,(PlzStyle)st,&pal);gs=plz_gpu_end(g);assert(!gs.error&&!gs.dropped&&!gs.glyph_deferred&&!gs.uploads);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,bytes);assert(hash()!=gb);
#endif
  assert(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_PREV)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==0);
 }
#ifdef PLZ_TEST_GPU_CONSOLE_ART
 assert(uploads==1);plz_gpu_paint_free(g);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,cx);eglDestroySurface(d,surf);eglTerminate(d);
#endif
 plz_rom_view_free(v);plz_rom_preferences_free(p);plz_rom_catalog_free(c);for(unsigned i=0;i<sizeof names/sizeof*names;i++){snprintf(path,sizeof path,"%s/roms/%s.nes",root,names[i]);struct stat info;assert(!stat(path,&info)&&info.st_size==16400);assert(!unlink(path));}snprintf(path,sizeof path,"%s/roms",root);assert(!rmdir(path)&&!rmdir(root));
 puts("PASS 48 actual grid pages per renderer, 6 styles, light/dark 100/140%, controller and touch, honest absent artwork, no ROM file changes");
 return 0;
}
