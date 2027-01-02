/* SPDX-License-Identifier: ISC */
#include "local_player_view.h"
#include "showcase/music.inc"
#include "showcase/paint.h"
#include "official_login_qr.h"
#include <stdio.h>
#include <string.h>
#define BUTTONS 21u
#define GROUP_BUTTON 20u
#define ACCOUNT_HELP_BUTTON 19u
#define SOURCE_BUTTON 15u
#define SEARCH_BUTTON 16u
#define SORT_BUTTON 17u
#define IMPORT_BUTTON 18u
static const char*const keys[]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9","Space","-","Clear","Back","Done"};
static const char*labels[BUTTONS]={"Pause / Resume","Previous","Next","Seek -10 s","Seek +10 s","Repeat","Shuffle","Stop","Volume -","Volume +","Refresh","Back","Add to playlist","Move up","Move down","Music source","Search tracks","Sort view","Import M3U","Official Spotify sign-in page","Artist / album group"};
static PlzRect box(unsigned i){if(i==GROUP_BUTTON)return(PlzRect){48,657,237,47};if(i==ACCOUNT_HELP_BUTTON)return(PlzRect){885,650,343,54};if(i==IMPORT_BUTTON)return(PlzRect){640,24,246,40};if(i==SORT_BUTTON)return(PlzRect){906,24,322,40};if(i==SEARCH_BUTTON)return(PlzRect){640,72,246,37};if(i==SOURCE_BUTTON)return (PlzRect){906,72,322,37};return (PlzRect){655+(int)(i%3)*190,310+(int)(i/3)*68,180,60};}
static PlzRect track_box(size_t i){return (PlzRect){48,115+(int)i*78,572,70};}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_local_view_open(PlzLocalView*v){if(v)memset(v,0,sizeof *v);}
size_t plz_local_view_page(const PlzLocalView*v){return v?v->selected/PLZ_LOCAL_PAGE*PLZ_LOCAL_PAGE:0;}
void plz_local_view_sync(PlzLocalView*v,const PlzLocalDeviceSnapshot*s){
 if(!v||!s)return;
 if(v->generation!=s->generation){v->generation=s->generation;v->selected=v->pending_selection?v->next_selection:0;v->pending_selection=false;}
 if(s->selection_hint&&s->selection_position<s->catalog.count)v->selected=s->selection_position;
 if(s->importing.stage==PLZ_IMPORT_RESULT&&s->importing.result==PLZ_IMPORT_OK){v->browse.query[0]=0;v->browse.group=PLZ_GROUP_NONE;v->browse.group_artist[0]=v->browse.group_album[0]=0;v->browse.sort=PLZ_LOCAL_SORT_QUEUE;v->browse.anchor_pending=false;v->selected=0;}
 if(!s->catalog.count)v->selected=0;else if(v->selected>=s->catalog.count)v->selected=s->catalog.count-1;
}
static size_t source_index(const PlzLocalDeviceSnapshot*s,size_t row){
 if(!s->filtered&&!s->sorted)return row;
 return row>=s->first&&row-s->first<s->count?s->row_index[row-s->first]:SIZE_MAX;
}
static void key_accept(PlzLocalView*v){
 if(v->key==40){v->keyboard=false;return;}
 size_t n=strlen(v->browse.query);
 if(v->key==38)v->browse.query[0]=0;
 else if(v->key==39){if(n)v->browse.query[n-1]=0;}
 else if(n+1<sizeof v->browse.query){v->browse.query[n]=v->key==36?' ':keys[v->key][0];v->browse.query[n+1]=0;}
 v->browse.anchor_pending=false;v->selected=0;
}
static PlzRect key_rect(size_t i){return(PlzRect){44+(int)(i%7)*168,170+(int)(i/7)*65,158,56};}
static const PlzLocalTrack*group_track(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s){return !s->busy&&v->selected>=s->first&&v->selected-s->first<s->count&&!s->row_missing[v->selected-s->first]?&s->row[v->selected-s->first]:NULL;}
static PlzRect group_box(unsigned i){return (PlzRect){80,165+(int)i*108,1120,94};}
static void group_apply(PlzLocalView*v,const PlzLocalDeviceSnapshot*s){
 const PlzLocalTrack*t=group_track(v,s);unsigned i=v->group_choice;if(i<2&&(!t||(i==0?!*t->artist:!*t->album)))return;
 size_t mapped=source_index(s,v->selected);v->browse.anchor_pending=!s->busy&&mapped!=SIZE_MAX&&v->selected<s->catalog.count;v->browse.anchor_generation=s->generation;v->browse.anchor_row=mapped;
 v->browse.group=i==0?PLZ_GROUP_ARTIST:i==1?PLZ_GROUP_ALBUM:PLZ_GROUP_NONE;
 snprintf(v->browse.group_artist,sizeof v->browse.group_artist,"%s",i<2?t->artist:"");snprintf(v->browse.group_album,sizeof v->browse.group_album,"%s",i==1?t->album:"");
 v->selected=0;v->group_picker=false;v->controls=false;
}
static PlzPlayerAction control(PlzLocalView*v,unsigned i,const PlzLocalDeviceSnapshot*s){
 static const PlzLocalCommandKind cmd[]={PLZ_LOCAL_CMD_PAUSE,PLZ_LOCAL_CMD_PREVIOUS,PLZ_LOCAL_CMD_NEXT,PLZ_LOCAL_CMD_SEEK_BACK,PLZ_LOCAL_CMD_SEEK_FORWARD,PLZ_LOCAL_CMD_REPEAT,PLZ_LOCAL_CMD_SHUFFLE,PLZ_LOCAL_CMD_STOP};
 if(i<8){
  if(!s->available||(!s->active&&i!=5&&i!=6))return (PlzPlayerAction){0};
  return (PlzPlayerAction){.kind=PLZ_PLAYER_COMMAND,.command={.kind=cmd[i]}};
 }
 if(i==8||i==9)return (PlzPlayerAction){.kind=PLZ_PLAYER_VOLUME,.volume_delta=i==8?-5:5};
 if(i==10)return (PlzPlayerAction){.kind=PLZ_PLAYER_REFRESH};
 if(i==11)return (PlzPlayerAction){.kind=PLZ_PLAYER_BACK};
 if(i==GROUP_BUTTON){v->group_picker=true;v->group_choice=0;return (PlzPlayerAction){0};}
 if(i==ACCOUNT_HELP_BUTTON){v->official_help=true;return (PlzPlayerAction){0};}
 if(i==IMPORT_BUTTON){
  v->import_selected=0;v->browse.import_first=0;
  return(PlzPlayerAction){.kind=PLZ_PLAYER_COMMAND,.command={.kind=PLZ_LOCAL_CMD_IMPORT_LIST,.catalog_generation=s->generation}};
 }
 if(i==SORT_BUTTON){
  size_t mapped=source_index(s,v->selected);
  v->browse.anchor_pending=!s->busy&&v->selected<s->catalog.count&&mapped!=SIZE_MAX;
  v->browse.anchor_generation=s->generation;v->browse.anchor_row=mapped;
  v->browse.sort=(PlzLocalSort)((v->browse.sort+1)%PLZ_LOCAL_SORT_COUNT);if(!v->browse.anchor_pending)v->selected=0;
  return(PlzPlayerAction){0};
 }
 if(i==SEARCH_BUTTON){v->keyboard=true;v->key=0;return(PlzPlayerAction){0};}
 if(i>=12){
  if(!s->playlist_ready||!s->playlist_writable||s->active||s->busy||!s->available)return (PlzPlayerAction){0};
  PlzLocalCommandKind kind=i==SOURCE_BUTTON?PLZ_LOCAL_CMD_PLAYLIST_SOURCE:i==12?PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE:i==13?PLZ_LOCAL_CMD_PLAYLIST_UP:PLZ_LOCAL_CMD_PLAYLIST_DOWN;
  if(i!=SOURCE_BUTTON&&v->selected>=s->catalog.count)return (PlzPlayerAction){0};
  if((i==13||i==14)&&(s->filtered||s->sorted||!s->playlist_selected||(i==13&&!v->selected)||(i==14&&v->selected+1>=s->catalog.count)))return (PlzPlayerAction){0};
  size_t mapped=i==SOURCE_BUTTON?0:source_index(s,v->selected);if(mapped==SIZE_MAX)return(PlzPlayerAction){0};
  v->pending_selection=true;v->next_selection=i==SOURCE_BUTTON?0:i==13?v->selected-1:i==14?v->selected+1:v->selected;
  return (PlzPlayerAction){.kind=PLZ_PLAYER_COMMAND,.command={.kind=kind,.index=mapped,.catalog_generation=s->generation}};
 }
 return (PlzPlayerAction){0};
}
static PlzPlayerAction play(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s){
 if(!s->available||s->busy||v->selected>=s->catalog.count||v->generation!=s->generation||(v->selected>=s->first&&v->selected-s->first<s->count&&s->row_missing[v->selected-s->first]))return (PlzPlayerAction){0};
 size_t mapped=source_index(s,v->selected);if(mapped==SIZE_MAX)return(PlzPlayerAction){0};
 return (PlzPlayerAction){.kind=PLZ_PLAYER_COMMAND,.command={.kind=PLZ_LOCAL_CMD_PLAY,.index=mapped,.catalog_generation=s->generation}};
}
static PlzPlayerAction import_action(PlzLocalCommandKind kind,size_t index,const PlzLocalDeviceSnapshot*s){return (PlzPlayerAction){.kind=PLZ_PLAYER_COMMAND,.command={kind,index,s->generation}};}
static PlzPlayerAction import_command(PlzLocalView*v,const PlzLocalDeviceSnapshot*s,int dy,int page,bool open,bool back){
 const PlzImportSnapshot*i=&s->importing;
 if(back)return i->stage==PLZ_IMPORT_APPLYING?(PlzPlayerAction){0}:import_action(PLZ_LOCAL_CMD_IMPORT_CANCEL,0,s);
 if(i->stage==PLZ_IMPORT_FILES_READY){
  if(v->import_selected>=i->files.count)v->import_selected=i->files.count?i->files.count-1:0;
  if(dy<0&&v->import_selected)v->import_selected--;
  if(dy>0&&v->import_selected+1<i->files.count)v->import_selected++;
  if(page<0)v->import_selected=v->import_selected>=PLZ_LOCAL_PAGE?v->import_selected-PLZ_LOCAL_PAGE:0;
  if(page>0&&i->files.count){v->import_selected+=PLZ_LOCAL_PAGE;if(v->import_selected>=i->files.count)v->import_selected=i->files.count-1;}
  if(open){if(!i->files.count)return import_action(PLZ_LOCAL_CMD_IMPORT_LIST,0,s);v->browse.import_first=0;return import_action(PLZ_LOCAL_CMD_IMPORT_PREVIEW,v->import_selected,s);}
 }else if(i->stage==PLZ_IMPORT_REVIEW){
  if(page<0||dy<0)v->browse.import_first=v->browse.import_first>=PLZ_LOCAL_PAGE?v->browse.import_first-PLZ_LOCAL_PAGE:0;
  if((page>0||dy>0)&&v->browse.import_first+PLZ_LOCAL_PAGE<i->count)v->browse.import_first+=PLZ_LOCAL_PAGE;
  if(open&&!s->active&&s->playlist_writable)return import_action(PLZ_LOCAL_CMD_IMPORT_APPLY,0,s);
 }else if(i->stage==PLZ_IMPORT_RESULT&&open){v->import_selected=v->browse.import_first=0;return import_action(PLZ_LOCAL_CMD_IMPORT_LIST,0,s);}
 return(PlzPlayerAction){0};
}
PlzPlayerAction plz_local_view_command(PlzLocalView*v,const PlzLocalDeviceSnapshot*s,int dx,int dy,int page,bool open,bool back){
 if(!v||!s)return (PlzPlayerAction){0};
 plz_local_view_sync(v,s);
 if(v->group_picker){if(back)v->group_picker=false;else if(open)group_apply(v,s);else if(dy<0&&v->group_choice)v->group_choice--;else if(dy>0&&v->group_choice<2)v->group_choice++;return(PlzPlayerAction){0};}
 if(v->official_help){if(back)v->official_help=false;return (PlzPlayerAction){0};}
 if(s->importing.stage!=PLZ_IMPORT_CLOSED)return import_command(v,s,dy,page,open,back);
 if(v->keyboard){
  if(back)v->keyboard=false;
  else if(open)key_accept(v);
  else if(dx<0&&v->key)v->key--;
  else if(dx>0&&v->key+1<sizeof keys/sizeof *keys)v->key++;
  else if(dy<0&&v->key>=7)v->key-=7;
  else if(dy>0&&v->key+7<sizeof keys/sizeof *keys)v->key+=7;
  return(PlzPlayerAction){0};
 }
 if(back)return (PlzPlayerAction){.kind=PLZ_PLAYER_BACK};
 if(v->controls){
  if(v->control==GROUP_BUTTON){if(dx>0)v->control=ACCOUNT_HELP_BUTTON;else if(dy<0||dx<0)v->controls=false;}
  else if(v->control==ACCOUNT_HELP_BUTTON){if(dx<0)v->control=GROUP_BUTTON;else if(dy<0)v->control=13;}
  else if(v->control==SOURCE_BUTTON){if(dx<0)v->controls=false;else if(dy<0)v->control=SORT_BUTTON;else if(dy>0)v->control=0;}
  else if(v->control==SEARCH_BUTTON){if(dx<0)v->controls=false;else if(dx>0)v->control=SOURCE_BUTTON;else if(dy<0)v->control=SORT_BUTTON;else if(dy>0)v->control=0;}
  else if(v->control==SORT_BUTTON){if(dx<0)v->control=IMPORT_BUTTON;else if(dy>0||dx>0)v->control=SEARCH_BUTTON;}
  else if(v->control==IMPORT_BUTTON){if(dx<0)v->controls=false;else if(dx>0)v->control=SORT_BUTTON;else if(dy>0)v->control=SEARCH_BUTTON;}
  else{
   if(dx<0){if(v->control%3==0)v->controls=false;else v->control--;}
   if(dx>0&&v->control%3<2)v->control++;
   if(dy<0)v->control=v->control>=3?v->control-3:SOURCE_BUTTON;
   if(dy>0){if(v->control+3<SOURCE_BUTTON)v->control+=3;else v->control=ACCOUNT_HELP_BUTTON;}
  }
  if(open&&v->controls)return control(v,v->control,s);
 }else{
  if(dx<0){v->controls=true;v->control=GROUP_BUTTON;}
  if(dx>0){v->controls=true;v->control=0;}
  if(dy<0&&v->selected)v->selected--;else if(dy<0){v->controls=true;v->control=SEARCH_BUTTON;}
  if(dy>0&&v->selected+1<s->catalog.count)v->selected++;
  if(page<0)v->selected=v->selected>=PLZ_LOCAL_PAGE?v->selected-PLZ_LOCAL_PAGE:0;
  if(page>0&&s->catalog.count){v->selected+=PLZ_LOCAL_PAGE;if(v->selected>=s->catalog.count)v->selected=s->catalog.count-1;}
  if(open&&!v->controls)return play(v,s);
 }
 return (PlzPlayerAction){0};
}
static PlzPlayerAction import_touch(PlzLocalView*v,const PlzLocalDeviceSnapshot*s,int x,int y){
 const PlzImportSnapshot*i=&s->importing;
 if(hit((PlzRect){1000,632,228,54},x,y))return import_command(v,s,0,0,false,true);
 if(hit((PlzRect){48,632,228,54},x,y))return import_command(v,s,0,0,true,false);
 if(hit((PlzRect){320,632,150,54},x,y))return import_command(v,s,0,-1,false,false);
 if(hit((PlzRect){790,632,150,54},x,y))return import_command(v,s,0,1,false,false);
 if(i->stage==PLZ_IMPORT_FILES_READY){size_t first=v->import_selected/PLZ_LOCAL_PAGE*PLZ_LOCAL_PAGE;
  for(size_t k=0;k<PLZ_LOCAL_PAGE&&first+k<i->files.count;k++)if(hit((PlzRect){48,135+78*(int)k,1180,70},x,y)){
   bool same=v->import_selected==first+k;v->import_selected=first+k;return same?import_command(v,s,0,0,true,false):(PlzPlayerAction){0};
  }
 }
 return(PlzPlayerAction){0};
}
PlzPlayerAction plz_local_view_touch(PlzLocalView*v,const PlzLocalDeviceSnapshot*s,int x,int y){
 if(!v||!s)return (PlzPlayerAction){0};
 plz_local_view_sync(v,s);
 if(v->group_picker){if(plz_login_page_hit_back(x,y))v->group_picker=false;else for(unsigned i=0;i<3;i++)if(hit(group_box(i),x,y)){v->group_choice=i;group_apply(v,s);break;}return(PlzPlayerAction){0};}
 if(v->official_help){if(plz_login_page_hit_back(x,y))v->official_help=false;return (PlzPlayerAction){0};}
 if(s->importing.stage!=PLZ_IMPORT_CLOSED)return import_touch(v,s,x,y);
 if(v->keyboard){for(size_t i=0;i<sizeof keys/sizeof *keys;i++)if(hit(key_rect(i),x,y)){v->key=i;key_accept(v);return(PlzPlayerAction){0};}
  if(hit((PlzRect){1000,632,228,54},x,y))v->keyboard=false;
  return(PlzPlayerAction){0};}
 for(size_t i=0;i<s->count;i++)if(hit(track_box(i),x,y)){bool same=!v->controls&&v->selected==s->first+i;v->controls=false;v->selected=s->first+i;return same?play(v,s):(PlzPlayerAction){0};}
 for(unsigned i=0;i<BUTTONS;i++)if(hit(box(i),x,y)){v->controls=true;v->control=i;return control(v,i,s);}
 if(hit((PlzRect){48,600,120,54},x,y)){v->controls=false;return plz_local_view_command(v,s,0,0,-1,false,false);}
 if(hit((PlzRect){500,600,120,54},x,y)){v->controls=false;return plz_local_view_command(v,s,0,0,1,false,false);}
 return (PlzPlayerAction){0};
}
static void rect(const PlzPaint*p,PlzRect r,int round,uint32_t c){p->rect(p->ctx,r,round,c);}
static void txt(const PlzPaint*p,PlzRect r,int sz,uint32_t c,const char*s){p->text(p->ctx,r,sz,c,PLZ_TEXT_LEFT,s);}
static void time_text(char*b,size_t cap,uint64_t f){uint64_t seconds=f/PLAZA_AUDIO_RATE;snprintf(b,cap,"%llu:%02llu",(unsigned long long)(seconds/60),(unsigned long long)(seconds%60));}
static void import_paint(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 const PlzImportSnapshot*i=&s->importing;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 rect(p,(PlzRect){0,0,1280,720},0,bg);txt(p,(PlzRect){48,24,1180,48},33,fg,"Plaza Music / Import local playlist");
 char b[160];if(*i->file){snprintf(b,sizeof b,"Selected playlist: %s",i->file);txt(p,(PlzRect){48,78,1180,32},20,fg,b);}else txt(p,(PlzRect){48,78,1180,32},20,fg,"Place .m3u / .m3u8 in " PLZ_IMPORT_DIR "/");
 const char*accept=NULL,*back="B Cancel";
 size_t count=0,start=0;
 if(i->stage==PLZ_IMPORT_FILES_READY){
  count=i->files.count;size_t sel=v->import_selected<count?v->import_selected:0;start=sel/PLZ_LOCAL_PAGE*PLZ_LOCAL_PAGE;
  for(size_t k=0;k<PLZ_LOCAL_PAGE&&start+k<count;k++){PlzRect r={48,135+78*(int)k,1180,70};rect(p,r,10,start+k==sel?accent:surface);rect(p,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},8,surface);txt(p,(PlzRect){r.x+15,r.y+8,r.w-30,r.h-16},23,fg,i->files.name[start+k]);}
  if(!count){rect(p,(PlzRect){48,135,1180,330},16,surface);txt(p,(PlzRect){64,155,1148,80},26,fg,plz_playlist_import_result(i->result));accept="A Refresh inbox";}
  else accept="A Preview";
  if(i->result!=PLZ_IMPORT_OK&&i->result!=PLZ_IMPORT_EMPTY)txt(p,(PlzRect){48,606,1180,23},16,fg,plz_playlist_import_result(i->result));
 }else if(i->stage==PLZ_IMPORT_REVIEW){
  snprintf(b,sizeof b,"%zu verified local tracks | Replace My Playlist only after confirmation",i->count);
  txt(p,(PlzRect){48,110,1180,25},18,fg,b);count=i->count;start=i->first;
  for(size_t k=0;k<i->rows;k++){PlzRect r={48,145+70*(int)k,1180,64};rect(p,r,9,surface);const char*name=strrchr(i->row[k],'/');txt(p,(PlzRect){64,r.y+4,1146,29},21,fg,name?name+1:i->row[k]);txt(p,(PlzRect){64,r.y+35,1146,25},16,fg,i->row[k]);}
  txt(p,(PlzRect){48,575,1180,45},20,fg,s->active?"Stop playback before replacing. B cancels without changing the existing list.":s->playlist_writable?"A explicitly replaces My Playlist with these verified identities. B cancels.":"Playlist is read-only. Cancel to leave it unchanged.");
  if(!s->active&&s->playlist_writable)accept="A Replace playlist";
 }else if(i->stage==PLZ_IMPORT_RESULT){
  rect(p,(PlzRect){48,135,1180,330},16,surface);txt(p,(PlzRect){68,160,1140,60},29,fg,plz_playlist_import_result(i->result));
  txt(p,(PlzRect){68,243,1140,60},21,fg,i->result==PLZ_IMPORT_OK?"My Playlist replaced with verified local tracks. No media files changed.":"Import rejected. Existing playlist and playback remain unchanged.");
  accept="A Review another";back="B Done";
 }else{
  rect(p,(PlzRect){48,135,1180,330},16,surface);txt(p,(PlzRect){68,155,1140,65},28,fg,i->stage==PLZ_IMPORT_LISTING?"Reading local inbox...":i->stage==PLZ_IMPORT_PREVIEWING?"Verifying indexed tracks and playlist...":"Revalidating and saving confirmed playlist...");
  txt(p,(PlzRect){68,238,1140,55},21,fg,"Background worker. No remote downloads, media changes or automatic playback.");
  if(i->stage==PLZ_IMPORT_APPLYING)back=NULL;
 }
 if(count>PLZ_LOCAL_PAGE){rect(p,(PlzRect){320,632,150,54},10,surface);txt(p,(PlzRect){334,635,126,48},19,fg,"L Previous");rect(p,(PlzRect){790,632,150,54},10,surface);txt(p,(PlzRect){806,635,120,48},19,fg,"R Next");snprintf(b,sizeof b,"Page %zu / %zu",start/PLZ_LOCAL_PAGE+1,(count+PLZ_LOCAL_PAGE-1)/PLZ_LOCAL_PAGE);txt(p,(PlzRect){500,632,270,54},19,fg,b);}
 if(accept){rect(p,(PlzRect){48,632,228,54},10,surface);txt(p,(PlzRect){61,635,202,48},19,fg,accept);}
 if(back){rect(p,(PlzRect){1000,632,228,54},10,surface);txt(p,(PlzRect){1016,635,196,48},19,fg,back);}
}
static void group_paint(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT),muted=plz_theme_color(st,pal,PLZ_MUTED);
 const PlzLocalTrack*t=group_track(v,s);rect(p,(PlzRect){0,0,1280,720},0,bg);txt(p,(PlzRect){48,24,1180,50},34,fg,"Plaza Music / Browse by group");txt(p,(PlzRect){48,84,1180,65},22,fg,t?t->title:"No selected track with decoded metadata");
 const char*titles[]={"Show only this artist","Show only this album (same artist tag)","Clear artist / album group"};
 const char*values[]={t&&*t->artist?t->artist:"Missing artist tag",t&&*t->album?t->album:"Missing album tag","Return to all groups; search and sort stay unchanged"};
 for(unsigned i=0;i<3;i++){PlzRect r=group_box(i);rect(p,r,12,v->group_choice==i?accent:surface);rect(p,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},9,surface);bool locked=i<2&&(!t||(i==0?!*t->artist:!*t->album));txt(p,(PlzRect){r.x+16,r.y+7,r.w-32,40},24,locked?muted:fg,titles[i]);txt(p,(PlzRect){r.x+16,r.y+48,r.w-32,35},19,locked?muted:fg,values[i]);}
 txt(p,(PlzRect){80,515,1120,60},20,fg,"Exact local metadata only. Playback queue, playlist, files and search unchanged.");PlzRect b=plz_login_page_back();rect(p,b,9,surface);p->text(p->ctx,b,22,fg,PLZ_TEXT_CENTER,"B Back");
}
void plz_local_view_paint_art(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s,unsigned volume,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,const PlzAlbumThumb*art,PlzAlbumState art_state){
 if(!v||!s||!p||!p->rect||!p->text)return;
 if(v->group_picker){group_paint(v,s,p,st,pal);return;}
 if(v->official_help){plz_login_page_paint(p,false,st,pal);return;}
 if(s->importing.stage!=PLZ_IMPORT_CLOSED){import_paint(v,s,p,st,pal);return;}
 const bool custom=pal&&pal->mask;
 uint32_t bg=custom?plz_theme_color(st,pal,PLZ_BG):0x11101c,surface=custom?plz_theme_color(st,pal,PLZ_SURFACE):0x242334;
 uint32_t text=custom?plz_theme_color(st,pal,PLZ_TEXT):0xfff8f6,accent=custom?plz_theme_color(st,pal,PLZ_ACCENT):0xff9579;
 uint32_t muted=custom?plz_theme_color(st,pal,PLZ_MUTED):0xbab5ce;
 fill(p,0,0,1280,720,0,bg);
 if(!v->keyboard){
  wash(p,628,0,652,646,custom?surface:0x492942,bg);
  fill(p,0,650,1280,70,0,surface);
 }
 fill(p,48,24,46,46,16,accent);
 symbol(p,ART_HEADPHONES,55,31,32,bg);
 type(p,107,21,480,51,35,text,v->standalone?"Standalone Player":"Local Music");
 char b[272];
 if(v->keyboard){
  snprintf(b,sizeof b,"Search %s: %.72s",s->playlist_selected?"My Playlist":"All Tracks",*v->browse.query?v->browse.query:"All");
  txt(p,(PlzRect){48,78,1180,50},26,text,b);
  if(s->busy)snprintf(b,sizeof b,"Reading library...");else snprintf(b,sizeof b,"%zu %s  |  Title, artist, album and filename",s->catalog.count,s->catalog.count==1?"match":"matches");txt(p,(PlzRect){48,130,1180,30},19,text,b);
  for(size_t i=0;i<sizeof keys/sizeof *keys;i++){PlzRect r=key_rect(i);rect(p,r,8,v->key==i?accent:surface);rect(p,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},6,surface);p->text(p->ctx,(PlzRect){r.x+6,r.y+4,r.w-12,r.h-8},22,text,PLZ_TEXT_CENTER,keys[i]);}
  rect(p,(PlzRect){1000,632,228,54},10,surface);txt(p,(PlzRect){1016,635,196,48},20,text,"B Done");
  txt(p,(PlzRect){48,632,900,54},20,text,"Search changes the view only. Playback and queue are unchanged.");
  return;
 }
 if(v->browse.group!=PLZ_GROUP_NONE)snprintf(b,sizeof b,"%s: %.45s | %zu matches",v->browse.group==PLZ_GROUP_ARTIST?"Artist":"Album",v->browse.group==PLZ_GROUP_ARTIST?v->browse.group_artist:v->browse.group_album,s->catalog.count);
 else if(s->filtered&&s->busy)snprintf(b,sizeof b,"Search: %.45s | Reading library",v->browse.query);
 else if(s->filtered)snprintf(b,sizeof b,"Search: %.45s | %zu %s",v->browse.query,s->catalog.count,s->catalog.count==1?"match":"matches");
 else snprintf(b,sizeof b,"%zu tracks | My Playlist: %zu | Local audio",s->catalog.count,s->playlist_count);
 txt(p,(PlzRect){48,78,580,30},19,text,b);
 if(s->busy&&!s->count){if(s->playlist_busy)snprintf(b,sizeof b,"Saving playlist...");else snprintf(b,sizeof b,"Reading library: %llu visited, %zu recognized",(unsigned long long)s->catalog.visited,s->catalog.count);txt(p,(PlzRect){58,141,550,48},20,text,b);}
 else if(!s->count)txt(p,(PlzRect){58,141,550,90},22,text,s->filtered?"No matching tracks. Clear group or change Search.":s->playlist_selected?"My Playlist is empty. Switch to All Tracks and add tracks.":"No recognized local tracks. Add supported audio; Refresh.");
 for(size_t i=0;i<s->count;i++){
  const PlzLocalTrack*t=&s->row[i];PlzRect r=track_box(i);
  bool focus=!v->controls&&v->selected==s->first+i;
  bool playing=s->active&&s->current==source_index(s,s->first+i);
  if(focus){
   rect(p,r,13,accent);
   fill(p,r.x+3,r.y+3,r.w-6,r.h-6,10,shade(surface,accent,28));
  }else fill(p,r.x+10,r.y+r.h,r.w-20,1,0,surface);
  if(playing){
   unsigned tick=(unsigned)(s->position/(PLAZA_AUDIO_RATE/8));
   for(unsigned k=0;k<4;k++){
    int h=s->paused?6:8+(int)((tick*(k+1)+7*k)%22);
    fill(p,r.x+15+7*(int)k,r.y+35-h/2,4,h,2,accent);
   }
  }else{
   snprintf(b,sizeof b,"%02zu",s->first+i+1);
   center(p,(PlzRect){r.x+5,r.y,47,r.h},17,muted,b);
  }
  type(p,r.x+57,r.y+4,423,34,23,playing?accent:text,*t->title?t->title:"Untitled");
  snprintf(b,sizeof b,"%s  /  %s",*t->artist?t->artist:"Unknown artist",*t->album?t->album:"Unknown album");
  type(p,r.x+57,r.y+37,423,26,17,muted,s->row_missing[i]?"Missing from scan — retained":b);
  char time[32];time_text(time,sizeof time,t->duration);
  p->text(p->ctx,(PlzRect){r.x+486,r.y+9,69,29},18,text,PLZ_TEXT_RIGHT,s->row_missing[i]?"Missing":time);
  if(playing||(!s->playlist_selected&&s->row_member[i]))
   p->text(p->ctx,(PlzRect){r.x+480,r.y+37,75,25},15,playing?accent:muted,PLZ_TEXT_RIGHT,playing?(s->paused?"Paused":"Playing"):"In list");
 }
 rect(p,(PlzRect){48,600,120,54},10,surface);txt(p,(PlzRect){62,602,100,50},20,text,"< L");
 rect(p,(PlzRect){500,600,120,54},10,surface);txt(p,(PlzRect){514,602,100,50},20,text,"R >");
 size_t pages=(s->catalog.count+PLZ_LOCAL_PAGE-1)/PLZ_LOCAL_PAGE;
 snprintf(b,sizeof b,"Page %zu / %zu",pages?plz_local_view_page(v)/PLZ_LOCAL_PAGE+1:0,pages);
 center(p,(PlzRect){170,600,328,50},19,muted,b);
 const PlzLocalTrack*selected=NULL;
 if(!s->active&&v->selected>=s->first&&v->selected-s->first<s->count&&!s->row_missing[v->selected-s->first])selected=&s->row[v->selected-s->first];
 const char*title=s->active?s->title:selected?selected->title:"Choose a local track";
 const char*artist=s->active?s->artist:selected?selected->artist:"";
 const char*album=s->active?s->album:selected?selected->album:"";
 PlzRect cover={651,121,176,176};
 fill(p,651,126,176,176,15,bg);
 if(art&&art->state==PLZ_ART_READY&&art->w&&art->h&&p->image)
  p->image(p->ctx,cover,13,art->rgba,art->w,art->h);
 else{
  /* A record sleeve remains legible while the album thumbnail is loading. */
  rect(p,cover,13,accent);
  for(int r=71;r>=33;r-=5)fill(p,739-r,200-r,r*2,r*2,r,(r/5)%2?0x171420:0x262539);
  fill(p,711,172,56,56,28,0xffd69a);
  fill(p,732,193,14,14,7,0x211727);
  center(p,(PlzRect){651,271,176,24},15,bg,art_state==PLZ_ART_LOADING?"Reading cover":art_state==PLZ_ART_UNSUPPORTED?"Unsupported":"No cover");
 }
 type(p,849,119,231,25,17,accent,s->active?(s->paused?"Paused":"Now playing"):selected?"Selected track":v->standalone?"No track playing":"Background music");
 snprintf(b,sizeof b,"%u%%",volume);
 symbol(p,ART_VOLUME,1134,121,21,muted);
 center(p,(PlzRect){1158,119,68,25},17,muted,b);
 type(p,848,145,378,43,30,text,*title?title:"Untitled");
 snprintf(b,sizeof b,"Artist: %s",*artist?artist:"Unknown");type(p,849,188,377,27,19,text,b);
 snprintf(b,sizeof b,"Album: %s",*album?album:"Unknown");type(p,849,215,377,25,17,muted,b);
 char a[32],z[32];time_text(a,sizeof a,s->active?s->position:0);time_text(z,sizeof z,s->active?s->duration:selected?selected->duration:0);
 int progress=s->active&&s->duration?(int)(370.0*(s->position>s->duration?s->duration:s->position)/s->duration):0;
 fill(p,850,254,370,6,3,shade(muted,bg,134));
 if(progress)fill(p,850,254,progress,6,3,accent);
 fill(p,844+progress,251,12,12,6,accent);
 type(p,849,265,140,27,16,muted,a);
 p->text(p->ctx,(PlzRect){1080,265,141,27},16,muted,PLZ_TEXT_RIGHT,z);
 static const unsigned icons[BUTTONS]={ART_PLAYER_PAUSE_FILLED,ART_PLAYER_SKIP_BACK_FILLED,ART_PLAYER_SKIP_FORWARD_FILLED,
  ART_REWIND_BACKWARD_10,ART_REWIND_FORWARD_10,ART_REPEAT,ART_ARROWS_SHUFFLE,ART_PLAYER_STOP_FILLED,ART_VOLUME_2,
  ART_VOLUME,ART_REFRESH,ART_LOGOUT,ART_PLAYLIST_ADD,ART_ARROW_UP,ART_ARROW_DOWN,ART_LIBRARY,ART_SEARCH,
  ART_ADJUSTMENTS_HORIZONTAL,ART_FILE_IMPORT,ART_HEADPHONES,ART_DISC};
 for(unsigned i=0;i<BUTTONS;i++){
  PlzRect r=box(i);bool focus=v->controls&&v->control==i;
  const char*label=labels[i];if(i==12&&s->playlist_selected)label="Remove from list";if(i==13&&(s->filtered||s->sorted))label="Up locked";if(i==14&&(s->filtered||s->sorted))label="Down locked";if(i==SORT_BUTTON){static const char*sorts[]={"Sort: Queue order","Sort: Title","Sort: Artist","Sort: Album"};label=(unsigned)v->browse.sort<PLZ_LOCAL_SORT_COUNT?sorts[v->browse.sort]:sorts[0];}if(i==SEARCH_BUTTON)label=s->filtered?"Search / Clear":"Search tracks";if(i==SOURCE_BUTTON)label=s->playlist_selected?"Source: My Playlist":"Source: All Tracks";if(i==5)label=s->repeat==PLZ_LOCAL_REPEAT_ONE?"Repeat: One":s->repeat==PLZ_LOCAL_REPEAT_ALL?"Repeat: All":"Repeat: Off";if(i==6)label=s->shuffle?"Shuffle: On":"Shuffle: Off";
  bool locked=(i<5&&!s->active)||(i==7&&!s->active)||(i>=12&&i<=SOURCE_BUTTON&&(!s->playlist_ready||!s->playlist_writable||s->active||s->busy||!s->available))||((i==13||i==14)&&(s->filtered||s->sorted||!s->playlist_selected));
  if(!i)label=s->paused?"Resume":"Pause";
  if(i==GROUP_BUTTON)label=v->browse.group==PLZ_GROUP_NONE?"Artist / album group":"Group active / clear";
  if(focus)rect(p,r,15,text);
  bool main=i==0&&s->active,on=(i==5&&(s->repeat==PLZ_LOCAL_REPEAT_ONE||s->repeat==PLZ_LOCAL_REPEAT_ALL))||(i==6&&s->shuffle);
  uint32_t ink=main?bg:locked?muted:on?accent:text;
  if(focus||i<3||i>=SOURCE_BUTTON||on)
   fill(p,r.x+3,r.y+3,r.w-6,r.h-6,12,main?accent:on?shade(surface,accent,34):surface);
  if(i==ACCOUNT_HELP_BUTTON){
   center(p,(PlzRect){r.x+4,r.y+3,r.w-8,25},17,text,label);
   center(p,(PlzRect){r.x+4,r.y+28,r.w-8,23},15,muted,"Not linked");
  }else{
   int edge=i<3?28:22;
   int inset=p->image?(i<3?53:43):10;
   symbol(p,i==0&&s->paused?ART_PLAYER_PLAY_FILLED:icons[i],r.x+13,r.y+(r.h-edge)/2,edge,ink);
   type(p,r.x+inset,r.y+3,r.w-inset-6,r.h-6,i<3?20:17,ink,label);
  }
 }
 const char*status=s->filtered||s->sorted?(s->active?"Browse view only | Stop playback before editing My Playlist":"Browse view only | Clear search and use Queue order to reorder"):s->playlist_busy?"Saving playlist...":s->playlist_ready&&!s->playlist_writable?"Playlist read-only: configuration unavailable":s->playlist_result==PLZ_PLAYLIST_DUPLICATE?"Track already in My Playlist":s->playlist_result==PLZ_PLAYLIST_IO?"Playlist save failed; previous list kept":s->playlist_result==PLZ_PLAYLIST_FULL?"Playlist is full":s->playlist_result==PLZ_PLAYLIST_INVALID?"Playlist change not available":!s->available?"Audio device not ready":s->catalog.state==PLZ_CATALOG_FULL?"Library limit reached (256 tracks)":s->catalog.state==PLZ_CATALOG_PARTIAL?"Some folders could not be read":s->catalog.state==PLZ_CATALOG_ERROR?"Cannot read local music roots":s->result==PLZ_LOCAL_IO?"File read / stream error":s->result==PLZ_LOCAL_UNSUPPORTED?"Track format unsupported or changed":s->active?(v->standalone?"Stop before editing playlist. B Exit stops playback.":"Stop track before editing playlist. B Back (music continues)"):(v->standalone?"A Play | Right Controls, Up Source | L/R Pages | B / + Exit":"A Play / tap twice  |  Right Controls, Up Source  |  L/R Pages  |  B Back");
 txt(p,(PlzRect){300,662,573,40},16,text,status);
}

void plz_local_view_paint(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s,unsigned volume,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){plz_local_view_paint_art(v,s,volume,p,st,pal,NULL,PLZ_ART_NONE);}
