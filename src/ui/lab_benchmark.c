/* SPDX-License-Identifier: ISC */
#include "lab_benchmark.h"
#include "home_toolbar.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define ICON 64u
#define WALL_W 640u
#define WALL_H 360u
#define MAX_NS UINT64_C(10000000000)
struct PlzLabFixture{uint8_t art[PLZ_LAB_ART][ICON*ICON*4],wall[WALL_W*WALL_H*4];PlzVisualEntry entry[PLZ_LAB_ENTRIES];char name[PLZ_LAB_ENTRIES][80];PlzToolbarPresentation toolbar[PLZ_STYLE_COUNT];};
PlzLabFixture*plz_lab_fixture_new(void){
 PlzLabFixture*f=calloc(1,sizeof*f);if(!f)return NULL;
 for(unsigned k=0;k<PLZ_LAB_ART;k++)for(unsigned y=0;y<ICON;y++)for(unsigned x=0;x<ICON;x++){size_t q=((size_t)y*ICON+x)*4;unsigned checker=(x/8+y/8+k)&1;f->art[k][q]=(uint8_t)(x*3+k*31+checker*55);f->art[k][q+1]=(uint8_t)(y*3+k*41+checker*70);f->art[k][q+2]=(uint8_t)(k*19+x+y);f->art[k][q+3]=255;}
 for(unsigned y=0;y<WALL_H;y++)for(unsigned x=0;x<WALL_W;x++){size_t q=((size_t)y*WALL_W+x)*4;f->wall[q]=(uint8_t)(24+x*80/WALL_W);f->wall[q+1]=(uint8_t)(34+y*90/WALL_H);f->wall[q+2]=(uint8_t)(68+(x+y)%48);f->wall[q+3]=255;}
 static const char*const names[]={"Workshop","Clock station","Puzzle archive","Science lab","Photo desk","Retro collection","Music room","Notebook","Simulation kit","Map viewer","Tool cabinet","Offline utility"};
 for(unsigned i=0;i<PLZ_LAB_ENTRIES;i++){snprintf(f->name[i],sizeof f->name[i],"%s %03u",names[i%(sizeof names/sizeof*names)],i+1);bool folder=i%13==0;f->entry[i]=(PlzVisualEntry){f->name[i],folder?"Synthetic folder":"Fictional entry",0x356ca0u+(i*997u)%0x809080u,folder?"F":"LAB",i%7==0,folder?NULL:f->art[i%PLZ_LAB_ART],folder?0u:ICON,folder?0u:ICON,folder?(1u+i%4):0u};}
 PlzHomeToolbar*t=malloc(sizeof*t);if(!t){free(f);return NULL;}plz_home_toolbar_defaults(t);for(unsigned i=0;i<PLZ_STYLE_COUNT;i++)plz_home_toolbar_present(t,(PlzStyle)i,NULL,&f->toolbar[i]);free(t);return f;
}
void plz_lab_fixture_free(PlzLabFixture*f){free(f);}
const uint8_t*plz_lab_fixture_art(const PlzLabFixture*f,unsigned i,unsigned*w,unsigned*h){if(!f||i>=PLZ_LAB_ART||!w||!h)return NULL;*w=*h=ICON;return f->art[i];}
const uint8_t*plz_lab_fixture_wall(const PlzLabFixture*f,unsigned*w,unsigned*h){if(!f||!w||!h)return NULL;*w=WALL_W;*h=WALL_H;return f->wall;}
void plz_lab_start(PlzLabBenchmark*b){if(b){memset(b,0,sizeof*b);b->phase=PLZ_LAB_WARMUP;}}
void plz_lab_cancel(PlzLabBenchmark*b){if(b){memset(b,0,sizeof*b);b->phase=PLZ_LAB_CANCELLED;}}
bool plz_lab_running(const PlzLabBenchmark*b){return b&&(b->phase==PLZ_LAB_WARMUP||b->phase==PLZ_LAB_MEASURE);}
size_t plz_lab_selection(unsigned f){static const unsigned anchor[]={0,17,53,127,249,499,498,300,72,5,220,0};if(f>=PLZ_LAB_SAMPLES)f=0;unsigned block=f/10,within=f%10,a=anchor[block];return a>=490?a-(within/3):a+(within/3);}
static int order(const void*a,const void*b){uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;return (x>y)-(x<y);}
bool plz_lab_summary(const uint64_t*ns,unsigned n,PlzLabSummary*out){
 if(!out)return false;
 *out=(PlzLabSummary){0};if(!ns||!n||n>PLZ_LAB_TOTAL)return false;
 uint64_t sorted[PLZ_LAB_TOTAL],sum=0;unsigned slow60=0,slow30=0;
 for(unsigned i=0;i<n;i++){uint64_t x=ns[i];if(!x||x>MAX_NS)return false;sorted[i]=x;sum+=x;if(x>UINT64_C(1000000000)/60)slow60++;if(x>UINT64_C(1000000000)/30)slow30++;}
 qsort(sorted,n,sizeof*sorted,order);unsigned low=(n+99u)/100u;uint64_t lo=0;for(unsigned i=n-low;i<n;i++)lo+=sorted[i];
 *out=(PlzLabSummary){.count=n,.slow60=slow60,.slow30=slow30,.mean_ns=sum/n,.p50_ns=sorted[(n*50u+99u)/100u-1],.p95_ns=sorted[(n*95u+99u)/100u-1],.p99_ns=sorted[(n*99u+99u)/100u-1],.max_ns=sorted[n-1],.fps=(double)n*1e9/(double)sum,.low1_fps=(double)low*1e9/(double)lo};return true;
}
bool plz_lab_presented(PlzLabBenchmark*b,uint64_t ns){
 if(!plz_lab_running(b))return false;
 if(b->style>=PLZ_STYLE_COUNT||b->frame>=PLZ_LAB_SAMPLES||!ns||(b->last_ns&&ns<=b->last_ns)){b->phase=PLZ_LAB_INVALID;return false;}
 if(b->phase==PLZ_LAB_MEASURE){if(!b->last_ns||ns-b->last_ns>MAX_NS){b->phase=PLZ_LAB_INVALID;return false;}b->samples[b->style][b->frame]=ns-b->last_ns;}
 b->last_ns=ns;if(++b->frame<PLZ_LAB_SAMPLES)return true;b->frame=0;
 if(b->phase==PLZ_LAB_WARMUP){b->phase=PLZ_LAB_MEASURE;return true;}
 if(++b->style<PLZ_STYLE_COUNT){b->phase=PLZ_LAB_WARMUP;return true;}
 /* Separate flat buffer avoids cross-subarray pointer arithmetic. */
 uint64_t all[PLZ_LAB_TOTAL];for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){if(!plz_lab_summary(b->samples[i],PLZ_LAB_SAMPLES,&b->result[i])){b->phase=PLZ_LAB_INVALID;return false;}memcpy(all+i*PLZ_LAB_SAMPLES,b->samples[i],sizeof b->samples[i]);}
 if(!plz_lab_summary(all,PLZ_LAB_TOTAL,&b->result[PLZ_STYLE_COUNT])){b->phase=PLZ_LAB_INVALID;return false;}b->phase=PLZ_LAB_DONE;return true;
}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t color,PlzTextAlign a,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},size,color,a,s);}
bool plz_lab_scene_paint(const PlzLabFixture*f,const PlzLabBenchmark*b,const PlzPaint*p,const char*backend,int width,int height){
 if(!f||!plz_lab_running(b)||!p||!p->rect||!p->text||b->style>=PLZ_STYLE_COUNT||!backend)return false;
 PlzStyle style=(PlzStyle)b->style;PlzMenuLayout l;if(!plz_menu_layout(style,PLZ_LAB_ENTRIES,plz_lab_selection(b->frame),&l))return false;
 PlzToolbarPresentation t=f->toolbar[style];plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Synthetic benchmark / 500 fictional entries";l.background_rgba=f->wall;l.background_w=WALL_W;l.background_h=WALL_H;l.animate_background=false;
 plz_menu_paint(&l,NULL,f->entry,PLZ_LAB_ENTRIES,p);p->rect(p->ctx,(PlzRect){8,4,1264,52},6,0x172431);
 char line[180];snprintf(line,sizeof line,"%s | %dx%d | Style %u/6 | %s %u/%u | item %zu/500 | B Cancel",backend,width,height,b->style+1,b->phase==PLZ_LAB_WARMUP?"Warm-up":"Measure",b->frame+1,PLZ_LAB_SAMPLES,plz_lab_selection(b->frame)+1);txt(p,16,6,1248,48,18,0xffffff,PLZ_TEXT_LEFT,line);return true;
}
void plz_lab_result_paint(const PlzLabBenchmark*b,const PlzPaint*p,const char*backend,int width,int height){
 if(!b||!p||!p->rect||!p->text||!backend)return;
 uint32_t bg=0x152332,fg=0xf0f4fa,muted=0xb6c4d2;char line[160];
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);snprintf(line,sizeof line,"Synthetic benchmark | %s | %dx%d",backend,width,height);txt(p,35,22,1210,50,31,fg,PLZ_TEXT_LEFT,line);
 if(b->phase!=PLZ_LAB_DONE){const char*state=b->phase==PLZ_LAB_CANCELLED?"Cancelled: no score retained":b->phase==PLZ_LAB_INVALID?"Invalid timing sample: no score retained":b->phase==PLZ_LAB_UNAVAILABLE?"Benchmark fixture unavailable: no score retained":"Ready: 500 fictional indexed entries, six styles";txt(p,35,120,1210,50,27,fg,PLZ_TEXT_LEFT,state);txt(p,35,186,1210,45,22,muted,PLZ_TEXT_LEFT,"120 warm-up + 120 measured per style; fixed selection/page sequence.");txt(p,35,245,1210,45,22,muted,PLZ_TEXT_LEFT,"Frame intervals include successful present return, not physical scanout.");txt(p,35,304,1210,45,22,muted,PLZ_TEXT_LEFT,"No SD or real games. No scores until a complete run.");}
 else{
  const char*head[]={"Style","FPS","1% low","p50 ms","p95 ms","p99 ms","Slow 60/30"};static const int x[]={50,255,385,525,665,805,955},w[]={190,118,128,128,128,128,265};
  for(unsigned j=0;j<7;j++)txt(p,x[j],92,w[j],42,21,muted,j?PLZ_TEXT_CENTER:PLZ_TEXT_LEFT,head[j]);
  static const char*const names[]={"Wii","DS","3DS","Wii U","Switch","Switch 2","All 720"};
  for(unsigned i=0;i<=PLZ_STYLE_COUNT;i++){const PlzLabSummary*s=&b->result[i];int y=140+(int)i*58;p->rect(p->ctx,(PlzRect){35,y,1210,50},7,i==PLZ_STYLE_COUNT?0x325171:0x23384c);txt(p,x[0],y+3,w[0],44,23,fg,PLZ_TEXT_LEFT,names[i]);double values[]={s->fps,s->low1_fps,s->p50_ns/1e6,s->p95_ns/1e6,s->p99_ns/1e6};for(unsigned j=0;j<5;j++){snprintf(line,sizeof line,j<2?"%.1f":"%.3f",values[j]);txt(p,x[j+1],y+3,w[j+1],44,21,fg,PLZ_TEXT_CENTER,line);}snprintf(line,sizeof line,"%u / %u",s->slow60,s->slow30);txt(p,x[6],y+3,w[6],44,21,fg,PLZ_TEXT_CENTER,line);}
  txt(p,35,556,1210,36,19,muted,PLZ_TEXT_LEFT,"120 samples/style; nearest rank; 1% low = reciprocal mean slowest ceil(1%).");txt(p,35,598,1210,36,19,muted,PLZ_TEXT_LEFT,!strncmp(backend,"HOST",4)?"Slow >1/60 s / >1/30 s; host timings only, no physical display cadence.":"Slow >1/60 s / >1/30 s; present-return cadence, not scanout or game FPS.");
 }
 txt(p,35,662,1210,36,22,fg,PLZ_TEXT_CENTER,"A Start new run      B Return / cancel      + Exit");
}
