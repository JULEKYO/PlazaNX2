/* SPDX-License-Identifier: ISC */
#include "gpu_paint.h"
#include <GLES3/gl3.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "plaza_font.inc"
#include "japanese_font/plaza_jp_font.inc"
#define BATCH 2048u
#define IMAGES 48u
#define SMALL_TEXTURES 48u
#define SMALL_BYTES (64u*64u*4u)
#define ATLAS 1024u
#define JP_PAGES 4u
#define JP_SLOTS (JP_PAGES*CELLS*CELLS)
#define JP_UPLOAD_CAP 256u
#define CELL 66u
#define CELLS (ATLAS/CELL)
#define GLYPHS (sizeof plz_glyphs/sizeof plz_glyphs[0])
#define LABEL_CAP 1024u
#define UPLOAD_CAP 32u
#define UPLOAD_BYTES (16u*1024u*1024u)
#define CACHE_BYTES (32u*1024u*1024u)
typedef struct {float xy[2],uv[2],local[2],size[2],radius,color[4],mode;} Vertex;
typedef struct {const uint8_t*rgba;unsigned w,h;uint64_t gen;GLuint tex;} Image;
typedef struct {GLuint tex;unsigned w,h;uint64_t stamp;uint32_t hash;uint8_t rgba[SMALL_BYTES];} SmallImage;
typedef struct {size_t glyph_plus_one;uint64_t used;} JpSlot;
struct PlzGpuPaint {GLuint prog,vao,vbo,atlas,white,transient,texture;Vertex vertices[BATCH*6];unsigned n,bytes;int w,h;bool active,batch_samples,clear_pending;uint32_t clear_fallback;PlzGpuStats stats;Image images[IMAGES];GLuint polished[PLZ_IMMUTABLE_ART_COUNT];SmallImage small[SMALL_TEXTURES];uint64_t stamp;GLuint jp_page[JP_PAGES];JpSlot jp_slots[JP_SLOTS];uint16_t jp_map[PLZ_JP_COUNT];uint64_t jp_tick;unsigned jp_count;};
static const char vs[]="#version 300 es\nlayout(location=0) in vec2 xy;layout(location=1) in vec2 uv;layout(location=2) in vec2 local;layout(location=3) in vec2 size;layout(location=4) in float radius;layout(location=5) in vec4 color;layout(location=6) in float mode;out vec2 st;out vec2 p;flat out vec2 dims;flat out float rad;flat out vec4 col;flat out float typ;void main(){gl_Position=vec4(xy.x/640.0-1.0,1.0-xy.y/360.0,0.0,1.0);st=uv;p=local;dims=size;rad=radius;col=color;typ=mode;}";
static const char fs[]="#version 300 es\nprecision highp float;in vec2 st;in vec2 p;flat in vec2 dims;flat in float rad;flat in vec4 col;flat in float typ;uniform sampler2D tex;out vec4 outColor;void main(){float coverage=1.0;if(rad>0.0){vec2 q=abs(p-dims*0.5)-(dims*0.5-vec2(rad));float d=length(max(q,0.0))-rad;if(typ< -0.5){float pixel=max(fwidth(d),0.0001);coverage=clamp(0.5-d/pixel,0.0,1.0);if(coverage<=0.0)discard;}else if(d>0.0)discard;}if(typ<0.5)outColor=vec4(col.rgb,col.a*coverage);else if(typ<1.5)outColor=texture(tex,st)*col;else outColor=vec4(col.rgb,col.a*texture(tex,st).r);}";
static GLuint shader(GLenum kind,const char *src){GLuint s=glCreateShader(kind);if(!s)return 0;glShaderSource(s,1,&src,NULL);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[512];glGetShaderInfoLog(s,sizeof log,NULL,log);fprintf(stderr,"GPU shader: %s\n",log);glDeleteShader(s);return 0;}return s;}
static GLuint texture(void){GLuint t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);return t;}
static bool atlas(PlzGpuPaint*p){if(GLYPHS>CELLS*CELLS)return false;uint8_t *a=calloc(ATLAS,ATLAS);if(!a)return false;
 for(size_t i=0;i<GLYPHS;i++){const PlzGlyph*g=&plz_glyphs[i];unsigned x=(unsigned)(i%CELLS)*CELL+1,y=(unsigned)(i/CELLS)*CELL+1;size_t pos=0,total=(size_t)g->w*g->h;if(g->w>64||g->h>64||(size_t)g->offset+g->length>sizeof plz_font_data){free(a);return false;}for(unsigned j=0;j<g->length;j++){unsigned b=plz_font_data[g->offset+j],n=(b&15u)+1;if(n>total-pos){free(a);return false;}while(n--){a[(y+pos/g->w)*ATLAS+x+pos%g->w]=(uint8_t)((b>>4)*17u);pos++;}}if(pos!=total){free(a);return false;}}
 p->atlas=texture();glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_R8,ATLAS,ATLAS,0,GL_RED,GL_UNSIGNED_BYTE,a);free(a);return glGetError()==GL_NO_ERROR;}
static void flush(PlzGpuPaint*p){if(!p->n)return;glBindTexture(GL_TEXTURE_2D,p->texture);glBindBuffer(GL_ARRAY_BUFFER,p->vbo);glBufferSubData(GL_ARRAY_BUFFER,0,(GLsizeiptr)(p->n*sizeof(Vertex)),p->vertices);glDrawArrays(GL_TRIANGLES,0,(GLsizei)p->n);p->stats.draws++;p->n=0;p->batch_samples=false;}
static bool valid(PlzRect r){return r.w>0&&r.h>0&&r.x>=-8192&&r.y>=-8192&&r.x<=8192&&r.y<=8192&&r.w<=8192&&r.h<=8192;}
static int min(int a,int b){return a<b?a:b;}static int max(int a,int b){return a>b?a:b;}
static void clear_color(uint32_t c){glClearColor(((c>>16)&255u)/255.0f,((c>>8)&255u)/255.0f,(c&255u)/255.0f,1);glClear(GL_COLOR_BUFFER_BIT);}
static void ensure_clear(PlzGpuPaint*p){if(p&&p->clear_pending){clear_color(p->clear_fallback);p->clear_pending=false;}}
static void quad_mask(PlzGpuPaint*p,PlzRect r,PlzRect mask,PlzRect clip,int radius,uint32_t color,GLuint tex,float mode,float alpha,float u0,float v0,float u1,float v1){
 if(!p||!p->active||!valid(r)||!valid(mask)||!valid(clip))return;
 int x0=max(r.x,max(clip.x,0)),y0=max(r.y,max(clip.y,0)),x1=min(r.x+r.w,min(clip.x+clip.w,PLZ_VIEW_W)),y1=min(r.y+r.h,min(clip.y+clip.h,PLZ_VIEW_H));if(x0>=x1||y0>=y1)return;
 ensure_clear(p);
 /* Solid geometry's fragment branch never samples a texture. Keep it
    ordered in the active sampled batch, or retarget a solid-only batch to
    the next texture. No sorting/reordering or blend-state change. */
 bool samples=mode>=0.5f;
 if(p->n+6>BATCH*6)flush(p);
 if(!p->n)p->texture=samples?tex:p->white;
 else if(samples&&tex!=p->texture){if(p->batch_samples)flush(p);p->texture=tex;}
 if(samples)p->batch_samples=true;
 const int px[6]={x0,x1,x0,x0,x1,x1},py[6]={y0,y0,y1,y1,y0,y1};float rad=(float)max(0,min(radius,min(mask.w,mask.h)/2));
 for(unsigned i=0;i<6;i++){float lx=(float)(px[i]-r.x),ly=(float)(py[i]-r.y);Vertex z={{(float)px[i],(float)py[i]},{u0+(u1-u0)*lx/r.w,v0+(v1-v0)*ly/r.h},{(float)(px[i]-mask.x),(float)(py[i]-mask.y)},{(float)mask.w,(float)mask.h},rad,{((color>>16)&255u)/255.0f,((color>>8)&255u)/255.0f,(color&255u)/255.0f,alpha},mode};p->vertices[p->n++]=z;}p->stats.quads++;
}
static void quad(PlzGpuPaint*p,PlzRect r,PlzRect clip,int radius,uint32_t color,GLuint tex,float mode,float alpha,float u0,float v0,float u1,float v1){quad_mask(p,r,r,clip,radius,color,tex,mode,alpha,u0,v0,u1,v1);}
static const PlzRect screen={0,0,PLZ_VIEW_W,PLZ_VIEW_H};
static void rect(void*ctx,PlzRect r,int radius,uint32_t c){PlzGpuPaint*p=ctx;
 /* The callback's rectangle color is always opaque. Only an exact first
    full logical background, with no corner mask, replaces the clear. */
 if(p&&p->active&&p->clear_pending&&r.x==0&&r.y==0&&r.w==PLZ_VIEW_W&&r.h==PLZ_VIEW_H&&radius==0){clear_color(c);p->clear_pending=false;p->stats.fused_clears++;return;}
 ensure_clear(p);quad(p,r,screen,radius<0?(radius< -8192?8192:-radius):radius,c,p->white,radius<0?-1.f:0.f,1,0,0,1,1);}
void plz_gpu_overlay_rect(PlzGpuPaint*p,PlzRect r,uint32_t c,unsigned alpha){if(p&&p->active)ensure_clear(p);if(p&&alpha)quad(p,r,screen,0,c,p->white,0,(float)(alpha>255?255:alpha)/255.0f,0,0,1,1);}
static bool image_size(unsigned w,unsigned h,unsigned*bytes){if(!w||!h||w>2048||h>2048)return false;*bytes=w*h*4u;return true;}
static bool upload(PlzGpuPaint*p,GLuint tex,const uint8_t*rgba,unsigned w,unsigned h){unsigned bytes;if(!rgba||!image_size(w,h,&bytes)||p->stats.uploads>=UPLOAD_CAP||bytes>UPLOAD_BYTES-p->bytes){p->stats.dropped++;return false;}flush(p);glBindTexture(GL_TEXTURE_2D,tex);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,(GLsizei)w,(GLsizei)h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);if(glGetError()!=GL_NO_ERROR){p->stats.error=true;return false;}p->stats.uploads++;p->bytes+=bytes;return true;}
/* Menu dock masks are colored RGBA stack scratch, not immutable source
 * pointers. Cache by exact bytes only when small; never use address identity. */
static GLuint small_texture(PlzGpuPaint*p,const uint8_t*rgba,unsigned w,unsigned h,unsigned bytes){
 uint32_t hash=2166136261u;for(unsigned i=0;i<bytes;i++)hash=(hash^rgba[i])*16777619u;
 unsigned slot=0;uint64_t age=UINT64_MAX;
 for(unsigned i=0;i<SMALL_TEXTURES;i++){SmallImage*m=&p->small[i];if(m->tex&&m->w==w&&m->h==h&&m->hash==hash&&!memcmp(m->rgba,rgba,bytes)){m->stamp=++p->stamp;return m->tex;}if(!m->tex){if(age!=0){slot=i;age=0;}continue;}if(m->stamp<age){age=m->stamp;slot=i;}}
 SmallImage*m=&p->small[slot];if(!m->tex)m->tex=texture();if(!upload(p,m->tex,rgba,w,h)){flush(p);glDeleteTextures(1,&m->tex);m->tex=0;return 0;}m->w=w;m->h=h;m->hash=hash;m->stamp=++p->stamp;memcpy(m->rgba,rgba,bytes);return m->tex;
}
static void image(void*ctx,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){PlzGpuPaint*p=ctx;if(p&&p->active)ensure_clear(p);unsigned bytes;if(!p||!p->active||!rgba||!valid(r)||!image_size(w,h,&bytes))return;
 /* Match the software painter: fit source aspect in the destination, keep
    empty margins transparent and round against the ORIGINAL destination. */
 int dw=r.w,dh=r.h;if((int64_t)dw*h>(int64_t)dh*w)dw=(int)((int64_t)dh*w/h);else dh=(int)((int64_t)dw*h/w);
 if(dw<=0||dh<=0)return;
 PlzRect fit={r.x+(r.w-dw)/2,r.y+(r.h-dh)/2,dw,dh};GLuint t=0;int art=plz_polished_art_index(rgba,w,h);
 if(art>=0){GLuint *slot=&p->polished[art];if(!*slot){*slot=texture();if(!upload(p,*slot,rgba,w,h)){glDeleteTextures(1,slot);*slot=0;return;}}t=*slot;}
 if(!t){for(unsigned i=0;i<IMAGES;i++)if(p->images[i].rgba==rgba&&p->images[i].w==w&&p->images[i].h==h){Image*m=&p->images[i];if(!m->tex){m->tex=texture();if(!upload(p,m->tex,rgba,w,h)){glDeleteTextures(1,&m->tex);m->tex=0;return;}}t=m->tex;break;}}
 if(!t){if(bytes<=SMALL_BYTES){t=small_texture(p,rgba,w,h,bytes);if(!t)return;}else{t=p->transient;if(!upload(p,t,rgba,w,h))return;}}quad_mask(p,fit,r,screen,radius,0xffffff,t,1,1,0,0,1,1);}
static const PlzGlyph* glyph_at(size_t i){return i<GLYPHS?&plz_glyphs[i]:i<GLYPHS+PLZ_JP_COUNT?&plz_jp_rows[i-GLYPHS].glyph:NULL;}
static size_t glyph_index(uint32_t cp){if(cp>=32&&cp<127)return cp-32;size_t lo=0,hi=GLYPHS;while(lo<hi){size_t m=(lo+hi)/2;if(plz_glyphs[m].cp<cp)lo=m+1;else hi=m;}if(lo<GLYPHS&&plz_glyphs[lo].cp==cp)return lo;lo=0;hi=PLZ_JP_COUNT;while(lo<hi){size_t m=(lo+hi)/2;if(plz_jp_rows[m].glyph.cp<cp)lo=m+1;else hi=m;}return lo<PLZ_JP_COUNT&&plz_jp_rows[lo].glyph.cp==cp?GLYPHS+lo:'?'-32;}
bool plz_gpu_font_has_codepoint(uint32_t cp){const PlzGlyph*g=glyph_at(glyph_index(cp));return g&&g->cp==cp;}
static int b64(unsigned char c){if(c>='A'&&c<='Z')return c-'A';if(c>='a'&&c<='z')return c-'a'+26;if(c>='0'&&c<='9')return c-'0'+52;if(c=='+')return 62;if(c=='/')return 63;return -1;}
static bool jp_unpack(size_t index,uint8_t*cell){const PlzJpRow*row=&plz_jp_rows[index];const PlzGlyph*g=&row->glyph;size_t total=(size_t)g->w*g->h,bytes=(total+3)/4,pos=0;const char*packed=row->packed;memset(cell,0,CELL*CELL);if(g->w>64||g->h>64||g->offset!=index||g->length!=(bytes+2)/3*4||g->length>PLZ_JP_MAX_ENCODED||strlen(packed)!=g->length)return false;for(size_t i=0;i<g->length;i+=4){int a=b64((unsigned char)packed[i]),b=b64((unsigned char)packed[i+1]),c=packed[i+2]=='='?0:b64((unsigned char)packed[i+2]),d=packed[i+3]=='='?0:b64((unsigned char)packed[i+3]);if(a<0||b<0||c<0||d<0)return false;unsigned v=((unsigned)a<<18)|((unsigned)b<<12)|((unsigned)c<<6)|(unsigned)d;for(unsigned j=0;j<3&&pos<total;j++)for(unsigned k=0;k<4&&pos<total;k++){cell[(1+pos/g->w)*CELL+1+pos%g->w]=(uint8_t)(((v>>(22-j*8-k*2))&3u)*85u);pos++;}}return pos==total;}
/* Four lazy 1 MiB R8 pages; max 900 resident JP glyphs. Never overwrite
 * a queued glyph: flush the ordered batch before modifying an atlas cell. */
static bool jp_slot(PlzGpuPaint*p,size_t index,unsigned*out){if(index>=PLZ_JP_COUNT)return false;if(p->jp_map[index]){unsigned s=(unsigned)p->jp_map[index]-1;p->jp_slots[s].used=++p->jp_tick;*out=s;return true;}if(p->stats.glyph_uploads>=JP_UPLOAD_CAP){p->stats.glyph_deferred++;return false;}uint8_t cell[CELL*CELL];if(!jp_unpack(index,cell)){p->stats.error=true;return false;}unsigned s=0;if(p->jp_count<JP_SLOTS)s=p->jp_count;else for(unsigned i=1;i<JP_SLOTS;i++)if(p->jp_slots[i].used<p->jp_slots[s].used)s=i;unsigned page=s/(CELLS*CELLS),local=s%(CELLS*CELLS),x=local%CELLS*CELL,y=local/CELLS*CELL;flush(p);if(!p->jp_page[page]){p->jp_page[page]=texture();glTexImage2D(GL_TEXTURE_2D,0,GL_R8,ATLAS,ATLAS,0,GL_RED,GL_UNSIGNED_BYTE,NULL);}glBindTexture(GL_TEXTURE_2D,p->jp_page[page]);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexSubImage2D(GL_TEXTURE_2D,0,(GLint)x,(GLint)y,CELL,CELL,GL_RED,GL_UNSIGNED_BYTE,cell);if(glGetError()!=GL_NO_ERROR){p->stats.error=true;return false;}if(p->jp_slots[s].glyph_plus_one)p->jp_map[p->jp_slots[s].glyph_plus_one-1]=0;else p->jp_count++;p->jp_slots[s]=(JpSlot){index+1,++p->jp_tick};p->jp_map[index]=(uint16_t)(s+1);p->stats.glyph_uploads++;*out=s;return true;}
static size_t codepoint(const unsigned char*s,size_t n,uint32_t*cp){unsigned c=s[0];if(c<128){*cp=c;return 1;}unsigned k=c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:0;*cp='?';if(!k||k>n)return 1;uint32_t v=c&((1u<<(7-k))-1u);for(unsigned i=1;i<k;i++){if((s[i]&0xc0)!=0x80)return 1;v=(v<<6)|(s[i]&63);}if((k==3&&v<0x800)||(k==4&&v<0x10000)||(v>=0xd800&&v<=0xdfff)||v>0x10ffff)return 1;*cp=v;return k;}
static int advance(size_t i,int s){const PlzGlyph*g=glyph_at(i);return g->advance64?max(1,(g->advance64*s+g->em*32)/(g->em*64)):0;}
static void glyph(PlzGpuPaint*p,size_t i,PlzRect clip,int pen,int baseline,int s,uint32_t c){const PlzGlyph*g=glyph_at(i);if(!g||!g->w||!g->h)return;GLuint tex=p->atlas;size_t cell_index=i;if(i>=GLYPHS){unsigned slot;if(!jp_slot(p,i-GLYPHS,&slot)){i=glyph_index('?');g=glyph_at(i);cell_index=i;}else{tex=p->jp_page[slot/(CELLS*CELLS)];cell_index=slot%(CELLS*CELLS);}}PlzRect r={pen+g->x*s/g->em,baseline+g->y*s/g->em,max(1,(g->w*s+g->em/2)/g->em),max(1,(g->h*s+g->em/2)/g->em)};float x=(float)(cell_index%CELLS*CELL+1),y=(float)(cell_index/CELLS*CELL+1);quad(p,r,clip,0,c,tex,2,1,x/ATLAS,y/ATLAS,(x+g->w)/ATLAS,(y+g->h)/ATLAS);}
static void text(void*ctx,PlzRect r,int s,uint32_t c,PlzTextAlign align,const char*label){PlzGpuPaint*p=ctx;if(p&&p->active)ensure_clear(p);if(!p||!p->active||!valid(r)||!label||s<=0||s>1024)return;s=min(512,min(s,max(1,r.h*PLZ_FONT_SIZE/(PLZ_FONT_ASCENT+PLZ_FONT_DESCENT))));size_t len=0,n=0,pos=0,run[LABEL_CAP];while(len<LABEL_CAP&&label[len])len++;int width=0;while(pos<len){uint32_t cp;pos+=codepoint((const unsigned char*)label+pos,len-pos,&cp);run[n]=glyph_index(cp);width+=advance(run[n++],s);}size_t dot=glyph_index('.');int dots=3*advance(dot,s);bool trunc=width>r.w||len==LABEL_CAP;if(trunc){while(n&&width+dots>r.w)width-=advance(run[--n],s);if(dots<=r.w)width+=dots;else trunc=false;}int pen=r.x;if(align==PLZ_TEXT_CENTER)pen+=(r.w-width)/2;else if(align==PLZ_TEXT_RIGHT)pen+=r.w-width;int line=(PLZ_FONT_ASCENT+PLZ_FONT_DESCENT)*s/PLZ_FONT_SIZE,baseline=r.y+(r.h-line)/2+PLZ_FONT_ASCENT*s/PLZ_FONT_SIZE;for(size_t i=0;i<n;i++){glyph(p,run[i],r,pen,baseline,s,c);pen+=advance(run[i],s);}if(trunc)for(unsigned i=0;i<3;i++){glyph(p,dot,r,pen,baseline,s,c);pen+=advance(dot,s);}}
PlzGpuPaint*plz_gpu_paint_new(void){PlzGpuPaint*p=calloc(1,sizeof *p);if(!p)return NULL;GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);free(p);return NULL;}p->prog=glCreateProgram();glAttachShader(p->prog,v);glAttachShader(p->prog,f);glLinkProgram(p->prog);glDeleteShader(v);glDeleteShader(f);GLint linked=0;glGetProgramiv(p->prog,GL_LINK_STATUS,&linked);if(!linked)goto fail;glGenVertexArrays(1,&p->vao);glBindVertexArray(p->vao);glGenBuffers(1,&p->vbo);glBindBuffer(GL_ARRAY_BUFFER,p->vbo);glBufferData(GL_ARRAY_BUFFER,sizeof p->vertices,NULL,GL_DYNAMIC_DRAW);
#define ATTR(i,n,member) glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,sizeof(Vertex),(const void*)offsetof(Vertex,member));glEnableVertexAttribArray(i)
 ATTR(0,2,xy);ATTR(1,2,uv);ATTR(2,2,local);ATTR(3,2,size);ATTR(4,1,radius);ATTR(5,4,color);ATTR(6,1,mode);
#undef ATTR
 p->white=texture();const uint8_t white[4]={255,255,255,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,white);p->transient=texture();if(!atlas(p)||glGetError()!=GL_NO_ERROR)goto fail;return p;
fail:plz_gpu_paint_free(p);return NULL;}
void plz_gpu_paint_free(PlzGpuPaint*p){if(!p)return;for(unsigned i=0;i<IMAGES;i++)glDeleteTextures(1,&p->images[i].tex);for(unsigned i=0;i<PLZ_IMMUTABLE_ART_COUNT;i++)glDeleteTextures(1,&p->polished[i]);for(unsigned i=0;i<SMALL_TEXTURES;i++)glDeleteTextures(1,&p->small[i].tex);for(unsigned i=0;i<JP_PAGES;i++)glDeleteTextures(1,&p->jp_page[i]);glDeleteTextures(1,&p->atlas);glDeleteTextures(1,&p->white);glDeleteTextures(1,&p->transient);glDeleteBuffers(1,&p->vbo);glDeleteVertexArrays(1,&p->vao);glDeleteProgram(p->prog);free(p);}
static bool begin_frame(PlzGpuPaint*p,int w,int h,uint32_t c,bool menu){if(!p||p->active||w<=0||h<=0||w>4096||h>4096)return false;p->stats=(PlzGpuStats){0};p->n=p->bytes=0;p->batch_samples=false;p->active=true;p->w=w;p->h=h;glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_STENCIL_TEST);p->clear_pending=menu&&(int64_t)w*PLZ_VIEW_H==(int64_t)h*PLZ_VIEW_W;p->clear_fallback=c;if(!p->clear_pending)clear_color(c);int vw=w,vh=h;if((int64_t)w*720>(int64_t)h*1280)vw=h*1280/720;else vh=w*720/1280;glViewport((w-vw)/2,(h-vh)/2,vw,vh);glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glUseProgram(p->prog);glBindVertexArray(p->vao);glActiveTexture(GL_TEXTURE0);glUniform1i(glGetUniformLocation(p->prog,"tex"),0);p->texture=p->white;return true;}
bool plz_gpu_begin(PlzGpuPaint*p,int w,int h,uint32_t c){return begin_frame(p,w,h,c,false);}
bool plz_gpu_begin_menu(PlzGpuPaint*p,int w,int h,uint32_t c){return begin_frame(p,w,h,c,true);}
PlzPaint plz_gpu_paint_callbacks(PlzGpuPaint*p){return(PlzPaint){rect,text,p,image};}
PlzGpuStats plz_gpu_end(PlzGpuPaint*p){if(!p||!p->active)return(PlzGpuStats){.error=true};ensure_clear(p);flush(p);p->active=false;p->stats.error|=glGetError()!=GL_NO_ERROR;return p->stats;}
void plz_gpu_image_forget(PlzGpuPaint*p,const uint8_t*rgba){if(!p||!rgba)return;for(unsigned i=0;i<IMAGES;i++)if(p->images[i].rgba==rgba){if(p->active)flush(p);glDeleteTextures(1,&p->images[i].tex);p->images[i]=(Image){0};}}
bool plz_gpu_image_register(PlzGpuPaint*p,const uint8_t*rgba,unsigned w,unsigned h,uint64_t gen){unsigned bytes;if(!p||!rgba||!gen||!image_size(w,h,&bytes))return false;for(unsigned i=0;i<IMAGES;i++)if(p->images[i].rgba==rgba){Image*m=&p->images[i];if(m->w==w&&m->h==h&&m->gen==gen)return true;plz_gpu_image_forget(p,rgba);break;}unsigned used=0;for(unsigned i=0;i<IMAGES;i++)if(p->images[i].rgba)used+=p->images[i].w*p->images[i].h*4u;if(bytes>CACHE_BYTES-used)return false;for(unsigned i=0;i<IMAGES;i++)if(!p->images[i].rgba){p->images[i]=(Image){rgba,w,h,gen,0};return true;}return false;}
