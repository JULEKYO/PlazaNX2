/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SHOWCASE_PAINT_H
#define PLZ_SHOWCASE_PAINT_H
#include "../menu_view.h"
static inline void fill(const PlzPaint*p,int x,int y,int w,int h,int radius,unsigned color){
 p->rect(p->ctx,(PlzRect){x,y,w,h},radius,color);
}
static inline void type(const PlzPaint*p,int x,int y,int w,int h,int px,unsigned c,const char*s){
 p->text(p->ctx,(PlzRect){x,y,w,h},px,c,PLZ_TEXT_LEFT,s);
}
static inline void center(const PlzPaint*p,PlzRect r,int px,unsigned c,const char*s){
 p->text(p->ctx,r,px,c,PLZ_TEXT_CENTER,s);
}
static inline unsigned shade(unsigned a,unsigned b,unsigned t){
 unsigned u=256-t;
 return (((a&0xff00ffu)*u+(b&0xff00ffu)*t)>>8&0xff00ffu)|
        (((a&0xff00u)*u+(b&0xff00u)*t)>>8&0xff00u);
}
static inline void wash(const PlzPaint*p,int x,int y,int w,int h,unsigned a,unsigned b){
 for(int i=0;i<h;i+=4)fill(p,x,y+i,w,h-i<4?h-i:4,0,shade(a,b,256u*i/h));
}
static inline void cue(const PlzPaint*p,int x,int y,int w,const char*key,const char*action,unsigned bg,unsigned ink,unsigned fg){
 fill(p,x,y,30,30,15,bg);
 center(p,(PlzRect){x,y,30,30},18,ink,key);
 type(p,x+39,y-2,w-39,34,19,fg,action);
}
#ifdef GLYPH_SIZE
/* Tabler masks are compiled into the binary. Image callbacks consume pixels
   synchronously. Separate slots keep each icon's pixels stable within a frame. */
static inline void symbol(const PlzPaint*p,unsigned id,int x,int y,int edge,unsigned color){
 static uint8_t rgba[sizeof glyphs/sizeof *glyphs][GLYPH_SIZE*GLYPH_SIZE*4];
 static unsigned packed[sizeof glyphs/sizeof *glyphs];
 if(!p->image||id>=sizeof glyphs/sizeof *glyphs)return;
 if(packed[id]!=(color|0xff000000u)){
  for(size_t j=0;j<GLYPH_SIZE*GLYPH_SIZE;j++){
   uint8_t *q=rgba[id]+j*4;
   q[0]=color>>16;q[1]=color>>8;q[2]=color;
   q[3]=17*((glyphs[id][j/2]>>((j&1)?0:4))&15);
  }
  packed[id]=color|0xff000000u;
 }
 p->image(p->ctx,(PlzRect){x,y,edge,edge},0,rgba[id],GLYPH_SIZE,GLYPH_SIZE);
}
#endif
#endif
