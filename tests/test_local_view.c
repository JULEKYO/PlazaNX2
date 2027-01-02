/* SPDX-License-Identifier: ISC */
#include "../src/ui/local_player_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct{unsigned rects,texts;bool title,page,repeat,artist,album,unknown,selected,cover,fallback;} Draw;
static void rect(void*x,PlzRect r,int radius,uint32_t color){(void)radius;(void)color;Draw*d=x;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);d->rects++;}
static void text(void*x,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){(void)size;(void)color;(void)align;Draw*d=x;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);d->texts++;if(strstr(s,"Local Music"))d->title=true;if(strstr(s,"Page 2 / 3"))d->page=true;if(strstr(s,"Repeat: All"))d->repeat=true;if(!strcmp(s,"Artist: Józef 東京"))d->artist=true;if(!strcmp(s,"Album: Łąka / 蝶"))d->album=true;if(!strcmp(s,"Album: Unknown"))d->unknown=true;if(!strcmp(s,"Selected track"))d->selected=true;if(!strcmp(s,"No cover"))d->fallback=true;}
static void image(void*x,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){(void)radius;Draw*d=x;if(w==32&&h==32){assert(rgba&&r.x>=0&&r.y>=0&&r.x+r.w<=1280&&r.y+r.h<=720);return;}assert(r.x==651&&r.y==121&&r.w==176&&r.h==176&&w==2&&h==1&&rgba[0]==255);d->cover=true;}
int main(void){
 PlzLocalView v;plz_local_view_open(&v);
 PlzLocalDeviceSnapshot s={.catalog={.state=PLZ_CATALOG_DONE,.count=13},.generation=9,.available=true,.count=6,.current=SIZE_MAX};
 assert(plz_local_view_command(&v,&s,0,0,1,false,false).kind==PLZ_PLAYER_NONE&&v.selected==6);
 s.first=6;
 PlzPlayerAction a=plz_local_view_command(&v,&s,0,0,0,true,false);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAY&&a.command.index==6&&a.command.catalog_generation==9);
 s.busy=true;assert(plz_local_view_command(&v,&s,0,0,0,true,false).kind==PLZ_PLAYER_NONE);s.busy=false;
 assert(plz_local_view_command(&v,&s,1,0,0,false,false).kind==PLZ_PLAYER_NONE&&v.controls);
 assert(plz_local_view_command(&v,&s,0,0,0,true,false).kind==PLZ_PLAYER_NONE);s.active=true;
 assert(plz_local_view_command(&v,&s,0,0,0,true,false).command.kind==PLZ_LOCAL_CMD_PAUSE);
 a=plz_local_view_touch(&v,&s,855,380);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_SEEK_FORWARD);
 a=plz_local_view_touch(&v,&s,665,515);assert(a.kind==PLZ_PLAYER_VOLUME&&a.volume_delta==5);
 a=plz_local_view_touch(&v,&s,50,195);assert(a.kind==PLZ_PLAYER_NONE&&v.selected==7);a=plz_local_view_touch(&v,&s,50,195);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.index==7);
 a=plz_local_view_touch(&v,&s,545,620);assert(v.selected==12&&a.kind==PLZ_PLAYER_NONE);
 a=plz_local_view_touch(&v,&s,60,620);assert(v.selected==6&&a.kind==PLZ_PLAYER_NONE);
 s.repeat=PLZ_LOCAL_REPEAT_ALL;strcpy(s.title,"Track");strcpy(s.artist,"Józef 東京");strcpy(s.album,"Łąka / 蝶");
 Draw d={0};PlzPaint p={rect,text,&d,NULL};plz_local_view_paint(&v,&s,75,&p,PLZ_SWITCH_2,NULL);assert(d.rects>25&&d.texts>20&&d.title&&d.page&&d.repeat&&d.artist&&d.album);
 s.active=false;strcpy(s.row[0].title,"Local tone");strcpy(s.row[0].artist,"Józef 東京");s.row[0].album[0]=0;Draw detail={0};PlzPaint detail_p={rect,text,&detail,NULL};plz_local_view_paint(&v,&s,75,&detail_p,PLZ_SWITCH_2,NULL);assert(detail.selected&&detail.artist&&detail.unknown&&detail.fallback);PlzAlbumThumb art={.state=PLZ_ART_READY,.w=2,.h=1};art.rgba[0]=255;Draw cover={0};PlzPaint cp={rect,text,&cover,image};plz_local_view_paint_art(&v,&s,75,&cp,PLZ_SWITCH_2,NULL,&art,PLZ_ART_READY);assert(cover.cover&&!cover.fallback&&cover.artist);
 s.generation++;plz_local_view_sync(&v,&s);assert(v.selected==0);
 s.active=false;s.playlist_ready=s.playlist_writable=true;s.first=0;
 a=plz_local_view_touch(&v,&s,660,600);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE&&a.command.index==0);
 s.generation++;plz_local_view_sync(&v,&s);assert(v.selected==0);
 a=plz_local_view_touch(&v,&s,950,90);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAYLIST_SOURCE);
 s.generation++;s.playlist_selected=true;s.catalog.count=4;s.count=4;plz_local_view_sync(&v,&s);
 s.row_missing[0]=true;a=plz_local_view_touch(&v,&s,60,130);assert(a.kind==PLZ_PLAYER_NONE);
 a=plz_local_view_touch(&v,&s,1045,600);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAYLIST_DOWN);
 s.generation++;plz_local_view_sync(&v,&s);assert(v.selected==1);
 a=plz_local_view_touch(&v,&s,855,600);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAYLIST_UP&&a.command.index==1);
 s.active=true;assert(plz_local_view_touch(&v,&s,660,600).kind==PLZ_PLAYER_NONE);
 s.active=false;v.controls=true;v.control=0;
 assert(plz_local_view_command(&v,&s,0,-1,0,false,false).kind==PLZ_PLAYER_NONE&&v.control==15);
 a=plz_local_view_command(&v,&s,0,0,0,true,false);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAYLIST_SOURCE);

 PlzLocalView q;plz_local_view_open(&q);
 PlzLocalDeviceSnapshot f={.catalog={.state=PLZ_CATALOG_DONE,.count=2},.generation=77,.available=true,.filtered=true,.count=2,.current=9,.active=true,.playlist_ready=true,.playlist_writable=true};
 f.row_index[0]=4;f.row_index[1]=9;strcpy(f.row[0].title,"First match");strcpy(f.row[1].title,"Playing match");strcpy(f.current_relative,"Music/current.wav");
 strcpy(q.browse.query,"B");
 /* Controller can focus Search directly from top of the list. */
 assert(plz_local_view_command(&q,&f,0,-1,0,false,false).kind==PLZ_PLAYER_NONE&&q.controls&&q.control==16);
 assert(plz_local_view_command(&q,&f,0,0,0,true,false).kind==PLZ_PLAYER_NONE&&q.keyboard);
 assert(plz_local_view_command(&q,&f,1,0,0,false,false).kind==PLZ_PLAYER_NONE&&q.key==1);
 assert(plz_local_view_command(&q,&f,0,0,0,true,false).kind==PLZ_PLAYER_NONE&&!strcmp(q.browse.query,"BB"));
 assert(plz_local_view_command(&q,&f,0,0,0,false,true).kind==PLZ_PLAYER_NONE&&!q.keyboard&&f.active);
 assert(plz_local_view_touch(&q,&f,650,90).kind==PLZ_PLAYER_NONE&&q.keyboard);
 assert(plz_local_view_touch(&q,&f,44+(38%7)*168+20,170+(38/7)*65+20).kind==PLZ_PLAYER_NONE&&!*q.browse.query);
 assert(plz_local_view_touch(&q,&f,44+(2%7)*168+20,170+(2/7)*65+20).kind==PLZ_PLAYER_NONE&&!strcmp(q.browse.query,"C"));
 assert(plz_local_view_touch(&q,&f,1020,650).kind==PLZ_PLAYER_NONE&&!q.keyboard);
 assert(plz_local_view_touch(&q,&f,60,195).kind==PLZ_PLAYER_NONE&&q.selected==1);
 a=plz_local_view_touch(&q,&f,60,195);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAY&&a.command.index==9&&a.command.catalog_generation==77);
 f.row_missing[1]=true;assert(plz_local_view_touch(&q,&f,60,195).kind==PLZ_PLAYER_NONE);f.row_missing[1]=false;
 f.active=false;f.playlist_selected=true;
 a=plz_local_view_touch(&q,&f,660,600);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE&&a.command.index==9);
 assert(plz_local_view_touch(&q,&f,855,600).kind==PLZ_PLAYER_NONE);
 assert(plz_local_view_touch(&q,&f,1045,600).kind==PLZ_PLAYER_NONE);

 /* Sort control is independently focusable and view-only. A touch cycles mode
    and anchors the selected original row. A sorted projection shares the
    exact source-index guard while playlist reordering stays disabled. */
 q.selected=1;q.controls=false;f.active=true;
 assert(plz_local_view_touch(&q,&f,950,40).kind==PLZ_PLAYER_NONE&&q.browse.sort==PLZ_LOCAL_SORT_TITLE&&q.browse.anchor_pending&&q.browse.anchor_row==9);
 f.filtered=false;f.sorted=true;f.row_index[0]=9;f.row_index[1]=4;f.selection_hint=true;f.selection_position=0;
 plz_local_view_sync(&q,&f);assert(q.selected==0);
 f.selection_hint=false;q.controls=false;
 a=plz_local_view_command(&q,&f,0,0,0,true,false);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.index==9);
 assert(plz_local_view_command(&q,&f,0,-1,0,false,false).kind==PLZ_PLAYER_NONE&&q.control==16);
 assert(plz_local_view_command(&q,&f,0,-1,0,false,false).kind==PLZ_PLAYER_NONE&&q.control==17);
 assert(plz_local_view_command(&q,&f,0,0,0,true,false).kind==PLZ_PLAYER_NONE&&q.browse.sort==PLZ_LOCAL_SORT_ARTIST);
 f.active=false;assert(plz_local_view_touch(&q,&f,855,600).kind==PLZ_PLAYER_NONE);
 assert(plz_local_view_touch(&q,&f,1045,600).kind==PLZ_PLAYER_NONE);
 assert(plz_local_view_touch(&q,&f,950,40).kind==PLZ_PLAYER_NONE&&q.browse.sort==PLZ_LOCAL_SORT_ALBUM);
 assert(plz_local_view_touch(&q,&f,950,40).kind==PLZ_PLAYER_NONE&&q.browse.sort==PLZ_LOCAL_SORT_QUEUE);
 /* Dedicated importer is explicit, never a playback command. */
 PlzLocalView imp;plz_local_view_open(&imp);
 PlzLocalDeviceSnapshot g={.generation=88,.available=true,.playlist_ready=true,.playlist_writable=true,.active=true};
 a=plz_local_view_touch(&imp,&g,700,40);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.kind==PLZ_LOCAL_CMD_IMPORT_LIST);
 g.importing.stage=PLZ_IMPORT_FILES_READY;g.importing.files.count=2;strcpy(g.importing.files.name[0],"first.m3u");strcpy(g.importing.files.name[1],"second.m3u8");
 assert(plz_local_view_command(&imp,&g,0,1,0,false,false).kind==PLZ_PLAYER_NONE&&imp.import_selected==1);
 a=plz_local_view_command(&imp,&g,0,0,0,true,false);assert(a.command.kind==PLZ_LOCAL_CMD_IMPORT_PREVIEW&&a.command.index==1&&a.command.catalog_generation==88);
 g.importing.stage=PLZ_IMPORT_REVIEW;g.importing.count=8;g.importing.rows=6;
 assert(plz_local_view_touch(&imp,&g,800,650).kind==PLZ_PLAYER_NONE&&imp.browse.import_first==6);
 assert(plz_local_view_touch(&imp,&g,330,650).kind==PLZ_PLAYER_NONE&&imp.browse.import_first==0);
 assert(plz_local_view_command(&imp,&g,0,0,0,true,false).kind==PLZ_PLAYER_NONE);
 a=plz_local_view_command(&imp,&g,0,0,0,false,true);assert(a.command.kind==PLZ_LOCAL_CMD_IMPORT_CANCEL);
 g.active=false;a=plz_local_view_touch(&imp,&g,60,650);assert(a.command.kind==PLZ_LOCAL_CMD_IMPORT_APPLY);
 g.importing.stage=PLZ_IMPORT_APPLYING;assert(plz_local_view_touch(&imp,&g,1100,650).kind==PLZ_PLAYER_NONE);
 g.importing.stage=PLZ_IMPORT_RESULT;g.importing.result=PLZ_IMPORT_CHANGED;
 a=plz_local_view_touch(&imp,&g,60,650);assert(a.command.kind==PLZ_LOCAL_CMD_IMPORT_LIST);
 printf("PASS player modal controller/touch, page boundaries, busy stale protection and bounded paint geometry\n");
}
