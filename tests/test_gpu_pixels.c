/* SPDX-License-Identifier: ISC */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "gpu_paint.h"
#include "gpu_timer.h"
#include "plaza_font.inc"
#include "japanese_font/plaza_jp_font.inc"
static void pixel(int x,int y,unsigned r,unsigned g,unsigned b){uint8_t p[4]={0};glReadPixels(x,719-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);if(p[0]!=r||p[1]!=g||p[2]!=b||p[3]!=255)fprintf(stderr,"pixel %d,%d = %u %u %u %u expected %u %u %u\n",x,y,p[0],p[1],p[2],p[3],r,g,b);assert(p[0]==r&&p[1]==g&&p[2]==b&&p[3]==255);}
static void utf8(uint32_t cp,char s[5]){if(cp<128){s[0]=(char)cp;s[1]=0;}else if(cp<2048){s[0]=(char)(0xc0|(cp>>6));s[1]=(char)(0x80|(cp&63));s[2]=0;}else if(cp<65536){s[0]=(char)(0xe0|(cp>>12));s[1]=(char)(0x80|((cp>>6)&63));s[2]=(char)(0x80|(cp&63));s[3]=0;}else{s[0]=(char)(0xf0|(cp>>18));s[1]=(char)(0x80|((cp>>12)&63));s[2]=(char)(0x80|((cp>>6)&63));s[3]=(char)(0x80|(cp&63));s[4]=0;}}
static uint32_t glyph_pixels(int x,int y,int w,int h){uint8_t b[64*64*4];assert(w<=64&&h<=64);glReadPixels(x,720-y-h,w,h,GL_RGBA,GL_UNSIGNED_BYTE,b);uint32_t hash=2166136261u;unsigned lit=0;for(int i=0;i<w*h;i++){hash=(hash^b[i*4])*16777619u;if(b[i*4]>100)lit++;}assert(lit>20);return hash;}
int main(void){EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(d!=EGL_NO_DISPLAY&&eglInitialize(d,NULL,NULL));assert(eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint conf[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(d,conf,&cfg,1,&n)&&n);const EGLint surf[]={EGL_WIDTH,1280,EGL_HEIGHT,720,EGL_NONE};EGLSurface s=eglCreatePbufferSurface(d,cfg,surf);const EGLint context[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLContext c=eglCreateContext(d,cfg,EGL_NO_CONTEXT,context);assert(s!=EGL_NO_SURFACE&&c!=EGL_NO_CONTEXT&&eglMakeCurrent(d,s,s,c));printf("Host GLES renderer: %s\n",glGetString(GL_RENDERER));PlzGpuPaint*p=plz_gpu_paint_new();assert(p);uint8_t tex[16]={255,0,0,255,255,0,0,255,0,0,255,255,0,0,255,255};assert(plz_gpu_image_register(p,tex,2,2,1));assert(plz_gpu_begin(p,1280,720,0x010203));PlzPaint paint=plz_gpu_paint_callbacks(p);paint.rect(paint.ctx,(PlzRect){20,20,100,100},20,0xff0000);paint.image(paint.ctx,(PlzRect){30,30,80,80},0,tex,2,2);paint.rect(paint.ctx,(PlzRect){50,50,20,20},0,0x00ff00);plz_gpu_overlay_rect(p,(PlzRect){120,20,20,20},0xffffff,128);paint.text(paint.ctx,(PlzRect){200,20,260,70},48,0xffffff,PLZ_TEXT_LEFT,"Plaza NX2");PlzGpuStats st=plz_gpu_end(p);assert(!st.error&&st.uploads==1&&st.quads>=8);pixel(0,0,1,2,3);pixel(125,25,128,129,129);pixel(20,20,1,2,3);pixel(25,70,255,0,0);pixel(40,40,255,0,0);pixel(40,100,0,0,255);pixel(55,55,0,255,0);unsigned count=0;for(int y=20;y<90;y++)for(int x=200;x<460;x++){uint8_t b[4];glReadPixels(x,719-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,b);if(b[0]>100)count++;}assert(count>100);assert(plz_gpu_begin(p,1280,720,0));paint.image(paint.ctx,(PlzRect){0,0,64,64},0,tex,2,2);st=plz_gpu_end(p);assert(st.uploads==0&&!st.error);pixel(8,8,255,0,0);plz_gpu_image_forget(p,tex);memset(tex,255,sizeof tex);assert(plz_gpu_image_register(p,tex,2,2,2));assert(plz_gpu_begin(p,1280,720,0));paint.image(paint.ctx,(PlzRect){0,0,64,64},0,tex,2,2);st=plz_gpu_end(p);assert(st.uploads==1&&!st.error);pixel(8,8,255,255,255);
 PlzVisualEntry entries[12];for(unsigned i=0;i<12;i++)entries[i]=(PlzVisualEntry){"GPU sample","Synthetic fixture",0x7393b0,"GPU",false,tex,2,2,0};for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)i,12,2,&l));assert(plz_gpu_begin(p,1280,720,0));plz_menu_paint(&l,NULL,entries,12,&paint);st=plz_gpu_end(p);printf("style %u: %u quads, %u draw calls, %u uploads\n",i,st.quads,st.draws,st.uploads);assert(!st.error&&!st.dropped&&st.quads>25);assert(plz_gpu_begin(p,1280,720,0));plz_menu_paint(&l,NULL,entries,12,&paint);st=plz_gpu_end(p);assert(!st.error&&!st.dropped&&st.uploads==0);}
 assert(plz_gpu_begin(p,1280,720,0));uint8_t small[4]={1,2,3,255};paint.image(paint.ctx,(PlzRect){0,0,16,16},0,small,1,1);small[0]=255;paint.image(paint.ctx,(PlzRect){16,0,16,16},0,small,1,1);st=plz_gpu_end(p);assert(st.uploads==2&&!st.error);pixel(8,8,1,2,3);pixel(24,8,255,2,3);assert(plz_gpu_begin(p,1280,720,0));paint.image(paint.ctx,(PlzRect){0,0,16,16},0,small,1,1);st=plz_gpu_end(p);assert(st.uploads==0&&!st.error);assert(plz_gpu_begin(p,1280,720,0));uint8_t other[65*65*4]={0};for(unsigned i=0;i<40;i++)paint.image(paint.ctx,(PlzRect){0,0,16,16},0,other,65,65);st=plz_gpu_end(p);assert(st.uploads==32&&st.dropped==8&&!st.error);/* Non-square images preserve aspect, untouched letterbox/pillarbox and
    center against the original rounded destination, not the fitted image. */
 uint8_t landscape[8]={255,0,0,255,0,0,255,255},portrait[8]={0,255,0,255,255,255,0,255};
 assert(plz_gpu_begin(p,1280,720,0x112233));paint.image(paint.ctx,(PlzRect){400,100,100,100},40,landscape,2,1);paint.image(paint.ctx,(PlzRect){600,100,100,100},40,portrait,1,2);st=plz_gpu_end(p);assert(!st.error);
 pixel(450,124,17,34,51);pixel(450,175,17,34,51);pixel(410,150,255,0,0);pixel(490,150,0,0,255);pixel(400,125,17,34,51);pixel(404,128,255,0,0);
 pixel(624,150,17,34,51);pixel(675,150,17,34,51);pixel(650,110,0,255,0);pixel(650,190,255,255,0);pixel(625,100,17,34,51);pixel(628,104,0,255,0);
 // No aspect fit stretching in a matching non-square destination either.
 assert(plz_gpu_begin(p,1280,720,0x112233));paint.image(paint.ctx,(PlzRect){400,100,120,60},0,landscape,2,1);st=plz_gpu_end(p);assert(!st.error&&st.uploads==0);pixel(410,101,255,0,0);pixel(510,159,0,0,255);pixel(399,100,17,34,51);
 /* Ordered mixed solid/sampled batch: intervening solid rectangles and
    overlays cannot cause a texture flush or reorder alpha composition. */
 const uint8_t red[4]={255,0,0,255},blue[4]={0,0,255,255};
 assert(plz_gpu_image_register(p,red,1,1,41)&&plz_gpu_image_register(p,blue,1,1,42));
 assert(plz_gpu_begin(p,1280,720,0));paint.image(paint.ctx,(PlzRect){0,0,20,20},0,red,1,1);paint.image(paint.ctx,(PlzRect){25,0,20,20},0,blue,1,1);assert(!plz_gpu_end(p).error);
 assert(plz_gpu_begin(p,1280,720,0));paint.rect(paint.ctx,(PlzRect){0,0,100,100},0,0x010203);
 paint.image(paint.ctx,(PlzRect){0,0,60,60},0,red,1,1);paint.rect(paint.ctx,(PlzRect){10,10,20,20},0,0x00ff00);
 paint.image(paint.ctx,(PlzRect){40,0,20,20},0,red,1,1);plz_gpu_overlay_rect(p,(PlzRect){0,0,10,10},0x0000ff,128);
 paint.image(paint.ctx,(PlzRect){50,50,20,20},0,blue,1,1);paint.rect(paint.ctx,(PlzRect){55,55,5,5},0,0xffffff);
 st=plz_gpu_end(p);assert(!st.error&&st.draws==2&&st.uploads==0);pixel(5,5,127,0,128);pixel(15,15,0,255,0);pixel(45,5,255,0,0);pixel(52,52,0,0,255);pixel(56,56,255,255,255);
 /* Registered source invalidation flushes queued consumers before deleting
    their texture; a following solid-only batch must never bind that name. */
 assert(plz_gpu_begin(p,1280,720,0));paint.image(paint.ctx,(PlzRect){0,0,20,20},0,red,1,1);
 plz_gpu_image_forget(p,red);paint.rect(paint.ctx,(PlzRect){25,0,20,20},0,0x00ff00);st=plz_gpu_end(p);
 assert(!st.error&&st.draws==2);pixel(5,5,255,0,0);pixel(30,5,0,255,0);
 assert(plz_gpu_begin(p,1280,720,0));for(unsigned i=0;i<2050;i++){paint.rect(paint.ctx,(PlzRect){0,0,20,20},0,0x010203);paint.image(paint.ctx,(PlzRect){0,0,20,20},0,blue,1,1);}
 st=plz_gpu_end(p);assert(!st.error&&st.draws==3&&st.quads==4100);pixel(5,5,0,0,255);
 plz_gpu_image_forget(p,blue);
 /* Real Japanese shape, mixed Latin and Polish context; compare against '?'. */
 assert(plz_gpu_begin(p,1280,720,0));const char*names[]={"日","本","語","?","Ł","日本語 Plaza Łódź"};for(unsigned i=0;i<6;i++)paint.text(paint.ctx,(PlzRect){(int)i*100,100, i==5?500:64,64},48,0xffffff,PLZ_TEXT_CENTER,names[i]);st=plz_gpu_end(p);assert(!st.error&&st.glyph_uploads==3&&!st.glyph_deferred);uint32_t a=glyph_pixels(0,100,64,64),b=glyph_pixels(100,100,64,64),g=glyph_pixels(200,100,64,64),q=glyph_pixels(300,100,64,64);assert(a!=b&&a!=g&&b!=g&&a!=q&&b!=q&&g!=q);
 assert(plz_gpu_begin(p,1280,720,0));paint.text(paint.ctx,(PlzRect){0,100,500,64},48,0xffffff,PLZ_TEXT_LEFT,names[5]);st=plz_gpu_end(p);assert(!st.error&&!st.glyph_uploads);
 unsigned actual=0;for(size_t start=0;start<PLZ_JP_COUNT;start+=100){assert(plz_gpu_begin(p,1280,720,0));for(size_t i=start;i<PLZ_JP_COUNT&&i<start+100;i++){char u[5];uint32_t cp=plz_jp_rows[i].glyph.cp;assert(plz_gpu_font_has_codepoint(cp));utf8(cp,u);paint.text(paint.ctx,(PlzRect){(int)((i-start)%20)*64,(int)((i-start)/20)*64,64,64},32,0xffffff,PLZ_TEXT_CENTER,u);}st=plz_gpu_end(p);assert(!st.error&&!st.glyph_deferred);actual+=st.glyph_uploads;}
 assert(actual>6800&&actual<=PLZ_JP_COUNT);assert(!plz_gpu_font_has_codepoint(0x10ffff));const uint32_t punctuation[]={0x2013,0x2014,0x2026,0x2018,0x2019,0x201c,0x201d};for(size_t i=0;i<sizeof punctuation/sizeof punctuation[0];i++)assert(plz_gpu_font_has_codepoint(punctuation[i]));printf("JP: %u glyph uploads, all %u codepoints found; eviction exercised\n",actual,PLZ_JP_COUNT);
 /* More cold glyphs than the upload budget do not expose stale cells or fail.
    They become real glyphs next frame; use a previously evicted early range. */
 assert(plz_gpu_begin(p,1280,720,0));for(size_t i=500;i<800;i++){char u[5];utf8(plz_jp_rows[i].glyph.cp,u);paint.text(paint.ctx,(PlzRect){0,0,64,64},32,0xffffff,PLZ_TEXT_CENTER,u);}st=plz_gpu_end(p);assert(!st.error&&st.glyph_uploads==256&&st.glyph_deferred==44);assert(plz_gpu_begin(p,1280,720,0));for(size_t i=500;i<800;i++){char u[5];utf8(plz_jp_rows[i].glyph.cp,u);paint.text(paint.ctx,(PlzRect){0,0,64,64},32,0xffffff,PLZ_TEXT_CENTER,u);}st=plz_gpu_end(p);assert(!st.error&&st.glyph_uploads==44&&!st.glyph_deferred);
 /* Real driver timer-query path. Test-only glFinish synchronizes the
    synthetic fixture; the production timer never waits or synchronizes. */
 PlzGpuTimer*timer=plz_gpu_timer_open();
 if(timer){PlzGpuTiming timing={0};for(unsigned f=0;f<10;f++){plz_gpu_timer_begin(timer,true);assert(plz_gpu_begin(p,1280,720,0x293345));for(unsigned i=0;i<80;i++)paint.rect(paint.ctx,(PlzRect){(int)(i%10)*128,(int)(i/10)*90,120,86},8,0x567890+i);st=plz_gpu_end(p);assert(!st.error);plz_gpu_timer_end(timer);glFinish();assert(glGetError()==GL_NO_ERROR);timing=plz_gpu_timer_read(timer);if(timing.valid)break;}
  if(timing.valid){assert(timing.elapsed_ns>0&&timing.elapsed_ns<=UINT64_C(10000000000));printf("Real GLES timer sample from host driver: %llu ns\n",(unsigned long long)timing.elapsed_ns);}else puts("Host timer extension returned no valid/disjoint-free sample");
  plz_gpu_timer_begin(timer,false);assert(!plz_gpu_timer_read(timer).valid);plz_gpu_timer_close(timer);
 }else{assert(!plz_gpu_timer_read(NULL).supported);puts("Host GLES timer unsupported: N/A");}
 plz_gpu_paint_free(p);eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(d,c);eglDestroySurface(d,s);eglTerminate(d);puts("Direct GLES pixel and bounded texture tests PASS");return 0;}
