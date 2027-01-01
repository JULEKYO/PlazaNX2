/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "controls.h"
#include "tutorial.h"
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
static bool same(const PlzControls*a,const PlzControls*b){for(unsigned i=0;i<PLZ_CONTROL_ACTION_COUNT;i++)if(a->button[i]!=b->button[i])return false;return true;}
typedef struct{PlzRect boxes[32];size_t n;} Bounds;
static void check(PlzRect b){assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
static void rect(void*c,PlzRect b,int radius,uint32_t color){(void)c;(void)radius;(void)color;check(b);}
static void text(void*c,PlzRect b,int font,uint32_t color,PlzTextAlign align,const char*s){(void)color;(void)align;assert(s&&font>0&&font<=b.h);check(b);Bounds*x=c;assert(x->n<32);for(size_t i=0;i<x->n;i++){PlzRect r=x->boxes[i];assert(b.x>=r.x+r.w||r.x>=b.x+b.w||b.y>=r.y+r.h||r.y>=b.y+b.h);}x->boxes[x->n++]=b;}
static void path(char*out,const char*d,const char*n){assert(snprintf(out,512,"%s/%s",d,n)<512);}
int main(void){
 PlzControls p=plz_controls_defaults(),q=p;assert(plz_controls_valid(&p));
 assert(p.button[PLZ_CONTROL_PREVIOUS]==PLZ_BUTTON_L&&p.button[PLZ_CONTROL_NEXT]==PLZ_BUTTON_R&&p.button[PLZ_CONTROL_OPEN]==PLZ_BUTTON_A&&p.button[PLZ_CONTROL_BACK]==PLZ_BUTTON_B);
 assert(p.button[PLZ_CONTROL_FAVOURITE]==PLZ_BUTTON_X&&p.button[PLZ_CONTROL_OPTIONS]==PLZ_BUTTON_Y&&p.button[PLZ_CONTROL_SETTINGS]==PLZ_BUTTON_PLUS&&p.button[PLZ_CONTROL_SEARCH]==PLZ_BUTTON_MINUS);
 for(unsigned i=0;i<PLZ_CONTROL_ACTION_COUNT;i++){assert(plz_controls_action(&p,1u<<p.button[i])==(PlzControlAction)i);assert(plz_controls_canonical_mask((PlzControlAction)i)==1u<<p.button[i]);}
 assert(plz_controls_action(&p,(1u<<PLZ_BUTTON_A)|(1u<<PLZ_BUTTON_B))==PLZ_CONTROL_BACK);
 assert(plz_controls_action(&p,(1u<<PLZ_BUTTON_L)|(1u<<PLZ_BUTTON_R))==PLZ_CONTROL_PREVIOUS);
 assert(plz_controls_action(&p,~0u)==PLZ_CONTROL_BACK&&plz_controls_action(&p,1u<<25)==PLZ_CONTROL_NONE);
 uint64_t raw_masks[PLZ_BUTTON_COUNT];for(unsigned i=0;i<PLZ_BUTTON_COUNT;i++)raw_masks[i]=1ull<<(i+25);
 assert(plz_controls_normalize(raw_masks[PLZ_BUTTON_L]|raw_masks[PLZ_BUTTON_A]|1,raw_masks)==((1u<<PLZ_BUTTON_L)|(1u<<PLZ_BUTTON_A)));
 assert(!plz_controls_assign(&p,PLZ_CONTROL_OPEN,PLZ_BUTTON_B)&&same(&p,&q));
 assert(plz_controls_assign(&p,PLZ_CONTROL_OPEN,PLZ_BUTTON_ZL)&&plz_controls_action(&p,1u<<PLZ_BUTTON_ZL)==PLZ_CONTROL_OPEN);
 assert(plz_controls_swap(&p,PLZ_CONTROL_OPEN,PLZ_CONTROL_BACK)&&plz_controls_valid(&p));
 for(unsigned i=0;i<40;i++){assert(plz_controls_cycle(&p,(PlzControlAction)(i%PLZ_CONTROL_ACTION_COUNT),i%2?1:-1)&&plz_controls_valid(&p));}
 assert(plz_controls_preset(&p,PLZ_CONTROL_PRESET_ALTERNATE)&&p.button[PLZ_CONTROL_OPEN]==PLZ_BUTTON_X);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned row=0;row<PLZ_CONTROL_ACTION_COUNT;row++){Bounds b={0};PlzPaint paint={rect,text,&b,NULL};plz_controls_paint(&p,row,&paint,(PlzStyle)st,NULL,NULL);assert(b.n==28);}
 char d[]="/tmp/plz-controls-XXXXXX";assert(mkdtemp(d));
 assert(plz_controls_load(d,&q)==PLZ_CONTROLS_MISSING);
 for(unsigned i=0;i<4;i++){assert(plz_controls_cycle(&p,PLZ_CONTROL_OPEN,1));assert(plz_controls_save(d,&p)==PLZ_CONTROLS_OK&&plz_controls_load(d,&q)==PLZ_CONTROLS_OK&&same(&p,&q));}
 PlzControls old=p;assert(plz_controls_cycle(&p,PLZ_CONTROL_BACK,1));fail_after_rotate=1;assert(plz_controls_save(d,&p)==PLZ_CONTROLS_IO);fail_after_rotate=0;
 assert(plz_controls_load(d,&q)==PLZ_CONTROLS_OK&&same(&old,&q));
 assert(plz_controls_save(d,&p)==PLZ_CONTROLS_OK&&plz_controls_load(d,&q)==PLZ_CONTROLS_OK&&same(&p,&q));
 PlzControls bad=p;bad.button[0]=bad.button[1];assert(plz_controls_save(d,&bad)==PLZ_CONTROLS_INVALID&&!plz_controls_valid(&bad));
 PlzTutorialPreferences t={0},loaded={0};PlzTutorialScreen s;
 assert(plz_tutorial_should_offer(&t)&&plz_tutorial_load(d,&t)==PLZ_TUTORIAL_MISSING);
 plz_tutorial_open(&s,true);assert(s.active&&s.prompt);assert(plz_tutorial_command(&s,&t,PLZ_TUTORIAL_BACK)==PLZ_TUTORIAL_DONE&&!s.active&&!plz_tutorial_should_offer(&t));
 assert(plz_tutorial_save(d,&t)==PLZ_TUTORIAL_OK&&plz_tutorial_load(d,&loaded)==PLZ_TUTORIAL_OK&&loaded.dismissed);
 plz_tutorial_open(&s,false);assert(s.active&&!s.prompt&&!plz_tutorial_should_offer(&loaded)); /* reopen without resetting persisted preference */
 for(unsigned page=0;page<PLZ_TUTORIAL_PAGES;page++){
  assert(s.page==page);
  for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){Bounds b={0};PlzPaint paint={rect,text,&b,NULL};plz_tutorial_paint(&s,&p,&paint,(PlzStyle)st,NULL);assert(b.n==6);}
  assert(plz_tutorial_command(&s,&loaded,PLZ_TUTORIAL_NEXT)==(page+1==PLZ_TUTORIAL_PAGES?PLZ_TUTORIAL_DONE:PLZ_TUTORIAL_STAY));
 }
 assert(!s.active&&loaded.dismissed&&plz_tutorial_save(d,&loaded)==PLZ_TUTORIAL_OK);
 plz_tutorial_open(&s,true);assert(plz_tutorial_command(&s,&loaded,PLZ_TUTORIAL_ACCEPT)==PLZ_TUTORIAL_STAY&&!s.prompt&&s.page==0);
 assert(plz_tutorial_command(&s,&loaded,PLZ_TUTORIAL_SKIP)==PLZ_TUTORIAL_DONE&&!s.active);
 char file[512];const char*names[]={"controls.v1","controls.v1.bak","tutorial.v1","tutorial.v1.bak"};
 for(unsigned i=0;i<4;i++){path(file,d,names[i]);assert(!unlink(file));}
 assert(!rmdir(d)&&calls>10&&overwrites==0);
 printf("PASS conflict-free controller mappings, multi-bit single action, six-style editors/tutorial, FAT %u renames without overwrite and restart/skip/reopen\n",calls);
}
