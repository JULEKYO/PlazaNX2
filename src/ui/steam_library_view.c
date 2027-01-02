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
#define PAGE 6u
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
struct PlzSteamWorker {Thread thread;Mutex lock;bool done;char root[1024];PlzSteamSnapshot*data;PlzSteamResult result;};
static void work(void*arg){PlzSteamWorker*w=arg;PlzSteamSnapshot*d=calloc(1,sizeof*d);PlzSteamResult r=d?plz_steam_snapshot_load(w->root,d):PLZ_STEAM_IO;mutexLock(&w->lock);w->data=d;w->result=r;w->done=true;mutexUnlock(&w->lock);}
static void free_worker(PlzSteamView*v){if(v->worker){threadWaitForExit(&v->worker->thread);threadClose(&v->worker->thread);free(v->worker->data);free(v->worker);v->worker=NULL;}}
static void reload(PlzSteamView*v){
 if(v->worker)return;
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
void plz_steam_view_close(PlzSteamView*v){if(!v)return;free_worker(v);free(v->snapshot);memset(v,0,sizeof*v);}
void plz_steam_view_tick(PlzSteamView*v){
 if(!v||!v->worker)return;
 PlzSteamWorker*w=v->worker;mutexLock(&w->lock);bool done=w->done;
 if(done){v->result=w->result;if(w->result==PLZ_STEAM_READY&&!v->cancelled){v->snapshot=w->data;w->data=NULL;}}
 mutexUnlock(&w->lock);if(!done)return;
 free_worker(v);if(v->cancelled){plz_steam_view_close(v);return;}filter(v);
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
 switch(c){case PLZ_STEAM_LINK_HELP:v->official_help=true;break;case PLZ_STEAM_BACK:plz_steam_view_close(v);break;case PLZ_STEAM_REFRESH:reload(v);break;case PLZ_STEAM_SEARCH:if(v->snapshot){v->keyboard=true;v->key=0;}break;case PLZ_STEAM_CATEGORY:v->category=(v->category+1)%6;filter(v);break;case PLZ_STEAM_ACCEPT:if(v->count)v->detail=true;else if(v->result!=PLZ_STEAM_READY)reload(v);break;case PLZ_STEAM_UP:v->selected=movement(v->selected,-3,v->count);break;case PLZ_STEAM_DOWN:v->selected=movement(v->selected,3,v->count);break;case PLZ_STEAM_LEFT:v->selected=movement(v->selected,-1,v->count);break;case PLZ_STEAM_RIGHT:v->selected=movement(v->selected,1,v->count);break;case PLZ_STEAM_PREV:v->selected=movement(v->selected,-PAGE,v->count);break;case PLZ_STEAM_NEXT:v->selected=movement(v->selected,PAGE,v->count);break;default:break;}
}
static PlzRect box(unsigned j){return (PlzRect){310+(int)(j%3)*313,165+(int)(j/3)*205,301,193};}
static PlzRect cat(unsigned j){return (PlzRect){20,145+(int)j*53,260,47};}
static PlzRect keybox(unsigned j){return (PlzRect){310+(int)(j%7)*135,370+(int)(j/7)*45,127,40};}
static const PlzRect back={1100,660,140,44},refresh={20,535,260,48},help={20,469,260,58},search={310,106,930,48},prev={310,582,150,44},next={1090,582,150,44};
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_steam_view_touch(PlzSteamView*v,int x,int y){
 if(!v||!v->active)return;
 if(v->official_help){if(plz_login_page_hit_back(x,y))v->official_help=false;return;}
 if(hit(back,x,y)){plz_steam_view_command(v,PLZ_STEAM_BACK);return;}
 if(v->worker||v->detail)return;
 if(v->keyboard){for(unsigned j=0;j<41;j++)if(hit(keybox(j),x,y)){v->key=j;key_accept(v);return;}return;}
 if(hit(help,x,y)){v->official_help=true;return;}
 if(hit(refresh,x,y)){reload(v);return;}
 if(hit(search,x,y)){plz_steam_view_command(v,PLZ_STEAM_SEARCH);return;}
 for(unsigned j=0;j<6;j++)if(hit(cat(j),x,y)){v->category=j;filter(v);return;}
 if(hit(prev,x,y)){plz_steam_view_command(v,PLZ_STEAM_PREV);return;}if(hit(next,x,y)){plz_steam_view_command(v,PLZ_STEAM_NEXT);return;}
 size_t start=v->selected/PAGE*PAGE;for(unsigned i=0;i<PAGE&&start+i<v->count;i++)if(hit(box(i),x,y)){v->selected=start+i;v->detail=true;return;}
}
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t c,const char*s){p->text(p->ctx,r,size,c,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,PlzRect r,bool sel,uint32_t c,uint32_t fg,uint32_t ac,const char*s){p->rect(p->ctx,r,9,sel?ac:c);if(sel)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},6,c);p->text(p->ctx,r,20,fg,PLZ_TEXT_CENTER,s);}
void plz_steam_view_paint(const PlzSteamView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!v->active||!p||!p->text||!p->rect)return;
 if(v->official_help){plz_login_page_paint(p,true,st,pal);return;}
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),fg=plz_theme_color(st,pal,PLZ_TEXT),c=plz_theme_color(st,pal,PLZ_SURFACE),ac=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);p->rect(p->ctx,(PlzRect){0,0,295,720},0,c);
 plz_system_icon_paint(p,PLZ_SYS_LIBRARY,(PlzRect){20,22,44,44},ac,c,PLZ_SYS_NORMAL);text(p,(PlzRect){76,20,210,48},27,fg,"Steam Library");
 text(p,(PlzRect){20,78,265,50},20,fg,"Imported metadata");
 for(unsigned i=0;i<6;i++)button(p,cat(i),v->category==i,c,fg,ac,cats[i]);
 if(!v->worker&&!v->keyboard&&!v->detail){p->rect(p->ctx,help,9,bg);p->text(p->ctx,(PlzRect){20,469,260,30},18,fg,PLZ_TEXT_CENTER,"+ Official sign-in page");p->text(p->ctx,(PlzRect){20,499,260,28},17,fg,PLZ_TEXT_CENTER,"Not linked");}
 button(p,refresh,false,bg,fg,ac,v->worker?"Reading...":"X Read local export");
 text(p,(PlzRect){20,603,265,38},16,fg,"No account or network");
 text(p,(PlzRect){20,655,265,42},18,fg,"- Title category");
 char b[160];snprintf(b,sizeof b,"%zu of %zu desktop install candidates",v->count,v->snapshot?v->snapshot->count:0);text(p,(PlzRect){310,16,930,43},30,fg,v->snapshot?b:"Desktop library snapshot");
 snprintf(b,sizeof b,"Exported UTC (reported): %s",v->snapshot?v->snapshot->exported_utc:"No export loaded");text(p,(PlzRect){310,62,930,35},19,fg,b);
 p->rect(p->ctx,search,8,c);snprintf(b,sizeof b,"%s%s",*v->query?"Search: ":"Y Search title or AppID",v->query);text(p,(PlzRect){330,109,900,42},21,fg,b);
 if(v->detail&&v->count){const PlzSteamRecord*r=&v->snapshot->record[v->filtered[v->selected]];p->rect(p->ctx,(PlzRect){310,165,930,410},13,c);
  text(p,(PlzRect){336,184,880,65},28,fg,r->title);snprintf(b,sizeof b,"AppID: %" PRIu32,r->appid);text(p,(PlzRect){336,263,880,44},21,fg,b);
  text(p,(PlzRect){336,320,880,44},22,fg,"Reported desktop install candidate at export time");
  text(p,(PlzRect){336,375,880,44},21,fg,"Current installation, ownership and compatibility unknown");
  text(p,(PlzRect){336,430,880,44},21,fg,"No console launch or game artwork is included.");
 }else if(v->snapshot){size_t first=v->selected/PAGE*PAGE,visible=v->keyboard?3:PAGE;
  for(size_t i=0;i<visible&&first+i<v->count;i++){const PlzSteamRecord*r=&v->snapshot->record[v->filtered[first+i]];PlzRect q=box((unsigned)i);p->rect(p->ctx,q,12,first+i==v->selected?ac:c);if(first+i==v->selected)p->rect(p->ctx,(PlzRect){q.x+3,q.y+3,q.w-6,q.h-6},9,c);
   plz_system_icon_paint(p,PLZ_SYS_LIBRARY,(PlzRect){q.x+13,q.y+14,58,58},ac,c,PLZ_SYS_NORMAL);text(p,(PlzRect){q.x+84,q.y+18,q.w-100,48},17,fg,"Desktop metadata");
   text(p,(PlzRect){q.x+13,q.y+82,q.w-26,55},23,fg,r->title);snprintf(b,sizeof b,"AppID %" PRIu32,r->appid);text(p,(PlzRect){q.x+13,q.y+140,q.w-26,39},18,fg,b);
  }
  if(!v->count)text(p,(PlzRect){310,182,930,50},27,fg,*v->query?"No matching titles":"No entries in this title group");
  if(v->keyboard){p->rect(p->ctx,(PlzRect){302,364,958,280},9,c);for(unsigned i=0;i<41;i++)button(p,keybox(i),v->key==i,bg,fg,ac,keys[i]);}
  else {button(p,prev,false,c,fg,ac,"L Previous");button(p,next,false,c,fg,ac,"R Next");snprintf(b,sizeof b,"%zu results | Page %zu of %zu",v->count,v->count?first/PAGE+1:0,(v->count+PAGE-1)/PAGE);p->text(p->ctx,(PlzRect){470,582,610,44},21,fg,PLZ_TEXT_CENTER,b);}
 }else{
  const char*state=v->worker?(v->cancelled?"Waiting for local read to settle":"Reading bounded local export..."):v->result==PLZ_STEAM_MISSING?"No local export file found":v->result==PLZ_STEAM_INVALID?"Invalid or oversized export":v->result==PLZ_STEAM_IO?"Local export could not be read":"No desktop metadata loaded";
  p->rect(p->ctx,(PlzRect){310,165,930,410},13,c);text(p,(PlzRect){336,196,880,55},29,fg,state);
  text(p,(PlzRect){336,274,880,48},22,fg,"Export from your explicitly selected desktop Steam library.");
  text(p,(PlzRect){336,332,880,48},20,fg,"Copy the metadata file to the Plaza-NX2 folder:");
  text(p,(PlzRect){336,384,880,48},22,fg,"steam-library.tsv");
  text(p,(PlzRect){336,460,880,48},21,fg,"No account, game files, credentials or save data are read.");
 }
 text(p,(PlzRect){310,645,780,20},16,fg,"Snapshot only; may be stale. Ownership never verified.");
 text(p,(PlzRect){310,670,780,36},18,fg,v->keyboard?"A Type | Y Hide":v->detail?"B Return to selected title":"A Details | Y Search | X Read export");
 button(p,back,false,c,fg,ac,"B Back");
}
