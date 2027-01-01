/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "accessibility.h"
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
static bool same(const PlzAccessibility*a,const PlzAccessibility*b){
 return a->text_scale==b->text_scale&&a->ui_scale==b->ui_scale&&a->icon_scale==b->icon_scale&&a->high_contrast==b->high_contrast&&a->strong_outlines==b->strong_outlines&&a->accent==b->accent&&a->reduced_motion==b->reduced_motion&&a->background_animations==b->background_animations&&a->animation_speed==b->animation_speed&&a->repeat_ms==b->repeat_ms&&a->navigation_sfx==b->navigation_sfx&&a->touch_scale==b->touch_scale&&a->show_hints==b->show_hints&&a->simplified_navigation==b->simplified_navigation;
}
typedef struct {PlzRect boxes[32];size_t n;bool marker,hints;} Bounds;
static void check_rect(PlzRect b){assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
static void rect(void*c,PlzRect b,int radius,uint32_t color){(void)c;(void)radius;(void)color;check_rect(b);}
static void text(void*c,PlzRect b,int font,uint32_t color,PlzTextAlign align,const char*s){
 (void)color;(void)align;check_rect(b);assert(font>=16&&font<=39&&font<=b.h&&s);
 Bounds*x=c;assert(x->n<32);
 for(size_t i=0;i<x->n;i++){PlzRect prior=x->boxes[i];assert(b.x>=prior.x+prior.w||prior.x>=b.x+b.w||b.y>=prior.y+prior.h||prior.y>=b.y+b.h);}
 x->boxes[x->n++]=b;if(!strcmp(s,">"))x->marker=true;if(strstr(s,"A  Save"))x->hints=true;
}
static void paths(char*out,const char*d,const char*n){assert(snprintf(out,512,"%s/%s",d,n)<512);}
int main(void){
 PlzAccessibility p=plz_accessibility_defaults(),q=p;assert(plz_accessibility_valid(&p)&&p.show_hints&&p.navigation_sfx&&p.background_animations);
 assert(plz_accessibility_field_count()==14&&plz_accessibility_move(0,-1)==13&&plz_accessibility_move(13,1)==0);
 for(size_t i=0;i<plz_accessibility_field_count();i++){assert(*plz_accessibility_field_name(i)&&plz_accessibility_adjust(&p,i,1)&&plz_accessibility_valid(&p));}
 assert(!same(&p,&q)&&p.text_scale==110&&p.ui_scale==105&&p.icon_scale==110&&p.high_contrast&&p.strong_outlines&&p.accent==PLZ_ACCENT_BLUE&&p.reduced_motion&&!p.background_animations&&p.animation_speed==125&&p.repeat_ms==190&&!p.navigation_sfx&&p.touch_scale==110&&!p.show_hints&&p.simplified_navigation);
 assert(plz_accessibility_animation_ms(&p,200)==0&&!plz_accessibility_background_enabled(&p)&&plz_accessibility_repeat_delay_ms(&p)==380);
 p.reduced_motion=false;assert(plz_accessibility_animation_ms(&p,200)==160&&!plz_accessibility_background_enabled(&p));
 p.background_animations=true;assert(plz_accessibility_background_enabled(&p));
 for(int i=0;i<20;i++){assert(plz_accessibility_adjust(&p,0,1)&&plz_accessibility_adjust(&p,1,1)&&plz_accessibility_adjust(&p,2,1)&&plz_accessibility_adjust(&p,8,1)&&plz_accessibility_adjust(&p,9,-1)&&plz_accessibility_adjust(&p,11,1));}
 assert(p.text_scale==140&&p.ui_scale==125&&p.icon_scale==120&&p.animation_speed==200&&p.repeat_ms==80&&p.touch_scale==150);
 assert(plz_accessibility_text_px(&p,20,27)==27&&plz_accessibility_animation_ms(&p,200)==100&&plz_accessibility_repeat_delay_ms(&p)==160);
 PlzCustomColors custom={.mask=1u<<PLZ_BG};custom.color[PLZ_BG]=0x123456;PlzCustomColors effective;
 plz_accessibility_effective_palette(PLZ_WII,&custom,&p,&effective);assert(effective.color[PLZ_BG]==0&&effective.color[PLZ_TEXT]==0xffffff&&effective.color[PLZ_ACCENT]==0x56b4e9&&custom.color[PLZ_BG]==0x123456);
 for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)for(size_t row=0;row<14;row++){
  Bounds b={0};PlzPaint paint={rect,text,&b,NULL};plz_accessibility_paint(&p,row,&paint,(PlzStyle)style,&custom,NULL);assert(b.marker&&b.hints&&b.n>=20);
 }
 char d[]="/tmp/plz-accessibility-XXXXXX";assert(mkdtemp(d));
 assert(plz_accessibility_load(d,&q)==PLZ_ACCESS_MISSING);
 for(unsigned i=0;i<5;i++){p.repeat_ms=80+i*30;assert(plz_accessibility_save(d,&p)==PLZ_ACCESS_OK&&plz_accessibility_load(d,&q)==PLZ_ACCESS_OK&&same(&p,&q));}
 p.repeat_ms=350;fail_after_rotate=1;assert(plz_accessibility_save(d,&p)==PLZ_ACCESS_IO);fail_after_rotate=0;
 assert(plz_accessibility_load(d,&q)==PLZ_ACCESS_OK&&q.repeat_ms==200);
 assert(plz_accessibility_save(d,&p)==PLZ_ACCESS_OK&&plz_accessibility_load(d,&q)==PLZ_ACCESS_OK&&same(&p,&q));
 PlzAccessibility bad=p;bad.text_scale=141;assert(plz_accessibility_save(d,&bad)==PLZ_ACCESS_INVALID);
 char primary[512],bak[512],tmp[512],corrupt[512],outside[512];paths(primary,d,"accessibility.v1");paths(bak,d,"accessibility.v1.bak");paths(tmp,d,"accessibility.v1.tmp");paths(corrupt,d,"accessibility.v1.corrupt");paths(outside,d,"outside");
 FILE*f=fopen(tmp,"wb");assert(f&&fputs("unknown",f)>=0&&!fclose(f));assert(plz_accessibility_save(d,&p)==PLZ_ACCESS_IO);
 f=fopen(tmp,"rb");char marker[8]={0};assert(f&&fread(marker,1,7,f)==7&&!fclose(f)&&!strcmp(marker,"unknown")&&!unlink(tmp));
 f=fopen(outside,"wb");assert(f&&fputs("outside",f)>=0&&!fclose(f));assert(!symlink(outside,tmp));assert(plz_accessibility_save(d,&p)==PLZ_ACCESS_IO&&!unlink(tmp));
 f=fopen(primary,"r+b");assert(f&&fseek(f,8,SEEK_SET)==0&&fputc(0,f)==0&&!fclose(f));
 assert(plz_accessibility_load(d,&q)==PLZ_ACCESS_OK&&q.repeat_ms==200);
 assert(plz_accessibility_save(d,&p)==PLZ_ACCESS_OK&&!access(corrupt,F_OK)&&plz_accessibility_load(d,&q)==PLZ_ACCESS_OK&&same(&p,&q));
 assert(!unlink(primary)&&!unlink(bak)&&!unlink(corrupt)&&!unlink(outside)&&!rmdir(d)&&calls>10&&overwrites==0);
 printf("PASS 14 accessibility settings, 84 six-style editor pages, FAT %u renames without overwrite, crash/CRC/temp recovery\n",calls);
}
