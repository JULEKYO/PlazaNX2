/* SPDX-License-Identifier: ISC
 * Offline exhibit viewer. Only exact user-placed local image names are read,
 * and only after explicitly selecting one. No network or filesystem writes.
 */
#define _POSIX_C_SOURCE 200809L
#include "museum_media.h"
#include "museum_articles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#define STBI_NO_STDIO
#include "../../third_party/stb/stb_image.h"
#define LOCAL_BYTES (512u*1024u)
#define LOCAL_DIM 1024u
#define COLUMNS 63u
static const PlzRect tabs[]={{645,18,187,52},{840,18,187,52},{1035,18,217,52}};
static const PlzRect previous={28,615,166,50},next={204,615,166,50},
    zoom_out={380,615,115,50},zoom_in={505,615,115,50},reset={630,615,166,50},
    back={1060,615,192,50};
static const PlzRect pan_l={878,445,82,48},pan_r={1110,445,82,48},
    pan_u={971,394,128,45},pan_d={971,499,128,45};
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static bool safe_id(const char*s){
 if(!s||!*s||strlen(s)>40)return false;
 for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='-'))return false;
 return true;
}
static bool article_valid(const char*s){
 if(!s||!*s)return false;
 for(size_t i=0;i<PLZ_MUSEUM_ARTICLE_LIMIT;i++){
  unsigned char c=(unsigned char)s[i];if(!c)return true;
  if((c<32&&c!='\n')||c>126)return false;
 }
 return s[PLZ_MUSEUM_ARTICLE_LIMIT]==0;
}
static size_t line(const char*s,size_t pos,char out[64]){
 size_t n=0;
 while(n<COLUMNS&&s[pos+n]&&s[pos+n]!='\n')n++;
 if(n==COLUMNS&&s[pos+n]&&s[pos+n]!=' '&&s[pos+n]!='\n'){
  size_t w=n;while(w&&s[pos+w-1]!=' ')w--;if(w)n=w-1;
 }
 memcpy(out,s+pos,n);out[n]=0;pos+=n;
 while(s[pos]==' ')pos++;
 if(s[pos]=='\n')pos++;
 return pos;
}
static bool paginate(PlzMuseumMedia*v){
 size_t i=0;char buf[64];v->page_count=0;v->page=0;
 do{
  if(v->page_count==PLZ_MUSEUM_MAX_PAGES)return false;
  v->offsets[v->page_count++]=i;
  for(unsigned j=0;j<PLZ_MUSEUM_PAGE_LINES&&v->article[i];j++)i=line(v->article,i,buf);
 }while(v->article[i]);return true;
}
static void observe(PlzMuseumMedia*v,const uint8_t*p,unsigned w,unsigned h,bool published){if(v->observer&&p)v->observer(v->observer_ctx,p,w,h,published);}
static void free_image(PlzMuseumMedia*v){
 observe(v,v->image,v->image_w,v->image_h,false);observe(v,v->crop,v->crop_w,v->crop_h,false);
 if(v->image)stbi_image_free(v->image);
 free(v->crop);v->image=NULL;v->crop=NULL;
 v->image_w=v->image_h=v->crop_w=v->crop_h=0;
 v->image_state=PLZ_MM_UNOPENED;
}
void plz_museum_media_observer(PlzMuseumMedia*v,PlzMuseumImageObserve fn,void*ctx){if(v&&v->active&&!v->image&&!v->crop){v->observer=fn;v->observer_ctx=ctx;}}
void plz_museum_media_close(PlzMuseumMedia*v){if(v){free_image(v);memset(v,0,sizeof *v);}}
bool plz_museum_media_open(PlzMuseumMedia*v,const PlzHistoryEntry*e,const char*root){
 if(!v||!e||!safe_id(e->id)||!article_valid(e->summary)||(root&&strlen(root)>=sizeof v->root))return false;
 memset(v,0,sizeof *v);v->entry=e;v->active=true;v->zoom=1;v->pan_x=v->pan_y=50;
 if(root)snprintf(v->root,sizeof v->root,"%s",root);
 const char*a=plz_museum_article(e->id);
 v->full_article=article_valid(a);v->article=v->full_article?a:e->summary;if(!paginate(v)){v->full_article=false;v->article=e->summary;(void)paginate(v);}return true;
}
static void pixels(uint8_t*p,unsigned w,unsigned h,unsigned x,unsigned y,unsigned rw,unsigned rh,uint32_t c){
 for(unsigned j=y;j<y+rh&&j<h;j++)for(unsigned i=x;i<x+rw&&i<w;i++){
  uint8_t*q=p+((size_t)j*w+i)*4;q[0]=(uint8_t)(c>>16);q[1]=(uint8_t)(c>>8);q[2]=(uint8_t)c;q[3]=255;
 }
}
static bool original(PlzMuseumMedia*v){
 /* Original conceptual illustration made of geometric archive motifs.
  * Deliberately never labelled as a historical photograph. */
 unsigned w=640,h=360;uint8_t*p=malloc((size_t)w*h*4);if(!p)return false;
 unsigned ev=(unsigned)v->entry->evidence;
 const uint32_t accents[]={0x40b8b0,0x709ce0,0xe9a75a,0x9a8bdf,0x68b998,0xb7bdca};
 uint32_t accent=accents[ev%(sizeof accents/sizeof accents[0])];
 for(unsigned y=0;y<h;y++)pixels(p,w,h,0,y,w,1,0x18202d+(y/24)*0x010101);
 pixels(p,w,h,48,38,544,284,0x303d50);
 pixels(p,w,h,68,58,504,244,0x192331);
 /* Three archive drawers and an abstract timeline strip. */
 for(unsigned i=0;i<3;i++){
  unsigned x=100+151*i;
  pixels(p,w,h,x,100,138,126,0x33455a);
  pixels(p,w,h,x+10,110,118,90,accent);
  pixels(p,w,h,x+25,130,88,10,0x202c3b);
  pixels(p,w,h,x+25,153,70,8,0x202c3b);
  pixels(p,w,h,x+25,172,46,8,0x202c3b);
  pixels(p,w,h,x+48,211,42,5,0x9aadc1);
 }
 pixels(p,w,h,100,260,440,4,0x8292a5);
 for(unsigned i=0;i<5;i++)pixels(p,w,h,100+105*i,253,16,16,i==ev%5?accent:0xb1bdc8);
 v->image=p;v->image_w=w;v->image_h=h;v->image_state=PLZ_MM_ORIGINAL;observe(v,p,w,h,true);return true;
}
static int read_image(const char*path,uint8_t**out,unsigned*w,unsigned*h){
 /* A return of zero means absent, -1 rejected, 1 decoded. */
 int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
#ifdef O_NONBLOCK
 flags|=O_NONBLOCK;
#endif
 struct stat lst;if(lstat(path,&lst))return errno==ENOENT?0:-1;
 if(!S_ISREG(lst.st_mode)||lst.st_size<8||lst.st_size>LOCAL_BYTES)return -1;
 int fd=open(path,flags);if(fd<0)return -1;
 struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size!=lst.st_size){close(fd);return -1;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return -1;}
 size_t n=(size_t)st.st_size;unsigned char*data=malloc(n);if(!data){fclose(f);return -1;}
 bool ok=fread(data,1,n,f)==n&&!ferror(f);if(fclose(f))ok=false;
 int iw=0,ih=0,c=0;
 if(ok)ok=stbi_info_from_memory(data,(int)n,&iw,&ih,&c)&&iw>0&&ih>0&&iw<=(int)LOCAL_DIM&&ih<=(int)LOCAL_DIM;
 uint8_t*p=ok?stbi_load_from_memory(data,(int)n,&iw,&ih,&c,4):NULL;free(data);
 if(!p||iw<=0||ih<=0||iw>(int)LOCAL_DIM||ih>(int)LOCAL_DIM){stbi_image_free(p);return -1;}
 *out=p;*w=(unsigned)iw;*h=(unsigned)ih;return 1;
}
static void crop_image(PlzMuseumMedia*v){
 observe(v,v->crop,v->crop_w,v->crop_h,false);free(v->crop);v->crop=NULL;v->crop_w=v->crop_h=0;
 if(!v->image||v->zoom<=1)return;
 unsigned w=v->image_w/v->zoom,h=v->image_h/v->zoom;if(!w)w=1;if(!h)h=1;
 unsigned x=(v->image_w-w)*v->pan_x/100,y=(v->image_h-h)*v->pan_y/100;
 uint8_t*p=malloc((size_t)w*h*4);if(!p){v->zoom=1;return;}
 for(unsigned j=0;j<h;j++)memcpy(p+(size_t)j*w*4,v->image+((size_t)(y+j)*v->image_w+x)*4,(size_t)w*4);
 v->crop=p;v->crop_w=w;v->crop_h=h;observe(v,p,w,h,true);
}
static void open_slot(PlzMuseumMedia*v){
 free_image(v);v->zoom=1;v->pan_x=v->pan_y=50;v->filename[0]=0;
 if(!v->slot){if(!original(v))v->image_state=PLZ_MM_INVALID;return;}
 snprintf(v->filename,sizeof v->filename,"%s-%02u.png / .jpg",v->entry->id,v->slot);
 if(!*v->root){v->image_state=PLZ_MM_MISSING;return;}
 char directory[192],path[272];int n=snprintf(directory,sizeof directory,"%s/museum",v->root);
 if(n<0||(size_t)n>=sizeof directory){v->image_state=PLZ_MM_INVALID;return;}
 struct stat st;if(lstat(directory,&st)){v->image_state=errno==ENOENT?PLZ_MM_MISSING:PLZ_MM_INVALID;return;}
 if(!S_ISDIR(st.st_mode)){v->image_state=PLZ_MM_INVALID;return;}
 const char*exts[]={"png","jpg","jpeg"};
 for(unsigned i=0;i<3;i++){
  n=snprintf(path,sizeof path,"%s/%s-%02u.%s",directory,v->entry->id,v->slot,exts[i]);
  if(n<0||(size_t)n>=sizeof path){v->image_state=PLZ_MM_INVALID;return;}
  int r=read_image(path,&v->image,&v->image_w,&v->image_h);
  if(r<0){v->image_state=PLZ_MM_INVALID;return;} /* don't silently mask invalid file */
  if(r>0){snprintf(v->filename,sizeof v->filename,"%s-%02u.%s",v->entry->id,v->slot,exts[i]);v->image_state=PLZ_MM_LOCAL;observe(v,v->image,v->image_w,v->image_h,true);return;}
 }
 v->image_state=PLZ_MM_MISSING;
}
static unsigned pan(unsigned x,int delta){int n=(int)x+delta;return n<0?0:n>100?100:(unsigned)n;}
bool plz_museum_media_command(PlzMuseumMedia*v,PlzMuseumCommand c){
 if(!v||!v->active)return false;
 if(c==PLZ_MM_BACK){plz_museum_media_close(v);return false;}
 if(c==PLZ_MM_PREVIOUS_TAB||c==PLZ_MM_NEXT_TAB){
  free_image(v);v->tab=(PlzMuseumTab)((v->tab+(c==PLZ_MM_PREVIOUS_TAB?PLZ_MM_TAB_COUNT-1:1))%PLZ_MM_TAB_COUNT);
  if(v->tab==PLZ_MM_GALLERY)open_slot(v);
  return true;
 }
 if(v->tab==PLZ_MM_ARTICLE){if(c==PLZ_MM_PREVIOUS&&v->page)v->page--;if((c==PLZ_MM_NEXT||c==PLZ_MM_SELECT)&&v->page+1<v->page_count)v->page++;if(c==PLZ_MM_RESET)v->page=0;}
 else if(v->tab==PLZ_MM_GALLERY){
  if(c==PLZ_MM_PREVIOUS||c==PLZ_MM_NEXT){
   unsigned n=v->slot;if(c==PLZ_MM_PREVIOUS&&n)n--;if(c==PLZ_MM_NEXT&&n<PLZ_MUSEUM_LOCAL_SLOTS)n++;
   if(n!=v->slot){v->slot=n;open_slot(v);}
  }else if(v->image){
   unsigned z=v->zoom,x=v->pan_x,y=v->pan_y;
   if(c==PLZ_MM_ZOOM_IN&&z<3)v->zoom++;
   if(c==PLZ_MM_SELECT){v->zoom=z<3?z+1:1;if(v->zoom==1)v->pan_x=v->pan_y=50;}
   if(c==PLZ_MM_ZOOM_OUT&&z>1)v->zoom--;
   if(c==PLZ_MM_RESET){v->zoom=1;v->pan_x=v->pan_y=50;}
   if(v->zoom>1){if(c==PLZ_MM_PAN_LEFT)v->pan_x=pan(x,-25);if(c==PLZ_MM_PAN_RIGHT)v->pan_x=pan(x,25);if(c==PLZ_MM_PAN_UP)v->pan_y=pan(y,-25);if(c==PLZ_MM_PAN_DOWN)v->pan_y=pan(y,25);}
   if(z!=v->zoom||x!=v->pan_x||y!=v->pan_y)crop_image(v);
  }else if(c==PLZ_MM_RESET||c==PLZ_MM_SELECT)open_slot(v);
 }
 return true;
}
bool plz_museum_media_touch(PlzMuseumMedia*v,int x,int y){
 if(!v||!v->active)return false;
 for(unsigned i=0;i<PLZ_MM_TAB_COUNT;i++)if(hit(tabs[i],x,y)){
  if((unsigned)v->tab!=i){free_image(v);v->tab=(PlzMuseumTab)i;if(v->tab==PLZ_MM_GALLERY)open_slot(v);}return true;}
 if(hit(back,x,y))return plz_museum_media_command(v,PLZ_MM_BACK);
 if(hit(previous,x,y))return plz_museum_media_command(v,PLZ_MM_PREVIOUS);
 if(hit(next,x,y))return plz_museum_media_command(v,PLZ_MM_NEXT);
 if(hit(zoom_out,x,y))return plz_museum_media_command(v,PLZ_MM_ZOOM_OUT);
 if(hit(zoom_in,x,y))return plz_museum_media_command(v,PLZ_MM_ZOOM_IN);
 if(hit(reset,x,y))return plz_museum_media_command(v,PLZ_MM_RESET);
 if(hit(pan_l,x,y))return plz_museum_media_command(v,PLZ_MM_PAN_LEFT);
 if(hit(pan_r,x,y))return plz_museum_media_command(v,PLZ_MM_PAN_RIGHT);
 if(hit(pan_u,x,y))return plz_museum_media_command(v,PLZ_MM_PAN_UP);
 if(hit(pan_d,x,y))return plz_museum_media_command(v,PLZ_MM_PAN_DOWN);
 return true;
}
static void label(const PlzPaint*p,PlzRect r,int px,uint32_t color,const char*s){p->text(p->ctx,r,px,color,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,10,bg);p->text(p->ctx,r,19,fg,PLZ_TEXT_CENTER,s);}
static void wrap(const PlzPaint*p,const char*s,int x,int y,int width,int size,int gap,unsigned rows,uint32_t color,unsigned col){
 size_t pos=0;while(rows--&&s[pos]){
  char b[64];unsigned n=0;while(n<col&&s[pos+n])n++;
  if(n==col&&s[pos+n]){unsigned j=n;while(j&&s[pos+j-1]!=' ')j--;if(j)n=j-1;}
  memcpy(b,s+pos,n);b[n]=0;label(p,(PlzRect){x,y,width,gap},size,color,b);pos+=n;while(s[pos]==' ')pos++;y+=gap;
 }
}
void plz_museum_media_paint(const PlzMuseumMedia*v,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal){
 if(!v||!v->active||!p||!p->rect||!p->text)return;
 uint32_t bg=plz_theme_color(style,pal,PLZ_BG),surface=plz_theme_color(style,pal,PLZ_SURFACE),fg=plz_theme_color(style,pal,PLZ_TEXT),accent=plz_theme_color(style,pal,PLZ_ACCENT),muted=plz_theme_color(style,pal,PLZ_MUTED);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);label(p,(PlzRect){28,17,600,55},30,fg,"TIME CAPSULE / EXHIBIT");
 static const char*names[]={"Article","Gallery","Video"};
 for(unsigned i=0;i<PLZ_MM_TAB_COUNT;i++)button(p,tabs[i],i==(unsigned)v->tab?accent:surface,i==(unsigned)v->tab?bg:fg,names[i]);
 label(p,(PlzRect){28,82,1224,44},29,fg,v->entry->title);
 char text[100];if(strlen(v->entry->utc)==21)snprintf(text,sizeof text,"%.10s to %.10s | %s",v->entry->utc,v->entry->utc+11,plz_history_evidence_name(v->entry->evidence));else snprintf(text,sizeof text,"%.10s | %s",v->entry->utc,plz_history_evidence_name(v->entry->evidence));
 label(p,(PlzRect){28,125,1224,31},18,muted,text);
 if(v->tab==PLZ_MM_ARTICLE){
  p->rect(p->ctx,(PlzRect){28,165,804,419},18,surface);p->rect(p->ctx,(PlzRect){847,165,405,419},18,surface);
  size_t pos=v->offsets[v->page];char row[64];
  label(p,(PlzRect){49,176,763,30},20,accent,v->full_article?"EXTENDED ARTICLE":"EXHIBIT SUMMARY");
  for(unsigned i=0;i<PLZ_MUSEUM_PAGE_LINES&&v->article[pos];i++){pos=line(v->article,pos,row);label(p,(PlzRect){49,212+(int)i*28,763,28},20,fg,row);}
  label(p,(PlzRect){868,184,364,31},21,fg,"SOURCE / EVIDENCE");
  wrap(p,v->entry->url,868,226,364,18,26,8,fg,33);
  wrap(p,v->full_article?"Source-linked original prose.":"No extended article is available for this exhibit.",868,457,364,17,25,4,muted,34);
  snprintf(text,sizeof text,"%zu / %zu pages",v->page+1,v->page_count);
  button(p,previous,surface,fg,v->page?"Up Previous":"First page");button(p,next,surface,fg,v->page+1<v->page_count?"Down Next":"Last page");button(p,reset,surface,fg,"X First page");
  label(p,(PlzRect){850,618,190,26},19,muted,text);
  p->rect(p->ctx,(PlzRect){850,651,190,6},3,muted);
  if(v->page_count)p->rect(p->ctx,(PlzRect){850,651,(int)(190*(v->page+1)/v->page_count),6},3,accent);
 }else if(v->tab==PLZ_MM_GALLERY){
  p->rect(p->ctx,(PlzRect){28,165,804,419},18,surface);p->rect(p->ctx,(PlzRect){847,165,405,419},18,surface);
  if(v->image&&p->image){
   const uint8_t*data=v->crop?v->crop:v->image;unsigned w=v->crop?v->crop_w:v->image_w,h=v->crop?v->crop_h:v->image_h;
   unsigned dw=770,dh=385;if((uint64_t)dw*h>(uint64_t)dh*w)dw=dh*w/h;else dh=dw*h/w;
   if(!dw)dw=1;
   if(!dh)dh=1;
   p->image(p->ctx,(PlzRect){45+(770-(int)dw)/2,182+(385-(int)dh)/2,(int)dw,(int)dh},10,data,w,h);
  }else{
   const char*missing=v->image_state==PLZ_MM_MISSING?"No user image in this slot":"Image unavailable or rejected";
   label(p,(PlzRect){60,298,740,42},28,fg,missing);
   label(p,(PlzRect){60,345,740,40},20,muted,"PNG/JPEG only, at most 512 KiB and 1024 x 1024.");
  }
  label(p,(PlzRect){868,180,364,31},21,fg,v->slot?"USER-PLACED IMAGE":"ORIGINAL ILLUSTRATION");
  wrap(p,v->slot?"Rights and historical authenticity unverified. Only use images you own or may lawfully show.":"Conceptual museum artwork; not an archival photograph or historical evidence.",868,219,364,18,25,5,fg,32);
  if(v->slot)wrap(p,v->filename,868,344,364,17,24,2,muted,33);
  else label(p,(PlzRect){868,344,364,25},17,muted,"Plaza-NX2 original / ISC");
  if(v->zoom>1&&v->image){button(p,pan_l,surface,fg,"Left");button(p,pan_r,surface,fg,"Right");button(p,pan_u,surface,fg,"Up");button(p,pan_d,surface,fg,"Down");}
  else label(p,(PlzRect){868,429,364,35},17,muted,v->image?"A / + Zoom in to pan.":"A Retry this image slot.");
  snprintf(text,sizeof text,"%u / 4 slots | %ux",v->slot+1,v->zoom);
  button(p,previous,surface,fg,v->slot?"ZL Prev":"First image");button(p,next,surface,fg,v->slot<PLZ_MUSEUM_LOCAL_SLOTS?"ZR Next":"Last image");if(v->image){button(p,zoom_out,surface,fg,"- Zoom");button(p,zoom_in,surface,fg,"+ Zoom");}button(p,reset,surface,fg,v->image?"X Fit":"A Retry");
  label(p,(PlzRect){850,628,190,26},19,muted,text);
 }else{
  p->rect(p->ctx,(PlzRect){28,165,1224,419},18,surface);
  p->text(p->ctx,(PlzRect){68,288,1144,55},29,fg,PLZ_TEXT_CENTER,"Video playback is unavailable in this build");
  p->text(p->ctx,(PlzRect){68,350,1144,45},19,muted,PLZ_TEXT_CENTER,"No video decoder, video downloads or licensed archive videos are bundled.");
 }
 button(p,back,surface,fg,"B Exhibits");
 const char*hints=v->tab==PLZ_MM_ARTICLE?"L/R Tabs | D-pad / Stick Page | A Next | X First | B Back":v->tab==PLZ_MM_GALLERY?(!v->image?"L/R Tabs | D-pad / Stick or ZL/ZR Image | A Retry | B Back":v->zoom>1?"L/R Tabs | D-pad / Stick Pan | ZL/ZR Image | A or +/- Zoom | X Fit | B Back":"L/R Tabs | D-pad / Stick or ZL/ZR Image | A or + Zoom / retry | X Fit | B Back"):"L/R Tabs | B Back | Video unavailable offline";
 p->text(p->ctx,(PlzRect){28,680,1224,28},17,muted,PLZ_TEXT_CENTER,hints);
}
