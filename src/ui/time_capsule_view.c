/* SPDX-License-Identifier: ISC */
#include "time_capsule_view.h"
#include "museum_articles.h"
#include <stdio.h>
#include <string.h>
#define VIEW_WIDTH 1280
static const PlzRect filters[]={{28,78,225,53},{263,78,245,53},{518,78,334,53},{862,78,390,53}};
static const PlzRect prev={28,615,158,50},next={196,615,158,50},details={831,615,200,50},back={1041,615,211,50},reset={364,615,145,50};
static const PlzRect timeline_toggle={891,15,361,49};
static const PlzRect more={931,550,300,35};
static PlzRect row_rect(size_t i){return (PlzRect){48,184+(int)i*82,520,74};}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static unsigned room_for(const PlzHistoryEntry *e){
    unsigned month=plz_history_month(e);
    return month<202610?0:month<202612?1:month<202701?2:3;
}
static size_t room_count(unsigned room){
    size_t n=0;for(size_t i=0;i<plz_history_count();i++)if(room_for(plz_history_at(i))==room)n++;
    return n;
}
static PlzRect room_rect(unsigned i){return (PlzRect){62+(int)i*294,397,278,191};}
const PlzHistoryEntry*plz_history_view_selected(const PlzHistoryView*v){return v&&v->active&&v->selected<v->results.count?plz_history_at(v->results.index[v->selected]):NULL;}
static bool refresh(PlzHistoryView*v,bool preserve){
    const PlzHistoryEntry*e=preserve?plz_history_view_selected(v):NULL;
    PlzHistoryResults r;if(!plz_history_filter(v->filter,&r))return false;
    if(v->room<PLZ_HISTORY_ROOMS){size_t n=0;for(size_t i=0;i<r.count;i++)if(room_for(plz_history_at(r.index[i]))==v->room)r.index[n++]=r.index[i];r.count=n;}
    v->results=r;v->selected=0;
    if(e)for(size_t i=0;i<r.count;i++)if(plz_history_at(r.index[i])==e){v->selected=i;break;}
    if(!r.count)v->source_details=false;
    return true;
}
bool plz_history_view_open(PlzHistoryView*v){
    if(!v||!plz_history_validate())return false;
    memset(v,0,sizeof *v);v->active=true;v->entrance=true;v->room=PLZ_HISTORY_ROOMS;v->filter.oldest_first=true;v->month_count=plz_history_months(v->months);return refresh(v,false);
}
bool plz_history_view_media_root(PlzHistoryView*v,const char*root){
    if(!v||!root||strlen(root)>=sizeof v->media_root)return false;
    snprintf(v->media_root,sizeof v->media_root,"%s",root);return true;
}
void plz_history_view_media_observer(PlzHistoryView*v,PlzMuseumImageObserve fn,void*ctx){if(v&&!v->media.active){v->media_observer=fn;v->media_observer_ctx=ctx;}}
void plz_history_view_dispose(PlzHistoryView*v){if(v){plz_museum_media_close(&v->media);v->active=false;}}
static void enter_room(PlzHistoryView*v,unsigned room){
    if(room>PLZ_HISTORY_ROOMS)return;
    v->room=room;v->entrance=false;v->timeline=false;v->source_details=false;v->month_index=0;
    v->filter=(PlzHistoryFilter){.oldest_first=true};
    if(room<PLZ_HISTORY_ROOMS){v->entrance_focus=room;v->visited_rooms|=1u<<room;}
    (void)refresh(v,false);
}
/* A second, chronological browse axis; the existing filtered list is preserved. */
static void timeline_open(PlzHistoryView*v){
    const bool entrance=v->entrance;if(entrance)enter_room(v,PLZ_HISTORY_ROOMS);
    v->timeline_from_entrance=entrance;v->timeline_previous_order=v->filter.oldest_first;
    v->timeline=true;v->source_details=false;v->filter.oldest_first=true;(void)refresh(v,true);
}
static void timeline_leave(PlzHistoryView*v,bool back_to_origin){
    bool entrance=back_to_origin&&v->timeline_from_entrance;v->timeline=false;v->source_details=false;
    v->filter.oldest_first=v->timeline_previous_order;(void)refresh(v,true);v->timeline_from_entrance=false;
    if(entrance){v->entrance=true;v->room=PLZ_HISTORY_ROOMS;}
}
static size_t timeline_start(const PlzHistoryView*v){size_t n=v->results.count;if(n<=5)return 0;size_t x=v->selected>2?v->selected-2:0;return x>n-5?n-5:x;}
static PlzRect timeline_node(size_t i){return (PlzRect){40+(int)i*243,438,228,127};}
static const char*room_short(unsigned room){static const char*const names[]={"Beginnings","Early ecosystem","Growing scene","Recent history"};return room<PLZ_HISTORY_ROOMS?names[room]:"All eras";}
PlzHistoryViewResult plz_history_view_command(PlzHistoryView*v,PlzHistoryViewCommand cmd){
    if(!v||!v->active)return PLZ_HVIEW_CLOSE;
    if(v->media.active){
        PlzMuseumCommand c;
        switch(cmd){
        case PLZ_HVIEW_BACK:c=PLZ_MM_BACK;break;
        case PLZ_HVIEW_PAGE_PREV:c=PLZ_MM_PREVIOUS_TAB;break;
        case PLZ_HVIEW_PAGE_NEXT:c=PLZ_MM_NEXT_TAB;break;
        /* D-pad/stick reads pages, selects gallery slots at fit, pans zoomed art. */
        case PLZ_HVIEW_UP:c=(v->media.tab==PLZ_MM_GALLERY&&v->media.zoom>1)?PLZ_MM_PAN_UP:PLZ_MM_PREVIOUS;break;
        case PLZ_HVIEW_DOWN:c=(v->media.tab==PLZ_MM_GALLERY&&v->media.zoom>1)?PLZ_MM_PAN_DOWN:PLZ_MM_NEXT;break;
        case PLZ_HVIEW_LEFT:c=(v->media.tab==PLZ_MM_GALLERY&&v->media.zoom>1)?PLZ_MM_PAN_LEFT:PLZ_MM_PREVIOUS;break;
        case PLZ_HVIEW_RIGHT:c=(v->media.tab==PLZ_MM_GALLERY&&v->media.zoom>1)?PLZ_MM_PAN_RIGHT:PLZ_MM_NEXT;break;
        case PLZ_HVIEW_MONTH_NEXT:c=PLZ_MM_ZOOM_IN;break;
        case PLZ_HVIEW_MONTH_PREV:c=PLZ_MM_ZOOM_OUT;break;
        /* Dedicated shoulder navigation remains available while D-pad pans. */
        case PLZ_HVIEW_SOURCE_PREV:c=PLZ_MM_PREVIOUS;break;
        case PLZ_HVIEW_SOURCE_NEXT:c=PLZ_MM_NEXT;break;
        case PLZ_HVIEW_ORDER_TOGGLE:case PLZ_HVIEW_RESET:c=PLZ_MM_RESET;break;
        case PLZ_HVIEW_ACCEPT:c=PLZ_MM_SELECT;break;
        case PLZ_HVIEW_PLATFORM_NEXT:c=PLZ_MM_RESET;break;
        default:return PLZ_HVIEW_STAY;
        }
        (void)plz_museum_media_command(&v->media,c);return PLZ_HVIEW_STAY;
    }
    if(v->timeline){
        if(cmd==PLZ_HVIEW_TIMELINE||cmd==PLZ_HVIEW_ORDER_TOGGLE){timeline_leave(v,false);return PLZ_HVIEW_STAY;}
        if(cmd==PLZ_HVIEW_BACK){if(v->source_details)v->source_details=false;else timeline_leave(v,true);return PLZ_HVIEW_STAY;}
        if(cmd==PLZ_HVIEW_PLATFORM_NEXT||cmd==PLZ_HVIEW_SOURCE_DETAILS){if(v->results.count)v->source_details=!v->source_details;return PLZ_HVIEW_STAY;}
        if(cmd==PLZ_HVIEW_LEFT)cmd=PLZ_HVIEW_UP;
        if(cmd==PLZ_HVIEW_RIGHT)cmd=PLZ_HVIEW_DOWN;
        /* Shoulder paging keeps its old meaning; no unadvertised filter mutations. */
        if(cmd!=PLZ_HVIEW_UP&&cmd!=PLZ_HVIEW_DOWN&&cmd!=PLZ_HVIEW_PAGE_PREV&&cmd!=PLZ_HVIEW_PAGE_NEXT&&cmd!=PLZ_HVIEW_ACCEPT&&cmd!=PLZ_HVIEW_MEDIA)return PLZ_HVIEW_STAY;
    }else if(cmd==PLZ_HVIEW_TIMELINE||(v->entrance&&cmd==PLZ_HVIEW_MONTH_NEXT)){timeline_open(v);return PLZ_HVIEW_STAY;}
    if(v->entrance){
        if(cmd==PLZ_HVIEW_BACK){v->active=false;return PLZ_HVIEW_CLOSE;}
        if(cmd==PLZ_HVIEW_ACCEPT){enter_room(v,v->entrance_focus);return PLZ_HVIEW_STAY;}
        if(cmd==PLZ_HVIEW_ORDER_TOGGLE){enter_room(v,PLZ_HISTORY_ROOMS);return PLZ_HVIEW_STAY;}
        if(cmd==PLZ_HVIEW_UP||cmd==PLZ_HVIEW_LEFT||cmd==PLZ_HVIEW_PAGE_PREV)v->entrance_focus=(v->entrance_focus+PLZ_HISTORY_ROOMS-1)%PLZ_HISTORY_ROOMS;
        if(cmd==PLZ_HVIEW_DOWN||cmd==PLZ_HVIEW_RIGHT||cmd==PLZ_HVIEW_PAGE_NEXT)v->entrance_focus=(v->entrance_focus+1)%PLZ_HISTORY_ROOMS;
        return PLZ_HVIEW_STAY;
    }
    switch(cmd){
    case PLZ_HVIEW_UP:if(v->selected)v->selected--;break;
    case PLZ_HVIEW_DOWN:if(v->selected+1<v->results.count)v->selected++;break;
    case PLZ_HVIEW_LEFT:case PLZ_HVIEW_PAGE_PREV:v->selected=v->selected>=PLZ_HISTORY_VIEW_ROWS?v->selected-PLZ_HISTORY_VIEW_ROWS:0;break;
    case PLZ_HVIEW_RIGHT:case PLZ_HVIEW_PAGE_NEXT:if(v->results.count){size_t n=v->selected+PLZ_HISTORY_VIEW_ROWS;v->selected=n<v->results.count?n:v->results.count-1;}break;
    case PLZ_HVIEW_SOURCE_PREV:case PLZ_HVIEW_SOURCE_NEXT:
        v->filter.source=(PlzHistorySource)(((unsigned)v->filter.source+(cmd==PLZ_HVIEW_SOURCE_PREV?PLZ_HISTORY_SOURCE_COUNT-1:1))%PLZ_HISTORY_SOURCE_COUNT);(void)refresh(v,false);break;
    case PLZ_HVIEW_PLATFORM_NEXT:
        v->filter.platform=(PlzHistoryPlatform)(((unsigned)v->filter.platform+1)%PLZ_HISTORY_PLATFORM_COUNT);(void)refresh(v,false);break;
    case PLZ_HVIEW_MONTH_PREV:case PLZ_HVIEW_MONTH_NEXT:{
        size_t count=v->month_count+1;v->month_index=(v->month_index+(cmd==PLZ_HVIEW_MONTH_PREV?count-1:1))%count;
        v->filter.month=v->month_index?v->months[v->month_index-1]:0;(void)refresh(v,false);break;}
    case PLZ_HVIEW_ORDER_TOGGLE:v->filter.oldest_first=!v->filter.oldest_first;(void)refresh(v,true);break;
    case PLZ_HVIEW_SOURCE_DETAILS:if(v->results.count)v->source_details=!v->source_details;break;
    case PLZ_HVIEW_ACCEPT:case PLZ_HVIEW_MEDIA:{const PlzHistoryEntry*e=plz_history_view_selected(v);if(e&&plz_museum_media_open(&v->media,e,v->media_root))plz_museum_media_observer(&v->media,v->media_observer,v->media_observer_ctx);break;}
    case PLZ_HVIEW_BACK:if(v->source_details)v->source_details=false;else{v->entrance=true;v->room=PLZ_HISTORY_ROOMS;v->filter=(PlzHistoryFilter){.oldest_first=true};v->month_index=0;(void)refresh(v,false);}break;
    case PLZ_HVIEW_TIMELINE:break;
    case PLZ_HVIEW_RESET:v->filter=(PlzHistoryFilter){.oldest_first=true};v->month_index=0;v->source_details=false;(void)refresh(v,false);break;
    }
    return PLZ_HVIEW_STAY;
}
PlzHistoryViewResult plz_history_view_touch(PlzHistoryView*v,int x,int y){
    if(!v||!v->active)return PLZ_HVIEW_CLOSE;
    if(v->media.active){(void)plz_museum_media_touch(&v->media,x,y);return PLZ_HVIEW_STAY;}
    if(hit(timeline_toggle,x,y))return plz_history_view_command(v,PLZ_HVIEW_TIMELINE);
    if(v->timeline){
        if(hit(prev,x,y))return plz_history_view_command(v,PLZ_HVIEW_PAGE_PREV);
        if(hit(next,x,y))return plz_history_view_command(v,PLZ_HVIEW_PAGE_NEXT);
        if(hit(details,x,y))return plz_history_view_command(v,PLZ_HVIEW_ACCEPT);
        if(hit(back,x,y))return plz_history_view_command(v,PLZ_HVIEW_BACK);
        if(hit((PlzRect){915,345,302,43},x,y))return plz_history_view_command(v,PLZ_HVIEW_SOURCE_DETAILS);
        size_t first=timeline_start(v);for(size_t i=0;i<5&&first+i<v->results.count;i++)if(hit(timeline_node(i),x,y)){bool same=v->selected==first+i;v->selected=first+i;if(same)return plz_history_view_command(v,PLZ_HVIEW_ACCEPT);return PLZ_HVIEW_STAY;}
        return PLZ_HVIEW_STAY;
    }
    if(v->entrance){
        if(hit((PlzRect){945,615,307,70},x,y))return plz_history_view_command(v,PLZ_HVIEW_BACK);
        if(hit((PlzRect){28,615,455,70},x,y))return plz_history_view_command(v,PLZ_HVIEW_ACCEPT);
        if(hit((PlzRect){493,615,435,70},x,y))return plz_history_view_command(v,PLZ_HVIEW_ORDER_TOGGLE);
        for(unsigned i=0;i<PLZ_HISTORY_ROOMS;i++)if(hit(room_rect(i),x,y)){enter_room(v,i);return PLZ_HVIEW_STAY;}
        return PLZ_HVIEW_STAY;
    }
    if(hit(more,x,y))return plz_history_view_command(v,PLZ_HVIEW_SOURCE_DETAILS);
    if(hit(filters[0],x,y))return plz_history_view_command(v,PLZ_HVIEW_ORDER_TOGGLE);
    if(hit(filters[1],x,y))return plz_history_view_command(v,PLZ_HVIEW_MONTH_NEXT);
    if(hit(filters[2],x,y))return plz_history_view_command(v,PLZ_HVIEW_PLATFORM_NEXT);
    if(hit(filters[3],x,y))return plz_history_view_command(v,PLZ_HVIEW_SOURCE_NEXT);
    if(hit(prev,x,y))return plz_history_view_command(v,PLZ_HVIEW_PAGE_PREV);
    if(hit(next,x,y))return plz_history_view_command(v,PLZ_HVIEW_PAGE_NEXT);
    if(hit(reset,x,y))return plz_history_view_command(v,PLZ_HVIEW_RESET);
    if(hit(details,x,y))return plz_history_view_command(v,PLZ_HVIEW_ACCEPT);
    if(hit(back,x,y))return plz_history_view_command(v,PLZ_HVIEW_BACK);
    size_t start=v->selected/PLZ_HISTORY_VIEW_ROWS*PLZ_HISTORY_VIEW_ROWS;
    for(size_t i=0;i<PLZ_HISTORY_VIEW_ROWS&&start+i<v->results.count;i++)if(hit(row_rect(i),x,y)){
        bool same=v->selected==start+i;v->selected=start+i;if(same)return plz_history_view_command(v,PLZ_HVIEW_ACCEPT);break;
    }
    return PLZ_HVIEW_STAY;
}
size_t plz_history_wrap(const char*s,size_t maximum,char out[][64],size_t capacity,bool words){
    if(!s||!out||!maximum||maximum>=64)return 0;
    size_t n=0;
    while(*s&&n<capacity){
        size_t remaining=strlen(s),len=remaining<maximum?remaining:maximum;
        if(words&&remaining>maximum){size_t k=len;while(k&&s[k]!=' ')k--;if(k)len=k;}
        memcpy(out[n],s,len);out[n][len]=0;n++;s+=len;
        if(words)while(*s==' ')s++;
    }
    /* Return count only, caller knows maximum supported source/summary lengths. */
    return n;
}
static void label(const PlzPaint*p,PlzRect r,int size,uint32_t color,const char*s){p->text(p->ctx,r,size,color,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,11,bg);p->text(p->ctx,r,20,fg,PLZ_TEXT_CENTER,s);}
static void lines(const PlzPaint*p,const char*s,int x,int y,int width,int h,int size,uint32_t color,size_t columns,size_t max,bool words){
    char rows[12][64];if(max>12)max=12;size_t n=plz_history_wrap(s,columns,rows,max,words);for(size_t i=0;i<n;i++)label(p,(PlzRect){x,y+(int)i*h,width,h},size,color,rows[i]);
}
/* Original geometric museum mark, not a reconstruction of any historical
 * media. The palette follows the active style and custom accessibility colors. */
static void monument(const PlzPaint*p,int x,int y,uint32_t a,uint32_t surface){
    p->rect(p->ctx,(PlzRect){x,y,56,48},10,a);
    p->rect(p->ctx,(PlzRect){x+8,y+9,40,5},2,surface);
    for(int col=0;col<3;col++)p->rect(p->ctx,(PlzRect){x+11+col*13,y+18,7,17},2,surface);
    p->rect(p->ctx,(PlzRect){x+7,y+39,42,4},2,surface);
}
static const char*era(unsigned room){
    static const char*const names[]={"01  |  The beginnings","02  |  Early ecosystem","03  |  A growing community","04  |  Recent history","Exhibition timeline"};
    return names[room<=PLZ_HISTORY_ROOMS?room:PLZ_HISTORY_ROOMS];
}
static void era_art(const PlzPaint*p,int x,int y,unsigned room,uint32_t a,uint32_t surface,uint32_t bg,uint32_t muted){
    if(room==0){ /* Public discussion: original overlapping speech panels. */
        p->rect(p->ctx,(PlzRect){x+20,y+10,126,56},13,a);
        p->rect(p->ctx,(PlzRect){x+38,y+60,14,16},3,a);
        p->rect(p->ctx,(PlzRect){x+83,y+47,126,44},11,bg);
        p->rect(p->ctx,(PlzRect){x+174,y+82,13,15},2,bg);
        for(int i=0;i<3;i++){p->rect(p->ctx,(PlzRect){x+44+i*27,y+30,14,5},2,surface);p->rect(p->ctx,(PlzRect){x+104+i*27,y+66,14,5},2,a);}
    }else if(room==1){ /* An abstract display and its emerging visuals. */
        p->rect(p->ctx,(PlzRect){x+32,y+4,166,83},12,a);
        p->rect(p->ctx,(PlzRect){x+40,y+12,150,67},8,bg);
        p->rect(p->ctx,(PlzRect){x+55,y+43,29,25},5,muted);
        p->rect(p->ctx,(PlzRect){x+90,y+27,37,41},6,a);
        p->rect(p->ctx,(PlzRect){x+133,y+18,40,50},6,surface);
        p->rect(p->ctx,(PlzRect){x+106,y+84,15,12},2,a);
        p->rect(p->ctx,(PlzRect){x+76,y+94,78,6},3,a);
    }else if(room==2){ /* Connected archive resources, no technical diagram. */
        p->rect(p->ctx,(PlzRect){x+50,y+25,130,6},3,muted);
        p->rect(p->ctx,(PlzRect){x+110,y+30,6,40},3,muted);
        p->rect(p->ctx,(PlzRect){x+19,y+6,63,45},10,bg);
        p->rect(p->ctx,(PlzRect){x+145,y+6,63,45},10,bg);
        p->rect(p->ctx,(PlzRect){x+78,y+62,72,37},10,a);
        for(int i=0;i<3;i++){
            p->rect(p->ctx,(PlzRect){x+28+i*16,y+25,9,6},2,a);
            p->rect(p->ctx,(PlzRect){x+154+i*16,y+25,9,6},2,a);
            p->rect(p->ctx,(PlzRect){x+90+i*17,y+78,9,6},2,surface);
        }
    }else{ /* Modern ecosystem mosaic. */
        for(int row=0;row<2;row++)for(int col=0;col<4;col++){
            int i=row*4+col;
            p->rect(p->ctx,(PlzRect){x+28+col*44,y+6+row*47,36,39},7,(i==0||i==5||i==7)?a:bg);
            p->rect(p->ctx,(PlzRect){x+39+col*44,y+20+row*47,14,11},3,(i==0||i==5||i==7)?surface:a);
        }
    }
}
static void timeline_paint(const PlzHistoryView*v,const PlzPaint*p,uint32_t bg,uint32_t surface,uint32_t fg,uint32_t accent,uint32_t muted){
    char line[120];size_t n=v->results.count,start=timeline_start(v);const PlzHistoryEntry*e=plz_history_view_selected(v);
    p->rect(p->ctx,(PlzRect){28,85,1224,315},18,surface);
    label(p,(PlzRect){46,97,320,31},22,accent,"CHRONOLOGICAL GALLERY");
    if(e){
        unsigned room=room_for(e);snprintf(line,sizeof line,"ERA %02u / 04   %s",room+1,room_short(room));label(p,(PlzRect){46,138,322,29},19,fg,line);
        p->rect(p->ctx,(PlzRect){46,171,292,153},12,bg);era_art(p,76,197,room,accent,surface,bg,muted);
        label(p,(PlzRect){46,332,292,26},17,muted,"Original era illustration");
        label(p,(PlzRect){46,361,292,26},17,accent,plz_museum_article(e->id)?"Extended article available":"Brief archive record");
        if(strlen(e->utc)==21)snprintf(line,sizeof line,"%.10s to %.10s  |  Date range",e->utc,e->utc+11);else if(strlen(e->utc)==10)snprintf(line,sizeof line,"%.10s  |  Date of record",e->utc);else snprintf(line,sizeof line,"%.10s %.8s UTC",e->utc,e->utc+11);
        label(p,(PlzRect){365,105,850,27},20,accent,line);
        lines(p,e->title,365,136,850,36,32,fg,45,2,true);
        snprintf(line,sizeof line,"%s | %s",plz_history_source_name(e->source),plz_history_evidence_name(e->evidence));label(p,(PlzRect){365,210,850,26},18,muted,line);
        if(v->source_details)lines(p,e->url,365,245,850,25,18,fg,67,4,strncmp(e->url,"https://",8)!=0);else lines(p,e->summary,365,245,850,25,20,fg,62,4,true);
        button(p,(PlzRect){915,345,302,43},bg,fg,v->source_details?"Y  Hide citation":"Y  Show citation");
    }else{label(p,(PlzRect){46,150,1150,40},30,fg,"No exhibits match these filters");label(p,(PlzRect){46,215,1150,34},22,muted,"Return to the list to change the archive filters.");}
    snprintf(line,sizeof line,"%s  |  Exhibits in record order, not to scale",v->room<PLZ_HISTORY_ROOMS?room_short(v->room):"All eras");label(p,(PlzRect){28,402,1224,28},18,muted,line);
    p->rect(p->ctx,(PlzRect){31,581,1218,5},2,muted);
    for(size_t i=0;i<5&&start+i<n;i++){
        const PlzHistoryEntry*r=plz_history_at(v->results.index[start+i]);PlzRect q=timeline_node(i);bool selected=start+i==v->selected;
        p->rect(p->ctx,q,12,selected?accent:surface);if(selected)p->rect(p->ctx,(PlzRect){q.x+3,q.y+3,q.w-6,q.h-6},10,surface);
        snprintf(line,sizeof line,"%.10s",r->utc);label(p,(PlzRect){q.x+12,q.y+8,q.w-24,24},18,accent,line);
        lines(p,r->title,q.x+12,q.y+35,q.w-24,24,19,fg,19,3,true);
        snprintf(line,sizeof line,"ERA %02u%s",room_for(r)+1,selected?"  SELECTED":"");label(p,(PlzRect){q.x+12,q.y+104,q.w-24,20},14,selected?accent:muted,line);
        p->rect(p->ctx,(PlzRect){q.x+q.w/2-2,565,4,18},2,selected?accent:muted);p->rect(p->ctx,(PlzRect){q.x+q.w/2-8,575,16,16},8,selected?accent:surface);
    }
    snprintf(line,sizeof line,"%zu / %zu exhibits",n?v->selected+1:0,n);p->text(p->ctx,(PlzRect){519,616,302,26},19,fg,PLZ_TEXT_CENTER,line);
    p->rect(p->ctx,(PlzRect){532,650,276,6},3,muted);if(n)p->rect(p->ctx,(PlzRect){532,650,(int)(276*(v->selected+1)/n),6},3,accent);
    button(p,prev,surface,fg,v->selected?"L Previous":"First exhibit");button(p,next,surface,fg,v->selected+1<n?"R Next":"Last exhibit");button(p,details,surface,fg,"A Open exhibit");button(p,back,surface,fg,"B Back");
    p->text(p->ctx,(PlzRect){28,676,1224,32},17,muted,PLZ_TEXT_CENTER,"Left / Right Exhibit | L/R Jump 5 | A Read / Gallery | Y Citation | X List | B Back");
}
#include "showcase/paint.h"
#include "showcase/archive.inc"
#include "../../third_party/stb/stb_image.h"
static void lobby(const PlzHistoryView*v,const PlzPaint*p){
    static const char*const names[]={"The beginnings","Early ecosystem","Growing community","Recent history"};
    static const char*const dates[]={"2019 - SEP 2026","OCT - NOV 2026","DEC 2026","JAN 2027"};
    static const char*const story[]={
        "From SmileBASIC to the first days of Switch 2.",
        "The first public tools take shape.",
        "A community starts shipping its own apps.",
        "The latest releases in the Plaza archive."
    };
    const unsigned amber=0xffac66, paper=0xfff3da, ink=0x0e1018, grey=0xb9b7c4;
    unsigned f=v->entrance_focus%PLZ_HISTORY_ROOMS;
    char line[96];
    /* The only photo is a fixed, bundled 896 x 322 JPEG. Decode once on
       the UI thread, retain at most 1.11 MiB for subsequent visits. */
    static unsigned char *photo;
    static bool attempted;
    fill(p,0,0,1280,720,0,ink);
    if(p->image&&!attempted){
        int w,h,n;
        attempted=true;
        photo=stbi_load_from_memory(archive_photo,sizeof archive_photo,&w,&h,&n,4);
        if(photo&&(w!=896||h!=322)){stbi_image_free(photo);photo=NULL;}
    }
    if(p->image&&photo)p->image(p->ctx,(PlzRect){0,0,1280,460},0,photo,896,322);
    for(int k=0;k<4;k++)fill(p,62+k*9,40,6,23,0,shade(amber,0xf44436,k*72));
    type(p,114,32,590,40,18,paper,"P L A Z A    /    DIGITAL MUSEUM");
    fill(p,994,17,234,45,22,ink);
    center(p,(PlzRect){994,17,234,45},19,paper,"+    Explore timeline");
    type(p,56,107,577,99,87,paper,"Time Capsule");
    snprintf(line,sizeof line,"CHAPTER   0%u    /    %zu EXHIBITS",f+1,room_count(f));
    type(p,63,240,600,29,18,amber,line);
    type(p,60,271,572,61,44,paper,names[f]);
    type(p,63,337,571,42,21,grey,story[f]);
    for(int i=0;i<117;i++)fill(p,62+i*10,447-(i%5==0?11:4),1,i%5==0?11:4,0,0x58515a);
    fill(p,62,449,1157,2,0,0x575361);
    fill(p,62,449,21+294*f,2,0,amber);
    for(unsigned i=0;i<PLZ_HISTORY_ROOMS;i++){
        int x=room_rect(i).x;
        bool focused=i==f,seen=(v->visited_rooms&(1u<<i))!=0;
        fill(p,x+9,438,24,24,12,ink);
        fill(p,x+12,441,18,18,9,focused?amber:grey);
        if(!seen)fill(p,x+16,445,10,10,5,ink);
        if(focused)fill(p,x+18,447,6,6,3,amber);
        type(p,x+9,479,264,31,18,focused?amber:grey,dates[i]);
        type(p,x+9,514,269,41,23,focused?paper:grey,names[i]);
        if(focused)fill(p,x+9,571,250,4,0,amber);
    }
    fill(p,61,607,1158,1,0,0x36333d);
    cue(p,65,638,232,"A","Enter chapter",amber,ink,paper);
    cue(p,537,638,257,"X","All exhibits",paper,ink,paper);
    cue(p,1110,638,125,"B","Back",paper,ink,paper);
}

void plz_history_view_paint(const PlzHistoryView*v,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal){
    if(!v||!v->active||!p||!p->text||!p->rect)return;
    if(v->media.active){plz_museum_media_paint(&v->media,p,style,pal);return;}
    if(v->entrance&&!v->timeline){lobby(v,p);return;}
    uint32_t bg=plz_theme_color(style,pal,PLZ_BG),surface=plz_theme_color(style,pal,PLZ_SURFACE),fg=plz_theme_color(style,pal,PLZ_TEXT),accent=plz_theme_color(style,pal,PLZ_ACCENT),muted=plz_theme_color(style,pal,PLZ_MUTED);
    if(!pal||!pal->mask){bg=0x0e1018;surface=0x21232f;fg=0xfff3da;accent=0xffac66;muted=0xb9b7c4;}
    char month[32],line[120];
    p->rect(p->ctx,(PlzRect){0,0,VIEW_WIDTH,720},0,bg);
    monument(p,28,12,accent,surface);
    label(p,(PlzRect){100,9,610,44},37,fg,"TIME CAPSULE");
    label(p,(PlzRect){103,49,600,26},17,muted,"THE DIGITAL MUSEUM  /  THE SWITCH 2 COMMUNITY");
    button(p,timeline_toggle,surface,fg,v->timeline?"R Stick   Return to list":v->entrance?"+   Explore timeline":"R Stick   Timeline");
    if(v->timeline){timeline_paint(v,p,bg,surface,fg,accent,muted);return;}
    (void)plz_history_month_label(v->filter.month,month,sizeof month);
    snprintf(line,sizeof line,"%s  [X]",v->filter.oldest_first?"Chronological":"Newest first");button(p,filters[0],surface,fg,line);
    snprintf(line,sizeof line,"%s  [+ / -]",month);button(p,filters[1],surface,fg,line);
    snprintf(line,sizeof line,"%s  [Y]",plz_history_platform_name(v->filter.platform));button(p,filters[2],surface,fg,line);
    snprintf(line,sizeof line,"%s  [ZL / ZR]",plz_history_source_name(v->filter.source));button(p,filters[3],surface,fg,line);
    size_t count=v->results.count,start=v->selected/PLZ_HISTORY_VIEW_ROWS*PLZ_HISTORY_VIEW_ROWS;
    const PlzHistoryEntry*e=plz_history_view_selected(v);
    label(p,(PlzRect){29,144,548,30},21,fg,era(v->room<PLZ_HISTORY_ROOMS?v->room:(e?room_for(e):PLZ_HISTORY_ROOMS)));
    p->rect(p->ctx,(PlzRect){34,188,3,390},1,muted);
    for(size_t i=0;i<PLZ_HISTORY_VIEW_ROWS&&start+i<count;i++){
        const PlzHistoryEntry*row=plz_history_at(v->results.index[start+i]);PlzRect r=row_rect(i);
        bool active=v->selected==start+i;
        p->rect(p->ctx,(PlzRect){29,r.y+30,13,13},6,active?accent:muted);
        p->rect(p->ctx,r,12,active?accent:surface);
        if(active)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},10,surface);
        char date[11];memcpy(date,row->utc,10);date[10]=0;
        label(p,(PlzRect){r.x+12,r.y+5,126,25},18,active?accent:muted,date);
        lines(p,row->title,r.x+143,r.y+4,r.w-155,24,20,fg,35,2,true);
        snprintf(line,sizeof line,"%s | %s",plz_history_source_name(row->source),plz_history_evidence_name(row->evidence));
        label(p,(PlzRect){r.x+12,r.y+51,r.w-24,20},16,muted,line);
    }
    if(!count){
        p->rect(p->ctx,(PlzRect){48,184,520,402},16,surface);
        p->text(p->ctx,(PlzRect){60,294,496,45},23,fg,PLZ_TEXT_CENTER,"No exhibits match these filters");
        lines(p,"Change a filter or reset to browse the archive.",78,350,460,28,19,muted,40,3,true);
    }
    p->rect(p->ctx,(PlzRect){589,145,663,448},18,surface);
    if(e){
        snprintf(line,sizeof line,"EXHIBIT %02zu  /  %02zu",v->selected+1,count);
        label(p,(PlzRect){615,160,590,25},18,accent,line);
        lines(p,e->title,615,190,611,35,30,fg,36,2,true);
        if(strlen(e->utc)==21)snprintf(line,sizeof line,"%.10s to %.10s  |  Date range",e->utc,e->utc+11);
        else if(strlen(e->utc)==10)snprintf(line,sizeof line,"%.10s  |  Date of record",e->utc);
        else snprintf(line,sizeof line,"%.10s  %.8s UTC",e->utc,e->utc+11);
        label(p,(PlzRect){615,264,611,25},19,accent,line);
        snprintf(line,sizeof line,"%s | %s",plz_history_source_name(e->source),plz_history_evidence_name(e->evidence));
        label(p,(PlzRect){615,295,611,25},18,muted,line);
        label(p,(PlzRect){615,332,611,28},22,fg,v->source_details?"PRIMARY SOURCE":"THE STORY");
        if(v->source_details){
            lines(p,e->url,615,370,611,25,18,fg,47,5,strncmp(e->url,"https://",8)!=0);
            lines(p,"Offline citation only. No external page is opened.",615,511,611,26,17,muted,50,2,true);
        }else{
            lines(p,e->summary,615,370,611,25,20,fg,45,7,true);
            label(p,(PlzRect){615,551,300,26},17,muted,"A Read full exhibit");
        }
        button(p,more,bg,fg,v->source_details?"Hide citation":"Quick citation");
    }else{
        monument(p,615,171,accent,surface);
        label(p,(PlzRect){615,236,610,45},32,fg,"Welcome to the archive");
        lines(p,"Explore public historical records in chronological order. Each exhibit identifies its evidence and original source.",615,304,611,33,23,fg,40,6,true);
    }
    button(p,prev,surface,fg,start?"L Previous":"First page");button(p,next,surface,fg,start+PLZ_HISTORY_VIEW_ROWS<count?"R Next":"Last page");button(p,reset,surface,fg,"Reset");
    snprintf(line,sizeof line,"%zu / %zu exhibits",count?v->selected+1:0,count);
    p->text(p->ctx,(PlzRect){519,616,302,26},19,fg,PLZ_TEXT_CENTER,line);
    p->rect(p->ctx,(PlzRect){532,650,276,6},3,muted);
    if(count)p->rect(p->ctx,(PlzRect){532,650,(int)(276*(v->selected+1)/count),6},3,accent);
    button(p,details,surface,fg,"A Open exhibit");button(p,back,surface,fg,v->source_details?"B Story":"B Museum");
    p->text(p->ctx,(PlzRect){28,676,1224,32},17,muted,PLZ_TEXT_CENTER,"D-pad / Stick Exhibit & page | L/R Page | A Open | B Back | X Order | +/- Month | Y Platform | ZL/ZR Source");
}
