/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SHOWCASE_HOME_H
#define PLZ_SHOWCASE_HOME_H
#include "../menu_view.h"
#include <string.h>
#include "home.inc"
/* Called only for built-in applications. Never replace user-supplied art. */
static inline void plz_showcase_tile(PlzVisualEntry*e){
 static const uint32_t colors[][3]={
  {0x09132a,0x1898de,0xffffff},{0x12cfed,0x0076bd,0xffffff},{0x312239,0x0d1222,0xffbc76}
 };
 static uint8_t tiles[3][128*128*4];
 if(e->icon_rgba||!e->symbol)return;
 int i=!strcmp(e->symbol,"STEAM_META")?0:!strcmp(e->symbol,"STORE")?1:!strcmp(e->symbol,"HISTORY")?2:-1;
 if(i<0)return;
 if(!tiles[i][3])for(int y=0;y<128;y++)for(int x=0;x<128;x++){
  int u=x-16,v=y-16,j=v*96+u;
  unsigned a=u>=0&&u<96&&v>=0&&v<96?(home_masks[i][j/2]>>((j&1)?0:4))&15:0;
  uint8_t*d=tiles[i]+4*(128*y+x);
  for(unsigned k=0;k<3;k++){
   unsigned b=(2-k)*8;
   unsigned top=(colors[i][0]>>b)&255,bot=(colors[i][1]>>b)&255,fg=(colors[i][2]>>b)&255;
   unsigned c=(top*(127-y)+bot*y)/127;
   d[k]=(c*(15-a)+fg*a)/15;
  }
  d[3]=255;
 }
 e->icon_rgba=tiles[i];e->icon_w=e->icon_h=128;
}
#endif
