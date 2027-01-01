/* Host-only recording callbacks; real application/session/raster executes. */
#include "switch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static NWindow win;
static unsigned loops,begins,ends,loads;
static int mode(const char*s){const char*p=getenv("PLZ_GRAPHICS_TEST");return p&&!strcmp(p,s);}
NWindow*nwindowGetDefault(void){return mode("windowfail")?NULL:&win;}
Result framebufferCreate(Framebuffer*f,NWindow*w,u32 width,u32 height,u32 format,u32 n){
 assert(w==&win&&format==PIXEL_FORMAT_RGBA_8888&&n==2);
 if(mode("createfail"))return 1;
 f->width=width;f->height=height;f->stride=width*4+32;f->ready=true;return 0;
}
Result framebufferMakeLinear(Framebuffer*f){
 assert(f->ready);if(mode("linearfail"))return 1;
 f->pixels=malloc((size_t)f->stride*f->height);assert(f->pixels);f->linear=true;return 0;
}
void*framebufferBegin(Framebuffer*f,u32*s){
 assert(f->ready&&f->linear&&!f->in_frame);if(mode("beginfail"))return NULL;
 f->in_frame=true;memset(f->pixels,0x5a,(size_t)f->stride*f->height);
 *s=f->stride;begins++;return f->pixels;
}
void framebufferEnd(Framebuffer*f){
 assert(f->in_frame);f->in_frame=false;ends++;
 unsigned char*p=f->pixels;
 assert(p[3]==255);
 for(u32 y=0;y<f->height;y++)for(u32 x=f->width*4;x<f->stride;x++)assert(p[(size_t)y*f->stride+x]==0x5a);
}
void framebufferClose(Framebuffer*f){
 assert(f->ready&&!f->in_frame&&begins==ends);
 printf("HOST_GRAPHICS_CLOSE begins=%u ends=%u loads=%u\n",begins,ends,loads);
 free(f->pixels);f->ready=false;
}
void padConfigureInput(unsigned n,unsigned styles){assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtonsDown(PadState*p){
 if(mode("launch"))return p->frame==8?HidNpadButton_A:0;
 if(mode("org")){
  if(p->frame==7)return HidNpadButton_Minus;
  if(p->frame==8||p->frame==9)return HidNpadButton_A;
  if(p->frame==10||p->frame==11)return HidNpadButton_Plus;
  if(p->frame==12)return HidNpadButton_Up;
  if(p->frame==13)return HidNpadButton_A;
  return 0;
 }
 if(p->frame==10)return HidNpadButton_Plus;
 if(p->frame==11)return HidNpadButton_Up;
 if(p->frame==12)return HidNpadButton_A;
 if(mode("updates")){
  if(p->frame==1)return HidNpadButton_Plus;
  if(p->frame==2||p->frame==4)return HidNpadButton_Down;
  if(p->frame==3)return HidNpadButton_A;
  if(p->frame==5)return HidNpadButton_X;
  if(p->frame==6||p->frame==7)return HidNpadButton_B;
  return 0;
 }
 if(mode("library")){
  if(p->frame==7||p->frame==9)return HidNpadButton_B;
  if(p->frame==8)return HidNpadButton_X;
  return 0;
 }
 if(p->frame==1)return HidNpadButton_R;
 if(p->frame==2)return HidNpadButton_Plus;
 if(p->frame==3)return HidNpadButton_A;
 if(p->frame==4)return HidNpadButton_Right;
 if(p->frame==5)return mode("cancel")?HidNpadButton_B:HidNpadButton_A;
 if(p->frame==6)return HidNpadButton_B;
 return 0;
}
bool appletMainLoop(void){return ++loops<=14;}
bool envHasNextLoad(void){return mode("launch");}
Result envSetNextLoad(const char*p,const char*a){
 assert(mode("launch"));assert(!strcmp(p,"sdmc:/switch/test.nro"));
 assert(!strcmp(a,"\"sdmc:/switch/test.nro\""));loads++;return 0;
}
