/* SPDX-License-Identifier: ISC */
#include "update_center.h"
#include <stdint.h>
#include <string.h>
typedef struct { const char *name,*url,*api; } Source;
static const Source sources[]={
 {"Plaza-NX2","https://github.com/JULEKYO/PlazaNX2/releases","https://api.github.com/repos/JULEKYO/PlazaNX2/releases/latest"},
 {"NX2 BreRun","https://github.com/byizmysh/nx2-brerun/releases","https://api.github.com/repos/byizmysh/nx2-brerun/releases/latest"},
 {"kaiHEN","https://github.com/ouncebrew/kaihen/releases","https://api.github.com/repos/ouncebrew/kaihen/releases/latest"}
};
static bool valid(PlzUpdateComponent i){return (unsigned)i<PLZ_UPDATE_COUNT;}
const char*plz_update_name(PlzUpdateComponent i){return valid(i)?sources[i].name:"Unknown";}
const char*plz_update_url(PlzUpdateComponent i){return valid(i)?sources[i].url:"";}
const char*plz_update_api(PlzUpdateComponent i){return valid(i)?sources[i].api:"";}
const char*plz_update_handoff_path(PlzUpdateComponent i){
 if(i==PLZ_UPDATE_BRERUN)return "sdmc:/switch/nx2-brerun/nx2-brerun.nro";
 return NULL;
}
const char*plz_update_status(PlzUpdateStatus s){
 switch(s){case PLZ_UPDATE_UNCHECKED:return "Not checked";case PLZ_UPDATE_CHECKING:return "Checking official source";case PLZ_UPDATE_CURRENT:return "Up to date";case PLZ_UPDATE_AVAILABLE:return "New release available";case PLZ_UPDATE_UNKNOWN_INSTALLED:return "Installed version unknown";case PLZ_UPDATE_UNCOMPARABLE:return "Check version / fork compatibility";case PLZ_UPDATE_ERROR:return "Release check unavailable";}
 return "Unknown";
}
void plz_update_init(PlzUpdateCenter*c){if(c)memset(c,0,sizeof*c);}
static bool text_ok(const char*s){if(!s||!*s)return false;size_t n=0;for(;s[n]&&n<47;n++){char a=s[n];if(!((a>='0'&&a<='9')||(a>='a'&&a<='z')||(a>='A'&&a<='Z')||a=='.'||a=='-'||a=='_'))return false;}return n<47||s[n]==0;}
/* Compare only stable 2-3-part dotted versions from the same numbering scheme.
 * Treat datestamps, forks, suffixes and malformed tags as uncomparable. */
static bool parse(const char*s,uint32_t v[3]){
 if(*s=='v'||*s=='V')s++;
 unsigned parts=0;
 while(*s){
  if(parts==3||*s<'0'||*s>'9')return false;
  uint32_t n=0;unsigned digits=0;
  while(*s>='0'&&*s<='9'){if(++digits>5)return false;n=n*10+(unsigned)(*s++-'0');}
  v[parts++]=n;
  if(!*s)break;
  if(*s++!='.'||!*s)return false;
 }
 return parts>=2;
}
static void calculate(PlzUpdateRecord*r){
 if(!*r->latest){r->status=PLZ_UPDATE_UNCHECKED;return;}
 if(!*r->installed){r->status=PLZ_UPDATE_UNKNOWN_INSTALLED;return;}
 uint32_t a[3]={0},b[3]={0};
 if(!parse(r->installed,a)||!parse(r->latest,b)){r->status=PLZ_UPDATE_UNCOMPARABLE;return;}
 for(unsigned i=0;i<3;i++){if(a[i]!=b[i]){r->status=a[i]<b[i]?PLZ_UPDATE_AVAILABLE:PLZ_UPDATE_UNCOMPARABLE;return;}}
 r->status=PLZ_UPDATE_CURRENT;
}
bool plz_update_installed(PlzUpdateCenter*c,PlzUpdateComponent i,const char*s){if(!c||!valid(i)||!text_ok(s))return false;strcpy(c->row[i].installed,s);calculate(&c->row[i]);return true;}
bool plz_update_release(PlzUpdateCenter*c,PlzUpdateComponent i,const char*s){if(!c||!valid(i)||!text_ok(s))return false;strcpy(c->row[i].latest,s);calculate(&c->row[i]);return true;}
void plz_update_error(PlzUpdateCenter*c,PlzUpdateComponent i){if(c&&valid(i)){c->row[i].latest[0]=0;c->row[i].status=PLZ_UPDATE_ERROR;}}
void plz_update_move(PlzUpdateCenter*c,int d){if(!c||!d)return;if(d<0)c->selected=(c->selected+PLZ_UPDATE_COUNT-1)%PLZ_UPDATE_COUNT;else c->selected=(c->selected+1)%PLZ_UPDATE_COUNT;}
