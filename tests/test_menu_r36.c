/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_ENTRIES 4352
static bool separate(PlzRect a,PlzRect b){return a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h;}
static void inside(PlzRect r){assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=PLZ_VIEW_W&&r.y+r.h<=PLZ_VIEW_H);}
static size_t reach(PlzStyle s,size_t count,const PlzLayoutSpec*spec){
 size_t queue[MAX_ENTRIES];bool seen[MAX_ENTRIES]={0};size_t read=0,write=0;if(!count)return 0;queue[write++]=0;seen[0]=true;
 static const int moves[][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
 while(read<write){size_t i=queue[read++];PlzMenuLayout l;assert(plz_menu_layout_config(s,count,i,spec,&l));assert(l.selected==i&&i>=l.start&&i<l.start+l.visible&&l.visible<=l.capacity);
  unsigned slot=(unsigned)(i-l.start);PlzRect r=l.tiles[slot];inside(r);size_t hit=SIZE_MAX;assert(plz_menu_touch(&l,r.x+r.w/2,r.y+r.h/2,1280,720,&hit)&&hit==i);
  int direction=0;assert(plz_menu_page_touch(&l,l.page_prev.x+l.page_prev.w/2,l.page_prev.y+l.page_prev.h/2,1280,720,&direction)==(l.start>0));if(l.start)assert(direction==-1);
  assert(plz_menu_page_touch(&l,(l.page_next.x+l.page_next.w/2)*2,(l.page_next.y+l.page_next.h/2)*2,2560,1440,&direction)==(l.start+l.visible<count));if(l.start+l.visible<count)assert(direction==1);
  plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  for(unsigned j=0;j<l.capacity;j++){inside(l.tiles[j]);assert(separate(l.tiles[j],l.page_prev)&&separate(l.tiles[j],l.page_next));for(unsigned k=0;k<j;k++)assert(separate(l.tiles[j],l.tiles[k]));}
  for(size_t m=0;m<sizeof moves/sizeof moves[0];m++){if(m==3&&plz_menu_down_to_dock(&l))continue;size_t n=plz_menu_move_config(s,count,i,moves[m][0],moves[m][1],moves[m][2],spec);assert(n<count);if(!seen[n]){seen[n]=true;queue[write++]=n;}}
 }
 return write;
}
typedef struct {uint64_t hash;bool page_label,position,library;int largest;unsigned images;} Record;
static void hash(Record*r,unsigned n){r->hash^=n;r->hash*=UINT64_C(1099511628211);}
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){inside(r);Record*c=ctx;hash(c,r.x);hash(c,r.y);hash(c,r.w);hash(c,r.h);hash(c,(unsigned)radius);hash(c,color);}
static void text(void*ctx,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*label){Record*c=ctx;assert(size>0&&size<=r.h&&label);rect(ctx,r,(int)align,color);hash(c,(unsigned)size);if(size>c->largest)c->largest=size;
 if(strstr(label,"Page "))c->page_label=true;
 if(strstr(label,"Items "))c->position=true;
 if(strstr(label,"Library")||strstr(label,"LIBRARY"))c->library=true;
 for(;*label;label++)hash(c,(unsigned char)*label);
}
static void image(void*ctx,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){assert(rgba&&w&&h);rect(ctx,r,radius,0);((Record*)ctx)->images++;}
static Record render(PlzMenuLayout*l,const PlzVisualEntry*entries,size_t n,const PlzCustomColors*pal){Record r={.hash=UINT64_C(1469598103934665603)};PlzPaint p={rect,text,&r,image};plz_menu_paint_status(l,pal,entries,n,&p,"21:05","Fri Jan 1","78%");return r;}
int main(void){
 static const unsigned counts[]={1,4,5,10,50,100,500,4352};PlzLayoutSpec spec;plz_layout_defaults(&spec);
 size_t visited=0;
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  bool library=false;for(unsigned i=0;i<plz_dock_count((PlzStyle)s);i++){PlzRect r;PlzDockAction a;assert(plz_dock_item((PlzStyle)s,i,&r,&a));inside(r);if(a==PLZ_DOCK_LIBRARY)library=true;}assert(library);
  for(unsigned n=0;n<sizeof counts/sizeof counts[0];n++){size_t k=reach((PlzStyle)s,counts[n],&spec);if(k!=counts[n])fprintf(stderr,"style %u count %u reachable %zu\n",s,counts[n],k);assert(k==counts[n]);visited+=k;}
 }
 for(unsigned c=1;c<=4;c++)for(unsigned r=1;r<=4;r++){spec.ds_cols=c;spec.ds_rows=r;assert(plz_layout_valid(&spec));for(unsigned n=0;n<7;n++){size_t k=reach(PLZ_DS,counts[n],&spec);if(k!=counts[n])fprintf(stderr,"DS %ux%u count %u reachable %zu\n",c,r,counts[n],k);assert(k==counts[n]);visited+=k;}}
 plz_layout_original_grid(&spec);assert(reach(PLZ_SWITCH_2,500,&spec)==500);plz_layout_defaults(&spec);spec.enabled=true;spec.gap=0;assert(reach(PLZ_SWITCH_2,500,&spec)==500);
 PlzVisualEntry entries[100];static const uint8_t art[8*4*4]={0};for(unsigned i=0;i<100;i++)entries[i]=(PlzVisualEntry){i%3?"An exceptionally long application name for ellipsis": "Virtual Folder",i%3?"Homebrew":"Folder",0x8e8555,"F",i%5==0,i%2?art:NULL,i%2?8u:0u,i%2?4u:0u,i%3?0u:1u};
 PlzCustomColors palette={0};assert(plz_custom_color_set(&palette,PLZ_BG,"#181020"));assert(plz_custom_color_set(&palette,PLZ_SURFACE,"#302039"));assert(plz_custom_color_set(&palette,PLZ_TEXT,"#FFFFFF"));assert(plz_custom_color_set(&palette,PLZ_ACCENT,"#EAC042"));
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)s,100,53,&l));l.category="Library";
  Record normal=render(&l,entries,100,NULL);assert(normal.images&&normal.library&&(l.scrolling?normal.position:normal.page_label));
  plz_menu_apply_accessibility(&l,140,125,120,150,true,true);Record large=render(&l,entries,100,&palette);assert(large.hash!=normal.hash&&large.largest>=normal.largest);
  plz_menu_apply_motion(&l,52,0,160,false);Record active=render(&l,entries,100,&palette);assert(active.hash!=large.hash);
  plz_menu_apply_motion(&l,52,0,160,true);Record reduced=render(&l,entries,100,&palette);assert(reduced.hash==large.hash);
  if(l.scrolling){size_t prev=l.style==PLZ_3DS?49:52;plz_menu_apply_motion(&l,prev,0,160,false);assert(l.motion_shift&&l.motion_window);Record shifted=render(&l,entries,100,&palette);assert(shifted.hash!=large.hash);plz_menu_apply_motion(&l,prev,80,160,false);assert(render(&l,entries,100,&palette).hash!=shifted.hash);plz_menu_apply_motion(&l,prev,160,160,false);assert(render(&l,entries,100,&palette).hash==large.hash);}
  plz_menu_background_phase(&l,1000,true);Record bg=render(&l,entries,100,&palette);if(s==PLZ_WII||s==PLZ_WII_U)assert(bg.hash!=large.hash);
 }
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned ms=0;ms<=160;ms+=20){PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,100,60,&l));plz_menu_apply_motion(&l,40,ms,160,false);for(unsigned i=0;i<l.visible;i++){PlzRect r=plz_menu_visual_tile_rect(&l,i);if(r.w<40||r.h<40)continue;size_t hit=SIZE_MAX;assert(plz_menu_touch(&l,r.x+r.w/2,r.y+r.h/2,1280,720,&hit)&&hit==l.start+i);}}
 assert(plz_motion_progress(0,160,false)==0&&plz_motion_progress(80,160,false)==500&&plz_motion_progress(160,160,false)==1000&&plz_motion_progress(UINT64_MAX,160,false)==1000&&plz_motion_progress(0,0,false)==1000&&plz_motion_progress(0,160,true)==1000);
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,100,60,&l));unsigned local=(unsigned)(l.selected-l.start);PlzRect base=plz_menu_visual_tile_rect(&l,local);plz_menu_apply_scene_motion(&l,0,180,false);PlzRect start=plz_menu_visual_tile_rect(&l,local);assert(start.w<base.w&&start.h<base.h);
  for(unsigned ms=0;ms<=180;ms+=15){plz_menu_apply_scene_motion(&l,ms,180,false);plz_menu_apply_feedback_motion(&l,l.selected,ms,180,false);for(unsigned j=0;j<l.visible;j++){PlzRect r=plz_menu_visual_tile_rect(&l,j),cell=l.tiles[j];assert(r.x>=cell.x&&r.y>=cell.y&&r.x+r.w<=cell.x+cell.w&&r.y+r.h<=cell.y+cell.h);size_t hit=SIZE_MAX;assert(plz_menu_touch(&l,r.x+r.w/2,r.y+r.h/2,1280,720,&hit)&&hit==l.start+j);}}
  plz_menu_apply_scene_motion(&l,0,180,true);plz_menu_apply_feedback_motion(&l,l.selected,60,180,true);PlzRect still=plz_menu_visual_tile_rect(&l,local);assert(!memcmp(&still,&base,sizeof base));}
 const size_t dock_counts[]={0,1,4,5,10,50,100,500};
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned k=0;k<sizeof dock_counts/sizeof dock_counts[0];k++){size_t count=dock_counts[k];for(size_t start=0;start<(count?count:1);start++){size_t sel=start;bool entered=false;for(unsigned tries=0;tries<8;tries++){PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,count,sel,&l));if(plz_menu_enter_dock(&l,0,1)){entered=true;break;}sel=plz_menu_move((PlzStyle)st,count,sel,0,1,0);}assert(entered);}
  unsigned n=plz_dock_count((PlzStyle)st),focus=0;bool back=false;for(unsigned j=0;j<n;j++){assert(focus==j);focus=plz_menu_dock_step((PlzStyle)st,focus,st==PLZ_3DS?0:1,st==PLZ_3DS?1:0,&back);assert(!back);}assert(focus==0);plz_menu_dock_step((PlzStyle)st,focus,st==PLZ_3DS?1:0,st==PLZ_3DS?0:-1,&back);assert(back);}
 printf("PASS %zu reachable index states across six styles, all 16 DS densities, 1..4352 entries, page controls, scaled hit targets, custom/large text and motion/reduced motion\n",visited+1000);
}
