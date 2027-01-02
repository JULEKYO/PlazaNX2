/* SPDX-License-Identifier: ISC
 * Original clipped software raster callbacks, independently written. */
#include "raster.h"
#include <string.h>
#include <stdatomic.h>
#include "plaza_font.inc"
#include "japanese_font/plaza_jp_font.inc"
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
void plz_raster_set_worker(PlzRaster*r,PlzRasterWorker*w){if(r)r->worker=w;}
static void fill(PlzRaster*r,int x,int y,int w,uint32_t c){
 if(y<0||y>=r->height)return;
 int a=max_i(0,x),b=min_i(r->width,x+w);if(a>=b)return;
 uint8_t*p=r->pixels+(size_t)y*r->stride+(size_t)a*4;
 const uint8_t pixel[4]={(uint8_t)(c>>16),(uint8_t)(c>>8),(uint8_t)c,255};
 for(int i=a;i<b;i++,p+=4)memcpy(p,pixel,4);
}
void plz_raster_clear(PlzRaster*r,uint32_t c){
 if(r&&r->pixels){r->menu_clear_pending=false;for(int y=0;y<r->height;y++)fill(r,0,y,r->width,c);}
}
void plz_raster_begin_menu(PlzRaster*r,uint32_t fallback){
 if(!r||!r->pixels)return;
 if(r->view_w==r->width&&r->view_h==r->height&&r->offset_x==0&&r->offset_y==0){
  r->menu_clear_color=fallback;r->menu_clear_pending=true;
 }else plz_raster_clear(r,fallback);
}
void plz_raster_finish_menu(PlzRaster*r){if(r&&r->menu_clear_pending)plz_raster_clear(r,r->menu_clear_color);}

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
static void mix_pixel(uint8_t*p,uint32_t c,unsigned a);
/* Exact 4x4 supersample coverage for partially covered corner pixels.
 * Full interior uses the original row fill; no offscreen surface, heap,
 * or full tile supersampling. Bounds keep fixed-point products safe. */
static unsigned corner_coverage(int dx,int dy,int radius){
 int rr=radius*8,rr2=rr*rr;
 int x=dx*8,y=dy*8;
 if((x+8)*(x+8)+(y+8)*(y+8)<=rr2)return 255;
 if(x*x+y*y>=rr2)return 0;
 unsigned hits=0;
 for(int sy=1;sy<8;sy+=2)for(int sx=1;sx<8;sx+=2)if((x+sx)*(x+sx)+(y+sy)*(y+sy)<=rr2)hits++;
 return (hits*255u+8u)/16u;
}
static void corner_pixel(uint8_t*p,uint32_t color,unsigned a){
 if(a==255){p[0]=(uint8_t)(color>>16);p[1]=(uint8_t)(color>>8);p[2]=(uint8_t)color;p[3]=255;}
 else if(a)mix_pixel(p,color,a);
}
static void smooth_rect(PlzRaster*r,PlzRect p,PlzRect q,int radius,uint32_t color){
 for(int y=q.y;y<q.y+q.h;y++){
  int ly=y-p.y,dy=ly<radius?radius-1-ly:ly>=p.h-radius?ly-(p.h-radius):-1;
  if(dy<0){fill(r,q.x,y,q.w,color);continue;}
  /* Interior between the corner squares is fully covered. Only two
   * thin corners get coverage calculations. */
  int x0=max_i(q.x,p.x+radius),x1=min_i(q.x+q.w,p.x+p.w-radius);
  if(x1>x0)fill(r,x0,y,x1-x0,color);
  for(int x=q.x;x<min_i(q.x+q.w,p.x+radius);x++){
   unsigned a=corner_coverage(radius-1-(x-p.x),dy,radius);
   corner_pixel(r->pixels+(size_t)y*r->stride+(size_t)x*4,color,a);
  }
  for(int x=max_i(q.x,p.x+p.w-radius);x<q.x+q.w;x++){
   unsigned a=corner_coverage(x-(p.x+p.w-radius),dy,radius);
   corner_pixel(r->pixels+(size_t)y*r->stride+(size_t)x*4,color,a);
  }
 }
}
static void draw_rect(void*ctx,PlzRect logical,int radius,uint32_t color){
 PlzRaster*r=ctx;PlzRect p;if(!r||!r->pixels||!map_rect(r,logical,&p))return;
 if(r->menu_clear_pending){
  if(radius==0&&p.x==0&&p.y==0&&p.w==r->width&&p.h==r->height)r->menu_clear_pending=false;
  else plz_raster_finish_menu(r);
 }
 bool smooth=radius<0;int logical_radius=smooth?(radius< -8192?8192:-radius):min_i(radius,8192);
 int round=logical_radius*r->view_h/PLZ_VIEW_H;
 round=min_i(round,min_i(p.w,p.h)/2);
 PlzRect q=clip_view(r,p);
 if(smooth&&round){smooth_rect(r,p,q,round,color);return;}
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
 if(cp>=32&&cp<127)return &plz_glyphs[cp-32];
 size_t lo=0,hi=sizeof plz_glyphs/sizeof plz_glyphs[0];
 while(lo<hi){size_t m=(lo+hi)/2;if(plz_glyphs[m].cp<cp)lo=m+1;else hi=m;}
 if(lo<sizeof plz_glyphs/sizeof plz_glyphs[0]&&plz_glyphs[lo].cp==cp)return &plz_glyphs[lo];
 lo=0;hi=sizeof plz_jp_rows/sizeof plz_jp_rows[0];
 while(lo<hi){size_t m=(lo+hi)/2;if(plz_jp_rows[m].glyph.cp<cp)lo=m+1;else hi=m;}
 if(lo<PLZ_JP_COUNT&&plz_jp_rows[lo].glyph.cp==cp)return &plz_jp_rows[lo].glyph;
 return &plz_glyphs['?'-32]; /* Genuine missing glyph only. */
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
static int advance(const PlzGlyph*g,int size){return g->advance64?max_i(1,(g->advance64*size+g->em*32)/(g->em*64)):0;}
static int base64_value(unsigned char c){
 if(c>='A'&&c<='Z')return c-'A';
 if(c>='a'&&c<='z')return c-'a'+26;
 if(c>='0'&&c<='9')return c-'0'+52;
 if(c=='+')return 62;
 if(c=='/')return 63;
 return -1;
}
static bool unpack_japanese(const PlzGlyph*g,uint8_t*alpha){
 size_t total=(size_t)g->w*g->h,bytes=(total+3)/4,pos=0;
 if(g->offset>=PLZ_JP_COUNT||g!=&plz_jp_rows[g->offset].glyph)return false;
 const char*packed=plz_jp_rows[g->offset].packed;
 if(g->length!=(bytes+2)/3*4||g->length>PLZ_JP_MAX_ENCODED||strlen(packed)!=g->length)return false;
 for(size_t i=0;i<g->length;i+=4){
  int a=base64_value((unsigned char)packed[i]),b=base64_value((unsigned char)packed[i+1]);
  int c=packed[i+2]=='='?0:base64_value((unsigned char)packed[i+2]),d=packed[i+3]=='='?0:base64_value((unsigned char)packed[i+3]);
  if(a<0||b<0||c<0||d<0)return false;
  unsigned v=((unsigned)a<<18)|((unsigned)b<<12)|((unsigned)c<<6)|(unsigned)d;
  for(unsigned j=0;j<3&&pos<total;j++)for(unsigned k=0;k<4&&pos<total;k++)alpha[pos++]=(uint8_t)(((v>>(22-j*8-k*2))&3u)*85u);
 }
 return pos==total;
}
static bool unpack(const PlzGlyph*g,uint8_t*alpha){
 size_t total=(size_t)g->w*g->h,pos=0;
 if(g->w>GLYPH_MAX||g->h>GLYPH_MAX)return false;
 if(g->em!=PLZ_FONT_SIZE)return unpack_japanese(g,alpha);
 if((size_t)g->offset+g->length>sizeof plz_font_data)return false;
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
void plz_raster_overlay_rect(PlzRaster*r,PlzRect logical,uint32_t color,unsigned alpha){
 PlzRect box;if(!r||!r->pixels||!alpha||!map_rect(r,logical,&box))return;if(alpha>255)alpha=255;plz_raster_finish_menu(r);
 int x0=box.x<0?0:box.x,y0=box.y<0?0:box.y,x1=box.x+box.w,y1=box.y+box.h;if(x1>r->width)x1=r->width;if(y1>r->height)y1=r->height;
 if(x0>=x1||y0>=y1)return;
 for(int y=y0;y<y1;y++){uint8_t*p=r->pixels+(size_t)y*r->stride+(size_t)x0*4;for(int x=x0;x<x1;x++,p+=4)mix_pixel(p,color,alpha);}
}

/* Axis positions are separable. Compute horizontal mapping once per draw
 * (bounded by the clipped physical viewport), vertical once per row.
 * Keep the original fixed-point clamping and pixel-centre rounding. */
#define PHYSICAL_MAX 4096u
static uint32_t axis_fp(int coordinate,unsigned size,int destination){
 int pos=(int)(((int64_t)2*coordinate+1)*size*128/destination-128);
 return (uint32_t)max_i(0,min_i(pos,((int)size-1)*256));
}
static unsigned sample_row(const uint8_t*top,const uint8_t*bottom,unsigned sw,uint32_t sx,unsigned fy){
 unsigned ix=sx>>8,fx=sx&255,nx=ix+1<sw?ix+1:ix;
 unsigned a0=(unsigned)top[ix]*(256-fx)+(unsigned)top[nx]*fx;
 unsigned a1=(unsigned)bottom[ix]*(256-fx)+(unsigned)bottom[nx]*fx;
 return (a0*(256-fy)+a1*fy+32768)/65536;
}
static void draw_glyph(PlzRaster*r,PlzRect clip,const PlzGlyph*g,int pen,int baseline,int size,uint32_t c){
 if(!g->w||!g->h)return;
 int w=max_i(1,(g->w*size+g->em/2)/g->em),h=max_i(1,(g->h*size+g->em/2)/g->em);
 int x=pen+g->x*size/g->em,y=baseline+g->y*size/g->em;
 int x0=max_i(x,clip.x),x1=min_i(x+w,clip.x+clip.w),y0=max_i(y,clip.y),y1=min_i(y+h,clip.y+clip.h);
 if(x0>=x1||y0>=y1)return;
 uint8_t alpha[GLYPH_MAX*GLYPH_MAX];if(!cached_alpha(g,alpha))return;
 /* A glyph cannot exceed 64*512/24 pixels even at maximum text size;
    clipping ensures the array is always sufficient. */
 uint32_t axis[GLYPH_MAX*512/24+1];
 unsigned cols=(unsigned)(x1-x0);
 if(cols>sizeof axis/sizeof axis[0])return;
 for(unsigned i=0;i<cols;i++)axis[i]=axis_fp(x0+(int)i-x,g->w,w);
 for(int py=y0;py<y1;py++){
  uint32_t sy=axis_fp(py-y,g->h,h);unsigned iy=sy>>8,ny=iy+1<g->h?iy+1:iy;
  const uint8_t*top=alpha+iy*g->w,*bottom=alpha+ny*g->w;
  uint8_t*dst=r->pixels+(size_t)py*r->stride+(size_t)x0*4;
  for(unsigned i=0;i<cols;i++,dst+=4)mix_pixel(dst,c,sample_row(top,bottom,g->w,axis[i],sy&255));
 }
}
static void draw_text(void*ctx,PlzRect logical,int font_px,uint32_t color,PlzTextAlign align,const char*label){
 PlzRaster*r=ctx;PlzRect p;if(!r||!r->pixels||!label||font_px<=0||font_px>1024||!map_rect(r,logical,&p))return;
 plz_raster_finish_menu(r);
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
static unsigned image_component(const uint8_t*a,const uint8_t*b,const uint8_t*c,const uint8_t*d,unsigned fx,unsigned fy,unsigned channel){
 unsigned top=(unsigned)a[channel]*(256-fx)+(unsigned)b[channel]*fx;
 unsigned bottom=(unsigned)c[channel]*(256-fx)+(unsigned)d[channel]*fx;
 return (top*(256-fy)+bottom*fy+32768)/65536;
}
static int image_inset(PlzRect p,int y,int round){
 int ly=y-p.y,dy=ly<round?round-1-ly:ly>=p.h-round?ly-(p.h-round):0;
 if(!dy)return 0;
 int lo=0,hi=round;
 while(lo<hi){int m=(lo+hi+1)/2;if(m*m+dy*dy<=round*round)lo=m;else hi=m-1;}
 /* The old image corner test allowed equality at radius; unlike rects,
    edge coordinate starts at round-1. Preserve precisely that boundary. */
 return max_i(0,round-1-lo);
}
typedef struct {
 PlzRaster*r;PlzRect p,fit,q;const uint8_t*rgba;unsigned w,h;
 int round,dw,dh;const uint32_t*axis;
} ImageRows;
/* Backgrounds are decoded/aspect-fitted to framebuffer size by the
 * wallpaper worker. For a 1:1 opaque span, source pixels are already final
 * RGBA bytes; inspect eight alpha bytes at once and copy the proven opaque prefix (whole row when opaque).
 * No assumed source immutability or pointer cache. The remaining mixed span and all aliased source
 * retain the original ordered pixel path. memcpy reads are alignment-safe
 * and the alpha mask is constructed in native byte order. */
static size_t opaque_prefix(const uint8_t*src,size_t pixels){
 size_t original=pixels;
 static const uint8_t alpha_bytes[8]={0,0,0,255,0,0,0,255};
 uint64_t mask;memcpy(&mask,alpha_bytes,sizeof mask);
 while(pixels>=8){
  uint64_t a,b,c,d;memcpy(&a,src,8);memcpy(&b,src+8,8);memcpy(&c,src+16,8);memcpy(&d,src+24,8);
  if(((a&b&c&d)&mask)!=mask)return original-pixels;
  src+=32;pixels-=8;
 }
 while(pixels){if(src[3]!=255)return original-pixels;src+=4;pixels--;}
 return original;
}
static void image_rows(const void*ctx,int first,int end_y){
 const ImageRows*j=ctx;PlzRaster*r=j->r;PlzRect p=j->p,fit=j->fit,q=j->q;
 const uint8_t*rgba=j->rgba;unsigned w=j->w,h=j->h;int round=j->round,dw=j->dw,dh=j->dh;const uint32_t*axis=j->axis;
 if(dw==(int)w&&dh==(int)h){
  for(int y=first;y<end_y;y++){
   int inset=image_inset(p,y,round),start=max_i(q.x,p.x+inset),end=min_i(q.x+q.w,p.x+p.w-inset);
   if(start>=end)continue;
   const uint8_t*src=rgba+((size_t)(y-fit.y)*w+(size_t)(start-fit.x))*4;
   uint8_t*dst=r->pixels+(size_t)y*r->stride+(size_t)start*4;
   size_t pixels=(size_t)(end-start),bytes=pixels*4u;
   uintptr_t sa=(uintptr_t)src,da=(uintptr_t)dst;
   bool apart=sa<=da?da-sa>=bytes:sa-da>=bytes;
   if(pixels>=16&&apart){
    size_t prefix=opaque_prefix(src,pixels);
    if(prefix>=16){size_t copy=prefix*4u;memcpy(dst,src,copy);src+=copy;dst+=copy;start+=(int)prefix;}
   }
   for(int x=start;x<end;x++,src+=4,dst+=4){
    if(src[3]==255)memcpy(dst,src,4);
    else mix_pixel(dst,((uint32_t)src[0]<<16)|((uint32_t)src[1]<<8)|src[2],src[3]);
   }
  }
  return;
 }
 for(int y=first;y<end_y;y++){
  int inset=image_inset(p,y,round),start=max_i(q.x,p.x+inset),end=min_i(q.x+q.w,p.x+p.w-inset);
  if(start>=end)continue;
  uint32_t sy=axis_fp(y-fit.y,h,dh);unsigned iy=sy>>8,fy=sy&255,ny=iy+1<h?iy+1:iy;
  const uint8_t*top=rgba+(size_t)iy*w*4,*bottom=rgba+(size_t)ny*w*4;
  uint8_t*dst=r->pixels+(size_t)y*r->stride+(size_t)start*4;
  for(int x=start;x<end;x++,dst+=4){
   uint32_t sx=axis[x-q.x];unsigned ix=sx>>8,fx=sx&255,nx=ix+1<w?ix+1:ix;
   const uint8_t*a=top+(size_t)ix*4,*b=top+(size_t)nx*4,*c=bottom+(size_t)ix*4,*d=bottom+(size_t)nx*4;
   unsigned alpha=(a[3]==255&&b[3]==255&&c[3]==255&&d[3]==255)?255:image_component(a,b,c,d,fx,fy,3);
   if(!alpha)continue;
   unsigned red=image_component(a,b,c,d,fx,fy,0),green=image_component(a,b,c,d,fx,fy,1),blue=image_component(a,b,c,d,fx,fy,2);
   if(alpha==255){dst[0]=(uint8_t)red;dst[1]=(uint8_t)green;dst[2]=(uint8_t)blue;dst[3]=255;}
   else mix_pixel(dst,(red<<16)|(green<<8)|blue,alpha);
  }
 }
}
static void draw_image(void*ctx,PlzRect logical,int radius,const uint8_t*rgba,unsigned w,unsigned h){
 PlzRaster*r=ctx;PlzRect p;if(!r||!r->pixels||!rgba||!w||!h||w>2048||h>2048||!map_rect(r,logical,&p))return;
 plz_raster_finish_menu(r);
 int dw=p.w,dh=p.h;if((int64_t)dw*h>(int64_t)dh*w)dw=(int)((int64_t)dh*w/h);else dh=(int)((int64_t)dw*h/w);
 if(dw<=0||dh<=0)return;
 PlzRect fit={p.x+(p.w-dw)/2,p.y+(p.h-dh)/2,dw,dh};PlzRect q=clip_view(r,fit);
 if(!q.w||!q.h||(unsigned)q.w>PHYSICAL_MAX)return;
 int round=min_i(max_i(0,min_i(radius,8192))*r->view_h/PLZ_VIEW_H,min_i(p.w,p.h)/2);
 uint32_t axis[PHYSICAL_MAX];bool scaled=dw!=(int)w||dh!=(int)h;
 if(scaled)for(int i=0;i<q.w;i++)axis[i]=axis_fp(q.x+i-fit.x,w,dw);
 ImageRows j={r,p,fit,q,rgba,w,h,round,dw,dh,scaled?axis:NULL};
 #ifdef PLZ_RASTER_PARALLEL
 /* Avoid parallel writes when source aliases the target, or if work is
    too small to amortize wakeup. Caller still owns immutable source until
    this synchronous callback returns. */
 uintptr_t src=(uintptr_t)rgba,dst=(uintptr_t)r->pixels;
 size_t src_bytes=(size_t)w*h*4u,dst_bytes=r->stride*(size_t)r->height;
 bool disjoint=(src<=dst?dst-src>=src_bytes:src-dst>=dst_bytes);
 if(scaled&&r->worker&&disjoint&&q.h>=32&&(size_t)q.w*q.h>=32768u&&
    plz_raster_worker_run(r->worker,image_rows,&j,q.y,q.y+q.h/2,q.y+q.h))return;
 #endif
 image_rows(&j,q.y,q.y+q.h);
}
PlzPaint plz_raster_paint(PlzRaster*r){return(PlzPaint){draw_rect,draw_text,r,draw_image};}
