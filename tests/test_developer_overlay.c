/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "developer_overlay.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int __real_rename(const char*,const char*);
static int fail_after_rotate;
static unsigned calls,overwrites;
int __wrap_rename(const char*from,const char*to){
 struct stat st;calls++;
 if(!lstat(to,&st)){overwrites++;errno=EEXIST;return -1;}
 if(errno!=ENOENT)return -1;
 if(fail_after_rotate==2){errno=EIO;return -1;}
 int r=__real_rename(from,to);size_t n=strlen(to);
 if(!r&&fail_after_rotate==1&&n>=4&&!strcmp(to+n-4,".bak"))fail_after_rotate=2;
 return r;
}
static bool same(const PlzDeveloperOverlay*a,const PlzDeveloperOverlay*b){return a->enabled==b->enabled&&a->position==b->position&&a->scale==b->scale&&a->opacity==b->opacity&&a->x==b->x&&a->y==b->y;}
static void bounds(PlzRect r){assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void rect(void*c,PlzRect r,int radius,uint32_t color){(void)c;(void)radius;(void)color;bounds(r);}
static void text(void*c,PlzRect r,int font,uint32_t color,PlzTextAlign align,const char*s){(void)color;(void)align;bounds(r);assert(font>0&&font<=r.h&&s);++*(unsigned*)c;}
int main(void){
 PlzDeveloperOverlay p=plz_overlay_defaults(),saved=p;
 assert(!p.enabled&&p.opacity==50&&plz_overlay_alpha(&p)==128);
 for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)for(unsigned pos=0;pos<PLZ_OVERLAY_POSITION_COUNT;pos++)for(unsigned scale=75;scale<=150;scale+=25)for(unsigned x=0;x<=100;x+=50)for(unsigned y=0;y<=100;y+=50){
  p.enabled=true;p.position=(PlzOverlayPosition)pos;p.scale=scale;p.x=x;p.y=y;
  PlzRect box=plz_overlay_bounds(&p);bounds(box);int previous=box.y;
  for(unsigned line=0;line<PLZ_OVERLAY_LINES;line++){PlzRect r=plz_overlay_line(&p,line);bounds(r);assert(r.x>=box.x&&r.y>=previous&&r.x+r.w<=box.x+box.w&&r.y+r.h<=box.y+box.h&&plz_overlay_text_size(&p,line)<=(unsigned)r.h);previous=r.y+r.h;}
  unsigned count=0;PlzPaint paint={rect,text,&count,NULL};PlzCustomColors pal={0};plz_overlay_editor_paint(&p,style,&paint,(PlzStyle)style,&pal,NULL);assert(count>=30);
 }
 p=saved;for(size_t i=0;i<PLZ_OVERLAY_FIELDS;i++)assert(plz_overlay_adjust(&p,i,1)&&plz_overlay_valid(&p));
 assert(p.enabled&&p.position==PLZ_OVERLAY_CUSTOM&&p.scale==125&&p.opacity==60&&p.x==10&&p.y==20);
 for(unsigned i=0;i<100;i++){assert(plz_overlay_adjust(&p,2,1)&&plz_overlay_adjust(&p,3,-1)&&plz_overlay_adjust(&p,4,1));}
 assert(p.scale==150&&p.opacity==0&&p.x==100&&plz_overlay_alpha(&p)==0);
 size_t row=3;assert(plz_overlay_editor_touch(683,110,&row)==PLZ_OVERLAY_TOUCH_RIGHT&&row==0);
 assert(plz_overlay_editor_touch(365,187,&row)==PLZ_OVERLAY_TOUCH_LEFT&&row==1);
 assert(plz_overlay_editor_touch(700,300,&row)==PLZ_OVERLAY_TOUCH_RIGHT&&row==2);
 assert(plz_overlay_editor_touch(65,650,&row)==PLZ_OVERLAY_TOUCH_SAVE);
 assert(plz_overlay_editor_touch(460,650,&row)==PLZ_OVERLAY_TOUCH_DEFAULTS);
 assert(plz_overlay_editor_touch(850,650,&row)==PLZ_OVERLAY_TOUCH_CANCEL);
 assert(plz_overlay_editor_touch(1000,300,&row)==PLZ_OVERLAY_TOUCH_NONE);
 char d[]="/tmp/plz-overlay-XXXXXX";assert(mkdtemp(d));PlzDeveloperOverlay q=saved;
 assert(plz_overlay_load(d,&q)==PLZ_OVERLAY_MISSING);
 for(unsigned i=0;i<5;i++){p.opacity=10+i*20;assert(plz_overlay_save(d,&p)==PLZ_OVERLAY_OK&&plz_overlay_load(d,&q)==PLZ_OVERLAY_OK&&same(&p,&q));}
 saved=p;PlzDeveloperOverlay edit=q;assert(plz_overlay_adjust(&edit,0,-1)&&!same(&edit,&saved));
 assert(plz_overlay_load(d,&q)==PLZ_OVERLAY_OK&&same(&q,&saved)); /* Cancel: staged copy never written. */
 p.opacity=30;fail_after_rotate=1;assert(plz_overlay_save(d,&p)==PLZ_OVERLAY_IO);fail_after_rotate=0;
 assert(plz_overlay_load(d,&q)==PLZ_OVERLAY_OK&&same(&q,&saved));
 assert(plz_overlay_save(d,&p)==PLZ_OVERLAY_OK&&plz_overlay_load(d,&q)==PLZ_OVERLAY_OK&&same(&q,&p));
 char a[512],b[512],c[512],unknown[512];snprintf(a,sizeof a,"%s/developer-overlay.v1",d);snprintf(b,sizeof b,"%s/developer-overlay.v1.bak",d);snprintf(c,sizeof c,"%s/developer-overlay.v1.tmp",d);snprintf(unknown,sizeof unknown,"%s/developer-overlay.v1.corrupt",d);
 FILE*f=fopen(c,"wb");assert(f&&fputs("unknown",f)>=0&&!fclose(f));assert(plz_overlay_save(d,&p)==PLZ_OVERLAY_IO&&!unlink(c));
 f=fopen(a,"r+b");assert(f&&fputc('!',f)=='!'&&!fclose(f));assert(plz_overlay_load(d,&q)==PLZ_OVERLAY_OK&&same(&q,&saved));
 assert(plz_overlay_save(d,&p)==PLZ_OVERLAY_OK&&!access(unknown,F_OK));
 assert(!unlink(a)&&!unlink(b)&&!unlink(unknown)&&!rmdir(d)&&calls>10&&!overwrites);
 printf("PASS overlay geometry 1080 six-style cases, editor touches, staged Cancel, default 50%%, FAT %u atomic renames, interruption/CRC recovery\n",calls);
}
