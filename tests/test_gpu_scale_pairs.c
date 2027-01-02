/* SPDX-License-Identifier: ISC — host EGL/GLES FBO proof; synthetic menu. */
#define _POSIX_C_SOURCE 200809L
#include "gpu_scale.h"
#include "gpu_paint.h"
#include "home_toolbar.h"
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
static uint8_t icon[16]={230,80,40,255,40,170,230,255,120,190,70,255,230,210,90,255};
static PlzVisualEntry entries[15];static PlzHomeToolbar toolbar;
static const char*names[]={"File Manager","Audio Studio","Workshop","Clock","Retro Library","System Tools","Puzzle Lab","Photo Gallery","Network Tools","Calculator","Diagnostics","Controller Test","Sandbox","Offline Notes","Theme Preview"};
static void scene(PlzGpuPaint*p,PlzStyle st,bool glyph_test){PlzPaint paint=plz_gpu_paint_callbacks(p);if(glyph_test){paint.rect(paint.ctx,(PlzRect){40,40,100,100},0,0x228844);paint.rect(paint.ctx,(PlzRect){1140,580,100,100},0,0x2277cc);paint.text(paint.ctx,(PlzRect){240,175,780,35},18,0xffffff,PLZ_TEXT_LEFT,"Small 18 px: Library Settings / Open applications");paint.text(paint.ctx,(PlzRect){240,235,780,42},24,0xffffff,PLZ_TEXT_LEFT,"24 px: Experimental menu scaling • Łódź");paint.text(paint.ctx,(PlzRect){240,300,780,55},32,0xffffff,PLZ_TEXT_LEFT,"32 px: Synthetic interface sample");return;}PlzMenuLayout layout;assert(plz_menu_layout(st,15,2,&layout));PlzToolbarPresentation dock;plz_home_toolbar_present(&toolbar,st,NULL,&dock);layout.toolbar=&dock;plz_menu_paint(&layout,NULL,entries,15,&paint);}
static uint8_t*read_pixels(int w,int h){uint8_t*b=malloc((size_t)w*h*4);assert(b);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,b);assert(glGetError()==GL_NO_ERROR);return b;}
static const uint8_t*at(const uint8_t*b,int w,int h,int x,int y){return b+((size_t)(h-1-y)*w+x)*4;}
static double milliseconds(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec*1000.0+t.tv_nsec/1000000.0;}

static void pair_frame(PlzGpuScale*s,PlzGpuPaint*p,bool scale,int iw,int ih,int ow,int oh,bool glyph,PlzGpuScaleInfo*out){
 PlzGpuScaleProfile profile=PLZ_SCALE_PROFILE_NATIVE;bool mismatch=false;
 if(scale){if(iw==1280&&ih==720&&ow==1920&&oh==1080)profile=PLZ_SCALE_PROFILE_720_1080;else if(iw==1920&&ih==1080&&ow==2560&&oh==1440)profile=PLZ_SCALE_PROFILE_1080_1440;else if(iw==1920&&ih==1080&&ow==3840&&oh==2160)profile=PLZ_SCALE_PROFILE_1080_2160;else profile=PLZ_SCALE_PROFILE_720_1080;}
 assert(plz_gpu_scale_begin_profile(s,profile,ow,oh,0x14202c,out,&mismatch));assert(plz_gpu_begin(p,out->render_w,out->render_h,0x14202c));scene(p,PLZ_SWITCH_2,glyph);PlzGpuStats stats=plz_gpu_end(p);assert(!stats.error&&!stats.dropped);assert(plz_gpu_scale_finish(s,scale?0.25f:0));
}
static void marker(const uint8_t*b,int w,int h,int sx,int sy,unsigned r,unsigned g,unsigned blue){const uint8_t*q=at(b,w,h,sx*w/1280,sy*h/720);assert(abs((int)q[0]-(int)r)<=1&&abs((int)q[1]-(int)g)<=1&&abs((int)q[2]-(int)blue)<=1);}
int main(void){
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);const EGLint surf[]={EGL_WIDTH,3840,EGL_HEIGHT,2160,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface e=eglCreatePbufferSurface(d,cfg,surf);EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,ctx);assert(e!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,e,e,c));printf("Host GLES renderer: %s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));PlzGpuPaint*p=plz_gpu_paint_new();PlzGpuScale*s=plz_gpu_scale_new();assert(p&&s);plz_home_toolbar_defaults(&toolbar);assert(plz_gpu_image_register(p,icon,2,2,1));for(unsigned i=0;i<15;i++)entries[i]=(PlzVisualEntry){names[i],"Synthetic local sample",0x7393b0,"GPU",false,icon,2,2,0};
 GLint maximum=0,viewport[2]={0};glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maximum);glGetIntegerv(GL_MAX_VIEWPORT_DIMS,viewport);printf("GL_MAX_TEXTURE_SIZE=%d viewport=%dx%d\n",maximum,viewport[0],viewport[1]);
 const int pairs[][4]={{1280,720,1920,1080},{1920,1080,2560,1440},{1920,1080,3840,2160}};PlzGpuScaleInfo info;
 for(unsigned k=0;k<3;k++){
  const int iw=pairs[k][0],ih=pairs[k][1],ow=pairs[k][2],oh=pairs[k][3];
  const EGLint size[]={EGL_WIDTH,ow,EGL_HEIGHT,oh,EGL_NONE};EGLSurface next=eglCreatePbufferSurface(d,cfg,size);assert(next!=EGL_NO_SURFACE&&eglMakeCurrent(d,next,next,c)&&eglDestroySurface(d,e));e=next;
  pair_frame(s,p,false,iw,ih,ow,oh,true,&info);uint8_t*a=read_pixels(ow,oh);
  pair_frame(s,p,true,iw,ih,ow,oh,true,&info);assert(!info.fallback&&info.active==PLZ_GPU_SCALE_EXPLICIT&&info.render_w==iw&&info.render_h==ih);uint8_t*b=read_pixels(ow,oh);
  marker(a,ow,oh,90,90,34,136,68);marker(b,ow,oh,90,90,34,136,68);marker(a,ow,oh,1190,630,34,119,204);marker(b,ow,oh,1190,630,34,119,204);marker(b,ow,oh,10,10,20,32,44);
  size_t changed=0,intersection=0,union_=0,ink[2]={0};uint64_t total=0;for(int y=0;y<oh;y++)for(int x=0;x<ow;x++){size_t q=((size_t)y*ow+x)*4;unsigned delta=0;for(unsigned i=0;i<3;i++)delta+=(unsigned)abs((int)a[q+i]-(int)b[q+i]);if(delta)changed++;total+=delta;if(x>=240*ow/1280&&x<1020*ow/1280&&y>=oh-335*oh/720&&y<oh-175*oh/720){bool aa=a[q]>=160,bb=b[q]>=160;ink[0]+=aa;ink[1]+=bb;intersection+=aa&&bb;union_+=aa||bb;}}
  assert(union_&&ink[0]&&ink[1]&&changed);printf("%dx%d -> %dx%d (actual FBO), %.2f MiB, glyph IoU %.3f ink %.3f, diff pixels %zu / %zu, mean RGB channel error %.4f\n",iw,ih,ow,oh,(double)info.offscreen_bytes/1048576.,(double)intersection/union_,(double)ink[1]/ink[0],changed,(size_t)ow*oh,(double)total/(3*(size_t)ow*oh));free(a);free(b);
  double rounds[2][3];for(unsigned r=0;r<3;r++)for(unsigned order=0;order<2;order++){unsigned scale=(r+order)%2;for(unsigned w=0;w<2;w++)pair_frame(s,p,scale,iw,ih,ow,oh,false,&info);glFinish();double start=milliseconds();for(unsigned i=0;i<8;i++)pair_frame(s,p,scale,iw,ih,ow,oh,false,&info);glFinish();rounds[scale][r]=(milliseconds()-start)/8.;}
  for(unsigned i=0;i<2;i++)for(unsigned a=0;a<3;a++)for(unsigned b=a+1;b<3;b++)if(rounds[i][a]>rounds[i][b]){double z=rounds[i][a];rounds[i][a]=rounds[i][b];rounds[i][b]=z;}
  printf("full own-UI timing native %.3f [%.3f,%.3f] ms, scale + composite %.3f [%.3f,%.3f] ms\n",rounds[0][1],rounds[0][0],rounds[0][2],rounds[1][1],rounds[1][0],rounds[1][2]);fflush(stdout);
  for(unsigned other=PLZ_SCALE_PROFILE_720_1080;other<PLZ_SCALE_PROFILE_COUNT;other++)if(other!=PLZ_SCALE_PROFILE_720_1080+k){bool mismatch=false;assert(plz_gpu_scale_begin_profile(s,(PlzGpuScaleProfile)other,ow,oh,0x14202c,&info,&mismatch)&&mismatch&&info.fallback&&info.active==PLZ_GPU_SCALE_NATIVE&&!info.offscreen_bytes&&info.render_w==ow&&info.render_h==oh);assert(plz_gpu_scale_finish(s,0));}
 }
 /* Reject impossible output; fallback native for aspect/oversize source; no new target. */
 assert(!plz_gpu_scale_begin_pair(s,1280,720,5000,3000,0,&info));pair_frame(s,p,true,1280,720,1280,960,true,&info);assert(info.fallback&&info.active==PLZ_GPU_SCALE_NATIVE&&!info.offscreen_bytes);assert(plz_gpu_scale_begin_pair(s,maximum+1,720,1920,1080,0,&info)&&info.fallback&&info.active==PLZ_GPU_SCALE_NATIVE&&!info.offscreen_bytes);assert(plz_gpu_scale_finish(s,0));
 plz_gpu_scale_free(s);plz_gpu_paint_free(p);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,e);eglTerminate(d);puts("PASS exact 720p->1080p, 1080p->1440p, 1080p->2160p pairs with honest fallback; no physical output or external games");
}
