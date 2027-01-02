/* SPDX-License-Identifier: ISC */
/* Standalone host renderer test with synthetic, explicitly labelled HID fixture.
 * Link the real controller_status_switch2.c and existing controller fixture
 * compiled with main=controller_fixture_main, plz_theme_color=fixture_theme_color.
 * Optional PLZ_CONTROLLER_GPU uses a real Mesa GLES pbuffer. */
#include "controller_status_view.h"
#include "raster.h"
#include <switch.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef PLZ_CONTROLLER_GPU
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
static void ppm(const char*dir,const char*renderer,unsigned theme,unsigned kind,const uint8_t*data,bool flip){
 if(!dir)return;
 char path[512];snprintf(path,sizeof path,"%s/controller-%s-%u-%u.ppm",dir,renderer,theme,kind);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n1280 720\n255\n");for(unsigned y=0;y<720;y++){const uint8_t*r=data+(flip?719-y:y)*1280u*4;for(unsigned x=0;x<1280;x++)assert(fwrite(r+x*4,1,3,f)==3);}assert(!fclose(f));
}
static uint64_t hash(const uint8_t*data){uint64_t h=UINT64_C(14695981039346656037);for(unsigned n=0;n<1280u*720*4;n++){assert(n%4!=3||data[n]==255);h=(h^data[n])*UINT64_C(1099511628211);}return h;}
int main(int argc,char**argv){
 uint8_t*cpu=malloc(1280u*720*4),*gpu=malloc(1280u*720*4);assert(cpu&&gpu);PlzRaster r;assert(plz_raster_init(&r,cpu,1280*4,1280,720));PlzPaint paint=plz_raster_paint(&r);
#ifdef PLZ_CONTROLLER_GPU
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cf;EGLint n=0;
 const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,attr,&cf,1,&n)&&n);
 const EGLint dims[]={EGL_WIDTH,1280,EGL_HEIGHT,720,EGL_NONE},ctx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLSurface surf=eglCreatePbufferSurface(d,cf,dims);EGLContext c=eglCreateContext(d,cf,EGL_NO_CONTEXT,ctx);assert(surf!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,surf,surf,c));PlzGpuPaint*g=plz_gpu_paint_new();assert(g);PlzPaint gp=plz_gpu_paint_callbacks(g);printf("Host renderer: %s\n",glGetString(GL_RENDERER));
#endif
 const PlzControllerStyle kinds[]={PLZ_CTRL_FULL,PLZ_CTRL_HANDHELD,PLZ_CTRL_DUAL,PLZ_CTRL_LEFT,PLZ_CTRL_RIGHT,PLZ_CTRL_GC,PLZ_CTRL_EXTERNAL,PLZ_CTRL_GENERIC,PLZ_CTRL_UNKNOWN};unsigned frames=0;
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned k=0;k<sizeof kinds/sizeof *kinds;k++){
  PlzControllerStatusView v={.testing=true};v.input=(PlzControllerInput){.available=k!=8,.style=kinds[k],.left_known=k<4||k==5,.right_known=k<3||k==4||k==5,.buttons=HidNpadButton_B|HidNpadButton_L|HidNpadButton_Right|HidNpadButton_StickR,.sample_number=42,.lx=-12000,.ly=5000,.rx=100,.ry=22000};PlzControllerStatus s={.available=true};s.slot[0]=(PlzControllerSlot){.state=PLZ_CTRL_CONNECTED,.style=kinds[k],.main={true,false,3},.left={true,true,2},.right={true,false,4},.wired=true};
  plz_raster_clear(&r,0);plz_controller_view_paint(&v,&s,&paint,(PlzStyle)st,NULL);uint64_t before=hash(cpu);
  if(argc>1&&(k==0||k==1||k==3||k==7))ppm(argv[1],"cpu",st,k,cpu,false);
  v.input.buttons=0;v.input.lx=0;v.input.ry=0;plz_controller_view_paint(&v,&s,&paint,(PlzStyle)st,NULL);uint64_t after=hash(cpu);assert(k==8?before==after:before!=after);
#ifdef PLZ_CONTROLLER_GPU
  assert(plz_gpu_begin(g,1280,720,0));plz_controller_view_paint(&v,&s,&gp,(PlzStyle)st,NULL);PlzGpuStats gs=plz_gpu_end(g);assert(!gs.error&&!gs.dropped&&gs.quads>40&&!gs.uploads);glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,gpu);uint64_t gpu_before=hash(gpu);assert(glGetError()==GL_NO_ERROR);
  v.input.buttons=HidNpadButton_B|HidNpadButton_L|HidNpadButton_Right|HidNpadButton_StickR;v.input.lx=-12000;v.input.ry=22000;assert(plz_gpu_begin(g,1280,720,0));plz_controller_view_paint(&v,&s,&gp,(PlzStyle)st,NULL);gs=plz_gpu_end(g);assert(!gs.error&&!gs.dropped&&!gs.uploads);glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,gpu);assert(glGetError()==GL_NO_ERROR);assert(k==8?gpu_before==hash(gpu):gpu_before!=hash(gpu));
  if(argc>1&&(k==0||k==1||k==3||k==7))ppm(argv[1],"gpu",st,k,gpu,true);
#endif
  frames++;
 }
 printf("Controller rendered %u style/state pairs; live input visible, absent sample unchanged\n",frames);
#ifdef PLZ_CONTROLLER_GPU
 plz_gpu_paint_free(g);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,surf);eglTerminate(d);
#endif
 free(cpu);free(gpu);return 0;
}
