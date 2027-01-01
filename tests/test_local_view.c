/* SPDX-License-Identifier: ISC */
#include "../src/ui/local_player_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct{unsigned rects,texts;bool title,page,repeat;} Draw;
static void rect(void*x,PlzRect r,int radius,uint32_t color){(void)radius;(void)color;Draw*d=x;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);d->rects++;}
static void text(void*x,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){(void)size;(void)color;(void)align;Draw*d=x;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);d->texts++;if(strstr(s,"Local Music"))d->title=true;if(strstr(s,"Page 2 / 3"))d->page=true;if(strstr(s,"Repeat: All"))d->repeat=true;}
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
 a=plz_local_view_touch(&v,&s,50,195);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.index==7);
 a=plz_local_view_touch(&v,&s,545,620);assert(v.selected==12&&a.kind==PLZ_PLAYER_NONE);
 a=plz_local_view_touch(&v,&s,60,620);assert(v.selected==6&&a.kind==PLZ_PLAYER_NONE);
 s.repeat=PLZ_LOCAL_REPEAT_ALL;strcpy(s.title,"Track");
 Draw d={0};PlzPaint p={rect,text,&d,NULL};plz_local_view_paint(&v,&s,75,&p,PLZ_SWITCH_2,NULL);assert(d.rects>25&&d.texts>20&&d.title&&d.page&&d.repeat);
 s.generation++;plz_local_view_sync(&v,&s);assert(v.selected==0);
 printf("PASS player modal controller/touch, page boundaries, busy stale protection and bounded paint geometry\n");
}
