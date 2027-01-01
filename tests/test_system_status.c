#include "system_status.h"
#include "system_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {PlzRect b[32];size_t n;} Bounds;
static void r(void*c,PlzRect b,int rad,uint32_t col){(void)c;(void)rad;(void)col;assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
static void t(void*c,PlzRect b,int sz,uint32_t col,PlzTextAlign a,const char*s){(void)a;assert(sz>0&&s);r(c,b,0,col);Bounds*x=c;assert(x->n<32);for(size_t i=0;i<x->n;i++){PlzRect q=x->b[i];assert(b.x>=q.x+q.w||q.x>=b.x+b.w||b.y>=q.y+q.h||q.y>=b.y+b.h);}x->b[x->n++]=b;}
int main(void){
 PlzSystemStatus s={0};char b[100];plz_status_time(&s,b,sizeof b);assert(!strcmp(b,"--:--"));
 assert(!plz_status_clock(&s,2027,2,29,25,0)&&!s.clock.known);
 assert(plz_status_clock(&s,2028,2,29,19,9));plz_status_time(&s,b,sizeof b);assert(!strcmp(b,"19:09"));plz_status_date(&s,b,sizeof b);assert(!strcmp(b,"2028-02-29"));
 assert(!plz_status_battery(&s,101,true,true));assert(plz_status_battery(&s,78,true,true));plz_status_battery_text(&s,b,sizeof b);assert(!strcmp(b,"78% CHARGING"));
 assert(!plz_status_storage(&s.internal,1,2));assert(plz_status_storage(&s.internal,10737418240,5368709120));plz_status_space(&s.internal,b,sizeof b);assert(!strcmp(b,"5.0 GiB free / 10.0 GiB total"));
 Bounds bounds={0};PlzPaint p={r,t,&bounds,NULL};for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){bounds.n=0;plz_system_paint(&s,&p,(PlzStyle)st,NULL);}
 puts("PASS system time/date/battery/charging/storage bounds, unavailable fallback and nonoverlapping system panel");
}
