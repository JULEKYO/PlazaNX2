/* SPDX-License-Identifier: ISC */
#include "time_capsule_view.h"
#include <stdio.h>
#include <string.h>
#define VIEW_WIDTH 1280
static const PlzRect filters[]={{28,78,225,53},{263,78,245,53},{518,78,334,53},{862,78,390,53}};
static const PlzRect prev={28,615,158,50},next={196,615,158,50},details={831,615,200,50},back={1041,615,211,50},reset={364,615,145,50};
static PlzRect row_rect(size_t i){return (PlzRect){28,145+(int)i*65,648,57};}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
const PlzHistoryEntry*plz_history_view_selected(const PlzHistoryView*v){return v&&v->active&&v->selected<v->results.count?plz_history_at(v->results.index[v->selected]):NULL;}
static bool refresh(PlzHistoryView*v,bool preserve){
    const PlzHistoryEntry*e=preserve?plz_history_view_selected(v):NULL;
    PlzHistoryResults r;if(!plz_history_filter(v->filter,&r))return false;
    v->results=r;v->selected=0;
    if(e)for(size_t i=0;i<r.count;i++)if(plz_history_at(r.index[i])==e){v->selected=i;break;}
    if(!r.count)v->source_details=false;
    return true;
}
bool plz_history_view_open(PlzHistoryView*v){
    if(!v||!plz_history_validate())return false;
    memset(v,0,sizeof *v);v->active=true;v->month_count=plz_history_months(v->months);return refresh(v,false);
}
PlzHistoryViewResult plz_history_view_command(PlzHistoryView*v,PlzHistoryViewCommand cmd){
    if(!v||!v->active)return PLZ_HVIEW_CLOSE;
    switch(cmd){
    case PLZ_HVIEW_UP:if(v->selected)v->selected--;break;
    case PLZ_HVIEW_DOWN:if(v->selected+1<v->results.count)v->selected++;break;
    case PLZ_HVIEW_PAGE_PREV:v->selected=v->selected>=PLZ_HISTORY_VIEW_ROWS?v->selected-PLZ_HISTORY_VIEW_ROWS:0;break;
    case PLZ_HVIEW_PAGE_NEXT:if(v->results.count){size_t n=v->selected+PLZ_HISTORY_VIEW_ROWS;v->selected=n<v->results.count?n:v->results.count-1;}break;
    case PLZ_HVIEW_SOURCE_PREV:case PLZ_HVIEW_SOURCE_NEXT:
        v->filter.source=(PlzHistorySource)(((unsigned)v->filter.source+(cmd==PLZ_HVIEW_SOURCE_PREV?PLZ_HISTORY_SOURCE_COUNT-1:1))%PLZ_HISTORY_SOURCE_COUNT);(void)refresh(v,false);break;
    case PLZ_HVIEW_PLATFORM_NEXT:
        v->filter.platform=(PlzHistoryPlatform)(((unsigned)v->filter.platform+1)%PLZ_HISTORY_PLATFORM_COUNT);(void)refresh(v,false);break;
    case PLZ_HVIEW_MONTH_PREV:case PLZ_HVIEW_MONTH_NEXT:{
        size_t count=v->month_count+1;v->month_index=(v->month_index+(cmd==PLZ_HVIEW_MONTH_PREV?count-1:1))%count;
        v->filter.month=v->month_index?v->months[v->month_index-1]:0;(void)refresh(v,false);break;}
    case PLZ_HVIEW_ORDER_TOGGLE:v->filter.oldest_first=!v->filter.oldest_first;(void)refresh(v,true);break;
    case PLZ_HVIEW_ACCEPT:if(v->results.count)v->source_details=!v->source_details;break;
    case PLZ_HVIEW_BACK:if(v->source_details)v->source_details=false;else{v->active=false;return PLZ_HVIEW_CLOSE;}break;
    case PLZ_HVIEW_RESET:v->filter=(PlzHistoryFilter){0};v->month_index=0;v->source_details=false;(void)refresh(v,false);break;
    }
    return PLZ_HVIEW_STAY;
}
PlzHistoryViewResult plz_history_view_touch(PlzHistoryView*v,int x,int y){
    if(!v||!v->active)return PLZ_HVIEW_CLOSE;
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
void plz_history_view_paint(const PlzHistoryView*v,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal){
    if(!v||!v->active||!p||!p->text||!p->rect)return;
    uint32_t bg=plz_theme_color(style,pal,PLZ_BG),surface=plz_theme_color(style,pal,PLZ_SURFACE),fg=plz_theme_color(style,pal,PLZ_TEXT),accent=plz_theme_color(style,pal,PLZ_ACCENT),muted=plz_theme_color(style,pal,PLZ_MUTED);
    p->rect(p->ctx,(PlzRect){0,0,VIEW_WIDTH,720},0,bg);label(p,(PlzRect){28,13,710,54},35,fg,"Time Capsule");
    p->text(p->ctx,(PlzRect){750,17,502,45},19,muted,PLZ_TEXT_RIGHT,"Curated offline snapshot | Jan 1, 2027");
    char month[32],line[120];(void)plz_history_month_label(v->filter.month,month,sizeof month);
    snprintf(line,sizeof line,"%s  [X]",v->filter.oldest_first?"Oldest first":"Newest first");button(p,filters[0],surface,fg,line);
    snprintf(line,sizeof line,"%s  [+ / -]",month);button(p,filters[1],surface,fg,line);
    snprintf(line,sizeof line,"%s  [Y]",plz_history_platform_name(v->filter.platform));button(p,filters[2],surface,fg,line);
    snprintf(line,sizeof line,"%s  [ZL / ZR]",plz_history_source_name(v->filter.source));button(p,filters[3],surface,fg,line);
    size_t count=v->results.count,start=v->selected/PLZ_HISTORY_VIEW_ROWS*PLZ_HISTORY_VIEW_ROWS;
    for(size_t i=0;i<PLZ_HISTORY_VIEW_ROWS&&start+i<count;i++){
        const PlzHistoryEntry*e=plz_history_at(v->results.index[start+i]);PlzRect r=row_rect(i);
        bool active=v->selected==start+i;p->rect(p->ctx,r,11,active?accent:surface);if(active)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},9,surface);
        char date[11];memcpy(date,e->utc,10);date[10]=0;
        label(p,(PlzRect){r.x+12,r.y+4,112,23},17,muted,date);
        label(p,(PlzRect){r.x+125,r.y+2,r.w-137,30},21,fg,e->title);
        snprintf(line,sizeof line,"%s | %s",plz_history_source_name(e->source),plz_history_evidence_name(e->evidence));
        label(p,(PlzRect){r.x+125,r.y+31,r.w-137,24},17,muted,line);
    }
    if(!count){
        p->rect(p->ctx,(PlzRect){28,145,648,447},16,surface);p->text(p->ctx,(PlzRect){44,258,616,60},26,fg,PLZ_TEXT_CENTER,"No records match these filters");
        p->text(p->ctx,(PlzRect){44,327,616,50},20,muted,PLZ_TEXT_CENTER,"Change a filter or reset to browse the archive.");
    }
    p->rect(p->ctx,(PlzRect){690,145,562,447},18,surface);const PlzHistoryEntry*e=plz_history_view_selected(v);
    if(e){
        lines(p,e->title,712,161,518,33,28,fg,30,2,true);
        snprintf(line,sizeof line,"%.10s  %.8s UTC",e->utc,e->utc+11);label(p,(PlzRect){712,231,518,32},20,accent,line);
        snprintf(line,sizeof line,"%s | %s",plz_history_source_name(e->source),plz_history_platform_name(e->platform));label(p,(PlzRect){712,266,518,28},18,muted,line);
        label(p,(PlzRect){712,299,518,28},20,fg,v->source_details?"Primary source URL":plz_history_evidence_name(e->evidence));
        if(v->source_details){
            lines(p,e->url,712,337,518,29,18,fg,47,5,false);
            lines(p,"Read-only citation. No internet connection or external page is opened by Plaza.",712,490,518,26,17,muted,49,3,true);
        }else{
            lines(p,e->summary,712,337,518,28,20,fg,42,7,true);
            label(p,(PlzRect){712,550,518,29},17,muted,"A View source | This is a historical record");
        }
    }else{
        label(p,(PlzRect){712,166,518,43},27,fg,"Offline, cited history");
        lines(p,"Dated upstream releases and public Plaza commits. No firmware, exploit files, commercial assets or network calls.",712,236,518,31,20,fg,44,5,true);
    }
    button(p,prev,surface,fg,start?"L Previous":"First page");button(p,next,surface,fg,start+PLZ_HISTORY_VIEW_ROWS<count?"R Next":"Last page");button(p,reset,surface,fg,"Reset");
    snprintf(line,sizeof line,"%zu records | %zu / %zu",count,count?start/PLZ_HISTORY_VIEW_ROWS+1:0,(count+PLZ_HISTORY_VIEW_ROWS-1)/PLZ_HISTORY_VIEW_ROWS);
    p->text(p->ctx,(PlzRect){519,616,302,48},19,fg,PLZ_TEXT_CENTER,line);
    button(p,details,surface,fg,v->source_details?"A Summary":"A Source");button(p,back,surface,fg,v->source_details?"B Summary":"B Back");
    p->text(p->ctx,(PlzRect){28,676,1224,32},17,muted,PLZ_TEXT_CENTER,"L/R Page | X Order | +/- Month | Y Platform | ZL/ZR Source | A Details | B Back");
}
