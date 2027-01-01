/* SPDX-License-Identifier: ISC */
#include "../src/ui/stream_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct{unsigned rects,texts;bool title,confirm;} Draw;
static void rect(void*x,PlzRect r,int radius,uint32_t color){(void)radius;(void)color;Draw*d=x;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);d->rects++;}
static void text(void*x,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){(void)size;(void)color;(void)align;Draw*d=x;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);d->texts++;if(strstr(s,"Host PC Streaming"))d->title=true;if(strstr(s,"Confirm that you installed"))d->confirm=true;}
int main(void){
 PlzStreamView v;plz_stream_view_open(&v);PlzStreamSnapshot s={.state=PLZ_STREAM_WORK_LIST,.generation=9,.checked=4};
 s.rows[0].state=PLZ_STREAM_CANDIDATE;strcpy(s.rows[0].candidate.metadata.name,"Super Moonlight NX2");strcpy(s.rows[0].candidate.path,plz_stream_path(0));s.rows[1].state=PLZ_STREAM_MISSING;
 Draw d={0};PlzPaint p={rect,text,&d,NULL};plz_stream_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL,NULL);assert(d.rects>10&&d.texts>10&&d.title&&!d.confirm);
 PlzStreamAction a=plz_stream_view_key(&v,&s,0,true,false,false);assert(a.kind==PLZ_STREAM_ACT_NONE&&v.confirming);
 plz_stream_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL,NULL);assert(d.confirm);
 a=plz_stream_view_key(&v,&s,0,false,true,false);assert(a.kind==PLZ_STREAM_ACT_NONE&&!v.confirming);
 a=plz_stream_view_touch(&v,&s,65,215);assert(a.kind==PLZ_STREAM_ACT_NONE&&!v.confirming&&v.selected==1);
 a=plz_stream_view_touch(&v,&s,65,130);assert(v.confirming&&a.kind==PLZ_STREAM_ACT_NONE);
 a=plz_stream_view_touch(&v,&s,700,490);assert(a.kind==PLZ_STREAM_ACT_CONFIRM&&v.verifying&&a.index==0&&a.generation==9);
 s.state=PLZ_STREAM_WORK_PREPARED;a=plz_stream_view_key(&v,&s,0,false,true,false);assert(a.kind==PLZ_STREAM_ACT_CANCEL_VERIFY&&!v.verifying);
 s.generation++;s.state=PLZ_STREAM_WORK_LIST;a=plz_stream_view_key(&v,&s,0,true,false,false);assert(v.confirming&&a.kind==PLZ_STREAM_ACT_NONE);
 s.generation++;a=plz_stream_view_key(&v,&s,0,true,false,false);assert(a.kind==PLZ_STREAM_ACT_NONE&&v.confirming); /* new candidate needs a fresh second consent */
 puts("PASS controller/touch two-step consent, only actual candidates, cancel prepared and stale generation protection, bounded modal paint");
}
