#define _POSIX_C_SOURCE 200809L
/* SPDX-License-Identifier: ISC */
#include "local_catalog.h"
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#define CATALOG_DEPTH 24u
typedef struct {DIR*d;char path[PLZ_LOCAL_PATH_LIMIT];} Cursor;
struct PlzLocalCatalog {
 char root[PLZ_LOCAL_PATH_LIMIT];unsigned next_root,depth;
 Cursor cursor[CATALOG_DEPTH];PlzCatalogStatus status;PlzLocalTrack track[PLZ_LOCAL_TRACK_LIMIT];
};
static unsigned char browse_lower(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c-'A'+'a'):c;}
static bool browse_contains(const char*text,const char*query){
 if(!*query)return true;
 for(;*text;text++){
  size_t k=0;while(query[k]&&text[k]&&browse_lower((unsigned char)query[k])==browse_lower((unsigned char)text[k]))k++;
  if(!query[k])return true;
 }
 return false;
}
bool plz_local_track_matches(const PlzLocalTrack*t,const char*q){
 return t&&q&&(browse_contains(t->title,q)||browse_contains(t->artist,q)||browse_contains(t->album,q)||browse_contains(t->relative,q));
}
static int browse_order(const char*a,const char*b){
 if(!*a||!*b)return *a?-1:*b?1:0;
 while(*a&&*b){unsigned char x=browse_lower((unsigned char)*a++),y=browse_lower((unsigned char)*b++);if(x!=y)return x<y?-1:1;}
 return *a?1:*b?-1:0;
}
static const char*track_title(const PlzLocalTrack*t){
 if(*t->title)return t->title;
 const char*name=strrchr(t->relative,'/');return name?name+1:t->relative;
}
int plz_local_track_compare(const PlzLocalTrack*a,const PlzLocalTrack*b,PlzLocalSort sort){
 if(!a||!b||sort==PLZ_LOCAL_SORT_QUEUE||(unsigned)sort>=PLZ_LOCAL_SORT_COUNT)return 0;
 int order=0;
 if(sort==PLZ_LOCAL_SORT_ARTIST){order=browse_order(a->artist,b->artist);if(!order)order=browse_order(a->album,b->album);}
 else if(sort==PLZ_LOCAL_SORT_ALBUM){order=browse_order(a->album,b->album);if(!order)order=browse_order(a->artist,b->artist);}
 if(!order)order=browse_order(track_title(a),track_title(b));
 return order;
}
static const char*roots[]={"Music","switch/Plaza-NX2/music"};
static bool good_name(const char*s){
 if(!s||!*s||s[0]=='.')return false;
 for(const unsigned char*c=(const unsigned char*)s;*c;c++)if(*c<32||*c==127||strchr("\\/:?*|\"<>",*c))return false;
 size_t n=strlen(s);return s[n-1]!='.'&&s[n-1]!=' ';
}
static bool ext(const char*s,const char*t){
 const char*d=strrchr(s,'.');if(!d)return false;
 while(*d&&*t)if(tolower((unsigned char)*d++)!=tolower((unsigned char)*t++))return false;
 return !*d&&!*t;
}
static bool join(char*out,size_t cap,const char*a,const char*b){int n=snprintf(out,cap,"%s%s%s",a,a[strlen(a)-1]=='/'?"":"/",b);return n>0&&(size_t)n<cap;}
static bool dir_path(const char*root,const char*rel,char*full){
 if(!join(full,PLZ_LOCAL_PATH_LIMIT,root,rel))return false;
 struct stat st;size_t offset=strlen(root);if(root[offset-1]!='/')offset++;
 for(char*s=full+offset;;s++){
  if(*s&&*s!='/')continue;
  char c=*s;*s=0;bool ok=!lstat(full,&st)&&S_ISDIR(st.st_mode);*s=c;
  if(!ok)return false;
  if(!c)break;
 }
 return true;
}
static bool push(PlzLocalCatalog*p,const char*rel){
 if(p->depth==CATALOG_DEPTH){p->status.errors++;return false;}
 char full[PLZ_LOCAL_PATH_LIMIT];if(!dir_path(p->root,rel,full)){p->status.errors++;return false;}
 DIR*d=opendir(full);if(!d){p->status.errors++;return false;}
 Cursor*c=&p->cursor[p->depth++];c->d=d;strcpy(c->path,rel);return true;
}
PlzLocalCatalog*plz_local_catalog_open(const char*root){
 if(!root||!*root||strlen(root)>=PLZ_LOCAL_PATH_LIMIT)return NULL;
 struct stat st;if(lstat(root,&st)||!S_ISDIR(st.st_mode))return NULL;
 PlzLocalCatalog*p=calloc(1,sizeof *p);if(!p)return NULL;
 strcpy(p->root,root);p->status.state=PLZ_CATALOG_SCANNING;return p;
}
void plz_local_catalog_close(PlzLocalCatalog*p){if(p){while(p->depth)closedir(p->cursor[--p->depth].d);free(p);}}
static int cmp(const void*a,const void*b){
 const PlzLocalTrack*x=a,*y=b;const unsigned char*p=(const unsigned char*)x->title,*q=(const unsigned char*)y->title;
 while(*p&&*q){int d=tolower(*p++)-tolower(*q++);if(d)return d;}
 if(*p!=*q)return (int)*p-(int)*q;
 return strcmp(x->relative,y->relative);
}
static void finish(PlzLocalCatalog*p){
 while(p->depth)closedir(p->cursor[--p->depth].d);
 qsort(p->track,p->status.count,sizeof p->track[0],cmp);
 p->status.state=p->status.count==PLZ_LOCAL_TRACK_LIMIT?PLZ_CATALOG_FULL:p->status.errors?PLZ_CATALOG_PARTIAL:PLZ_CATALOG_DONE;
}
static void fallback_title(char dst[128],const char*name){
 size_t n=(size_t)(strrchr(name,'.')-name);if(n>127)n=127;
 while(n&&((unsigned char)name[n]&0xc0u)==0x80u)--n;
 memcpy(dst,name,n);dst[n]=0;
}
PlzCatalogStatus plz_local_catalog_step(PlzLocalCatalog*p,unsigned budget){
 if(!p)return (PlzCatalogStatus){.state=PLZ_CATALOG_ERROR};
 if(p->status.state!=PLZ_CATALOG_SCANNING)return p->status;
 while(budget--){
  if(!p->depth){
   if(p->next_root>=sizeof roots/sizeof roots[0]){finish(p);break;}
   const char*r=roots[p->next_root++];
   char full[PLZ_LOCAL_PATH_LIMIT];struct stat st;
   if(!join(full,sizeof full,p->root,r)){p->status.errors++;continue;}
   if(lstat(full,&st)&&errno==ENOENT)continue;
   (void)push(p,r);continue;
  }
  Cursor*c=&p->cursor[p->depth-1];
  errno=0;struct dirent*d=readdir(c->d);
  if(!d){if(errno)p->status.errors++;closedir(c->d);p->depth--;continue;}
  if(!strcmp(d->d_name,".")||!strcmp(d->d_name,".."))continue;
  p->status.visited++;
  if(!good_name(d->d_name)){p->status.rejected++;continue;}
  char rel[PLZ_LOCAL_PATH_LIMIT],full[PLZ_LOCAL_PATH_LIMIT];
  if(!join(rel,sizeof rel,c->path,d->d_name)||!join(full,sizeof full,p->root,rel)){p->status.errors++;continue;}
  struct stat st;if(lstat(full,&st)){p->status.errors++;continue;}
  if(S_ISDIR(st.st_mode)){(void)push(p,rel);continue;}
  if(!S_ISREG(st.st_mode)){p->status.rejected++;continue;}
  if(!ext(rel,".wav")&&!ext(rel,".opus")&&!ext(rel,".ogg")&&!ext(rel,".mp3")&&!ext(rel,".flac")){p->status.rejected++;continue;}
  /* Path still under trusted roots (single-user SD traversal); actual player
     revalidates all path components again immediately before opening. */
  PlazaAudioMusicInfo info={0};
  if(plazaAudioProbeInfo(full,&info)!=PLAZA_AUDIO_OK||!info.duration){p->status.rejected++;continue;}
  if(p->status.count==PLZ_LOCAL_TRACK_LIMIT){finish(p);break;}
  PlzLocalTrack*t=&p->track[p->status.count++];
  strcpy(t->relative,rel);t->duration=info.duration;strcpy(t->artist,info.artist);strcpy(t->album,info.album);
  if(*info.title)strcpy(t->title,info.title);else fallback_title(t->title,d->d_name);
 }
 return p->status;
}
PlzCatalogStatus plz_local_catalog_status(const PlzLocalCatalog*p){return p?p->status:(PlzCatalogStatus){.state=PLZ_CATALOG_ERROR};}
const PlzLocalTrack*plz_local_catalog_track(const PlzLocalCatalog*p,size_t i){return p&&i<p->status.count?&p->track[i]:NULL;}
