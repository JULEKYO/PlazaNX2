/* SPDX-License-Identifier: ISC */
#include "release_check.h"
#include <ctype.h>
#include <string.h>
#define JSON_LIMIT (256u*1024u)
typedef struct {const char*p,*end;} Parser;
static void ws(Parser*j){while(j->p<j->end&&(*j->p==' '||*j->p=='\n'||*j->p=='\r'||*j->p=='\t'))j->p++;}
static bool take(Parser*j,char c){ws(j);if(j->p==j->end||*j->p!=c)return false;j->p++;return true;}
/* Relevant fields have simple ASCII values. Skipping other strings accepts
 * valid JSON escapes, without allocating or interpreting release notes. */
static bool str(Parser*j,char*out,size_t cap){
 if(!take(j,'"'))return false;
 size_t n=0;bool simple=true;
 while(j->p<j->end){
  unsigned char ch=(unsigned char)*j->p++;
  if(ch=='"'){if(out){if(!simple||n>=cap)return false;out[n]=0;}return true;}
  if(ch<32)return false;
  if(ch=='\\'){
   if(j->p==j->end)return false;
   ch=(unsigned char)*j->p++;
   if(ch=='u'){for(int i=0;i<4;i++){if(j->p==j->end||!isxdigit((unsigned char)*j->p++))return false;}}
   else if(!strchr("\"\\/bfnrt",ch))return false;
   simple=false;
  }
  if(out){if(n+1>=cap)return false;out[n++]=(char)ch;}
 }
 return false;
}
static bool lit(Parser*j,const char*s){ws(j);size_t n=strlen(s);if((size_t)(j->end-j->p)<n||memcmp(j->p,s,n))return false;j->p+=n;return true;}
static bool value(Parser*j,unsigned depth){
 if(depth>32)return false;
 ws(j);if(j->p==j->end)return false;
 char c=*j->p;if(c=='"')return str(j,NULL,0);
 if(c=='{'){
  j->p++;if(take(j,'}'))return true;
  do{if(!str(j,NULL,0)||!take(j,':')||!value(j,depth+1))return false;}while(take(j,','));
  return take(j,'}');
 }
 if(c=='['){j->p++;if(take(j,']'))return true;do{if(!value(j,depth+1))return false;}while(take(j,','));return take(j,']');}
 if(c=='t')return lit(j,"true");
 if(c=='f')return lit(j,"false");
 if(c=='n')return lit(j,"null");
 if(c=='-')j->p++;
 if(j->p==j->end||!isdigit((unsigned char)*j->p))return false;
 if(*j->p=='0')j->p++;else while(j->p<j->end&&isdigit((unsigned char)*j->p))j->p++;
 if(j->p<j->end&&*j->p=='.'){j->p++;if(j->p==j->end||!isdigit((unsigned char)*j->p))return false;while(j->p<j->end&&isdigit((unsigned char)*j->p))j->p++;}
 if(j->p<j->end&&(*j->p=='e'||*j->p=='E')){j->p++;if(j->p<j->end&&(*j->p=='+'||*j->p=='-'))j->p++;if(j->p==j->end||!isdigit((unsigned char)*j->p))return false;while(j->p<j->end&&isdigit((unsigned char)*j->p))j->p++;}
 return true;
}
bool plz_release_parse(PlzUpdateCenter*c,PlzUpdateComponent i,const char*json,size_t n){
 if(!c||(unsigned)i>=PLZ_UPDATE_COUNT||!json||!n||n>JSON_LIMIT)return false;
 Parser j={json,json+n};char tag[48]={0},url[256]={0};unsigned seen=0;
 if(!take(&j,'{'))return false;
 do{
  char key[128];if(!str(&j,key,sizeof key)||!take(&j,':'))return false;
  unsigned bit=!strcmp(key,"tag_name")?1:!strcmp(key,"html_url")?2:!strcmp(key,"draft")?4:!strcmp(key,"prerelease")?8:0;
  if(bit&&seen&bit)return false;
  seen|=bit;
  if(bit==1){if(!str(&j,tag,sizeof tag))return false;}
  else if(bit==2){if(!str(&j,url,sizeof url))return false;}
  else if(bit==4||bit==8){if(!lit(&j,"false"))return false;}
  else if(!value(&j,0))return false;
 }while(take(&j,','));
 if(!take(&j,'}'))return false;
 ws(&j);
 if(j.p!=j.end||seen!=15||!*tag)return false;
 const char*base=plz_update_url(i);size_t bl=strlen(base);
 if(strncmp(url,base,bl)||strncmp(url+bl,"/tag/",5)||strcmp(url+bl+5,tag))return false;
 return plz_update_release(c,i,tag);
}
