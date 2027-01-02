/* SPDX-License-Identifier: ISC */
#include "stream_view.h"
#include "../ui/showcase/stream.inc"
#include "../ui/showcase/paint.h"
#include <stdio.h>
#include <string.h>
#define ITEMS (PLZ_STREAM_ROWS+2u)
static PlzRect row(size_t i){return (PlzRect){60,125+(int)i*85,1160,76};}
static PlzRect refresh_box(void){return (PlzRect){60,490,560,66};}
static PlzRect back_box(void){return (PlzRect){660,490,560,66};}
static PlzRect confirm_box(bool yes){return yes?(PlzRect){650,470,455,75}:(PlzRect){175,470,455,75};}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_stream_view_open(PlzStreamView*v){if(v)memset(v,0,sizeof *v);}
static void sync(PlzStreamView*v,const PlzStreamSnapshot*s){
 if(v->generation!=s->generation){v->generation=s->generation;v->selected=0;v->confirming=v->verifying=false;}
 if(v->verifying&&s->state==PLZ_STREAM_WORK_FAILED){v->verifying=false;v->confirming=false;}
}
PlzStreamAction plz_stream_view_key(PlzStreamView*v,const PlzStreamSnapshot*s,int dy,bool accept,bool back,bool refresh){
 if(!v||!s)return (PlzStreamAction){0};
 sync(v,s);
 if(back){
  if(v->verifying){v->verifying=v->confirming=false;return (PlzStreamAction){.kind=PLZ_STREAM_ACT_CANCEL_VERIFY};}
  if(v->confirming){v->confirming=false;return (PlzStreamAction){0};}
  return (PlzStreamAction){.kind=PLZ_STREAM_ACT_BACK};
 }
 if(v->verifying)return (PlzStreamAction){0};
 if(v->confirming){if(accept&&v->selected<PLZ_STREAM_ROWS&&s->state==PLZ_STREAM_WORK_LIST&&s->rows[v->selected].state==PLZ_STREAM_CANDIDATE){v->confirming=false;v->verifying=true;return (PlzStreamAction){.kind=PLZ_STREAM_ACT_CONFIRM,.index=v->selected,.generation=s->generation};}return (PlzStreamAction){0};}
 if(dy<0)v->selected=(v->selected+ITEMS-1)%ITEMS;
 if(dy>0)v->selected=(v->selected+1)%ITEMS;
 if(refresh||(accept&&v->selected==PLZ_STREAM_ROWS))return (PlzStreamAction){.kind=PLZ_STREAM_ACT_REFRESH};
 if(accept&&v->selected==PLZ_STREAM_ROWS+1)return (PlzStreamAction){.kind=PLZ_STREAM_ACT_BACK};
 if(accept&&v->selected<PLZ_STREAM_ROWS&&s->state==PLZ_STREAM_WORK_LIST&&s->rows[v->selected].state==PLZ_STREAM_CANDIDATE)v->confirming=true;
 return (PlzStreamAction){0};
}
PlzStreamAction plz_stream_view_touch(PlzStreamView*v,const PlzStreamSnapshot*s,int x,int y){
 if(!v||!s)return (PlzStreamAction){0};
 sync(v,s);
 if(v->verifying||v->confirming){if(hit(confirm_box(false),x,y))return plz_stream_view_key(v,s,0,false,true,false);if(v->confirming&&hit(confirm_box(true),x,y))return plz_stream_view_key(v,s,0,true,false,false);return (PlzStreamAction){0};}
 for(size_t i=0;i<PLZ_STREAM_ROWS;i++)if(hit(row(i),x,y)){v->selected=i;return plz_stream_view_key(v,s,0,true,false,false);}
 if(hit(refresh_box(),x,y))return plz_stream_view_key(v,s,0,false,false,true);
 if(hit(back_box(),x,y))return plz_stream_view_key(v,s,0,false,true,false);
 return (PlzStreamAction){0};
}
static void rect(const PlzPaint*p,PlzRect r,int radius,uint32_t c){p->rect(p->ctx,r,radius,c);}
static void txt(const PlzPaint*p,PlzRect r,int size,uint32_t c,const char*s){p->text(p->ctx,r,size,c,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t surface,uint32_t accent,uint32_t text,bool focus,const char*s){
 rect(p,r,12,focus?accent:surface);rect(p,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},9,surface);txt(p,(PlzRect){r.x+15,r.y+4,r.w-30,r.h-8},23,text,s);
}
static const char*status(PlzStreamState s){
 switch(s){case PLZ_STREAM_MISSING:return "Not installed here";case PLZ_STREAM_UNMATCHED:return "Unexpected metadata";case PLZ_STREAM_INVALID:return "Invalid/unreadable NRO";case PLZ_STREAM_CHANGED:return "File changed during scan";case PLZ_STREAM_CANDIDATE:return "Recognized candidate";default:return "Not verified";}
}
void plz_stream_view_paint(const PlzStreamView*v,const PlzStreamSnapshot*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,const char*notice){
 if(!v||!s||!p||!p->rect||!p->text)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 if(!pal||!pal->mask){bg=0x070c20;surface=0x16254b;text=0xecf6ff;accent=0x85d7ff;}
 rect(p,(PlzRect){0,0,1280,720},0,bg);wash(p,0,0,1280,336,shade(surface,accent,30),bg);
 symbol(p,ART_MOON,58,32,67,accent);
 txt(p,(PlzRect){146,19,1070,54},34,text,"Super Moonlight NX2");
 txt(p,(PlzRect){146,72,1070,38},21,text,"Host PC Streaming  /  Sunshine host required. Not native PC execution.");
 if(v->confirming||v->verifying){
  const PlzStreamCandidate*c=&s->rows[v->selected<PLZ_STREAM_ROWS?v->selected:0].candidate;
  rect(p,(PlzRect){160,146,960,430},20,surface);
  txt(p,(PlzRect){185,165,910,52},29,text,v->verifying?"Rechecking the selected NRO...":"Open this installed streaming client?");
  txt(p,(PlzRect){185,232,910,40},24,text,c->metadata.name);
  txt(p,(PlzRect){185,272,910,40},18,text,c->path);
  txt(p,(PlzRect){185,316,910,38},19,text,"Confirm that you installed this NRO from the trusted upstream release.");
  txt(p,(PlzRect){185,359,910,40},19,text,"Plaza will close normally. Pair with Sunshine in the client itself.");
  txt(p,(PlzRect){185,402,910,44},18,text,"No Steam login; Tailscale QR is optional networking, not a game account.");
  button(p,confirm_box(false),surface,accent,text,true,v->verifying?"Cancel verification":"B Cancel");
  if(!v->verifying)button(p,confirm_box(true),surface,accent,text,false,"A Confirm and open");
  return;
 }
 for(size_t i=0;i<PLZ_STREAM_ROWS;i++){
  const PlzStreamRow*r=&s->rows[i];PlzRect b=row(i);
  rect(p,b,12,v->selected==i?accent:surface);rect(p,(PlzRect){b.x+3,b.y+3,b.w-6,b.h-6},9,surface);
  bool found=i<s->checked&&r->state==PLZ_STREAM_CANDIDATE;
  symbol(p,found?ART_SERVER:ART_DEVICE_DESKTOP,b.x+18,b.y+17,40,found?accent:text);
  txt(p,(PlzRect){b.x+81,b.y+5,1064,33},22,text,plz_stream_path(i));
  char line[160];
  if(i>=s->checked)snprintf(line,sizeof line,"%s",s->state==PLZ_STREAM_WORK_SCANNING?"Checking...":"Unchecked");
  else if(r->state==PLZ_STREAM_CANDIDATE)snprintf(line,sizeof line,"Candidate %s | SHA %02x%02x%02x%02x%02x%02x... | %llu bytes",r->candidate.metadata.version,r->candidate.digest[0],r->candidate.digest[1],r->candidate.digest[2],r->candidate.digest[3],r->candidate.digest[4],r->candidate.digest[5],(unsigned long long)r->candidate.bytes);
  else snprintf(line,sizeof line,"%s",status(r->state));
  txt(p,(PlzRect){b.x+81,b.y+42,1064,28},18,text,line);
 }
 button(p,refresh_box(),surface,accent,text,v->selected==PLZ_STREAM_ROWS,"X Refresh local candidates");
 button(p,back_box(),surface,accent,text,v->selected==PLZ_STREAM_ROWS+1,"B Back");
 txt(p,(PlzRect){60,570,1160,32},18,text,"Upstream: github.com/davidkalil10/super-moonlight-nx2/releases");
 txt(p,(PlzRect){60,607,1160,28},18,text,"Install the official NRO manually. AV1 issue? Try H.264 in Moonlight.");
 const char*message=notice&&*notice?notice:s->state==PLZ_STREAM_WORK_FAILED?"File changed or verification failed. Refresh to try again.":"Metadata is self-reported; SHA detects replacement, not official signing. A chooses candidate.";
 txt(p,(PlzRect){60,649,1160,42},18,text,message);
}
