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
  /* A touch click is already a completed press/release gesture. Mouse and
   * Joy-Con pointers keep the existing same-source double-click policy. */
  if(e->source==PLZ_POINTER_TOUCH){a.activate=true;plz_pointer_reset(c);return a;}
  if(c->pending&&c->source==e->source&&c->last==hit&&now>=c->time_ms&&now-c->time_ms<=450){a.activate=true;plz_pointer_reset(c);}
  else *c=(PlzPointerClick){true,hit,now,e->source};
 }
 return a;
}

/* Static high-contrast contact/press feedback: no hitbox changes and no
 * animation, so reduced-motion users receive the same immediate cue. */
void plz_pointer_feedback_paint(const PlzPaint*p,const PlzMenuLayout*l,size_t slot,int x,int y,bool down,uint32_t accent){
 if(!p||!p->rect)return;
 if(l&&slot>=l->start&&slot-l->start<l->visible){PlzRect r=plz_menu_visual_tile_rect(l,(unsigned)(slot-l->start));
  if(r.w>=40&&r.h>=40){int w=down?5:3;
   p->rect(p->ctx,(PlzRect){r.x,r.y,r.w,w},1,accent);p->rect(p->ctx,(PlzRect){r.x,r.y+r.h-w,r.w,w},1,accent);
   p->rect(p->ctx,(PlzRect){r.x,r.y,w,r.h},1,accent);p->rect(p->ctx,(PlzRect){r.x+r.w-w,r.y,w,r.h},1,accent);}}
 if(x<18||y<18||x>=PLZ_VIEW_W-18||y>=PLZ_VIEW_H-18)return;
 int side=down?14:11;
 for(int i=0;i<4;i++){int xx=x+(i&1?side:-side),yy=y+(i&2?side:-side),sx=(i&1)?-1:1,sy=(i&2)?-1:1;
  p->rect(p->ctx,(PlzRect){sx>0?xx:xx-8,yy-2,9,5},2,0xffffff);p->rect(p->ctx,(PlzRect){xx-2,sy>0?yy:yy-8,5,9},2,0xffffff);
  p->rect(p->ctx,(PlzRect){sx>0?xx:xx-7,yy-1,8,3},1,accent);p->rect(p->ctx,(PlzRect){xx-1,sy>0?yy:yy-7,3,8},1,accent);
 }
}
