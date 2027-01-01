/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "hpak_catalog.h"
#include "sha256.h"
#include "config_replace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HPAK_BASE "https://hpak.ouncebrew.org/"
typedef struct {const unsigned char *p,*end;} Parser;
static bool digit(unsigned char c){return c>='0'&&c<='9';}
static bool lower(unsigned char c){return c>='a'&&c<='z';}
static bool upper(unsigned char c){return c>='A'&&c<='Z';}
static unsigned char fold(unsigned char c){return upper(c)?(unsigned char)(c-'A'+'a'):c;}
static unsigned hv(unsigned char c){return digit(c)?c-'0':lower(c)&&c<='f'?c-'a'+10:upper(c)&&c<='F'?c-'A'+10:99;}
static void ws(Parser *j){while(j->p<j->end&&strchr(" \r\n\t",*j->p)&&*j->p)j->p++;}
static bool take(Parser *j,unsigned char c){ws(j);if(j->p==j->end||*j->p!=c)return false;j->p++;return true;}
static bool literal(Parser*j,const char*s){ws(j);size_t n=strlen(s);if((size_t)(j->end-j->p)<n||memcmp(j->p,s,n))return false;j->p+=n;return true;}
static bool u16(Parser*j,unsigned *v){*v=0;for(int i=0;i<4;i++){if(j->p==j->end)return false;unsigned x=hv(*j->p++);if(x>15)return false;*v=*v*16+x;}return true;}
static bool char_value(Parser*j,unsigned *v){
 if(j->p==j->end)return false;
 unsigned c=*j->p++;if(c<32)return false;
 if(c=='\\'){
  if(j->p==j->end)return false;
  c=*j->p++;
  switch(c){
   case '\\':case '"':case '/':*v=c;return true;
   case 'b':case 'f':case 'n':case 'r':case 't':*v=' ';return true; /* display normalization */
   case 'u':
    if(!u16(j,&c))return false;
    if(c>=0xd800&&c<=0xdbff){
     if((size_t)(j->end-j->p)<2||j->p[0]!='\\'||j->p[1]!='u')return false;
     j->p+=2;
     unsigned lo;if(!u16(j,&lo)||lo<0xdc00||lo>0xdfff)return false;
     c=0x10000+(c-0xd800)*1024+lo-0xdc00;
    }else if(c>=0xdc00&&c<=0xdfff)return false;
    *v=c;return true;
   default:return false;
  }
 }
 if(c<128){*v=c;return true;}
 unsigned rest,min;
 if(c>=0xc2&&c<=0xdf){rest=1;min=0x80;c&=31;}
 else if(c>=0xe0&&c<=0xef){rest=2;min=0x800;c&=15;}
 else if(c>=0xf0&&c<=0xf4){rest=3;min=0x10000;c&=7;}
 else return false;
 while(rest--){if(j->p==j->end||(*j->p&0xc0)!=0x80)return false;c=(c<<6)|(*j->p++&63);}
 if(c<min||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return false;
 *v=c;return true;
}
static size_t utf8(unsigned c,unsigned char b[4]){
 if(c<128){b[0]=(unsigned char)c;return 1;}
 if(c<2048){b[0]=(unsigned char)(0xc0|(c>>6));b[1]=(unsigned char)(0x80|(c&63));return 2;}
 if(c<65536){b[0]=(unsigned char)(0xe0|(c>>12));b[1]=(unsigned char)(0x80|((c>>6)&63));b[2]=(unsigned char)(0x80|(c&63));return 3;}
 b[0]=(unsigned char)(0xf0|(c>>18));b[1]=(unsigned char)(0x80|((c>>12)&63));b[2]=(unsigned char)(0x80|((c>>6)&63));b[3]=(unsigned char)(0x80|(c&63));return 4;
}
/* strict strings never truncate; description strings sanitize control/bidi and truncate
 * on codepoint boundaries. Unknown strings are syntactically checked without allocation. */
static bool str(Parser*j,char*out,size_t cap,bool display,bool*valid){
 if(!take(j,'"'))return false;
 size_t n=0;bool cut=false;
 while(j->p<j->end&&*j->p!='"'){
  unsigned c;if(!char_value(j,&c))return false;
  bool bad=c<32||(c>=127&&c<=159)||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069);
  if(bad){if(!display&&valid)*valid=false;c=' ';}
  if(out){
   unsigned char bytes[4];size_t k=utf8(c,bytes);
   if(cut||n+k>=cap){cut=true;if(!display&&valid)*valid=false;}
   else {memcpy(out+n,bytes,k);n+=k;}
  }
 }
 if(j->p==j->end)return false;
 j->p++;
 if(out)out[n]=0;
 return true;
}
static bool number(Parser*j,uint64_t *n,bool *integer){
 ws(j);if(j->p==j->end)return false;bool good=true;uint64_t x=0;
 if(*j->p=='-'){good=false;j->p++;}
 if(j->p==j->end||!digit(*j->p))return false;
 if(*j->p=='0')j->p++;
 else while(j->p<j->end&&digit(*j->p)){
  unsigned v=*j->p++-'0';if(x>(UINT64_MAX-v)/10)good=false;else x=x*10+v;
 }
 if(j->p<j->end&&*j->p=='.'){good=false;j->p++;if(j->p==j->end||!digit(*j->p))return false;while(j->p<j->end&&digit(*j->p))j->p++;}
 if(j->p<j->end&&(*j->p=='e'||*j->p=='E')){good=false;j->p++;if(j->p<j->end&&(*j->p=='+'||*j->p=='-'))j->p++;if(j->p==j->end||!digit(*j->p))return false;while(j->p<j->end&&digit(*j->p))j->p++;}
 if(n)*n=x;
 if(integer)*integer=good;
 return true;
}
static bool skip(Parser*j,unsigned depth){
 if(depth>32)return false;
 ws(j);if(j->p==j->end)return false;
 switch(*j->p){
 case '"':return str(j,NULL,0,false,NULL);
 case '{':
  j->p++;if(take(j,'}'))return true;
  do{if(!str(j,NULL,0,false,NULL)||!take(j,':')||!skip(j,depth+1))return false;}while(take(j,','));
  return take(j,'}');
 case '[':
  j->p++;if(take(j,']'))return true;
  do{if(!skip(j,depth+1))return false;}while(take(j,','));
  return take(j,']');
 case 't':return literal(j,"true");case 'f':return literal(j,"false");case 'n':return literal(j,"null");
 default:return number(j,NULL,NULL);
 }
}
static const char *repo_name(PlzHpakRepo r){return r==PLZ_HPAK_CORE?"core":r==PLZ_HPAK_COMMUNITY?"community":NULL;}
const char *plz_hpak_index_url(PlzHpakRepo r){return r==PLZ_HPAK_CORE?HPAK_BASE "core/repo.json":r==PLZ_HPAK_COMMUNITY?HPAK_BASE "community/repo.json":NULL;}
static bool token(const char*s,bool name){
 if(!digit((unsigned char)*s)&&!lower((unsigned char)*s)&&(name||!upper((unsigned char)*s)))return false;
 for(;*s;s++)if(!digit((unsigned char)*s)&&!lower((unsigned char)*s)&&(name||!upper((unsigned char)*s))&&*s!='.'&&*s!='_'&&*s!='-'&&(name||*s!='+'))return false;
 return true;
}
static bool hash_ok(const char*s){if(strlen(s)!=64)return false;for(;*s;s++)if(!digit((unsigned char)*s)&&(*s<'a'||*s>'f'))return false;return true;}
static bool ending(const char*s,const char*e){size_t n=strlen(s),m=strlen(e);if(n<m)return false;for(size_t i=0;i<m;i++)if(fold((unsigned char)s[n-m+i])!=(unsigned char)e[i])return false;return true;}
static bool row(Parser*j,PlzHpakRepo repo,PlzHpakEntry*e,bool*usable){
 memset(e,0,sizeof(*e));*usable=false;if(!take(j,'{'))return false;
 if(take(j,'}'))return true;
 char url[384]={0};unsigned seen=0;bool valid=true;
 do{
  char k[128];bool keyok=true;if(!str(j,k,sizeof(k),false,&keyok)||!keyok||!take(j,':'))return false;
  unsigned bit=0;char*out=NULL;size_t cap=0;bool display=false;
#define F(key,mask,member,d) if(!strcmp(k,key)){bit=mask;out=e->member;cap=sizeof(e->member);display=d;}
  F("name",1,name,false) else F("version",2,version,false) else F("file",4,file,false)
  else F("sha256",8,sha256,false) else if(!strcmp(k,"size"))bit=16;
  else if(!strcmp(k,"direct_url")){bit=32;out=url;cap=sizeof(url);}
  else F("title",64,title,true) else F("author",128,author,true)
  else F("description",256,description,true) else F("category",512,category,true)
#undef F
  if(bit&&(seen&bit))return false;
  seen|=bit;
  ws(j);if(j->p==j->end)return false;
  if(out&&*j->p=='"'){if(!str(j,out,cap,display,&valid))return false;}
  else if(bit==16&&(*j->p=='-'||digit(*j->p))){bool good;if(!number(j,&e->size,&good))return false;valid=valid&&good;}
  else {if(!skip(j,0))return false;if(bit)valid=false;}
 }while(take(j,','));
 if(!take(j,'}'))return false;
 if(!valid||(seen&63)!=63||!token(e->name,true)||!token(e->version,false)||!token(e->file,false)||!hash_ok(e->sha256)||!e->size)return true;
 char expected[384];int n=snprintf(expected,sizeof(expected),HPAK_BASE "%s/packages/%s/%s",repo_name(repo),e->name,e->version);
 if(n<0||(size_t)n>=sizeof(expected)||strcmp(url,expected))return true;
 n=snprintf(e->download_url,sizeof(e->download_url),"%s/%s",url,e->file);
 if(n<0||(size_t)n>=sizeof(e->download_url))return true;
 e->kind=ending(e->file,".nro")?PLZ_HPAK_NRO:ending(e->file,".zip")?PLZ_HPAK_ZIP:PLZ_HPAK_OTHER;
 e->repo_mask=1u<<(unsigned)repo;
 if(!e->title[0])snprintf(e->title,sizeof(e->title),"%s",e->name);
 *usable=true;return true;
}
static bool add(PlzHpakCatalog*c,const PlzHpakEntry*e){
 bool conflict=false;
 for(size_t i=0;i<c->count;i++){
  PlzHpakEntry *x=&c->row[i];
  if(strcmp(x->name,e->name)||strcmp(x->version,e->version))continue;
  if(!strcmp(x->sha256,e->sha256)&&x->size==e->size&&!strcmp(x->file,e->file)){
   x->repo_mask|=e->repo_mask;return true;
  }
  x->conflict=true;conflict=true;
 }
 if(c->count>=PLZ_HPAK_CAP)return false;
 c->row[c->count]=*e;c->row[c->count++].conflict=conflict;return true;
}
bool plz_hpak_parse(PlzHpakCatalog*c,PlzHpakRepo repo,const char*json,size_t n){
 if(!c||!json||!repo_name(repo)||!n||n>PLZ_HPAK_JSON_MAX||c->count>PLZ_HPAK_CAP)return false;
 PlzHpakCatalog *copy=malloc(sizeof(*copy));if(!copy)return false;*copy=*c;copy->rejected=0;
 /* Remove rows from this repo on refresh, but preserve duplicates from the other.
  * Retain old URL from the contributing repo only when it remains a contributor. */
 unsigned mask=1u<<(unsigned)repo;size_t w=0;
 for(size_t i=0;i<copy->count;i++){
  PlzHpakEntry e=copy->row[i];e.repo_mask&=~mask;
  if(!e.repo_mask)continue;
  PlzHpakRepo remaining=(e.repo_mask&1u)?PLZ_HPAK_CORE:PLZ_HPAK_COMMUNITY;
  int k=snprintf(e.download_url,sizeof(e.download_url),HPAK_BASE "%s/packages/%s/%s/%s",repo_name(remaining),e.name,e.version,e.file);
  if(k<0||(size_t)k>=sizeof(e.download_url)){free(copy);return false;}
  copy->row[w++]=e;
 }
 copy->count=w;for(size_t i=0;i<w;i++)copy->row[i].conflict=false;
 for(size_t i=0;i<w;i++)for(size_t k=i+1;k<w;k++)if(!strcmp(copy->row[i].name,copy->row[k].name)&&!strcmp(copy->row[i].version,copy->row[k].version))copy->row[i].conflict=copy->row[k].conflict=true;
 Parser j={(const unsigned char*)json,(const unsigned char*)json+n};bool ok=false,found=false;
 if(!take(&j,'{'))goto done;
 do{
  char k[128];bool v=true;if(!str(&j,k,sizeof(k),false,&v)||!v||!take(&j,':'))goto done;
  if(strcmp(k,"packages")){if(!skip(&j,0))goto done;continue;}
  if(found||!take(&j,'['))goto done;
  found=true;if(take(&j,']'))continue;
  do{
   PlzHpakEntry e;bool usable;
   if(!row(&j,repo,&e,&usable))goto done;
   if(usable){if(!add(copy,&e))goto done;}else copy->rejected++;
  }while(take(&j,','));
  if(!take(&j,']'))goto done;
 }while(take(&j,','));
 if(!take(&j,'}'))goto done;
 ws(&j);
 if(j.p!=j.end||!found)goto done;
 *c=*copy;ok=true;
done:free(copy);return ok;
}
static bool contains(const char*s,const char*q){
 if(!q||!*q)return true;
 for(;*s;s++){
  const char*a=s,*b=q;while(*a&&*b&&fold((unsigned char)*a)==fold((unsigned char)*b)){a++;b++;}
  if(!*b)return true;
 }
 return false;
}
bool plz_hpak_matches(const PlzHpakEntry*r,const char*q,const char*category){
 return r&&contains(r->category,category)&&(contains(r->title,q)||contains(r->name,q)||contains(r->author,q)||contains(r->description,q));
}
bool plz_hpak_verify(const PlzHpakEntry*r,const char*path){
 if(!r||!path||r->conflict||!hash_ok(r->sha256)||!r->size)return false;
 struct stat st;if(plz_config_stat(path,&st)||!S_ISREG(st.st_mode)||(uint64_t)st.st_size!=r->size)return false;
 int flags=O_RDONLY;
#ifndef __SWITCH__
 flags|=O_NOFOLLOW;
#endif
 int fd=open(path,flags);if(fd<0)return false;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||(uint64_t)st.st_size!=r->size){close(fd);return false;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return false;}
 PlzSha256 h;plz_sha256_init(&h);uint64_t remaining=r->size;unsigned char b[16384],d[32];bool ok=true;
 while(remaining){size_t k=remaining>sizeof(b)?sizeof(b):(size_t)remaining;if(fread(b,1,k,f)!=k){ok=false;break;}plz_sha256_update(&h,b,k);remaining-=k;}
 if(fgetc(f)!=EOF||ferror(f))ok=false;
 if(fclose(f))ok=false;
 if(!ok)return false;
 plz_sha256_final(&h,d);char actual[65];for(size_t i=0;i<32;i++)snprintf(actual+i*2,3,"%02x",d[i]);
 return !strcmp(actual,r->sha256);
}
