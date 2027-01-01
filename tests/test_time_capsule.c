/* SPDX-License-Identifier: ISC */
#include "time_capsule_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned checks,rects,labels;
#define CHECK(q) do{assert(q);checks++;}while(0)
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)ctx;(void)radius;(void)color;CHECK(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);rects++;}
static void text(void*ctx,PlzRect r,int px,uint32_t c,PlzTextAlign a,const char*s){(void)ctx;(void)c;(void)a;CHECK(s&&px>0&&r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);labels++;}
uint32_t plz_theme_color(PlzStyle st,const PlzCustomColors*p,PlzColorSlot sl){(void)st;(void)p;return (uint32_t)sl;}
int main(void){
    CHECK(plz_history_validate());CHECK(plz_history_count()==19);CHECK(!plz_history_at(19));
    unsigned months[PLZ_HISTORY_MONTH_MAX];CHECK(plz_history_months(months)==4);
    CHECK(months[0]==202701&&months[1]==202612&&months[2]==202611&&months[3]==202610);
    char label[32];CHECK(plz_history_month_label(202610,label,sizeof label)&&!strcmp(label,"Oct 2026"));
    CHECK(!plz_history_month_label(202613,label,sizeof label));CHECK(!plz_history_month_label(202610,label,2));
    PlzHistoryResults r;PlzHistoryFilter f={0};CHECK(plz_history_filter(f,&r)&&r.count==19);
    CHECK(!strcmp(plz_history_at(r.index[0])->id,"plaza-r42"));CHECK(!strcmp(plz_history_at(r.index[18])->id,"seedsow-013"));
    f.oldest_first=true;CHECK(plz_history_filter(f,&r)&&!strcmp(plz_history_at(r.index[0])->id,"seedsow-013"));
    for(unsigned source=1;source<PLZ_HISTORY_SOURCE_COUNT;source++){
        f=(PlzHistoryFilter){.source=(PlzHistorySource)source};CHECK(plz_history_filter(f,&r)&&r.count);
        for(size_t i=0;i<r.count;i++)CHECK(plz_history_at(r.index[i])->source==(PlzHistorySource)source);
    }
    for(unsigned platform=1;platform<PLZ_HISTORY_PLATFORM_COUNT;platform++){
        f=(PlzHistoryFilter){.platform=(PlzHistoryPlatform)platform};CHECK(plz_history_filter(f,&r)&&r.count);
        for(size_t i=0;i<r.count;i++)CHECK(plz_history_at(r.index[i])->platform==(PlzHistoryPlatform)platform);
    }
    for(size_t i=0;i<4;i++){f=(PlzHistoryFilter){.month=months[i]};CHECK(plz_history_filter(f,&r)&&r.count);for(size_t j=0;j<r.count;j++)CHECK(plz_history_month(plz_history_at(r.index[j]))==months[i]);}
    CHECK(!plz_history_filter((PlzHistoryFilter){.month=202501},&r));CHECK(!plz_history_filter((PlzHistoryFilter){.source=PLZ_HISTORY_SOURCE_COUNT},&r));
    for(size_t i=0;i<plz_history_count();i++){
        const PlzHistoryEntry*e=plz_history_at(i);char rows[12][64],url[200]={0};
        size_t n=plz_history_wrap(e->url,47,rows,12,false);CHECK(n<=5&&n>=1);
        for(size_t j=0;j<n;j++)strcat(url,rows[j]);
        CHECK(!strcmp(url,e->url));
        n=plz_history_wrap(e->summary,42,rows,12,true);CHECK(n<=7&&n>0);
        char summary[256]={0};for(size_t j=0;j<n;j++){if(j)strcat(summary," ");strcat(summary,rows[j]);}
        CHECK(!strcmp(summary,e->summary));
        n=plz_history_wrap(e->title,30,rows,12,true);CHECK(n<=2&&n>0);
    }
    PlzHistoryView v;CHECK(plz_history_view_open(&v));CHECK(v.results.count==19);
    CHECK(!strcmp(plz_history_view_selected(&v)->id,"plaza-r42"));CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.selected==7);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.selected==14);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.selected==18);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.selected==18);
    const PlzHistoryEntry*e=plz_history_view_selected(&v);CHECK(plz_history_view_command(&v,PLZ_HVIEW_ORDER_TOGGLE)==PLZ_HVIEW_STAY&&e==plz_history_view_selected(&v)&&v.selected==0);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.source_details);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&!v.source_details);
    CHECK(plz_history_view_touch(&v,940,640)==PLZ_HVIEW_STAY&&v.source_details);
    CHECK(plz_history_view_touch(&v,1100,640)==PLZ_HVIEW_STAY&&!v.source_details);
    CHECK(plz_history_view_touch(&v,960,110)==PLZ_HVIEW_STAY&&v.filter.source==PLZ_HISTORY_SEEDSOW&&v.results.count==1);
    CHECK(plz_history_view_touch(&v,380,110)==PLZ_HVIEW_STAY&&v.filter.month==202701&&!v.results.count);
    CHECK(plz_history_view_touch(&v,580,640)==PLZ_HVIEW_STAY&&!v.results.count); /* gap/read-only counter */
    PlzPaint p={rect,text,NULL,NULL};
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_history_view_paint(&v,&p,(PlzStyle)style,NULL);
    CHECK(plz_history_view_touch(&v,400,640)==PLZ_HVIEW_STAY&&v.results.count==19);
    for(size_t i=0;i<plz_history_count();i++){
        v.selected=i;v.source_details=false;
        for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_history_view_paint(&v,&p,(PlzStyle)style,NULL);
        v.source_details=true;for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_history_view_paint(&v,&p,(PlzStyle)style,NULL);
    }
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY);CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_CLOSE&&!v.active);
    printf("Time Capsule: %zu records, %u checks, %u bounded rectangles, %u bounded labels, six theme paints per record\n",plz_history_count(),checks,rects,labels);
    return 0;
}
