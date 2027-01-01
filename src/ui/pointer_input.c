/* SPDX-License-Identifier: ISC */
#include "pointer_input.h"
#include <string.h>
bool plz_pointer_map(int x,int y,int w,int h,int*lx,int*ly){
 if(!lx||!ly||w<=0||h<=0)return false;
 int64_t vw=w,vh=h;
 if(vw*PLZ_VIEW_H>vh*PLZ_VIEW_W)vw=vh*PLZ_VIEW_W/PLZ_VIEW_H;else vh=vw*PLZ_VIEW_H/PLZ_VIEW_W;
 int64_t ox=(w-vw)/2,oy=(h-vh)/2;
 if(vw<=0||vh<=0||x<ox||x>=ox+vw||y<oy||y>=oy+vh)return false;
 *lx=(int)(((int64_t)x-ox)*PLZ_VIEW_W/vw);*ly=(int)(((int64_t)y-oy)*PLZ_VIEW_H/vh);return true;
}
void plz_pointer_reset(PlzPointerClick*c){if(c)memset(c,0,sizeof*c);}
PlzPointerAction plz_pointer_action(PlzPointerClick*c,const PlzMenuLayout*l,const PlzPointerEvent*e,int width,int height,int band,uint64_t now){
 PlzPointerAction a={0};if(!c||!l||!e||band<0||band>=height/2)return a;
 if(!e->active&&!e->left&&!e->right&&!e->wheel)return a;
 if(e->wheel){a.page=e->wheel>0?-1:1;plz_pointer_reset(c);return a;}
 size_t hit=0;
 if(!plz_menu_touch(l,e->x,e->y-band,width,height-2*band,&hit)){if(e->left||e->right)plz_pointer_reset(c);return a;}
 a.hit=e->moved||e->left||e->right;a.index=hit;
 if(e->right){a.context=true;plz_pointer_reset(c);return a;}
 if(e->left){
  if(c->pending&&c->source==e->source&&c->last==hit&&now>=c->time_ms&&now-c->time_ms<=450){a.activate=true;plz_pointer_reset(c);}
  else *c=(PlzPointerClick){true,hit,now,e->source};
 }
 return a;
}
