/* SPDX-License-Identifier: ISC
 * Original clipped software raster callbacks, independently written. */
#include "raster.h"
#include <string.h>
#include <stdatomic.h>
#include "plaza_font.inc"
#define GLYPH_MAX 64
#define LABEL_CAP 1024
#define GLYPH_CACHE_SLOTS 64u
/* Bounded process-local cache (~256 KiB), exact original glyph alpha.
 * Native UI has one render thread. A concurrent host renderer never waits:
 * if the cache lock is busy, it decodes locally instead. No heap per glyph. */
typedef struct {const PlzGlyph*key;uint8_t alpha[GLYPH_MAX*GLYPH_MAX];} GlyphCacheSlot;
static GlyphCacheSlot glyph_cache[GLYPH_CACHE_SLOTS];
static atomic_flag glyph_cache_lock=ATOMIC_FLAG_INIT;
static int min_i(int a,int b){return a<b?a:b;}
static int max_i(int a,int b){return a>b?a:b;}
bool plz_raster_init(PlzRaster*r,void*p,size_t stride,int w,int h){
 if(!r)return false;
 memset(r,0,sizeof *r);
 if(!p||w<=0||h<=0||w>4096||h>4096||stride<(size_t)w*4||stride>SIZE_MAX/(size_t)h)return false;
 r->pixels=p;r->stride=stride;r->width=w;r->height=h;
 int vw=w,vh=h;
 if((int64_t)w*PLZ_VIEW_H>(int64_t)h*PLZ_VIEW_W)vw=h*PLZ_VIEW_W/PLZ_VIEW_H;
 else vh=w*PLZ_VIEW_H/PLZ_VIEW_W;
 if(!vw||!vh){memset(r,0,sizeof *r);return false;}
 r->view_w=vw;r->view_h=vh;r->offset_x=(w-vw)/2;r->offset_y=(h-vh)/2;return true;
}
static void fill(PlzRaster*r,int x,int y,int w,uint32_t c){
 if(y<0||y>=r->height)return;
 int a=max_i(0,x),b=min_i(r->width,x+w);if(a>=b)return;
 uint8_t*p=r->pixels+(size_t)y*r->stride+(size_t)a*4;
 const uint8_t pixel[4]={(uint8_t)(c>>16),(uint8_t)(c>>8),(uint8_t)c,255};
 for(int i=a;i<b;i++,p+=4)memcpy(p,pixel,4);
}
void plz_raster_clear(PlzRaster*r,uint32_t c){
 if(r&&r->pixels)for(int y=0;y<r->height;y++)fill(r,0,y,r->width,c);
}
/* Bound the painter's logical input before arithmetic; callers cannot cause
 * out-of-range screen writes even with negative or huge geometry. */
static bool map_rect(const PlzRaster*r,PlzRect in,PlzRect*out){
 if(in.w<=0||in.h<=0||in.x< -8192||in.y< -8192||in.x>8192||in.y>8192||in.w>8192||in.h>8192)return false;
 int x0=r->offset_x+in.x*r->view_w/PLZ_VIEW_W,y0=r->offset_y+in.y*r->view_h/PLZ_VIEW_H;
 int x1=r->offset_x+(in.x+in.w)*r->view_w/PLZ_VIEW_W,y1=r->offset_y+(in.y+in.h)*r->view_h/PLZ_VIEW_H;
 *out=(PlzRect){x0,y0,x1-x0,y1-y0};return out->w>0&&out->h>0;
}
static PlzRect clip_view(const PlzRaster*r,PlzRect p){
 int x0=max_i(p.x,r->offset_x),x1=min_i(p.x+p.w,r->offset_x+r->view_w);
 int y0=max_i(p.y,r->offset_y),y1=min_i(p.y+p.h,r->offset_y+r->view_h);
 return (PlzRect){x0,y0,max_i(0,x1-x0),max_i(0,y1-y0)};
}
static void draw_rect(void*ctx,PlzRect logical,int radius,uint32_t color){
 PlzRaster*r=ctx;PlzRect p;if(!r||!r->pixels||!map_rect(r,logical,&p))return;
 int round=max_i(0,min_i(radius,8192))*r->view_h/PLZ_VIEW_H;
 round=min_i(round,min_i(p.w,p.h)/2);
 PlzRect q=clip_view(r,p);
 for(int y=q.y;y<q.y+q.h;y++){
  int inset=0,local=y-p.y;
  int dy=local<round?round-1-local:local>=p.h-round?local-(p.h-round):0;
  if(dy){
   /* Radius <=2048 and only corner rows use this bounded integer search. */
   int lo=0,hi=round;
   while(lo<hi){int m=(lo+hi+1)/2;if(m*m+dy*dy<=round*round)lo=m;else hi=m-1;}
   inset=round-lo;
  }
  int x0=max_i(q.x,p.x+inset),x1=min_i(q.x+q.w,p.x+p.w-inset);
  if(x1>x0)fill(r,x0,y,x1-x0,color);
 }
}
static const PlzGlyph* glyph(uint32_t cp){
 size_t lo=0,hi=sizeof plz_glyphs/sizeof plz_glyphs[0];
 while(lo<hi){size_t m=(lo+hi)/2;if(plz_glyphs[m].cp<cp)lo=m+1;else hi=m;}
 if(lo<sizeof plz_glyphs/sizeof plz_glyphs[0]&&plz_glyphs[lo].cp==cp)return &plz_glyphs[lo];
 return &plz_glyphs['?'-32]; /* ASCII is the contiguous first range. */
}
static size_t codepoint(const unsigned char*s,size_t n,uint32_t*cp){
 if(!n){*cp='?';return 0;}
 unsigned c=s[0];if(c<128){*cp=c;return 1;}
 unsigned k=c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:0;
 if(!k||k>n){*cp='?';return 1;}
 uint32_t v=c&((1u<<(7-k))-1u);
 for(unsigned i=1;i<k;i++){if((s[i]&0xc0)!=0x80){*cp='?';return 1;}v=(v<<6)|(s[i]&63);}
 if((k==3&&v<0x800)||(k==4&&v<0x10000)||(v>=0xd800&&v<=0xdfff)||v>0x10ffff){*cp='?';return 1;}
 *cp=v;return k;
}
static int advance(const PlzGlyph*g,int size){return max_i(1,(g->advance64*size+PLZ_FONT_SIZE*32)/(PLZ_FONT_SIZE*64));}
static bool unpack(const PlzGlyph*g,uint8_t*alpha){
 size_t total=(size_t)g->w*g->h,pos=0;
 if(g->w>GLYPH_MAX||g->h>GLYPH_MAX||(size_t)g->offset+g->length>sizeof plz_font_data)return false;
 for(size_t i=0;i<g->length;i++){
  unsigned b=plz_font_data[g->offset+i],n=(b&15)+1;
  if(n>total-pos)return false;
  memset(alpha+pos,(b>>4)*17,n);pos+=n;
 }
 return pos==total;
}
static bool cached_alpha(const PlzGlyph*g,uint8_t*alpha){
 size_t total=(size_t)g->w*g->h;
 if(g->w>GLYPH_MAX||g->h>GLYPH_MAX)return false;
 /* Mix high and low bits so ASCII/extended glyphs do not always collide. */
 unsigned slot=(unsigned)((g->cp*UINT32_C(2654435761))>>26)&(GLYPH_CACHE_SLOTS-1u);
 if(atomic_flag_test_and_set_explicit(&glyph_cache_lock,memory_order_acquire))return unpack(g,alpha);
 GlyphCacheSlot*c=&glyph_cache[slot];bool ok=true;
 if(c->key!=g){c->key=NULL;ok=unpack(g,c->alpha);if(ok)c->key=g;}
 if(ok)memcpy(alpha,c->alpha,total);
 atomic_flag_clear_explicit(&glyph_cache_lock,memory_order_release);return ok;
}
static void mix_pixel(uint8_t*p,uint32_t c,unsigned a){
 if(!a)return;
 const unsigned inv=255-a;
 p[0]=(uint8_t)(((c>>16&255)*a+p[0]*inv+127)/255);
 p[1]=(uint8_t)(((c>>8&255)*a+p[1]*inv+127)/255);
 p[2]=(uint8_t)(((c&255)*a+p[2]*inv+127)/255);p[3]=255;
}
static unsigned sample(const uint8_t*a,int w,int h,int x,int y,int dw,int dh){
 /* Pixel-centre bilinear sampling with clamped edge coordinates. */
 int sx=((2*x+1)*w*128/dw)-128,sy=((2*y+1)*h*128/dh)-128;
 sx=max_i(0,min_i(sx,(w-1)*256));sy=max_i(0,min_i(sy,(h-1)*256));
 int ix=sx/256,iy=sy/256,fx=sx%256,fy=sy%256,nx=min_i(ix+1,w-1),ny=min_i(iy+1,h-1);
 unsigned a0=(unsigned)a[iy*w+ix]*(256-fx)+(unsigned)a[iy*w+nx]*fx;
 unsigned a1=(unsigned)a[ny*w+ix]*(256-fx)+(unsigned)a[ny*w+nx]*fx;
 return (a0*(256-fy)+a1*fy+32768)/65536;
}
static void draw_glyph(PlzRaster*r,PlzRect clip,const PlzGlyph*g,int pen,int baseline,int size,uint32_t c){
 if(!g->w||!g->h)return;
 int w=max_i(1,(g->w*size+PLZ_FONT_SIZE/2)/PLZ_FONT_SIZE),h=max_i(1,(g->h*size+PLZ_FONT_SIZE/2)/PLZ_FONT_SIZE);
 int x=pen+g->x*size/PLZ_FONT_SIZE,y=baseline+g->y*size/PLZ_FONT_SIZE;
 int x0=max_i(x,clip.x),x1=min_i(x+w,clip.x+clip.w),y0=max_i(y,clip.y),y1=min_i(y+h,clip.y+clip.h);
 if(x0>=x1||y0>=y1)return;
 uint8_t alpha[GLYPH_MAX*GLYPH_MAX];if(!cached_alpha(g,alpha))return;
 for(int py=y0;py<y1;py++){
  uint8_t*dst=r->pixels+(size_t)py*r->stride+(size_t)x0*4;
  for(int px=x0;px<x1;px++,dst+=4)mix_pixel(dst,c,sample(alpha,g->w,g->h,px-x,py-y,w,h));
 }
}
static void draw_text(void*ctx,PlzRect logical,int font_px,uint32_t color,PlzTextAlign align,const char*label){
 PlzRaster*r=ctx;PlzRect p;if(!r||!r->pixels||!label||font_px<=0||font_px>1024||!map_rect(r,logical,&p))return;
 PlzRect clip=clip_view(r,p);if(!clip.w||!clip.h)return;
 int size=max_i(1,font_px*r->view_h/PLZ_VIEW_H);
 size=min_i(size,max_i(1,p.h*PLZ_FONT_SIZE/(PLZ_FONT_ASCENT+PLZ_FONT_DESCENT)));
 size=min_i(size,512);
 const unsigned char*s=(const unsigned char*)label;size_t len=0;while(len<LABEL_CAP&&s[len])len++;
 const PlzGlyph *run[LABEL_CAP];size_t count=0,pos=0;int width=0;
 while(pos<len&&count<LABEL_CAP){uint32_t cp;size_t n=codepoint(s+pos,len-pos,&cp);pos+=n;run[count]=glyph(cp);width+=advance(run[count++],size);}
 const PlzGlyph*dot=glyph('.');int dots=3*advance(dot,size);bool truncate=width>p.w||len==LABEL_CAP;
 if(truncate){
  while(count&&width+dots>p.w)width-=advance(run[--count],size);
  if(dots<=p.w)width+=dots;else truncate=false;
 }
 int pen=p.x;if(align==PLZ_TEXT_CENTER)pen+=(p.w-width)/2;else if(align==PLZ_TEXT_RIGHT)pen+=p.w-width;
 int line=(PLZ_FONT_ASCENT+PLZ_FONT_DESCENT)*size/PLZ_FONT_SIZE;
 int baseline=p.y+(p.h-line)/2+PLZ_FONT_ASCENT*size/PLZ_FONT_SIZE;
 for(size_t i=0;i<count;i++){draw_glyph(r,clip,run[i],pen,baseline,size,color);pen+=advance(run[i],size);}
 if(truncate)for(unsigned i=0;i<3;i++){draw_glyph(r,clip,dot,pen,baseline,size,color);pen+=advance(dot,size);}
}
typedef struct {unsigned lo,hi,frac;} AxisSample;
static AxisSample image_axis(int coordinate,unsigned size,int destination){
 int pos=(int)(((int64_t)2*coordinate+1)*size*128/destination-128);
 pos=max_i(0,min_i(pos,((int)size-1)*256));
 unsigned lo=(unsigned)pos/256u;
 return (AxisSample){lo,lo+1u<size?lo+1u:lo,(unsigned)pos%256u};
}
static unsigned image_component(const uint8_t*a,const uint8_t*b,const uint8_t*c,const uint8_t*d,unsigned fx,unsigned fy,unsigned channel){
 unsigned top=(unsigned)a[channel]*(256-fx)+(unsigned)b[channel]*fx;
 unsigned bottom=(unsigned)c[channel]*(256-fx)+(unsigned)d[channel]*fx;
 return (top*(256-fy)+bottom*fy+32768)/65536;
}
static void draw_image(void*ctx,PlzRect logical,int radius,const uint8_t*rgba,unsigned w,unsigned h){
 PlzRaster*r=ctx;PlzRect p;if(!r||!r->pixels||!rgba||!w||!h||w>2048||h>2048||!map_rect(r,logical,&p))return;
 int dw=p.w,dh=p.h;if((int64_t)dw*h>(int64_t)dh*w)dw=(int)((int64_t)dh*w/h);else dh=(int)((int64_t)dw*h/w);
 if(dw<=0||dh<=0)return;
 PlzRect fit={p.x+(p.w-dw)/2,p.y+(p.h-dh)/2,dw,dh};PlzRect q=clip_view(r,fit);
 int round=min_i(max_i(0,min_i(radius,8192))*r->view_h/PLZ_VIEW_H,min_i(p.w,p.h)/2);
 for(int y=q.y;y<q.y+q.h;y++){
  AxisSample sy=image_axis(y-fit.y,h,dh);const uint8_t*top=rgba+(size_t)sy.lo*w*4,*bottom=rgba+(size_t)sy.hi*w*4;
  for(int x=q.x;x<q.x+q.w;x++){
  int lx=x-p.x,ly=y-p.y,dx=lx<round?round-1-lx:lx>=p.w-round?lx-(p.w-round):0,dy=ly<round?round-1-ly:ly>=p.h-round?ly-(p.h-round):0;
  if(dx&&dy&&dx*dx+dy*dy>round*round)continue;
  if(dw==(int)w&&dh==(int)h){const uint8_t*src=rgba+((size_t)(y-fit.y)*w+(size_t)(x-fit.x))*4;uint8_t*dst=r->pixels+(size_t)y*r->stride+(size_t)x*4;if(src[3]==255){memcpy(dst,src,4);continue;}mix_pixel(dst,((uint32_t)src[0]<<16)|((uint32_t)src[1]<<8)|src[2],src[3]);continue;}
  AxisSample sx=image_axis(x-fit.x,w,dw);const uint8_t*a=top+(size_t)sx.lo*4,*b=top+(size_t)sx.hi*4,*c=bottom+(size_t)sx.lo*4,*d=bottom+(size_t)sx.hi*4;
  unsigned alpha=image_component(a,b,c,d,sx.frac,sy.frac,3);if(!alpha)continue;
  uint8_t*dst=r->pixels+(size_t)y*r->stride+(size_t)x*4;
  uint32_t color=(image_component(a,b,c,d,sx.frac,sy.frac,0)<<16)|(image_component(a,b,c,d,sx.frac,sy.frac,1)<<8)|image_component(a,b,c,d,sx.frac,sy.frac,2);
  if(alpha==255){dst[0]=(uint8_t)(color>>16);dst[1]=(uint8_t)(color>>8);dst[2]=(uint8_t)color;dst[3]=255;}else mix_pixel(dst,color,alpha);
  }
 }
}
PlzPaint plz_raster_paint(PlzRaster*r){return(PlzPaint){draw_rect,draw_text,r,draw_image};}
