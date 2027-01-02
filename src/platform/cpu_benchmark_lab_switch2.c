/* SPDX-License-Identifier: ISC — optional serial CPU raster comparison only. */
#include <switch.h>
#include "raster.h"
#include "lab_benchmark.h"
#ifndef __SWITCH2__
#error "Build with official Switch 2 libounce"
#endif
int main(void){
 NWindow*w=nwindowGetDefault();if(!w)return 1;Framebuffer fb={0};unsigned width=1920,height=1080;
 if(R_FAILED(framebufferCreate(&fb,w,width,height,PIXEL_FORMAT_RGBA_8888,2))){width=1280;height=720;if(R_FAILED(framebufferCreate(&fb,w,width,height,PIXEL_FORMAT_RGBA_8888,2)))return 2;}
 if(R_FAILED(framebufferMakeLinear(&fb))){framebufferClose(&fb);return 3;}
 PlzLabFixture*f=plz_lab_fixture_new();if(!f){framebufferClose(&fb);return 4;}
 PlzLabBenchmark b={0};PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);int rc=0;
 while(appletMainLoop()){
  padUpdate(&pad);u64 keys=padGetButtonsDown(&pad);if(keys&HidNpadButton_Plus)break;
  if(keys&HidNpadButton_B){if(plz_lab_running(&b))plz_lab_cancel(&b);else b.phase=PLZ_LAB_IDLE;}
  else if((keys&HidNpadButton_A)&&!plz_lab_running(&b))plz_lab_start(&b);
  u32 stride=0;void*pix=framebufferBegin(&fb,&stride);if(!pix){rc=5;break;}
  PlzRaster r;bool ok=plz_raster_init(&r,pix,stride,(int)width,(int)height),running=plz_lab_running(&b);
  if(ok){plz_raster_clear(&r,0x101010);PlzPaint paint=plz_raster_paint(&r);if(running)ok=plz_lab_scene_paint(f,&b,&paint,"CPU raster serial",(int)width,(int)height);else plz_lab_result_paint(&b,&paint,"CPU raster serial",(int)width,(int)height);}
  framebufferEnd(&fb);if(!ok){rc=6;break;}
  if(running)(void)plz_lab_presented(&b,armTicksToNs(armGetSystemTick()));
 }
 plz_lab_fixture_free(f);framebufferClose(&fb);return rc;
}
