/* SPDX-License-Identifier: ISC — optional synthetic laboratory, not launcher. */
#include <switch.h>
#include <EGL/egl.h>
#include <stdint.h>
#include "frame_interp_lab.h"
#ifndef __SWITCH2__
#error "Build with official Switch 2 libounce/OunceVK"
#endif
int main(void){
 int rc=1;bool current=false,slab=false,known=true,edge=false,dirty=true;PlzFrameLab lab={0};
 EGLDisplay d=EGL_NO_DISPLAY;EGLContext c=EGL_NO_CONTEXT;EGLSurface surface=EGL_NO_SURFACE;
 NWindow*w=nwindowGetDefault();if(!w)return 1;if(R_FAILED(nwindowSetDimensions(w,1280,720)))return 2;
 d=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(d==EGL_NO_DISPLAY||!eglInitialize(d,NULL,NULL)||!eglBindAPI(EGL_OPENGL_ES_API))goto done;
 EGLConfig config;EGLint count=0;const EGLint cfg[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 if(!eglChooseConfig(d,cfg,&config,1,&count)||count<1)goto done;
 surface=eglCreateWindowSurface(d,config,(EGLNativeWindowType)(uintptr_t)w,NULL);if(surface==EGL_NO_SURFACE)goto done;
 const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_NONE};c=eglCreateContext(d,config,EGL_NO_CONTEXT,attr);if(c==EGL_NO_CONTEXT||!eglMakeCurrent(d,surface,surface,c))goto done;current=true;
 EGLint width=0,height=0;if(!eglQuerySurface(d,surface,EGL_WIDTH,&width)||!eglQuerySurface(d,surface,EGL_HEIGHT,&height)||width<160||height<90||width>4096||height>4096||!eglSwapInterval(d,1))goto done;
 if(!plz_frame_lab_init(&lab,1280,720))goto done;
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);rc=0;
 while(appletMainLoop()){
  padUpdate(&pad);u64 keys=padGetButtonsDown(&pad);if(keys&HidNpadButton_Plus)break;
  if(keys&HidNpadButton_X){slab=!slab;dirty=true;}
  if(keys&HidNpadButton_Y){known=!known;dirty=true;}
  if(keys&HidNpadButton_A){edge=!edge;dirty=true;}
  if(keys&HidNpadButton_B){slab=false;known=true;edge=false;dirty=true;}
  if(dirty){int dx=edge?-640:320;if(!plz_frame_lab_scene(&lab,dx,0,slab)||!plz_frame_lab_blend(&lab)||!plz_frame_lab_compensate(&lab,dx,0,known)){rc=3;break;}dirty=false;}
  if(!plz_frame_lab_present_grid(&lab,width,height)||!eglSwapBuffers(d,surface)){rc=4;break;}
 }
done:
 if(current)plz_frame_lab_close(&lab);
 if(d!=EGL_NO_DISPLAY){eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(c!=EGL_NO_CONTEXT)eglDestroyContext(d,c);if(surface!=EGL_NO_SURFACE)eglDestroySurface(d,surface);eglTerminate(d);}
 return rc;
}
