/* SPDX-License-Identifier: ISC */
#include "local_player_view.h"
#include <stdio.h>
#include <string.h>
#define BUTTONS 12u
static const char*labels[BUTTONS]={"Pause / Resume","Previous","Next","Seek -10 s","Seek +10 s","Repeat","Shuffle","Stop","Volume -","Volume +","Refresh","Back"};
static PlzRect box(unsigned i){return (PlzRect){655+(int)(i%3)*190,310+(int)(i/3)*68,180,60};}
static PlzRect track_box(size_t i){return (PlzRect){48,115+(int)i*78,572,70};}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_local_view_open(PlzLocalView*v){if(v)memset(v,0,sizeof *v);}
size_t plz_local_view_page(const PlzLocalView*v){return v?v->selected/PLZ_LOCAL_PAGE*PLZ_LOCAL_PAGE:0;}
void plz_local_view_sync(PlzLocalView*v,const PlzLocalDeviceSnapshot*s){
 if(!v||!s)return;
 if(v->generation!=s->generation){v->generation=s->generation;v->selected=0;}
 if(!s->catalog.count)v->selected=0;else if(v->selected>=s->catalog.count)v->selected=s->catalog.count-1;
}
static PlzPlayerAction control(unsigned i,const PlzLocalDeviceSnapshot*s){
 static const PlzLocalCommandKind cmd[]={PLZ_LOCAL_CMD_PAUSE,PLZ_LOCAL_CMD_PREVIOUS,PLZ_LOCAL_CMD_NEXT,PLZ_LOCAL_CMD_SEEK_BACK,PLZ_LOCAL_CMD_SEEK_FORWARD,PLZ_LOCAL_CMD_REPEAT,PLZ_LOCAL_CMD_SHUFFLE,PLZ_LOCAL_CMD_STOP};
 if(i<8){
  if(!s->available||(!s->active&&i!=5&&i!=6))return (PlzPlayerAction){0};
  return (PlzPlayerAction){.kind=PLZ_PLAYER_COMMAND,.command={.kind=cmd[i]}};
 }
 if(i==8||i==9)return (PlzPlayerAction){.kind=PLZ_PLAYER_VOLUME,.volume_delta=i==8?-5:5};
 if(i==10)return (PlzPlayerAction){.kind=PLZ_PLAYER_REFRESH};
 if(i==11)return (PlzPlayerAction){.kind=PLZ_PLAYER_BACK};
 return (PlzPlayerAction){0};
}
static PlzPlayerAction play(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s){
 if(!s->available||s->busy||v->selected>=s->catalog.count||v->generation!=s->generation)return (PlzPlayerAction){0};
 return (PlzPlayerAction){.kind=PLZ_PLAYER_COMMAND,.command={.kind=PLZ_LOCAL_CMD_PLAY,.index=v->selected,.catalog_generation=s->generation}};
}
PlzPlayerAction plz_local_view_command(PlzLocalView*v,const PlzLocalDeviceSnapshot*s,int dx,int dy,int page,bool open,bool back){
 if(!v||!s)return (PlzPlayerAction){0};
 plz_local_view_sync(v,s);
 if(back)return (PlzPlayerAction){.kind=PLZ_PLAYER_BACK};
 if(v->controls){
  if(dx<0){if(v->control%3==0)v->controls=false;else v->control--;}
  if(dx>0&&v->control%3<2)v->control++;
  if(dy<0&&v->control>=3)v->control-=3;
  if(dy>0&&v->control+3<BUTTONS)v->control+=3;
  if(open&&v->controls)return control(v->control,s);
 }else{
  if(dx>0){v->controls=true;v->control=0;}
  if(dy<0&&v->selected)v->selected--;
  if(dy>0&&v->selected+1<s->catalog.count)v->selected++;
  if(page<0)v->selected=v->selected>=PLZ_LOCAL_PAGE?v->selected-PLZ_LOCAL_PAGE:0;
  if(page>0&&s->catalog.count){v->selected+=PLZ_LOCAL_PAGE;if(v->selected>=s->catalog.count)v->selected=s->catalog.count-1;}
  if(open&&!v->controls)return play(v,s);
 }
 return (PlzPlayerAction){0};
}
PlzPlayerAction plz_local_view_touch(PlzLocalView*v,const PlzLocalDeviceSnapshot*s,int x,int y){
 if(!v||!s)return (PlzPlayerAction){0};
 plz_local_view_sync(v,s);
 for(size_t i=0;i<s->count;i++)if(hit(track_box(i),x,y)){v->controls=false;v->selected=s->first+i;return play(v,s);}
 for(unsigned i=0;i<BUTTONS;i++)if(hit(box(i),x,y)){v->controls=true;v->control=i;return control(i,s);}
 if(hit((PlzRect){48,600,120,54},x,y)){v->controls=false;return plz_local_view_command(v,s,0,0,-1,false,false);}
 if(hit((PlzRect){500,600,120,54},x,y)){v->controls=false;return plz_local_view_command(v,s,0,0,1,false,false);}
 return (PlzPlayerAction){0};
}
static void rect(const PlzPaint*p,PlzRect r,int round,uint32_t c){p->rect(p->ctx,r,round,c);}
static void txt(const PlzPaint*p,PlzRect r,int sz,uint32_t c,const char*s){p->text(p->ctx,r,sz,c,PLZ_TEXT_LEFT,s);}
static void time_text(char*b,size_t cap,uint64_t f){uint64_t seconds=f/PLAZA_AUDIO_RATE;snprintf(b,cap,"%llu:%02llu",(unsigned long long)(seconds/60),(unsigned long long)(seconds%60));}
void plz_local_view_paint(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s,unsigned volume,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!s||!p||!p->rect||!p->text)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 rect(p,(PlzRect){0,0,1280,720},0,bg);txt(p,(PlzRect){48,24,1180,55},34,text,"Plaza-NX2 / Local Music");
 char b[192];snprintf(b,sizeof b,"%zu tracks   WAV / Ogg Opus   /Music + Plaza music",s->catalog.count);txt(p,(PlzRect){48,78,1180,30},19,text,b);
 if(s->busy){snprintf(b,sizeof b,"Reading library: %llu visited, %zu recognized",(unsigned long long)s->catalog.visited,s->catalog.count);txt(p,(PlzRect){58,141,550,48},20,text,b);}
 else if(!s->count)txt(p,(PlzRect){58,141,550,90},22,text,"No playable local tracks. Add WAV or Opus; Refresh.");
 for(size_t i=0;i<s->count;i++){
  const PlzLocalTrack*t=&s->row[i];PlzRect r=track_box(i);
  bool focus=!v->controls&&v->selected==s->first+i;
  rect(p,r,12,focus?accent:surface);rect(p,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},10,surface);
  txt(p,(PlzRect){r.x+15,r.y+4,470,34},22,text,t->title[0]?t->title:"Untitled");
  txt(p,(PlzRect){r.x+15,r.y+38,470,26},17,text,t->artist[0]?t->artist:"Local audio");
  char time[32];time_text(time,sizeof time,t->duration);txt(p,(PlzRect){r.x+490,r.y+14,78,40},17,text,time);
  if(s->active&&s->current==s->first+i)txt(p,(PlzRect){r.x+490,r.y+44,78,24},15,accent,"Playing");
 }
 rect(p,(PlzRect){48,600,120,54},10,surface);txt(p,(PlzRect){62,602,100,50},20,text,"< L");
 rect(p,(PlzRect){500,600,120,54},10,surface);txt(p,(PlzRect){514,602,100,50},20,text,"R >");
 size_t pages=(s->catalog.count+PLZ_LOCAL_PAGE-1)/PLZ_LOCAL_PAGE;
 snprintf(b,sizeof b,"Page %zu / %zu",pages?plz_local_view_page(v)/PLZ_LOCAL_PAGE+1:0,pages);
 txt(p,(PlzRect){210,600,278,54},22,text,b);
 rect(p,(PlzRect){640,115,600,186},18,surface);
 txt(p,(PlzRect){660,126,550,40},27,text,s->active?(s->paused?"Paused":"Now playing"):"Background music");
 txt(p,(PlzRect){660,169,550,32},23,text,s->active?s->title:"Choose a local track");
 txt(p,(PlzRect){660,202,550,28},17,text,s->active?s->artist:"Theme audio resumes after Stop");
 char a[32],z[32];time_text(a,sizeof a,s->position);time_text(z,sizeof z,s->duration);snprintf(b,sizeof b,"%s / %s    Volume %u%%",a,z,volume);txt(p,(PlzRect){660,233,550,28},19,text,b);
 rect(p,(PlzRect){660,270,550,10},5,bg);if(s->duration){uint64_t f=s->position>s->duration?s->duration:s->position;int w=(int)((double)f*550.0/(double)s->duration);if(w>0)rect(p,(PlzRect){660,270,w,10},5,accent);}
 for(unsigned i=0;i<BUTTONS;i++){
  PlzRect r=box(i);bool focus=v->controls&&v->control==i;
  rect(p,r,10,focus?accent:surface);rect(p,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},8,surface);
  const char*label=labels[i];if(i==5)label=s->repeat==PLZ_LOCAL_REPEAT_ONE?"Repeat: One":s->repeat==PLZ_LOCAL_REPEAT_ALL?"Repeat: All":"Repeat: Off";if(i==6)label=s->shuffle?"Shuffle: On":"Shuffle: Off";
  txt(p,(PlzRect){r.x+9,r.y+3,r.w-18,r.h-6},19,text,label);
 }
 const char*status=!s->available?"Audio device not ready":s->catalog.state==PLZ_CATALOG_FULL?"Library limit reached (256 tracks)":s->catalog.state==PLZ_CATALOG_PARTIAL?"Some folders could not be read":s->catalog.state==PLZ_CATALOG_ERROR?"Cannot read local music roots":s->result==PLZ_LOCAL_IO?"File read / stream error":s->result==PLZ_LOCAL_UNSUPPORTED?"Track format unsupported or changed":"A Play   Left/Right Controls   L/R Pages   B Back (music continues in Plaza)";
 txt(p,(PlzRect){48,662,1180,40},18,text,status);
}
