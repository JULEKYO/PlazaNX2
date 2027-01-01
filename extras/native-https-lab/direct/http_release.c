/* SPDX-License-Identifier: ISC */
#include "http_release.h"
#include <stdint.h>
#include <string.h>
typedef struct{const unsigned char*p;size_t n;} Slice;
static bool eq(Slice a,const char*b){size_t n=strlen(b);if(a.n!=n)return false;for(size_t i=0;i<n;i++){unsigned char x=a.p[i],y=(unsigned char)b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return false;}return true;}
static bool line(const unsigned char*r,size_t n,size_t*at,Slice*s,size_t max){size_t a=*at,i=a;while(i<n&&i-a<=max&&r[i]!='\r'&&r[i]!='\n')i++;if(i>=n||i-a>max||n-i<2||r[i]!='\r'||r[i+1]!='\n')return false;s->p=r+a;s->n=i-a;*at=i+2;return true;}
static bool token(unsigned char c){return(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||strchr("!#$%&'*+-.^_`|~",c)!=NULL;}
static bool field(Slice s,Slice*name,Slice*value){size_t i=0;while(i<s.n&&s.p[i]!=':'){if(!s.p[i]||!token(s.p[i]))return false;i++;}if(!i||i==s.n)return false;name->p=s.p;name->n=i;size_t a=i+1,b=s.n;for(i=a;i<b;i++)if((s.p[i]<32&&s.p[i]!='\t')||s.p[i]==127)return false;while(a<b&&(s.p[a]==' '||s.p[a]=='\t'))a++;while(b>a&&(s.p[b-1]==' '||s.p[b-1]=='\t'))b--;value->p=s.p+a;value->n=b-a;return true;}
static bool integer(Slice s,unsigned base,size_t*out){if(!s.n||s.n>10)return false;size_t v=0;for(size_t i=0;i<s.n;i++){unsigned c=s.p[i],d;if(c>='0'&&c<='9')d=c-'0';else if(c>='a'&&c<='f')d=c-'a'+10;else if(c>='A'&&c<='F')d=c-'A'+10;else return false;if(d>=base||v>(SIZE_MAX-d)/base)return false;v=v*base+d;}*out=v;return true;}
static bool json_type(Slice s){size_t i=0;while(i<s.n&&s.p[i]!=';'&&s.p[i]!=' '&&s.p[i]!='\t')i++;Slice mime={s.p,i};return eq(mime,"application/json")||eq(mime,"application/vnd.github+json");}
bool plz_http_release_body(const unsigned char*r,size_t n,unsigned char*b,size_t cap,size_t*used){
 if(used)*used=0;
 if(!r||!b||!used||n>PLZ_HTTP_RAW_MAX||cap>PLZ_HTTP_BODY_MAX)return false;
 size_t at=0,length=0;Slice s;bool have_length=false,chunked=false,encoding=false,type=false;
 if(!line(r,n,&at,&s,256)||s.n<12||memcmp(s.p,"HTTP/1.1 200",12)||(s.n>12&&s.p[12]!=' '))return false;
 for(size_t i=12;i<s.n;i++)if(s.p[i]<32||s.p[i]==127)return false;
 unsigned headers=0;
 for(;;){
  if(!line(r,n,&at,&s,8192)||at>PLZ_HTTP_HEADER_MAX||++headers>96)return false;
  if(!s.n)break;
  Slice k,v;if(!field(s,&k,&v))return false;
  if(eq(k,"content-length")){if(have_length||!integer(v,10,&length)||length>cap)return false;have_length=true;}
  else if(eq(k,"transfer-encoding")){if(chunked||!eq(v,"chunked"))return false;chunked=true;}
  else if(eq(k,"content-encoding")){if(encoding||!eq(v,"identity"))return false;encoding=true;}
  else if(eq(k,"content-type")){if(type||!json_type(v))return false;type=true;}
  else if(eq(k,"location")||eq(k,"upgrade"))return false;
 }
 if(!type||have_length==chunked)return false;
 if(have_length){if(!length||n-at!=length)return false;memcpy(b,r+at,length);*used=length;return true;}
 size_t total=0;unsigned chunks=0;
 for(;;){
  size_t len=0;if(!line(r,n,&at,&s,16)||!integer(s,16,&len)||++chunks>16384)return false;
  if(!len){if(!line(r,n,&at,&s,0)||s.n||at!=n||!total)return false;*used=total;return true;}
  if(len>cap-total||len>n-at||n-at-len<2||r[at+len]!='\r'||r[at+len+1]!='\n')return false;
  memcpy(b+total,r+at,len);total+=len;at+=len+2;
 }
}
