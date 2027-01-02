/* SPDX-License-Identifier: ISC
   Console-specific shelves share the existing catalog, selection and actions. */
#ifndef PLZ_CONSOLE_ROOMS_H
#define PLZ_CONSOLE_ROOMS_H
#include "paint.h"
typedef struct {unsigned bg,panel,ink,key,contrast;int left,width,radius;} Room;
static const Room rooms[PLZ_ROM_SYSTEM_COUNT]={
 [PLZ_ROM_NES]       ={0x1c1c20,0x303036,0xf5f2e7,0xd22939,0xffffff,460,775,0},
 [PLZ_ROM_SNES]      ={0xc1bed2,0xe6e5f0,0x292843,0x6050a0,0xffffff, 45,705,12},
 [PLZ_ROM_N64]       ={0x102850,0x1c3761,0xf6faff,0xffd231,0x121f32,518,705, 6},
 [PLZ_ROM_GB]        ={0x98b457,0xabc566,0x172b1c,0x1b3828,0xc0df78, 64,692, 0},
 [PLZ_ROM_GBC]       ={0x3e1f68,0x543780,0xfffaff,0x92e56b,0x252044,460,762,18},
 [PLZ_ROM_GBA]       ={0x17144a,0x29275d,0xf9faff,0x70defb,0x111339, 50,747,22},
 [PLZ_ROM_NDS]       ={0xf5f5f5,0xe5e8ec,0x202530,0x146eac,0xffffff,524,716, 5},
 [PLZ_ROM_3DS]       ={0xf4f8fa,0xffffff,0x323d49,0x01937a,0xffffff, 42,730,18},
 [PLZ_ROM_GENESIS]   ={0x100e23,0x30294c,0xffffff,0xf1225c,0xffffff,468,750, 3},
 [PLZ_ROM_SMS]       ={0xededeb,0xffffff,0x17171a,0x9e1528,0xffffff, 40,695, 0},
 [PLZ_ROM_GG]        ={0x202733,0x303c4c,0xffffff,0x3eceed,0x132029,434,796, 9},
 [PLZ_ROM_ATARI2600] ={0x120f1f,0x292638,0xfff3e8,0xffad48,0x2d1f20,570,655, 1},
 [PLZ_ROM_PS1]       ={0x090b44,0x23266a,0xffffff,0x66ecf9,0x0b1842, 55,696,15},
 [PLZ_ROM_PS2]       ={0x030916,0x111f38,0xe2edff,0xa0e7ff,0x04112a,526,695, 3},
 [PLZ_ROM_PSP]       ={0x123989,0x1b53a5,0xffffff,0xeaecff,0x152950,341,875,12},
 [PLZ_ROM_GAMECUBE]  ={0x0e0a20,0x2a2049,0xeae3ff,0xbd9afa,0x1c1236,560,658, 8},
 [PLZ_ROM_WII]       ={0xe0f3fb,0xffffff,0x184563,0x0088b2,0xffffff, 44,730,22}
};
static bool in_room(const PlzRomView*v){return !v->folders&&v->category>0&&v->category<PLZ_ROM_SYSTEM_COUNT;}
static PlzRect shelf(const PlzRomView*v,size_t i){
 Room d=rooms[v->category];
 int width=(d.width-24)/3;
 if(v->grid)return (PlzRect){d.left+(int)(i%3)*(width+12),116+(int)(i/3)*204,width,190};
 int shift=v->category==PLZ_ROM_PSP&&v->selected%RV_ROWS==i?24:0;
 return (PlzRect){d.left+shift,109+(int)i*58,d.width-shift,52};
}
static PlzRect room_action(unsigned n){return (PlzRect){33+(int)n*411,539,390,51};}
static void rainbow(const PlzPaint*p,int x,int y,int width,int h){
 const unsigned c[]={0xe43353,0xff9538,0xffdc57,0x30bc74,0x3596ff,0x815acb};
 for(int i=0;i<6;i++)fill(p,x,y+i*h,width,h,0,c[i]);
}
static void scenery(const PlzPaint*p,int k,Room d,int x,int w){
 int mid=x+w/2;
 switch(k){
 case PLZ_ROM_NES:
  fill(p,0,0,421,522,0,0xe4e1d7);fill(p,0,84,421,76,0,0x26262a);
  for(int j=0;j<7;j++)fill(p,277,7+j*10,109,5,0,0x353439);
  fill(p,0,160,421,10,0,0xd22939);break;
 case PLZ_ROM_SNES:{
  const unsigned buttons[]={0x266dd1,0x159647,0xe4404d,0xffbb27};
  for(int j=0;j<4;j++)fill(p,1092+(j%2)*39,18+(j/2)*34,34,32,16,buttons[j]);
  fill(p,0,91,1280,4,0,d.key);break;}
 case PLZ_ROM_N64:
  for(int j=0;j<5;j++)fill(p,mid-161+j*15,148-j*11,265,151,7,(unsigned[]){0x1b5b39,0x008853,0xc02735,0xf5b817,0x1747bb}[j]);
  break;
 case PLZ_ROM_GB:
  for(int j=0;j<5;j++)fill(p,19+j*8,0,4,523,0,0x617c3b);
  fill(p,792,97,440,419,0,d.ink);fill(p,798,103,428,407,0,d.bg);
  for(int j=0;j<5;j++)fill(p,1054+j*31,23,20,45,0,d.ink);
  break;
 case PLZ_ROM_GBC:rainbow(p,0,0,1280,2);fill(p,mid-153,102,306,211,85,0x24103f);break;
 case PLZ_ROM_GBA:
  wash(p,0,0,1280,450,0x3844ac,d.bg);
  fill(p,x,109,w,215,100,0x121038);fill(p,x+68,119,w-136,195,40,0x4f5caa);break;
 case PLZ_ROM_NDS:
  fill(p,36,98,440,210,10,0xc5cbd0);fill(p,44,106,424,194,5,0xffffff);
  for(int i=0;i<11;i++)fill(p,53+i*39,314,26,6,3,0x888d91);
  fill(p,36,326,440,180,10,0xd4dae0);fill(p,44,334,424,164,4,0xffffff);break;
 case PLZ_ROM_3DS:
  for(int j=0;j<9;j++)for(int i=0;i<12;i++)fill(p,x+10+i*34,103+j*24,4,4,2,0xccdce3);
  fill(p,mid-105,111,210,206,34,0xdde8ee);fill(p,mid-101,112,202,198,33,0xffffff);break;
 case PLZ_ROM_GENESIS:case PLZ_ROM_SMS:
  for(int i=0;i<1280;i+=32)fill(p,i,0,1,527,0,shade(d.bg,d.ink,31));
  for(int i=0;i<527;i+=32)fill(p,0,i,1280,1,0,shade(d.bg,d.ink,31));
  fill(p,0,0,1280,89,0,d.panel);fill(p,0,86,1280,5,0,d.key);break;
 case PLZ_ROM_GG:rainbow(p,mid-147,271,294,6);break;
 case PLZ_ROM_ATARI2600:
  fill(p,0,0,1280,80,0,0x2455bc);rainbow(p,0,80,1280,3);
  for(int j=0;j<8;j++)fill(p,40,130+j*21,w-20,14,0,shade(0xd13b35,d.bg,32*j));
  break;
 case PLZ_ROM_PS1:
  wash(p,0,0,1280,527,0x393e9f,d.bg);
  for(int j=0;j<4;j++)fill(p,x+52+j*85,135+j*36,105,105,53,shade(d.bg,0x7982ff,92+36*j));
  break;
 case PLZ_ROM_PS2:
  for(int j=0;j<16;j++){
   int h=34+(j*87)%149,y=302-h;
   fill(p,x+9+j*26,y,25,h,0,shade(d.bg,0x3554a4,56+j*9));
   fill(p,x+9+j*26,y,25,3,0,0x4a73ca);
  }
  for(int j=0;j<25;j++)fill(p,x+(j*91)%w,101+(j*39)%201,3,3,1,d.key);
  break;
 case PLZ_ROM_PSP:
  wash(p,0,0,1280,526,0x1568c9,0x09215f);
  for(int j=0;j<9;j++)for(int i=0;i<128;i++){
   int h=168+j*10+(i-44)*(i-44)/50;
   fill(p,i*10,h,10,3,1,shade(0x154997,0x85e2ff,j*14));
  }break;
 case PLZ_ROM_GAMECUBE:
  for(int j=0;j<5;j++){
   int a=216-32*j;
   fill(p,mid-a/2,209-a/2,a,a,9,shade(0x371973,0xe3c9ff,j*47));
   fill(p,mid-a/2+6,215-a/2,a-12,a-12,6,d.bg);
  }break;
 case PLZ_ROM_WII:
  for(int i=0;i<75;i++)fill(p,0,7*i,1280,1,0,0xcde6ef);
  fill(p,mid-145,110,290,201,38,0xffffff);break;
 }
}
static void system_library(const PlzRomView*v,const PlzPaint*p){
 int k=v->category;Room d=rooms[k];
 int x=d.left<200?d.left+d.width+36:37,w=d.left<200?1244-x:d.left-74;
 unsigned ink=k==PLZ_ROM_NES?0x252527:d.ink;
 size_t count=v->count,page=page_size(v),first=v->selected/page*page;
 const PlzRomEntry*e=plz_rom_view_selected(v);
 const PlzRomPreference*pref=e?plz_rom_preference(v->prefs,e->id):NULL;
 char text[164];
 fill(p,0,0,1280,720,0,d.bg);
 scenery(p,k,d,x,w);
 type(p,49,17,660,61,38,ink,category_name(k));
 snprintf(text,sizeof text,"%zu titles    /    %zu of %zu",count,count?first/page+1:0,(count+page-1)/page);
 type(p,725,28,338,38,20,d.ink,text);
 if(v->query[0])type(p,x+21,103,w-42,30,18,ink,v->query);
 int id=console_art_id(k);
 if(id>=0&&p->image){
  const uint8_t*art=plz_console_icon_art((unsigned)id);
  if(art)p->image(p->ctx,(PlzRect){x+w/2-85,133,170,170},0,art,96,96);
 }else app_icon(p,x+w/2-44,164,k,false);
 title_lines(p,(PlzRect){x+20,344,w-40,89},e?e->title:"No matching games",3,24,ink,PLZ_TEXT_CENTER);
 if(e)snprintf(text,sizeof text,"%.1f MiB   /   %s",e->bytes/1048576.0,status_name(e->status));
 else snprintf(text,sizeof text,"%s",v->scan==PLZ_ROMSCAN_ACTIVE?"Scanning the SD card":"Check the ROM folder");
 center(p,(PlzRect){x+10,433,w-20,33},18,ink,text);
 center(p,(PlzRect){x+10,467,w-20,29},17,ink,pref&&*pref->backend_id?pref->backend_id:"Local library");
 for(size_t j=0;j<page&&j+first<count;j++){
  PlzRect q=shelf(v,j);const Row*r=&v->rows[first+j];bool active=j+first==v->selected;
  unsigned face=active?d.key:d.panel,fg=active?d.contrast:d.ink;
  int corner=k==PLZ_ROM_WII?25:d.radius;
  p->rect(p->ctx,q,corner,face);
  snprintf(text,sizeof text,"%02zu",first+j+1);
  if(v->grid){
   if(k==PLZ_ROM_WII||k==PLZ_ROM_3DS)fill(p,q.x+19,q.y+17,q.w-38,83,17,shade(face,fg,17));
   else if(k==PLZ_ROM_NES||k==PLZ_ROM_GB||k==PLZ_ROM_GBC){
    for(int z=0;z<4;z++)fill(p,q.x+9,q.y+11+z*6,q.w-18,3,0,shade(face,fg,60));
   }else if(k==PLZ_ROM_PS1||k==PLZ_ROM_PS2||k==PLZ_ROM_GAMECUBE){
    fill(p,q.x+q.w/2-41,q.y+9,82,82,41,shade(face,fg,48));
   }
   center(p,(PlzRect){q.x+5,q.y+32,q.w-10,63},42,fg,text);
   title_lines(p,(PlzRect){q.x+12,q.y+102,q.w-24,78},r->e->title,3,18,fg,PLZ_TEXT_CENTER);
  }else{
   center(p,(PlzRect){q.x+7,q.y,62,q.h},18,fg,text);
   type(p,q.x+80,q.y,q.w-139,q.h,active?25:21,fg,r->e->title);
   if(active)fill(p,q.x+67,q.y+11,3,q.h-22,1,fg);
  }
  if(r->favourite)center(p,(PlzRect){q.x+q.w-38,q.y+5,30,34},19,fg,"★");
 }
 if(!count)center(p,(PlzRect){d.left,221,d.width,74},27,d.ink,v->query[0]?"Clear the search to see all titles":"No titles found on this SD card");
 if(e){
  button(p,room_action(0),d.panel,d.ink,pref&&pref->favourite?"Y   Remove favorite":"Y   Favorite");
  button(p,room_action(1),d.panel,d.ink,pref&&pref->pinned?"ZR   Unpin":"ZR   Pin to Home");
  button(p,room_action(2),d.panel,d.ink,has_backend(e)?"-   Emulator settings":"No direct emulator");
 }
 const PlzRect controls[]={back,search,refresh,prev,next,layout_button,sort_button};
 const char*names[]={"B  Back","X  Search","Refresh","L  Prev","R  Next",v->grid?"ZL  List":"ZL  Grid",v->alphabetical?"A-Z":"Favorites first"};
 for(unsigned i=0;i<7;i++)button(p,controls[i],d.panel,d.ink,names[i]);
 center(p,(PlzRect){32,674,1216,36},18,d.ink,*v->notice?v->notice:"D-pad   Select       A   Open details       R Stick   Sort       Launch requires verification");
}
#endif
