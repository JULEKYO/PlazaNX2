/* SPDX-License-Identifier: ISC — original simple bitmap glyphs, own lab only. */
#include "frame_lab_hud.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define HW 640
#define HH 40
static const uint8_t alphabet[26][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,14},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},{1,1,1,1,17,17,14},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
static const uint8_t digits[10][7]={{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
static unsigned bits(char ch,unsigned y){
 if(ch>='a'&&ch<='z')ch=(char)(ch-'a'+'A');
 if(ch>='A'&&ch<='Z')return alphabet[ch-'A'][y];
 if(ch>='0'&&ch<='9')return digits[ch-'0'][y];
 if(ch=='.')return y==6?4:0;
 if(ch==':')return y==2||y==5?4:0;
 if(ch=='-')return y==3?31:0;
 if(ch=='+')return y==3?31:y==2||y==4?4:0;
 if(ch=='/')return 1u<<(y*4/6);
 if(ch=='|')return 4;
 return 0;
}
static void line(uint8_t*p,const char*s,unsigned y,uint8_t r,uint8_t g,uint8_t b){
 if(!s)return;
 for(unsigned i=0;s[i]&&i<105;i++)for(unsigned j=0;j<7;j++)for(unsigned k=0;k<5;k++)if(bits(s[i],j)&(16u>>k)){size_t q=((size_t)(HH-1-y-j)*HW+5+i*6+k)*4;p[q]=r;p[q+1]=g;p[q+2]=b;}
}
bool plz_frame_hud_open(PlzFrameLabHud*h){
 if(!h)return false;
 *h=(PlzFrameLabHud){0};glGenTextures(1,&h->texture);glBindTexture(GL_TEXTURE_2D,h->texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,HW,HH,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);glGenFramebuffers(1,&h->fbo);glBindFramebuffer(GL_FRAMEBUFFER,h->fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,h->texture,0);
 bool ok=h->texture&&h->fbo&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glGetError()==GL_NO_ERROR;glBindFramebuffer(GL_FRAMEBUFFER,0);if(!ok)plz_frame_hud_close(h);return ok;
}
void plz_frame_hud_close(PlzFrameLabHud*h){if(!h)return;glBindFramebuffer(GL_FRAMEBUFFER,0);if(h->fbo)glDeleteFramebuffers(1,&h->fbo);if(h->texture)glDeleteTextures(1,&h->texture);*h=(PlzFrameLabHud){0};}
bool plz_frame_hud_update(PlzFrameLabHud*h,const char*a,const char*b,const char*c,const char*d){
 if(!h||!h->texture)return false;
 uint8_t*p=malloc(HW*HH*4u);if(!p)return false;
 for(size_t i=0;i<HW*HH*4u;i+=4){p[i]=16;p[i+1]=26;p[i+2]=42;p[i+3]=255;}
 line(p,a,2,116,227,255);line(p,b,12,255,255,255);line(p,c,22,222,230,242);line(p,d,32,185,208,235);
 glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,h->texture);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,HW,HH,GL_RGBA,GL_UNSIGNED_BYTE,p);free(p);return glGetError()==GL_NO_ERROR;
}
bool plz_frame_hud_present(const PlzFrameLabHud*h,int w,int height){
 if(!h||!h->fbo||w<160||height<90||w>4096||height>4096)return false;
 int hh=height*HH/360;if(hh<20)hh=20;glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glBindFramebuffer(GL_READ_FRAMEBUFFER,h->fbo);glReadBuffer(GL_COLOR_ATTACHMENT0);glDisable(GL_SCISSOR_TEST);glBlitFramebuffer(0,0,HW,HH,0,height-hh,w,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);glBindFramebuffer(GL_FRAMEBUFFER,0);return glGetError()==GL_NO_ERROR;
}
