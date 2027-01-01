/* SPDX-License-Identifier: ISC */
#include "home_placement_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define N 32u
static size_t rows[N];
static PlzPointerDragEvent touch(int x,int y,bool pressed,bool down,bool release,bool cancel){return(PlzPointerDragEvent){.source=PLZ_POINTER_TOUCH,.pressed=pressed,.down=down,.released=release,.cancelled=cancel,.x=x,.y=y};}
static PlzPlacementAction pointer(PlzHomePlacementView*v,PlzMenuLayout*l,PlzPointerDragEvent e,uint64_t now){return plz_home_placement_view_pointer(v,l,rows,N,&e,1280,720,now);}
static PlzPlacementAction command(PlzHomePlacementView*v,PlzPlacementCommand c){return plz_home_placement_view_command(v,c,rows,N);}
static void r(void*ctx,PlzRect b,int rad,uint32_t col){(void)rad;(void)col;assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);(*(unsigned*)ctx)++;}
static void t(void*ctx,PlzRect b,int sz,uint32_t col,PlzTextAlign a,const char*s){(void)a;assert(sz>0&&s);r(ctx,b,0,col);}
int main(void){
 for(size_t i=0;i<N;i++)rows[i]=SIZE_MAX;
 rows[0]=10;rows[1]=11;rows[7]=12;
 PlzHomePlacementView v;plz_home_placement_view_open(&v,PLZ_HOME_AUTOMATIC,false,0);
 assert(command(&v,PLZ_PLACE_ACCEPT).kind==PLZ_PLACE_MODE);assert(command(&v,PLZ_PLACE_NEXT).kind==PLZ_PLACE_NONE);PlzPlacementAction a=command(&v,PLZ_PLACE_ACCEPT);assert(a.kind==PLZ_PLACE_MODE&&a.mode==PLZ_HOME_MANUAL);
 plz_home_placement_view_sync(&v,PLZ_HOME_MANUAL,true);v.menu_selected=3;a=command(&v,PLZ_PLACE_ACCEPT);assert(a.kind==PLZ_PLACE_BEGIN_EDIT&&a.mode==PLZ_HOME_MANUAL);plz_home_placement_view_begin_edit(&v,0);
 assert(command(&v,PLZ_PLACE_ACCEPT).kind==PLZ_PLACE_NONE&&v.source==0);plz_home_placement_view_choose(&v,15);assert(command(&v,PLZ_PLACE_ACCEPT).kind==PLZ_PLACE_NONE&&v.stage==PLZ_PLACE_CONFIRM&&!v.swap);assert(rows[0]==10&&rows[15]==SIZE_MAX);assert(command(&v,PLZ_PLACE_BACK).kind==PLZ_PLACE_NONE&&v.stage==PLZ_PLACE_EDIT&&v.source==SIZE_MAX);
 plz_home_placement_view_choose(&v,0);command(&v,PLZ_PLACE_ACCEPT);plz_home_placement_view_choose(&v,7);command(&v,PLZ_PLACE_ACCEPT);assert(v.swap);a=command(&v,PLZ_PLACE_ACCEPT);assert(a.kind==PLZ_PLACE_MOVE&&a.from==0&&a.to==7&&rows[0]==10&&rows[7]==12);
 /* A discovery/rebuild that changes a selected row invalidates confirmation. */
 plz_home_placement_view_choose(&v,0);command(&v,PLZ_PLACE_ACCEPT);plz_home_placement_view_choose(&v,7);command(&v,PLZ_PLACE_ACCEPT);rows[7]=99;assert(command(&v,PLZ_PLACE_ACCEPT).kind==PLZ_PLACE_NONE);rows[7]=12;
 PlzMenuLayout l;assert(plz_menu_layout(PLZ_SWITCH_2,N,0,&l));PlzRect first=l.tiles[0],second=l.tiles[1];int x=first.x+first.w/2,y=first.y+first.h/2;
 a=pointer(&v,&l,touch(x,y,true,true,false,false),100);assert(a.kind==PLZ_PLACE_SELECT&&v.source==0);
 a=pointer(&v,&l,touch(x,y,false,false,true,false),120);assert(a.kind==PLZ_PLACE_NONE&&v.source==SIZE_MAX); /* tap isn't a move */
 pointer(&v,&l,touch(x,y,true,true,false,false),200);pointer(&v,&l,touch(second.x+second.w/2,y,false,true,false,false),240);a=pointer(&v,&l,touch(second.x+second.w/2,y,false,false,true,false),260);assert(a.kind==PLZ_PLACE_SELECT&&v.stage==PLZ_PLACE_CONFIRM&&v.swap);assert(command(&v,PLZ_PLACE_BACK).kind==PLZ_PLACE_NONE&&v.source==SIZE_MAX);
 /* Real edge dwell, never one page per frame. Root applies requested page. */
 pointer(&v,&l,touch(x,y,true,true,false,false),1000);int edge_x=l.page_next.x+l.page_next.w/2,edge_y=l.page_next.y+l.page_next.h/2;pointer(&v,&l,touch(edge_x,edge_y,false,true,false,false),1100);assert(pointer(&v,&l,touch(edge_x,edge_y,false,true,false,false),1549).kind!=PLZ_PLACE_PAGE);a=pointer(&v,&l,touch(edge_x,edge_y,false,true,false,false),1550);assert(a.kind==PLZ_PLACE_PAGE&&a.page==1&&v.source==0);
 assert(plz_menu_layout(PLZ_SWITCH_2,N,6,&l));assert(pointer(&v,&l,touch(edge_x,edge_y,false,true,false,false),1551).kind!=PLZ_PLACE_PAGE);assert(pointer(&v,&l,touch(edge_x,edge_y,false,true,false,false),2149).kind!=PLZ_PLACE_PAGE);a=pointer(&v,&l,touch(edge_x,edge_y,false,true,false,false),2150);assert(a.kind==PLZ_PLACE_PAGE&&a.page==1);
 assert(plz_menu_layout(PLZ_SWITCH_2,N,12,&l));PlzRect target=l.tiles[2];int tx=target.x+target.w/2,ty=target.y+target.h/2;pointer(&v,&l,touch(tx,ty,false,true,false,false),2200);a=pointer(&v,&l,touch(tx,ty,false,false,true,false),2250);assert(a.kind==PLZ_PLACE_SELECT&&v.stage==PLZ_PLACE_CONFIRM&&!v.swap&&v.target==14);
 /* Touch confirmation button requires press then release; no commit on drag release. */
 assert(pointer(&v,&l,touch(395,496,true,true,false,false),2300).kind==PLZ_PLACE_NONE);a=pointer(&v,&l,touch(395,496,false,false,true,false),2350);assert(a.kind==PLZ_PLACE_MOVE&&a.from==0&&a.to==14);
 assert(plz_menu_layout(PLZ_SWITCH_2,N,0,&l));pointer(&v,&l,touch(x,y,true,true,false,false),2400);assert(v.source==0);pointer(&v,&l,touch(0,0,false,false,false,true),2410);assert(v.source==SIZE_MAX&&v.stage==PLZ_PLACE_EDIT);assert(pointer(&v,&l,touch(tx,ty,false,false,true,false),2420).kind==PLZ_PLACE_NONE);
 /* Release outside the grid cancels; no invisible target. */
 pointer(&v,&l,touch(x,y,true,true,false,false),2500);pointer(&v,&l,touch(10,710,false,true,false,false),2550);assert(pointer(&v,&l,touch(10,710,false,false,true,false),2560).kind==PLZ_PLACE_NONE&&v.source==SIZE_MAX);
 assert(command(&v,PLZ_PLACE_BACK).kind==PLZ_PLACE_NONE&&v.stage==PLZ_PLACE_MENU);v.menu_selected=5;command(&v,PLZ_PLACE_ACCEPT);assert(v.stage==PLZ_PLACE_RESET_CONFIRM);assert(command(&v,PLZ_PLACE_BACK).kind==PLZ_PLACE_NONE);command(&v,PLZ_PLACE_ACCEPT);assert(command(&v,PLZ_PLACE_ACCEPT).kind==PLZ_PLACE_RESET);
 /* Painter bounds all six styles and actual text/rect callbacks. */
 PlzVisualEntry e[N];memset(e,0,sizeof e);e[0].name="Long sample homebrew title for clipping";e[1].name="Destination folder";unsigned painted=0;PlzPaint paint={r,t,&painted,NULL};
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){plz_home_placement_view_open(&v,PLZ_HOME_HYBRID,true,0);plz_home_placement_view_paint(&v,NULL,e,N,&paint,(PlzStyle)s,NULL);plz_home_placement_view_begin_edit(&v,0);assert(plz_menu_layout((PlzStyle)s,N,0,&l));command(&v,PLZ_PLACE_ACCEPT);plz_home_placement_view_paint(&v,&l,e,N,&paint,(PlzStyle)s,NULL);plz_home_placement_view_choose(&v,1);command(&v,PLZ_PLACE_ACCEPT);plz_home_placement_view_paint(&v,&l,e,N,&paint,(PlzStyle)s,NULL);}
 assert(painted>100);puts("PASS placement menu, controller pickup/swap/confirm/cancel, stale rows, held touch cross-page edge dwell, explicit touch confirmation, no accidental move, six painter bounds");
}
