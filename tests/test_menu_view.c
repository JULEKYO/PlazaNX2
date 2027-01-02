#include "menu_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)color;(void)radius;assert(r.w>0&&r.h>0&&r.x>=0&&r.y>=0&&r.x+r.w<=1280&&r.y+r.h<=720);(*(unsigned*)ctx)++;}
static unsigned no_art_text;
static void text(void*ctx,PlzRect r,int font,uint32_t c,PlzTextAlign a,const char*t){(void)c;(void)a;assert(font>0&&t);if(!strcmp(t,"NO ART"))no_art_text++;assert(strcmp(t,"Wii")&&strcmp(t,"Nintendo DS")&&strcmp(t,"Nintendo 3DS")&&strcmp(t,"Wii U")&&strcmp(t,"Nintendo Switch")&&strcmp(t,"Nintendo Switch 2"));rect(ctx,r,0,c);}
static bool apart(PlzRect a,PlzRect b){return !b.w||!b.h||a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h;}
static void options_geometry(void){
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned style=0;style<3;style++){
  PlzLayoutSpec spec;plz_layout_defaults(&spec);if(style==1){spec.enabled=true;spec.info=(PlzRect){65,72,300,55};}else if(style==2)plz_layout_original_grid(&spec);
  PlzMenuLayout l;assert(plz_menu_layout_config((PlzStyle)st,35,3,&spec,&l));assert(!plz_menu_options_bounds(&l).w);l.pointer_options_visible=true;plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  PlzRect r=plz_menu_options_bounds(&l);assert(r.w>=72&&r.h>=40&&r.x>=0&&r.y>=0&&r.x+r.w<=1280&&r.y+r.h<=720);
  assert(plz_menu_options_touch(&l,r.x+r.w/2,r.y+r.h/2)&&!plz_menu_options_touch(&l,r.x+r.w,r.y+r.h/2));
  assert(apart(r,l.grid)&&apart(r,l.page_prev)&&apart(r,l.page_next)&&apart(r,l.page_label)&&apart(r,l.page_track)&&apart(r,l.page_hint));
  if(l.custom)assert(apart(r,l.actions)&&apart(r,l.status));
  else for(unsigned k=0;k<plz_dock_count((PlzStyle)st);k++){PlzRect d;PlzDockAction a;assert(plz_dock_item((PlzStyle)st,k,&d,&a));assert(apart(r,d));}
  PlzMenuProgress progress={.scan=PLZ_PROGRESS_SCAN_QUICK};l.progress=&progress;assert(apart(r,plz_menu_progress_bounds(&l)));
 }
}
int main(void){
 options_geometry();
 const unsigned caps[]={12,4,18,15,5,6};
 PlzCustomColors color={0};
 assert(plz_custom_color_set(&color,PLZ_BG,"#123456"));
 assert(plz_custom_color_set(&color,PLZ_ACCENT,"#Ff0000"));
 assert(!plz_custom_color_set(&color,PLZ_ACCENT,"#wrong!"));
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  assert(plz_theme_color(s,&color,PLZ_BG)==0x123456&&plz_theme_color(s,&color,PLZ_ACCENT)==0xff0000);
  for(unsigned n=0;n<45;n++)for(unsigned sel=0;sel<45;sel++){
   PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)s,n,sel,&l));assert(l.capacity==caps[s]);
   for(unsigned k=0;k<l.capacity;k++){PlzRect r=l.tiles[k];assert(r.x>=0&&r.y>=0&&r.x+r.w<=1280&&r.y+r.h<=720);
    for(unsigned j=0;j<k;j++){PlzRect o=l.tiles[j];assert(r.x>=o.x+o.w||o.x>=r.x+r.w||r.y>=o.y+o.h||o.y>=r.y+r.h);}
    size_t index=999;assert(plz_menu_touch(&l,r.x+r.w/2,r.y+r.h/2,1280,720,&index)==(k<l.visible));if(k<l.visible)assert(index==l.start+k);
    if(k<l.visible){int x=r.x+r.w/2,y=r.y+r.h/2;
     assert(plz_menu_touch(&l,x*2,y*2,2560,1440,&index)&&index==l.start+k);
     assert(plz_menu_touch(&l,x*3/2,y*3/2,1920,1080,&index)&&index==l.start+k);
     assert(plz_menu_touch(&l,x*3/2,y*3/2+60,1920,1200,&index)&&index==l.start+k);
     assert(!plz_menu_touch(&l,x*3/2,0,1920,1200,&index));
    }
   }
   if(n){assert(plz_menu_move((PlzStyle)s,n,sel,1,1,1)<n);assert(plz_menu_move((PlzStyle)s,n,sel,-1,-1,-1)<n);}
  }
  PlzVisualEntry e[24];for(unsigned i=0;i<24;i++)e[i]=(PlzVisualEntry){"Test app","Homebrew",0x2288bb,"T",i==1,NULL,0,0,i%3};
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)s,24,1,&l));unsigned cmds=0;
  PlzPaint p={rect,text,&cmds,NULL};plz_menu_paint(&l,&color,e,24,&p);assert(cmds>20);
 }
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  PlzVisualEntry apps[]={{"Plaza Music","Plaza App",0x4666a7,"MUSIC",false,NULL,0,0,0},{"Time Capsule","Plaza App",0x8e6e45,"HISTORY",false,NULL,0,0,0}};
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)s,2,0,&l));unsigned cmds=0;
  PlzPaint p={rect,text,&cmds,NULL};no_art_text=0;plz_menu_paint(&l,&color,apps,2,&p);assert(cmds>20&&!no_art_text);
 }
 plz_custom_color_clear(&color,PLZ_BG);assert(plz_theme_color(PLZ_WII,&color,PLZ_BG)!=0x123456);
 assert(plz_menu_move(PLZ_DS,24,5,1,0,0)==6);assert(plz_menu_move(PLZ_DS,24,5,0,1,0)==7);
 assert(plz_menu_move(PLZ_SWITCH,24,5,0,1,0)==5);
 puts("PASS six distinct layouts, page and hit testing, scaled controller navigation, valid custom RGB slots and actual draw commands");
}
