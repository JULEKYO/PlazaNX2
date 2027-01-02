/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "time_capsule_view.h"
#include "museum_media.h"
#include "raster.h"
#include "icon_fixtures.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void put(const char*path,const void*data,size_t n){FILE*f=fopen(path,"wb");assert(f&&fwrite(data,1,n,f)==n&&!fclose(f));}
static uint64_t hash(const uint8_t*p,size_t n){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static void shot(const PlzHistoryView*v,PlzRaster*r,PlzPaint*p,int st,const char*tag,const char*dir){
 plz_history_view_paint(v,p,(PlzStyle)st,NULL);
 if(dir){char path[256];int n=snprintf(path,sizeof path,"%s/%s-%d.ppm",dir,tag,st);assert(n>0&&(size_t)n<sizeof path);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n1280 720\n255\n");for(unsigned y=0;y<720;y++)for(unsigned x=0;x<1280;x++){uint8_t*q=r->pixels+y*r->stride+x*4;assert(q[3]==255&&fwrite(q,1,3,f)==3);}assert(!fclose(f));}
}
static unsigned published,forgotten;
static const uint8_t*registered[2];
static void observe(void*ctx,const uint8_t*p,unsigned w,unsigned h,bool add){(void)ctx;assert(p&&w&&h);
 if(add){unsigned i=0;while(i<2&&registered[i])i++;assert(i<2);registered[i]=p;published++;}
 else {unsigned i=0;while(i<2&&registered[i]!=p)i++;assert(i<2);registered[i]=NULL;forgotten++;}
}
int main(int argc,char**argv){
 const char*preview=argc==2?argv[1]:NULL;char root[]="/tmp/plaza-museum-media-XXXXXX";assert(mkdtemp(root));char dir[128],pngpath[200],jpgpath[200],badpath[200],linkpath[200];
 snprintf(dir,sizeof dir,"%s/museum",root);assert(!mkdir(dir,0700));
 snprintf(pngpath,sizeof pngpath,"%s/prelaunch-discussion-01.png",dir);put(pngpath,png,sizeof png);
 snprintf(jpgpath,sizeof jpgpath,"%s/prelaunch-discussion-02.jpg",dir);put(jpgpath,jpeg,sizeof jpeg);
 snprintf(badpath,sizeof badpath,"%s/prelaunch-discussion-03.png",dir);put(badpath,"corrupt!",8);
 snprintf(linkpath,sizeof linkpath,"%s/prelaunch-discussion-03.jpg",dir);assert(!symlink(jpgpath,linkpath));
 uint8_t*px=calloc(1280*720,4);assert(px);PlzRaster r;assert(plz_raster_init(&r,px,1280*4,1280,720));PlzPaint p=plz_raster_paint(&r);
 PlzHistoryView v;assert(plz_history_view_open(&v));assert(plz_history_view_media_root(&v,root));plz_history_view_media_observer(&v,observe,NULL);assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY);
 /* The corpus may add earlier events. Find the known record by identity. */
 while(strcmp(plz_history_view_selected(&v)->id,"prelaunch-discussion")){
  size_t prev=v.selected;assert(plz_history_view_command(&v,PLZ_HVIEW_DOWN)==PLZ_HVIEW_STAY&&v.selected!=prev);
 }
 assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.media.active);
 assert(v.media.tab==PLZ_MM_ARTICLE&&v.media.full_article&&v.media.image_state==PLZ_MM_UNOPENED&&!v.media.image);
 uint64_t article_hash=0;
 for(int st=0;st<PLZ_STYLE_COUNT;st++){shot(&v,&r,&p,st,"article",preview);if(st==PLZ_SWITCH)article_hash=hash(px,1280*720*4);}
 assert(!v.media.image); /* painting article never decodes */
 assert(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.media.tab==PLZ_MM_GALLERY);
 assert(v.media.image_state==PLZ_MM_ORIGINAL&&v.media.image_w==640&&v.media.image_h==360);
 for(int st=0;st<PLZ_STYLE_COUNT;st++)shot(&v,&r,&p,st,"illustration",preview);
 shot(&v,&r,&p,PLZ_SWITCH,"illustration",NULL);uint64_t original=hash(px,1280*720*4);assert(original!=article_hash);
 assert(plz_history_view_command(&v,PLZ_HVIEW_DOWN)==PLZ_HVIEW_STAY&&v.media.slot==1&&v.media.image_state==PLZ_MM_LOCAL);
 assert(v.media.image_w==7&&v.media.image_h==21);uint8_t*img=v.media.image;
 for(int st=0;st<PLZ_STYLE_COUNT;st++)shot(&v,&r,&p,st,"user-image",NULL);
 assert(img==v.media.image&&!v.media.crop);
 assert(plz_history_view_touch(&v,558,640)==PLZ_HVIEW_STAY&&v.media.zoom==2&&v.media.crop_w==3&&v.media.crop_h==10);
 assert(plz_history_view_command(&v,PLZ_HVIEW_RIGHT)==PLZ_HVIEW_STAY&&v.media.pan_x==75);
 assert(plz_history_view_command(&v,PLZ_HVIEW_DOWN)==PLZ_HVIEW_STAY&&v.media.pan_y==75);
 assert(plz_history_view_command(&v,PLZ_HVIEW_MONTH_NEXT)==PLZ_HVIEW_STAY&&v.media.zoom==3&&v.media.crop_w==2&&v.media.crop_h==7);
 assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.media.zoom==1&&!v.media.crop);
 assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.media.zoom==2&&v.media.crop);
 assert(plz_history_view_command(&v,PLZ_HVIEW_ORDER_TOGGLE)==PLZ_HVIEW_STAY&&v.media.zoom==1);
 assert(plz_history_view_command(&v,PLZ_HVIEW_SOURCE_NEXT)==PLZ_HVIEW_STAY&&v.media.slot==2&&v.media.image_state==PLZ_MM_LOCAL&&v.media.image_w==16&&v.media.image_h==8);
 assert(plz_history_view_command(&v,PLZ_HVIEW_SOURCE_NEXT)==PLZ_HVIEW_STAY&&v.media.slot==3&&v.media.image_state==PLZ_MM_INVALID&&!v.media.image); /* corrupt PNG masks neither image nor unsafe symlink */
 assert(!unlink(badpath));assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.media.image_state==PLZ_MM_INVALID);
 assert(!unlink(linkpath));assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.media.image_state==PLZ_MM_MISSING);
 FILE*big=fopen(badpath,"wb");assert(big&&!fseek(big,512*1024,SEEK_SET)&&fputc(0,big)!=EOF&&!fclose(big));
 assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.media.image_state==PLZ_MM_INVALID);assert(!unlink(badpath));
 assert(plz_history_view_touch(&v,1140,40)==PLZ_HVIEW_STAY&&v.media.tab==PLZ_MM_VIDEO&&!v.media.image);
 for(int st=0;st<PLZ_STYLE_COUNT;st++)shot(&v,&r,&p,st,"video-unavailable",preview);
 assert(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&!v.media.active&&!v.media.image&&v.active&&!v.entrance);
 assert(plz_history_view_command(&v,PLZ_HVIEW_MEDIA)==PLZ_HVIEW_STAY&&v.media.active&&!v.media.image);
 assert(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.media.image);
 plz_history_view_dispose(&v);assert(!v.active&&!v.media.image&&!v.media.crop&&published==forgotten&&published>=5&&!registered[0]&&!registered[1]);
 char longtext[2801];for(unsigned i=0;i<2800;i++)longtext[i]=i%8==7?' ':'A';longtext[2800]=0;
 PlzHistoryEntry fake=*plz_history_at(0);fake.id="fixture-long";fake.summary=longtext;
 PlzMuseumMedia media={0};assert(plz_museum_media_open(&media,&fake,root)&&!media.full_article&&media.page_count>2);
 assert(plz_museum_media_command(&media,PLZ_MM_NEXT)&&media.page==1);
 assert(plz_museum_media_command(&media,PLZ_MM_RESET)&&media.page==0);
 plz_museum_media_close(&media);
 assert(!unlink(pngpath)&&!unlink(jpgpath)&&!rmdir(dir)&&!rmdir(root));free(px);
 puts("PASS museum article/gallery/video: actual CPU raster six styles, lazy PNG+JPEG decode, 1x/2x/3x crop, pan, touch, source label, corrupt/oversize/symlink rejection, unavailable video and cleanup");
}
