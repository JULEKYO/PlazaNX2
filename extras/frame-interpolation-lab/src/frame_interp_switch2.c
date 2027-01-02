/* SPDX-License-Identifier: ISC — optional synthetic laboratory, not launcher. */
#include <switch.h>
#include <EGL/egl.h>
#include <stdint.h>
#include <stdio.h>
#include "frame_interp_lab.h"
#include "frame_lab_hud.h"
#ifndef __SWITCH2__
#error "Build with official Switch 2 libounce/OunceVK"
#endif
int main(void){
 int rc=1;bool current=false,slab=false,known=true,grid=false,dirty=true;unsigned factor=1;PlzFrameLab lab={0};PlzFrameLabHud hud={0};PlzFrameCadence cadence={0};
 EGLDisplay d=EGL_NO_DISPLAY;EGLContext c=EGL_NO_CONTEXT;EGLSurface surface=EGL_NO_SURFACE;
 NWindow*w=nwindowGetDefault();if(!w)return 1;if(R_FAILED(nwindowSetDimensions(w,1280,720)))return 2;
 d=eglGetDisplay(EGL_DEFAULT_DISPLAY);if(d==EGL_NO_DISPLAY||!eglInitialize(d,NULL,NULL)||!eglBindAPI(EGL_OPENGL_ES_API))goto done;
 EGLConfig config;EGLint count=0;const EGLint cfg[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};
 if(!eglChooseConfig(d,cfg,&config,1,&count)||count<1)goto done;
 surface=eglCreateWindowSurface(d,config,(EGLNativeWindowType)(uintptr_t)w,NULL);if(surface==EGL_NO_SURFACE)goto done;
 const EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_NONE};c=eglCreateContext(d,config,EGL_NO_CONTEXT,attr);if(c==EGL_NO_CONTEXT||!eglMakeCurrent(d,surface,surface,c))goto done;current=true;
 EGLint width=0,height=0;if(!eglQuerySurface(d,surface,EGL_WIDTH,&width)||!eglQuerySurface(d,surface,EGL_HEIGHT,&height)||width<160||height<90||width>4096||height>4096||!eglSwapInterval(d,1))goto done;
 if(!plz_frame_lab_init(&lab,1280,720)||!plz_frame_hud_open(&hud))goto done;
 bool exact=width==1280&&height==720;
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);rc=0;
 uint64_t last=0,start=0,sum=0,worst=0,source_presents=0,generated_presents=0;unsigned periods=0;char timing[100]="MEASURING PRESENT INTERVALS";
 bool update=true;
 while(appletMainLoop()){
  padUpdate(&pad);u64 keys=padGetButtonsDown(&pad);if(keys&HidNpadButton_Plus)break;
  if(keys&HidNpadButton_A){factor=factor%3+1;dirty=true;}
  if(keys&HidNpadButton_B){factor=1;slab=false;known=true;grid=false;dirty=true;}
  if(keys&HidNpadButton_X){slab=!slab;dirty=true;}
  if(keys&HidNpadButton_Y){known=!known;dirty=true;}
  if(keys&HidNpadButton_ZL){grid=!grid;dirty=true;}
  bool static_view=grid||!exact;
  if(dirty){if(!plz_frame_cadence_reset(&cadence,factor,known,slab)){rc=3;break;}
   if(static_view&&(!plz_frame_lab_scene(&lab,324,0,slab)||!plz_frame_lab_blend(&lab)||!plz_frame_lab_compensate(&lab,324,0,known))){rc=3;break;}
   last=start=sum=worst=source_presents=generated_presents=0;periods=0;snprintf(timing,sizeof timing,"MEASURING PRESENT INTERVALS");update=true;dirty=false;
  }
  bool generated=false;
  if(static_view){if(!plz_frame_lab_present_grid(&lab,width,height)){rc=4;break;}}
  else{PlzFrameCadenceFrame frame;if(!plz_frame_cadence_step(&lab,&cadence,&frame)||!plz_frame_lab_present(&lab,frame.target,false,width,height)){rc=4;break;}generated=frame.generated;}
  if(update){
   char title[110],counts[110];
   if(static_view){snprintf(title,sizeof title,"OWN SYNTHETIC LAB | %s | ACTUAL %dX%d",exact?"STATIC COMPARISON":"SURFACE MISMATCH - STATIC ONLY",width,height);snprintf(counts,sizeof counts,"NO LIVE CADENCE | %s | %s",known?"KNOWN VECTOR":"UNKNOWN - FALLBACK",slab?"OCCLUDER":"CLEAN");}
   else{snprintf(title,sizeof title,"OWN SYNTHETIC LAB | %uX %s | ACTUAL %dX%d | %s",factor,factor==1?"NATIVE":"ATTEMPT CADENCE",width,height,known?(slab?"OCCLUDER":"CLEAN VECTOR"):"UNKNOWN - FALLBACK");snprintf(counts,sizeof counts,"SOURCE DRAWS %llu | SOURCE PRESENTS %llu | GENERATED PRESENTS %llu",(unsigned long long)cadence.rendered,(unsigned long long)source_presents,(unsigned long long)generated_presents);}
   if(!plz_frame_hud_update(&hud,title,counts,timing,"A MODE  B NATIVE  X SLAB  Y VECTOR  ZL GRID  + EXIT | OWN SCENE ONLY")){rc=4;break;}update=false;
  }
  if(!plz_frame_hud_present(&hud,width,height)||!eglSwapBuffers(d,surface)){rc=4;break;}
  if(!static_view){if(generated)generated_presents++;else source_presents++;}
  uint64_t now=armGetSystemTick();if(last){uint64_t ns=armTicksToNs(now-last);sum+=ns;if(ns>worst)worst=ns;periods++;}else start=now;last=now;
  if(periods&&sum&&armTicksToNs(now-start)>=1000000000u){snprintf(timing,sizeof timing,"ACTUAL PRESENT %.1F FPS | MEAN %.2F MS WORST %.2F MS | GENERATED ARE ATTEMPTS",(double)periods*1e9/sum,(double)sum/periods/1e6,(double)worst/1e6);sum=worst=0;periods=0;start=now;update=true;}
 }
done:
 if(current){plz_frame_hud_close(&hud);plz_frame_lab_close(&lab);}
 if(d!=EGL_NO_DISPLAY){eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(c!=EGL_NO_CONTEXT)eglDestroyContext(d,c);if(surface!=EGL_NO_SURFACE)eglDestroySurface(d,surface);eglTerminate(d);}
 return rc;
}
