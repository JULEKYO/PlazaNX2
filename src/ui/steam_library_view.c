/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "steam_library_view.h"
#include "official_login_qr.h"
#include "../core/config_replace.h"
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <time.h>
#define PAGE 9u
static unsigned char fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+32):c;}
static bool contains(const char*s,const char*q){if(!*q)return true;for(;*s;s++){size_t i=0;while(q[i]&&s[i]&&fold((unsigned char)s[i])==fold((unsigned char)q[i]))i++;if(!q[i])return true;}return false;}
static bool number(const unsigned char*s,size_t n,uint32_t*out,bool zero){
 if(!n||n>10||(n>1&&s[0]=='0'))return false;
 uint64_t v=0;for(size_t i=0;i<n;i++){if(s[i]<'0'||s[i]>'9')return false;v=v*10+s[i]-'0';if(v>UINT32_MAX)return false;}
 if(!v&&!zero)return false;
 *out=(uint32_t)v;return true;
}
static bool timestamp(const unsigned char*s,size_t n){
 if(n!=20||s[4]!='-'||s[7]!='-'||s[10]!='T'||s[13]!=':'||s[16]!=':'||s[19]!='Z')return false;
 for(size_t i=0;i<n;i++)if(i!=4&&i!=7&&i!=10&&i!=13&&i!=16&&i!=19&&(s[i]<'0'||s[i]>'9'))return false;
 unsigned yr=(s[0]-'0')*1000+(s[1]-'0')*100+(s[2]-'0')*10+s[3]-'0',mo=(s[5]-'0')*10+s[6]-'0',day=(s[8]-'0')*10+s[9]-'0';
 unsigned hh=(s[11]-'0')*10+s[12]-'0',mm=(s[14]-'0')*10+s[15]-'0',ss=(s[17]-'0')*10+s[18]-'0';
 static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 return yr>=1970&&mo>0&&mo<=12&&day>0&&day<=days[mo-1]+(mo==2&&yr%4==0&&(yr%100!=0||yr%400==0))&&hh<24&&mm<60&&ss<60;
}
static bool title_ok(const unsigned char*s,size_t n){
 bool visible=false;
 if(!n||n>PLZ_STEAM_TITLE_BYTES)return false;
 for(size_t i=0;i<n;){
  uint32_t cp=s[i++],min=0;unsigned extra=0;
  if(cp>=0xc2&&cp<=0xdf){cp&=31;extra=1;min=0x80;}
  else if(cp>=0xe0&&cp<=0xef){cp&=15;extra=2;min=0x800;}
  else if(cp>=0xf0&&cp<=0xf4){cp&=7;extra=3;min=0x10000;}
  else if(cp>=0x80)return false;
  if(extra>n-i)return false;
  for(unsigned j=0;j<extra;j++){unsigned char b=s[i++];if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}
  if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||cp<32||(cp>=0x7f&&cp<=0x9f)||(cp>=0x200b&&cp<=0x200f)||(cp>=0x2028&&cp<=0x202e)||(cp>=0x2060&&cp<=0x206f)||cp==0xfeff)return false;
  if(cp!=' '&&cp!=0xa0)visible=true;
 }
 return visible;
}
static int compare(const void*a,const void*b){const PlzSteamRecord*x=a,*y=b;const unsigned char*s=(const unsigned char*)x->title,*t=(const unsigned char*)y->title;while(*s&&*t&&fold(*s)==fold(*t)){s++;t++;}int diff=(int)fold(*s)-(int)fold(*t);return diff?diff:x->appid<y->appid?-1:x->appid>y->appid;}
static bool next_line(const unsigned char**p,const unsigned char*end,const unsigned char**line,size_t*n){const unsigned char*q=memchr(*p,'\n',(size_t)(end-*p));if(!q)return false;*line=*p;*n=(size_t)(q-*p);*p=q+1;return true;}
bool plz_steam_snapshot_parse(const unsigned char*bytes,size_t n,PlzSteamSnapshot*out){
 if(!bytes||!out||!n||n>PLZ_STEAM_MAX_BYTES)return false;
 memset(out,0,sizeof*out);const unsigned char*p=bytes,*end=bytes+n,*line;size_t len;uint32_t count;
 if(!next_line(&p,end,&line,&len)||len!=9||memcmp(line,"PLZSTEAM1",9)||!next_line(&p,end,&line,&len)||!timestamp(line,len))goto bad;
 memcpy(out->exported_utc,line,20);
 if(!next_line(&p,end,&line,&len)||!number(line,len,&count,true)||count>PLZ_STEAM_MAX_RECORDS)goto bad;
 for(size_t j=0;j<count;j++){
  if(!next_line(&p,end,&line,&len))goto bad;
  const unsigned char*tab=memchr(line,'\t',len);uint32_t id;
  if(!tab||!number(line,(size_t)(tab-line),&id,false)||!title_ok(tab+1,len-(size_t)(tab+1-line)))goto bad;
  for(size_t k=0;k<j;k++)if(out->record[k].appid==id)goto bad;
  out->record[j].appid=id;memcpy(out->record[j].title,tab+1,len-(size_t)(tab+1-line));
 }
 if(p!=end)goto bad;
 out->count=count;qsort(out->record,out->count,sizeof out->record[0],compare);return true;
 bad:memset(out,0,sizeof*out);return false;
}
static bool same(const struct stat*a,const struct stat*b){return a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mtime==b->st_mtime&&S_ISREG(b->st_mode);}
PlzSteamResult plz_steam_snapshot_load(const char*root,PlzSteamSnapshot*out){
 if(!root||!*root||!out)return PLZ_STEAM_IO;
 char path[1200];size_t rn=strlen(root);int n=snprintf(path,sizeof path,"%s%s%s",root,root[rn-1]=='/'?"":"/",PLZ_STEAM_FILENAME);
 if(n<0||(size_t)n>=sizeof path)return PLZ_STEAM_IO;
 size_t start=rn+(root[rn-1]=='/'?0:1);
 for(char*q=path+start;*q;q++)if(*q=='/'){*q=0;struct stat st;int rc=plz_config_stat(path,&st);*q='/';if(rc)return errno==ENOENT?PLZ_STEAM_MISSING:PLZ_STEAM_IO;if(!S_ISDIR(st.st_mode))return PLZ_STEAM_INVALID;}
 struct stat before,opened,after;if(plz_config_stat(path,&before))return errno==ENOENT?PLZ_STEAM_MISSING:PLZ_STEAM_IO;
 if(!S_ISREG(before.st_mode)||before.st_size<=0||before.st_size>PLZ_STEAM_MAX_BYTES)return PLZ_STEAM_INVALID;
 int flags=O_RDONLY;
#ifndef __SWITCH__
 #ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
 #endif
 #ifdef O_NONBLOCK
 flags|=O_NONBLOCK;
 #endif
#endif
 int fd=open(path,flags);if(fd<0)return PLZ_STEAM_IO;
 if(fstat(fd,&opened)||!same(&before,&opened)){close(fd);return PLZ_STEAM_INVALID;}
 size_t len=(size_t)opened.st_size;unsigned char*bytes=malloc(len);if(!bytes){close(fd);return PLZ_STEAM_IO;}
 size_t at=0;while(at<len){ssize_t got=read(fd,bytes+at,len-at);if(got<0&&errno==EINTR)continue;if(got<=0)break;at+=(size_t)got;}
 bool ok=at==len&&!fstat(fd,&after)&&same(&opened,&after);if(close(fd))ok=false;
 PlzSteamResult r=!ok?PLZ_STEAM_IO:plz_steam_snapshot_parse(bytes,len,out)?PLZ_STEAM_READY:PLZ_STEAM_INVALID;free(bytes);return r;
}
#include "icon_decode.h"
#include "../../third_party/stb/stb_image.h"
/* One nine-title page. The worker owns its input and result until joined.
   Scrolling changes only the desired IDs, never a buffer being decoded. */
typedef struct {uint8_t rgba[460*215*4];unsigned w,h;} SteamBanner;
struct PlzSteamArt {
 Thread thread;
 Mutex lock;
 bool running,done,stop;
 char root[1024];
 uint32_t ids[PAGE];
 PlzIcon icons[PAGE];
 SteamBanner wide[PAGE];
};
/* Normalize the optional wide desktop cache image independently of portrait covers. */
static void banner_decode(const uint8_t*data,size_t size,SteamBanner*out){
 unsigned w,h;
 if(!plz_icon_dimensions(data,size,&w,&h)||w<128||h<60||w<2*h||w*4>9*h)return;
 int width,height,channels;
 uint8_t*src=stbi_load_from_memory(data,(int)size,&width,&height,&channels,4);
 if(!src)return;
 if((unsigned)width==w&&(unsigned)height==h){
  for(unsigned y=0;y<215;y++)for(unsigned x=0;x<460;x++)
   memcpy(out->rgba+(y*460+x)*4,src+((y*h/215)*w+x*w/460)*4,4);
  out->w=460;out->h=215;
 }
 stbi_image_free(src);
}
static void read_cover(const char*root,uint32_t id,PlzIcon*icon,SteamBanner*banner){
 char file[1200];struct stat before,opened,after;
 size_t len=strlen(root);
 int n=snprintf(file,sizeof file,"%s%sswitch/Plaza-NX2/steam-covers/%" PRIu32 "%s.jpg",root,root[len-1]=='/'?"":"/",id,banner?"-wide":"");
 if(n<0||(size_t)n>=sizeof file)return;
 for(char*s=file+len+(root[len-1]=='/'?0:1);*s;s++)if(*s=='/'){
  *s=0;int err=plz_config_stat(file,&before);*s='/';
  if(err||!S_ISDIR(before.st_mode))return;
 }
 if(plz_config_stat(file,&before)||!S_ISREG(before.st_mode)||before.st_size<8||before.st_size>262144)return;
 int flags=O_RDONLY;
#ifndef __SWITCH__
 #ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
 #endif
 #ifdef O_NONBLOCK
 flags|=O_NONBLOCK;
 #endif
#endif
 int fd=open(file,flags);
 if(fd<0)return;
 if(fstat(fd,&opened)||!same(&before,&opened)){close(fd);return;}
 size_t size=(size_t)opened.st_size,at=0;
 uint8_t*data=malloc(size);
 while(data&&at<size){
  ssize_t got=read(fd,data+at,size-at);
  if(got<0&&errno==EINTR)continue;
  if(got<=0)break;
  at+=(size_t)got;
 }
 bool ok=at==size&&!fstat(fd,&after)&&same(&opened,&after);
 if(close(fd))ok=false;
 if(ok&&data[0]==0xff&&data[1]==0xd8){
  if(banner)banner_decode(data,size,banner);else plz_icon_decode(data,size,icon);
 }
 free(data);
}
static void cover_work(void*ctx){
 PlzSteamArt*a=ctx;
 for(unsigned i=0;i<PAGE&&a->ids[i];i++){
  mutexLock(&a->lock);bool stop=a->stop;mutexUnlock(&a->lock);
  if(stop)break;
  read_cover(a->root,a->ids[i],&a->icons[i],NULL);
  read_cover(a->root,a->ids[i],NULL,&a->wide[i]);
 }
 mutexLock(&a->lock);a->done=true;mutexUnlock(&a->lock);
}
static void discard_art(PlzSteamView*v){
 PlzSteamArt*a=v->art;
 if(!a)return;
 if(a->running){
  mutexLock(&a->lock);a->stop=true;mutexUnlock(&a->lock);
  threadWaitForExit(&a->thread);threadClose(&a->thread);
 }
 free(a);v->art=NULL;
}
static void update_art(PlzSteamView*v){
 if(!v->snapshot||!v->count||v->keyboard||v->art_unavailable)return;
 if(!v->art){
  v->art=calloc(1,sizeof *v->art);
  if(!v->art){v->art_unavailable=true;return;}
  strcpy(v->art->root,v->root);mutexInit(&v->art->lock);
 }
 PlzSteamArt*a=v->art;
 if(a->running){
  mutexLock(&a->lock);bool done=a->done;mutexUnlock(&a->lock);
  if(!done)return;
  threadWaitForExit(&a->thread);threadClose(&a->thread);a->running=false;
 }
 size_t base=v->selected/PAGE*PAGE;
 uint32_t ids[PAGE]={0};
 for(unsigned i=0;i<PAGE&&base+i<v->count;i++)ids[i]=v->snapshot->record[v->filtered[base+i]].appid;
 if(!memcmp(ids,a->ids,sizeof ids))return;
 memcpy(a->ids,ids,sizeof ids);
 for(unsigned i=0;i<PAGE;i++)a->wide[i].w=a->wide[i].h=a->icons[i].w=a->icons[i].h=0;
 a->done=false;
 if(R_FAILED(threadCreate(&a->thread,cover_work,a,NULL,0x40000,0x2e,-2)))return;
 if(R_FAILED(threadStart(&a->thread))){threadClose(&a->thread);return;}
 a->running=true;
}
static const PlzIcon*cover(const PlzSteamView*v,uint32_t id){
 const PlzSteamArt*a=v->art;
 if(a&&!a->running)for(unsigned i=0;i<PAGE;i++)if(a->ids[i]==id&&a->icons[i].w)return &a->icons[i];
 return NULL;
}

struct PlzSteamWorker {Thread thread;Mutex lock;bool done;char root[1024];PlzSteamSnapshot*data;PlzSteamResult result;};
static void work(void*arg){PlzSteamWorker*w=arg;PlzSteamSnapshot*d=calloc(1,sizeof*d);PlzSteamResult r=d?plz_steam_snapshot_load(w->root,d):PLZ_STEAM_IO;mutexLock(&w->lock);w->data=d;w->result=r;w->done=true;mutexUnlock(&w->lock);}
static void free_worker(PlzSteamView*v){if(v->worker){threadWaitForExit(&v->worker->thread);threadClose(&v->worker->thread);free(v->worker->data);free(v->worker);v->worker=NULL;}}
static void reload(PlzSteamView*v){
 if(v->worker)return;
 discard_art(v);v->art_unavailable=false;
 free(v->snapshot);v->snapshot=NULL;v->count=v->selected=0;v->detail=v->keyboard=false;v->cancelled=false;
 PlzSteamWorker*w=calloc(1,sizeof*w);if(!w){v->result=PLZ_STEAM_IO;return;}strcpy(w->root,v->root);mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,work,w,NULL,0x20000,0x2e,-2))){free(w);v->result=PLZ_STEAM_IO;return;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);v->result=PLZ_STEAM_IO;return;}
 v->worker=w;v->result=PLZ_STEAM_READING;
}
static unsigned category(const char*s){unsigned char c=fold((unsigned char)*s);return c>='a'&&c<='f'?1:c>='g'&&c<='l'?2:c>='m'&&c<='r'?3:c>='s'&&c<='z'?4:5;}
static void filter(PlzSteamView*v){
 v->count=0;v->selected=0;if(!v->snapshot)return;
 for(size_t j=0;j<v->snapshot->count;j++){PlzSteamRecord*r=&v->snapshot->record[j];char id[16];snprintf(id,sizeof id,"%" PRIu32,r->appid);if((!v->category||category(r->title)==v->category)&&(contains(r->title,v->query)||contains(id,v->query)))v->filtered[v->count++]=j;}
}
bool plz_steam_view_open(PlzSteamView*v,const char*root){if(!v||v->active||!root||!*root||strlen(root)>=sizeof v->root)return false;memset(v,0,sizeof*v);strcpy(v->root,root);v->active=true;return true;}
void plz_steam_view_close(PlzSteamView*v){if(!v)return;free_worker(v);discard_art(v);free(v->snapshot);memset(v,0,sizeof*v);}
void plz_steam_view_tick(PlzSteamView*v){
 if(!v)return;
 if(!v->worker){update_art(v);return;}
 PlzSteamWorker*w=v->worker;mutexLock(&w->lock);bool done=w->done;
 if(done){v->result=w->result;if(w->result==PLZ_STEAM_READY&&!v->cancelled){v->snapshot=w->data;w->data=NULL;}}
 mutexUnlock(&w->lock);if(!done)return;
 free_worker(v);if(v->cancelled){plz_steam_view_close(v);return;}filter(v);update_art(v);
}
static const char*const keys[]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9","Space","-","Clear","Delete","Done"};
static const char*const cats[]={"All titles","A-F","G-L","M-R","S-Z","0-9 / Other"};
static void key_accept(PlzSteamView*v){size_t n=strlen(v->query);if(v->key==40){v->keyboard=false;return;}if(v->key==38)v->query[0]=0;else if(v->key==39){if(n)v->query[n-1]=0;}else if(n+1<sizeof v->query){v->query[n]=v->key==36?' ':keys[v->key][0];v->query[n+1]=0;}filter(v);}
static size_t movement(size_t x,int delta,size_t n){if(!n)return 0;int t=(int)x+delta;return t<0?0:(size_t)t>=n?n-1:(size_t)t;}
void plz_steam_view_command(PlzSteamView*v,PlzSteamCommand c){
 if(!v||!v->active)return;
 if(v->official_help){if(c==PLZ_STEAM_BACK)v->official_help=false;return;}
 if(v->worker){if(c==PLZ_STEAM_BACK)v->cancelled=true;return;}
 if(v->keyboard){switch(c){case PLZ_STEAM_ACCEPT:key_accept(v);break;case PLZ_STEAM_BACK:case PLZ_STEAM_SEARCH:v->keyboard=false;break;case PLZ_STEAM_LEFT:v->key=(unsigned)movement(v->key,-1,41);break;case PLZ_STEAM_RIGHT:v->key=(unsigned)movement(v->key,1,41);break;case PLZ_STEAM_UP:v->key=(unsigned)movement(v->key,-7,41);break;case PLZ_STEAM_DOWN:v->key=(unsigned)movement(v->key,7,41);break;default:break;}return;}
 if(v->detail){if(c==PLZ_STEAM_BACK||c==PLZ_STEAM_ACCEPT)v->detail=false;return;}
 switch(c){case PLZ_STEAM_LINK_HELP:v->official_help=true;break;case PLZ_STEAM_BACK:plz_steam_view_close(v);break;case PLZ_STEAM_REFRESH:reload(v);break;case PLZ_STEAM_SEARCH:if(v->snapshot){v->keyboard=true;v->key=0;}break;case PLZ_STEAM_CATEGORY:v->category=(v->category+1)%6;filter(v);break;case PLZ_STEAM_ACCEPT:if(v->count)v->detail=true;else if(v->result!=PLZ_STEAM_READY)reload(v);break;case PLZ_STEAM_UP:v->selected=movement(v->selected,-5,v->count);break;case PLZ_STEAM_DOWN:v->selected=movement(v->selected,5,v->count);break;case PLZ_STEAM_LEFT:v->selected=movement(v->selected,-1,v->count);break;case PLZ_STEAM_RIGHT:v->selected=movement(v->selected,1,v->count);break;case PLZ_STEAM_PREV:v->selected=movement(v->selected,-(int)PAGE,v->count);break;case PLZ_STEAM_NEXT:v->selected=movement(v->selected,PAGE,v->count);break;default:break;}
}
static PlzRect box(unsigned j){
 if(!j)return (PlzRect){48,90,522,244};
 if(j<5)return (PlzRect){583+(int)(j-1)*165,93,157,236};
 return (PlzRect){48+299*(int)(j-5),478,286,162};
}
static PlzRect cat(unsigned j){return (PlzRect){315+(int)j*110,401,106,38};}
static PlzRect keybox(unsigned j){return (PlzRect){60+(int)(j%7)*167,293+(int)(j/7)*55,155,47};}
static const PlzRect back={1122,667,150,51},refresh={710,667,151,51},help={238,667,203,51},
 search={930,4,125,48},prev={478,667,87,51},next={569,667,110,51},menu={20,667,193,51},accept={882,667,230,51};
static size_t available(const PlzSteamView*v){
 size_t n=v->count-v->selected/PAGE*PAGE;
 return n<PAGE?n:PAGE;
}
static size_t carousel(const PlzSteamView*v,unsigned offset){
 size_t start=v->selected/PAGE*PAGE;
 return start+(v->selected-start+offset)%available(v);
}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_steam_view_touch(PlzSteamView*v,int x,int y){
 if(!v||!v->active)return;
 if(v->official_help){if(plz_login_page_hit_back(x,y))v->official_help=false;return;}
 if(hit(back,x,y)){plz_steam_view_command(v,PLZ_STEAM_BACK);return;}
 if(v->worker||v->detail)return;
 if(v->keyboard){for(unsigned j=0;j<41;j++)if(hit(keybox(j),x,y)){v->key=j;key_accept(v);return;}return;}
 if(v->snapshot&&hit(accept,x,y)){plz_steam_view_command(v,PLZ_STEAM_ACCEPT);return;}
 if(hit(menu,x,y)&&v->snapshot){plz_steam_view_command(v,PLZ_STEAM_CATEGORY);return;}
 if(hit(help,x,y)){v->official_help=true;return;}
 if(hit(refresh,x,y)){reload(v);return;}
 if(hit(search,x,y)){plz_steam_view_command(v,PLZ_STEAM_SEARCH);return;}
 for(unsigned j=0;j<6;j++)if(hit(cat(j),x,y)){v->category=j;filter(v);return;}
 if(hit(prev,x,y)){plz_steam_view_command(v,PLZ_STEAM_PREV);return;}if(hit(next,x,y)){plz_steam_view_command(v,PLZ_STEAM_NEXT);return;}
 if(!v->snapshot)return;
 if(v->count&&available(v)<=5){
  const PlzSteamCommand actions[]={PLZ_STEAM_SEARCH,PLZ_STEAM_REFRESH,PLZ_STEAM_LINK_HELP,PLZ_STEAM_ACCEPT};
  for(unsigned i=0;i<4;i++)if(y<598&&hit(box(5+i),x,y)){plz_steam_view_command(v,actions[i]);return;}
 }
 for(unsigned i=0;i<available(v);i++)if(hit(box(i),x,y)){
  v->selected=carousel(v,i);v->detail=i==0;return;
 }
}
#include "showcase/deck.inc"
#include "showcase/paint.h"
static unsigned tint(const PlzSteamView*v,const PlzSteamRecord*r){
 const PlzIcon*img=r?cover(v,r->appid):NULL;
 if(!img)return 0x214a69;
 unsigned long red=0,green=0,blue=0,n=0;
 for(unsigned i=0;i<img->w*img->h;i+=113){
  const uint8_t*q=img->rgba+i*4;red+=q[0];green+=q[1];blue+=q[2];n++;
 }
 return shade(0x163657,((red/n)<<16)|((green/n)<<8)|(blue/n),50);
}
static void poster(const PlzSteamView*v,const PlzPaint*p,const PlzSteamRecord*r,PlzRect q,bool focus){
 const PlzIcon*img=cover(v,r->appid);
 int x=q.x,y=q.y;
 if(focus){
  fill(p,x-7,y-7,q.w+14,q.h+14,4,0xffffff);
  fill(p,x-4,y-4,q.w+8,q.h+8,2,0x10171f);
 }
 if(img&&p->image){
  fill(p,x,y,q.w,q.h,0,0x10171f);
  p->image(p->ctx,q,0,img->rgba,img->w,img->h);
  return;
 }
 static const unsigned inks[]={0x266d98,0x685487,0xa54a3e,0x2a766c,0x4165a0,0x805038};
 unsigned c=inks[(r->appid/10+r->appid)%6];
 wash(p,x,y,q.w,q.h,c,0x121e30);
 char monogram[5]={0};
 unsigned char lead=(unsigned char)r->title[0];
 size_t multibyte=lead<128?1:lead<224?2:lead<240?3:4;
 memcpy(monogram,r->title,multibyte);
 for(int j=0;j<4;j++)fill(p,x+17,y+18+j*6,36+j*10,3,0,shade(c,0xffffff,60+j*28));
 type(p,x+14,y+50,q.w-27,108,82,0xffffff,monogram);
 type(p,x+14,y+q.h-86,q.w-24,38,19,0xffffff,r->title);
 char id[30];snprintf(id,sizeof id,"AppID %" PRIu32,r->appid);
 type(p,x+14,y+q.h-46,q.w-24,30,16,0xc0d3e2,id);
}
/* Image dimensions stay bounded, and the worker only reads the visible page. */
static const SteamBanner*wide(const PlzSteamView*v,uint32_t id){
 const PlzSteamArt*a=v->art;
 if(a&&!a->running)for(unsigned i=0;i<PAGE;i++)if(a->ids[i]==id&&a->wide[i].w)return &a->wide[i];
 return NULL;
}
static void landscape(const PlzSteamView*v,const PlzPaint*p,const PlzSteamRecord*r,PlzRect q,bool focus){
 const SteamBanner*w=wide(v,r->appid);const PlzIcon*im=cover(v,r->appid);
 int h=q.w*215/460;
 if(focus){
  fill(p,q.x-4,q.y-4,q.w+8,h+8,2,0xe7f5ff);
  fill(p,q.x-2,q.y-2,q.w+4,h+4,0,0x0b121e);
 }
 if(w&&p->image){
  p->image(p->ctx,(PlzRect){q.x,q.y,q.w,h},0,w->rgba,w->w,w->h);
 }else{
  unsigned col=tint(v,r);
  wash(p,q.x,q.y,q.w,h,col,0x0e1a2b);
  int margin=14;
  if(im&&p->image){
   p->image(p->ctx,(PlzRect){q.x,q.y,h*2/3,h},0,im->rgba,im->w,im->h);
   margin+=h*2/3;
  }
  type(p,q.x+margin,q.y+h/2-26,q.w-margin-12,50,focus?29:19,0xffffff,r->title);
 }
 if(focus){
  fill(p,q.x+q.w-42,q.y+h-36,34,29,6,0x101923);
  symbol(p,ART_DEVICE_GAMEPAD_2,q.x+q.w-38,q.y+h-34,26,0xffffff);
 }else{
  fill(p,q.x,q.y+h,q.w,q.h-h,0,0x263645);
  type(p,q.x+10,q.y+h,q.w-20,q.h-h,16,0xe2ebf5,r->title);
 }
}
static void big_picture(const PlzSteamView*v,const PlzPaint*p,const PlzSteamRecord*item){
 const unsigned white=0xf5f9ff,grey=0xc6d4df,ink=0x0a1018;
 char b[160];
 const SteamBanner*art=item?wide(v,item->appid):NULL;
 fill(p,0,0,1280,720,0,0x192735);
 if(art&&p->image&&art->w&&art->h){
  /* Small, dimmed copy behind the rail. The image callback scales it. */
  static unsigned char backdrop[64*20*4];
  for(unsigned y=0;y<20;y++)for(unsigned x=0;x<64;x++){
   const unsigned char*s=art->rgba+4*((y*art->h/20)*art->w+x*art->w/64);
   unsigned a=y<8?26:((20-y)*26/12);
   unsigned c=shade(0x192735,((unsigned)s[0]<<16)|((unsigned)s[1]<<8)|s[2],a);
   unsigned char*d=backdrop+4*(y*64+x);d[0]=c>>16;d[1]=c>>8;d[2]=c;d[3]=255;
  }
  p->image(p->ctx,(PlzRect){0,0,1280,400},0,backdrop,64,20);
 }
 type(p,48,35,819,40,26,white,*v->query?v->query:"Your Games");
 symbol(p,ART_SEARCH,1006,16,23,white);
 symbol(p,ART_DEVICE_DESKTOP,1055,16,24,grey);
 struct tm local;time_t now=time(NULL);
 if(now!=(time_t)-1&&localtime_r(&now,&local))strftime(b,sizeof b,"%H:%M",&local);
 else strcpy(b,"--:--");
 center(p,(PlzRect){1088,7,90,40},20,white,b);
 symbol(p,ART_BRAND_STEAM,1190,9,37,white);
 if(item){
  landscape(v,p,item,box(0),true);
  for(unsigned j=1;j<available(v);j++){
   const PlzSteamRecord*r=&v->snapshot->record[v->filtered[carousel(v,j)]];
   if(j<5)poster(v,p,r,box(j),false);
   else landscape(v,p,r,box(j),false);
  }
  type(p,48,341,1065,32,23,white,item->title);
  snprintf(b,sizeof b,"PC LIBRARY    /    %.10s    /    APPID %" PRIu32,v->snapshot->exported_utc,item->appid);
  type(p,49,372,890,23,14,grey,b);
  snprintf(b,sizeof b,"%zu / %zu",v->selected+1,v->count);
  p->text(p->ctx,(PlzRect){1040,344,195,34},17,grey,PLZ_TEXT_RIGHT,b);
  if(available(v)>5)type(p,48,449,530,24,15,0xabc7da,"MORE FROM YOUR LIBRARY");
 }else{
  center(p,(PlzRect){60,177,1160,71},33,white,"No matching titles");
  center(p,(PlzRect){60,256,1160,52},21,grey,"Y   Edit search         -   Change group");
 }
 for(unsigned i=0;i<6;i++){
  PlzRect t=cat(i);bool on=i==v->category;
  if(on)p->rect(p->ctx,t,20,0x405264);
  center(p,t,16,on?white:grey,cats[i]);
 }
 if(item&&available(v)<=5){
  const char*actions[]={"Search library","Reload export","Sign-in help","Game details"};
  for(unsigned j=0;j<4;j++){
   PlzRect q=box(5+j);
   fill(p,q.x,q.y,q.w,120,5,0x243849);
   const unsigned glyphs4[]={ART_SEARCH,ART_FILE_IMPORT,ART_BRAND_STEAM,ART_DEVICE_GAMEPAD_2};
   symbol(p,glyphs4[j],q.x+q.w/2-19,q.y+19,38,0xc0dfef);
   center(p,(PlzRect){q.x,q.y+67,q.w,36},20,white,actions[j]);
  }
 }
 fill(p,0,666,1280,54,0,0x06090e);
 fill(p,36,679,92,28,14,white);
 center(p,(PlzRect){36,679,92,28},16,ink,"STEAM");
 type(p,139,673,84,38,16,white,"FILTER");
 center(p,help,16,grey,"+   SIGN-IN HELP");
 center(p,prev,16,grey,"L  PREV");center(p,next,16,grey,"R  NEXT");
 cue(p,719,678,151,"X","RELOAD",white,ink,white);
 cue(p,933,678,155,"A","SELECT",white,ink,white);
 cue(p,1126,678,149,"B","BACK",white,ink,white);
}

void plz_steam_view_paint(const PlzSteamView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!v->active||!p||!p->text||!p->rect)return;
 if(v->official_help){plz_login_page_paint(p,true,st,pal);return;}
 const unsigned ink=0x101925,white=0xf5f9ff,grey=0xb6c9d8,blue=0x86d6ff;
 const PlzSteamRecord*item=v->snapshot&&v->selected<v->count?&v->snapshot->record[v->filtered[v->selected]]:NULL;
 if(v->snapshot&&!v->keyboard&&!v->detail){big_picture(v,p,item);return;}
 char b[192];
 unsigned accent=tint(v,item);
 wash(p,0,0,1280,470,accent,ink);
 fill(p,0,470,1280,250,0,ink);
 symbol(p,ART_BRAND_STEAM,58,28,43,white);
 type(p,119,19,129,58,29,white,"STEAM");
 fill(p,252,31,1,35,0,grey);
 type(p,274,19,414,58,30,white,"Library");
 if(v->snapshot&&!v->detail){
  fill(p,797,23,425,54,5,white);
  symbol(p,ART_SEARCH,813,37,26,v->keyboard?ink:grey);
  type(p,856,26,349,47,20,v->keyboard?ink:white,*v->query?v->query:"Y    Search title or AppID");
 }
 if(v->keyboard){
  type(p,59,131,1100,45,28,white,"Search library");
  snprintf(b,sizeof b,"%zu matches",v->count);
  type(p,59,191,195,36,21,blue,b);
  if(item)type(p,267,191,934,36,21,white,item->title);
  for(unsigned i=0;i<41;i++){
   bool sel=i==v->key;PlzRect k=keybox(i);
   p->rect(p->ctx,k,4,sel?white:0x263e55);center(p,k,22,sel?ink:white,keys[i]);
  }
 }else if(v->detail&&item){
  poster(v,p,item,(PlzRect){59,140,278,417},false);
  type(p,396,158,810,34,19,blue,"STEAM   /   PC LIBRARY");
  type(p,394,208,814,71,43,white,item->title);
  snprintf(b,sizeof b,"AppID %" PRIu32 "    /    %.10s   %.5s UTC",item->appid,v->snapshot->exported_utc,v->snapshot->exported_utc+11);
  type(p,395,289,810,45,22,grey,b);
  type(p,395,380,810,39,22,white,"This title appears in your local PC export.");
  type(p,395,426,810,39,20,grey,"Installation and ownership may have changed.");
  type(p,395,469,810,39,20,grey,"This view cannot launch or stream PC games.");
 }else{
  const char*state=v->worker?(v->cancelled?"Closing library...":"Reading PC library..."):
   v->result==PLZ_STEAM_MISSING?"Export file missing":v->result==PLZ_STEAM_INVALID?"Invalid export file":
   v->result==PLZ_STEAM_IO?"Could not read the export":"Your PC library";
  symbol(p,ART_FILE_IMPORT,62,185,69,blue);
  type(p,58,270,1150,80,54,white,state);
  type(p,62,360,1140,46,24,grey,"Copy your desktop export to the SD card, then press X to load it.");
  type(p,62,414,1140,45,23,blue,PLZ_STEAM_FILENAME);
  type(p,62,491,1140,43,20,grey,"Local catalog only. No account connection or game streaming.");
 }
 fill(p,0,640,1280,80,0,0x09111a);
 if(!v->detail&&!v->keyboard&&!v->worker){
  cue(p,718,672,183,"X",v->snapshot?"Reload":"Load export",white,ink,white);
  cue(p,247,672,247,"+","Sign-in help",white,ink,white);
  if(v->snapshot)cue(p,469,664,210,"-","Title group",white,ink,white);
 }
 if(v->keyboard)cue(p,56,664,229,"Y","Hide keyboard",white,ink,white);
 if((item&&!v->detail)||v->keyboard)cue(p,953,664,156,"A",v->keyboard?"Type":"Details",white,ink,white);
 cue(p,1124,672,136,"B","Back",white,ink,white);
}
