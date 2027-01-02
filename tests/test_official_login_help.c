/* SPDX-License-Identifier: ISC — host UI QR pixels, no account/network. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "pc_runtime_view.h"
#include "official_login_qr.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
#define SIDE 222
#define Y 357
static const int x0[]={239,819};
typedef struct {unsigned char pixels[2][SIDE*SIDE];unsigned labels;unsigned white[2],runs[2];} Capture;
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){
 Capture*c=ctx;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);
 for(unsigned i=0;i<2;i++)if(r.x>=x0[i]&&r.x+r.w<=x0[i]+SIDE&&r.y>=Y&&r.y+r.h<=Y+SIDE){
  assert(!radius&&(color==0xffffffffu||color==0xff000000u));
  if(color==0xffffffffu){assert(r.x==x0[i]&&r.y==Y&&r.w==SIDE&&r.h==SIDE);c->white[i]++;}
  else{assert(r.x>=x0[i]+24&&r.y>=Y+24&&r.x+r.w<=x0[i]+SIDE-24&&r.y+r.h<=Y+SIDE-24);assert(r.h==6&&r.w%6==0);c->runs[i]++;}
  for(int yy=r.y-Y;yy<r.y+r.h-Y;yy++)memset(c->pixels[i]+yy*SIDE+r.x-x0[i],color==0xffffffffu?255:0,(size_t)r.w);
 }
}
static void label(void*ctx,PlzRect r,int size,uint32_t color,PlzTextAlign a,const char*s){
 Capture*c=ctx;(void)color;(void)a;assert(size>0&&s&&r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);
 for(unsigned i=0;i<2;i++)assert(r.x+r.w<=x0[i]||r.x>=x0[i]+SIDE||r.y+r.h<=Y||r.y>=Y+SIDE);
 if(!strcmp(s,"Official sign-in pages"))c->labels|=1u;
 if(!strcmp(s,"No account linked"))c->labels|=2u;
 if(!strcmp(s,"https://help.steampowered.com/en/login"))c->labels|=4u;
 if(!strcmp(s,"https://accounts.spotify.com/en/login"))c->labels|=8u;
 if(strstr(s,"not account pairing codes"))c->labels|=16u;
 if(strstr(s,"NOT a Steam Guard challenge"))c->labels|=32u;
 if(!strcmp(s,"Plaza never reads your password. Sign-in is handled by the official provider."))c->labels|=64u;
}
static void privacy_rect(void*ctx,PlzRect r,int radius,uint32_t c){(void)ctx;(void)radius;(void)c;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void privacy_label(void*ctx,PlzRect r,int sz,uint32_t c,PlzTextAlign a,const char*s){(void)a;privacy_rect(ctx,r,0,c);assert(sz>0&&s);if(!strcmp(s,"Plaza never reads your password. Sign-in is handled by the official provider.")){assert(r.y>=630&&r.x+r.w<=1000&&sz>=16);(*(int*)ctx)++;}}
int main(int argc,char**argv){
 assert(argc==2);PlzRuntimeView v;plz_runtime_view_open_catalog(&v);assert(v.stage==PLZ_RTV_LIST);
 plz_runtime_catalog_command(&v,NULL,0,0,1,false,false);
 plz_runtime_catalog_command(&v,NULL,5,0,0,true,false);
 assert(v.stage==PLZ_RTV_DETAIL&&v.catalog_index==11&&!plz_runtime_view_desktop_info(&v)&&!v.steam_requested);
 plz_runtime_catalog_command(&v,NULL,0,0,0,true,false);assert(v.stage==PLZ_RTV_DETAIL&&!v.steam_requested);
 plz_runtime_view_touch(&v,NULL,100,620);assert(v.stage==PLZ_RTV_DETAIL&&!v.steam_requested);
 for(int st=0;st<PLZ_STYLE_COUNT;st++){
  int privacy=0;PlzPaint pp={privacy_rect,privacy_label,&privacy,NULL};plz_login_page_paint(&pp,true,(PlzStyle)st,NULL);plz_login_page_paint(&pp,false,(PlzStyle)st,NULL);assert(privacy==2);
  Capture c={0};PlzPaint p={rect,label,&c,NULL};plz_runtime_view_paint(&v,&p,(PlzStyle)st,NULL);assert(c.labels==127u);
  for(unsigned i=0;i<2;i++){
   assert(c.white[i]==1&&c.runs[i]>50);
   for(int y=0;y<SIDE;y++)for(int x=0;x<SIDE;x++)if(x<24||y<24||x>=SIDE-24||y>=SIDE-24)assert(c.pixels[i][y*SIDE+x]==255);
   char path[2048];int n=snprintf(path,sizeof path,"%s/%d-%u.pgm",argv[1],st,i);assert(n>0&&(size_t)n<sizeof path);FILE*f=fopen(path,"wb");assert(f&&fprintf(f,"P5\n%d %d\n255\n",SIDE,SIDE)>0&&fwrite(c.pixels[i],1,SIDE*SIDE,f)==SIDE*SIDE&&!fclose(f));
  }
 }
 plz_runtime_catalog_command(&v,NULL,0,0,0,false,true);assert(v.stage==PLZ_RTV_LIST&&v.catalog_index==11);
 plz_runtime_view_touch(&v,NULL,900,450);assert(v.stage==PLZ_RTV_DETAIL&&v.catalog_index==11&&!plz_runtime_view_desktop_info(&v)&&!v.steam_requested);
 plz_runtime_view_touch(&v,NULL,1100,680);assert(v.stage==PLZ_RTV_LIST&&v.catalog_index==11);
 puts("PASS account link help: controller/touch, no account action, 6 styles, labels and QR quiet zones");
}
