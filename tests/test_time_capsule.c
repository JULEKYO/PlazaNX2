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
    CHECK(plz_history_validate());size_t total=plz_history_count();CHECK(total==33&&total<=PLZ_HISTORY_MAX);CHECK(!plz_history_at(total));
    unsigned months[PLZ_HISTORY_MONTH_MAX];size_t month_count=plz_history_months(months);CHECK(month_count==9);
    CHECK(months[0]==202701&&months[month_count-1]==201905);
    char label[32];CHECK(plz_history_month_label(202610,label,sizeof label)&&!strcmp(label,"Oct 2026"));
    CHECK(!plz_history_month_label(202613,label,sizeof label));CHECK(!plz_history_month_label(202610,label,2));
    PlzHistoryResults r;PlzHistoryFilter f={0};CHECK(plz_history_filter(f,&r)&&r.count==total);
    CHECK(!strcmp(plz_history_at(r.index[0])->id,"plaza-r42"));CHECK(!strcmp(plz_history_at(r.index[total-1])->id,"smilebasic-origins"));
    f.oldest_first=true;CHECK(plz_history_filter(f,&r)&&!strcmp(plz_history_at(r.index[0])->id,"smilebasic-origins"));
    bool ns2jb=false,gap=false,day=false,range=false,community_growth=false;unsigned new_records=0;
    for(size_t i=0;i<total;i++){const PlzHistoryEntry*e=plz_history_at(i);size_t n=strlen(e->utc);day|=n==10;range|=n==21;
        if(e->source==PLZ_HISTORY_NS2JB){CHECK(!strncmp(e->url,"Sammy Hajhamid",14)&&n==21);ns2jb=true;}
        if(!strcmp(e->id,"community-growth")){CHECK(!strcmp(e->utc,"2025-06-18")&&e->source==PLZ_HISTORY_COMMUNITY&&e->evidence==PLZ_HISTORY_ANNOUNCEMENT);community_growth=true;}
        if(!strcmp(e->id,"early-record-gap")){CHECK(strstr(e->summary,"PICO-8")&&e->evidence==PLZ_HISTORY_ARCHIVE_GAP);gap=true;}
        if(!strcmp(e->id,"smilebasic-origins")){CHECK(n==10&&!strcmp(e->utc,"2019-05-23")&&e->source==PLZ_HISTORY_SMILEBOOM&&e->platform==PLZ_HISTORY_SWITCH1_CONTEXT);new_records|=1u;}
        if(!strcmp(e->id,"civilization-vii-release")){CHECK(n==10&&!strcmp(e->utc,"2025-06-05")&&e->source==PLZ_HISTORY_2K&&e->evidence==PLZ_HISTORY_PUBLICATION);new_records|=2u;}
        if(!strcmp(e->id,"smilebasic-services")){CHECK(n==21&&!strcmp(e->utc,"2026-10-21/2026-11-18")&&e->source==PLZ_HISTORY_SMILEBOOM&&e->evidence==PLZ_HISTORY_ANNOUNCEMENT);new_records|=4u;}
        if(!strcmp(e->id,"civswitch-milestone")){CHECK(n==10&&!strcmp(e->utc,"2026-11-01")&&e->source==PLZ_HISTORY_GEZINE&&e->evidence==PLZ_HISTORY_RELEASE&&!strstr(e->url,"http"));new_records|=8u;}
    }
    CHECK(ns2jb&&gap&&day&&range&&community_growth&&new_records==15u);
    CHECK(!strcmp(plz_history_at(1)->utc,"2024-12-26")&&plz_history_at(1)->source==PLZ_HISTORY_COMMUNITY);
    CHECK(plz_history_filter((PlzHistoryFilter){.month=202412,.source=PLZ_HISTORY_COMMUNITY},&r)&&r.count==1&&r.index[0]==1);
    for(unsigned source=1;source<PLZ_HISTORY_SOURCE_COUNT;source++){
        f=(PlzHistoryFilter){.source=(PlzHistorySource)source};CHECK(plz_history_filter(f,&r)&&r.count);
        for(size_t i=0;i<r.count;i++)CHECK(plz_history_at(r.index[i])->source==(PlzHistorySource)source);
    }
    for(unsigned platform=1;platform<PLZ_HISTORY_PLATFORM_COUNT;platform++){
        f=(PlzHistoryFilter){.platform=(PlzHistoryPlatform)platform};CHECK(plz_history_filter(f,&r)&&r.count);
        for(size_t i=0;i<r.count;i++)CHECK(plz_history_at(r.index[i])->platform==(PlzHistoryPlatform)platform);
    }
    for(size_t i=0;i<month_count;i++){f=(PlzHistoryFilter){.month=months[i]};CHECK(plz_history_filter(f,&r)&&r.count);for(size_t j=0;j<r.count;j++)CHECK(plz_history_month(plz_history_at(r.index[j]))==months[i]);}
    CHECK(!plz_history_filter((PlzHistoryFilter){.month=202502},&r));CHECK(!plz_history_filter((PlzHistoryFilter){.source=PLZ_HISTORY_SOURCE_COUNT},&r));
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
    PlzHistoryView v;CHECK(plz_history_view_open(&v));CHECK(v.results.count==total);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_LEFT)==PLZ_HVIEW_STAY&&v.entrance_focus==PLZ_HISTORY_ROOMS-1);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_RIGHT)==PLZ_HVIEW_STAY&&v.entrance_focus==0);
    CHECK(v.entrance&&v.filter.oldest_first&&plz_history_view_selected(&v)==plz_history_at(0));
    PlzPaint entrance_paint={rect,text,NULL,NULL};
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_history_view_paint(&v,&entrance_paint,(PlzStyle)style,NULL);
    size_t room_total=0;
    for(unsigned room=0;room<PLZ_HISTORY_ROOMS;room++){
        CHECK(v.entrance&&v.entrance_focus==room);
        for(int st=PLZ_WII;st<PLZ_STYLE_COUNT;st++)plz_history_view_paint(&v,&entrance_paint,(PlzStyle)st,NULL);
        CHECK(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&!v.entrance&&v.room==room&&v.results.count>0);
        if(room==0)CHECK(v.results.count==10);
        room_total+=v.results.count;
        for(size_t i=0;i<v.results.count;i++){
            v.selected=i;unsigned m=plz_history_month(plz_history_view_selected(&v));
            CHECK(room==(m<202610?0u:m<202612?1u:m<202701?2u:3u));
            for(int st=PLZ_WII;st<PLZ_STYLE_COUNT;st++)plz_history_view_paint(&v,&entrance_paint,(PlzStyle)st,NULL);
        }
        CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&v.entrance&&v.entrance_focus==room);
        CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.entrance);
    }
    CHECK(room_total==total&&v.visited_rooms==15u&&v.entrance_focus==0);
    CHECK(plz_history_view_touch(&v,700,400)==PLZ_HVIEW_STAY&&!v.entrance&&v.room==2);
    size_t growing_count=v.results.count;
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_MONTH_NEXT)==PLZ_HVIEW_STAY&&v.results.count==0&&v.room==2);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_RESET)==PLZ_HVIEW_STAY&&v.room==2&&v.results.count==growing_count);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&v.entrance&&v.entrance_focus==2);
    CHECK(plz_history_view_touch(&v,700,640)==PLZ_HVIEW_STAY&&!v.entrance&&v.room==PLZ_HISTORY_ROOMS);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.selected==PLZ_HISTORY_VIEW_ROWS);
    while(v.selected+1<v.results.count)CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_NEXT)==PLZ_HVIEW_STAY&&v.selected==v.results.count-1);
    const PlzHistoryEntry*e=plz_history_view_selected(&v);CHECK(plz_history_view_command(&v,PLZ_HVIEW_ORDER_TOGGLE)==PLZ_HVIEW_STAY&&e==plz_history_view_selected(&v)&&v.selected==0);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY&&v.media.active);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&!v.media.active);
    CHECK(plz_history_view_touch(&v,1080,570)==PLZ_HVIEW_STAY&&v.source_details);
    CHECK(plz_history_view_touch(&v,1100,640)==PLZ_HVIEW_STAY&&!v.source_details);
    CHECK(plz_history_view_touch(&v,960,110)==PLZ_HVIEW_STAY&&v.filter.source==PLZ_HISTORY_SEEDSOW&&v.results.count>=1);
    CHECK(plz_history_view_touch(&v,380,110)==PLZ_HVIEW_STAY&&v.filter.month==202701&&!v.results.count);
    CHECK(plz_history_view_touch(&v,580,640)==PLZ_HVIEW_STAY&&!v.results.count); /* gap/read-only counter */
    PlzPaint p={rect,text,NULL,NULL};
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_history_view_paint(&v,&p,(PlzStyle)style,NULL);
    CHECK(plz_history_view_touch(&v,400,640)==PLZ_HVIEW_STAY&&v.results.count==total);
    for(size_t i=0;i<plz_history_count();i++){
        v.selected=i;v.source_details=false;
        for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_history_view_paint(&v,&p,(PlzStyle)style,NULL);
        v.source_details=true;for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_history_view_paint(&v,&p,(PlzStyle)style,NULL);
    }
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY);CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&v.entrance);CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_CLOSE&&!v.active);
    CHECK(plz_history_view_open(&v));CHECK(plz_history_view_command(&v,PLZ_HVIEW_MONTH_NEXT)==PLZ_HVIEW_STAY&&v.timeline&&!v.entrance&&v.results.count==total);
    CHECK(v.filter.oldest_first&&v.selected==0);
    for(size_t i=0;i<total;i++){
        CHECK(v.selected==i);if(i+1<total)CHECK(plz_history_view_selected(&v)==plz_history_at(i));
        for(int st=PLZ_WII;st<PLZ_STYLE_COUNT;st++)plz_history_view_paint(&v,&p,(PlzStyle)st,NULL);
        CHECK(plz_history_view_command(&v,PLZ_HVIEW_PLATFORM_NEXT)==PLZ_HVIEW_STAY&&v.source_details);
        for(int st=PLZ_WII;st<PLZ_STYLE_COUNT;st++)plz_history_view_paint(&v,&p,(PlzStyle)st,NULL);
        CHECK(plz_history_view_command(&v,PLZ_HVIEW_PLATFORM_NEXT)==PLZ_HVIEW_STAY&&!v.source_details);
        CHECK(plz_history_view_command(&v,PLZ_HVIEW_RIGHT)==PLZ_HVIEW_STAY);
    }
    CHECK(v.selected==total-1);CHECK(plz_history_view_command(&v,PLZ_HVIEW_PAGE_PREV)==PLZ_HVIEW_STAY&&v.selected==total-6);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&v.entrance&&!v.timeline);
    CHECK(plz_history_view_touch(&v,1080,35)==PLZ_HVIEW_STAY&&v.timeline);
    CHECK(plz_history_view_touch(&v,270,640)==PLZ_HVIEW_STAY&&v.selected==5);
    CHECK(plz_history_view_touch(&v,110,640)==PLZ_HVIEW_STAY&&v.selected==0);
    CHECK(plz_history_view_touch(&v,1140,640)==PLZ_HVIEW_STAY&&v.entrance&&!v.timeline);
    CHECK(plz_history_view_touch(&v,1080,35)==PLZ_HVIEW_STAY&&v.timeline);
    CHECK(plz_history_view_touch(&v,510,490)==PLZ_HVIEW_STAY&&v.selected==1);
    CHECK(plz_history_view_touch(&v,510,490)==PLZ_HVIEW_STAY&&v.media.active);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&!v.media.active&&v.timeline&&v.selected==1);
    CHECK(plz_history_view_touch(&v,1070,365)==PLZ_HVIEW_STAY&&v.source_details);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&!v.source_details&&v.timeline);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_ORDER_TOGGLE)==PLZ_HVIEW_STAY&&!v.timeline&&!v.entrance&&v.selected==1);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_ORDER_TOGGLE)==PLZ_HVIEW_STAY&&!v.filter.oldest_first);
    const PlzHistoryEntry* kept=plz_history_view_selected(&v);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_TIMELINE)==PLZ_HVIEW_STAY&&v.timeline&&v.filter.oldest_first&&plz_history_view_selected(&v)==kept);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_TIMELINE)==PLZ_HVIEW_STAY&&!v.timeline&&!v.filter.oldest_first&&plz_history_view_selected(&v)==kept);
    CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&v.entrance);CHECK(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_CLOSE);
    printf("Time Capsule: %zu records, %u checks, %u bounded rectangles, %u bounded labels, six theme paints per record\n",plz_history_count(),checks,rects,labels);
    return 0;
}
