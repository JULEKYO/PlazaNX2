/* SPDX-License-Identifier: ISC */
#include "installed_titles.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
bool plz_installed_id(const char*s,uint64_t*out){
 if(!s||!out||strlen(s)!=22||memcmp(s,"title:",6))return false;
 uint64_t id=0;for(size_t i=6;i<22;i++){char c=s[i];unsigned v;if(c>='0'&&c<='9')v=(unsigned)(c-'0');else if(c>='a'&&c<='f')v=(unsigned)(c-'a'+10);else return false;id=(id<<4)|v;}if(!id)return false;*out=id;return true;
}
void plz_installed_display_text(char*out,size_t cap,const char*in,size_t input_cap){plz_display_text(out,cap,in,input_cap);}
static bool known(const PlzInstalledCatalog*c,uint64_t id){for(size_t i=0;i<c->count;i++)if(c->ids[i]==id)return true;return false;}
void plz_installed_init(PlzInstalledCatalog*c,const PlzInstalledProvider*p){
 if(!c)return;
 memset(c,0,sizeof*c);if(p)c->provider=*p;c->state=p&&p->list?PLZ_INSTALLED_ACTIVE:PLZ_INSTALLED_UNAVAILABLE;
}
void plz_installed_tick(PlzInstalledCatalog*c,PlzLibrary*l){
 if(!c||!l||c->state!=PLZ_INSTALLED_ACTIVE)return;
 if(c->page_index==c->page_count){
  if(c->offset>=PLZ_INSTALLED_LIMIT){c->state=PLZ_INSTALLED_LIMIT_REACHED;return;}
  if(!c->provider.list(c->provider.ctx,c->offset,c->page,PLZ_INSTALLED_PAGE,&c->page_count)||c->page_count>PLZ_INSTALLED_PAGE){c->state=PLZ_INSTALLED_UNAVAILABLE;return;}
  c->page_index=0;if(!c->page_count){c->state=PLZ_INSTALLED_DONE;return;}c->offset+=c->page_count;return;
 }
 uint64_t id=c->page[c->page_index++];if(!id||known(c,id))return;
 if(c->count>=PLZ_INSTALLED_LIMIT){c->state=PLZ_INSTALLED_LIMIT_REACHED;return;}
 PlzInstalledMetadata m={0};bool found=c->provider.metadata&&c->provider.metadata(c->provider.ctx,id,&m);
 char name[PLZ_NAME_CAP],identity[23];snprintf(identity,sizeof identity,"title:%016" PRIx64,id);
 plz_installed_display_text(name,sizeof name,found?m.name:NULL,sizeof m.name);
 if(!*name)snprintf(name,sizeof name,"Unknown title");
 PlzGamePlatform platform=found&&(unsigned)m.platform<=PLZ_PLATFORM_SWITCH2?m.platform:PLZ_PLATFORM_UNKNOWN;
 if(plz_entry_discover_installed(l,id,name,platform)!=PLZ_OK)return;
 if(found){char publisher[PLZ_NAME_CAP],version[24];plz_installed_display_text(publisher,sizeof publisher,m.publisher,sizeof m.publisher);plz_installed_display_text(version,sizeof version,m.version,sizeof m.version);(void)plz_entry_metadata(l,identity,publisher,version,m.icon_available);(void)plz_entry_play_age(l,identity,m.play_age_known,m.play_age_minutes);}
 c->ids[c->count++]=id;c->revision++;
}
bool plz_installed_fresh(const PlzInstalledCatalog*c,const char*identity){uint64_t id=0;return c&&plz_installed_id(identity,&id)&&known(c,id);}
PlzSystemLaunchResult plz_installed_launch(PlzInstalledCatalog*c,const PlzLibrary*l,const char*identity){
 uint64_t id;const PlzEntry*e=l?plz_entry_find(l,identity):NULL;
 if(!c||!e||e->kind!=PLZ_INSTALLED_TITLE||!plz_installed_id(identity,&id)||!known(c,id))return PLZ_SYSTEM_LAUNCH_NOT_FRESH;
 if(!c->provider.list||!c->provider.launch)return PLZ_SYSTEM_LAUNCH_UNAVAILABLE;
 /* Revalidate against fresh OS record enumeration before a single standard
    launch request. No account override, save operations or custom arguments. */
 for(size_t o=0;o<PLZ_INSTALLED_LIMIT;){
  uint64_t ids[PLZ_INSTALLED_PAGE];size_t n=0;
  if(!c->provider.list(c->provider.ctx,o,ids,PLZ_INSTALLED_PAGE,&n)||n>PLZ_INSTALLED_PAGE)return PLZ_SYSTEM_LAUNCH_UNAVAILABLE;
  if(!n)break;
  for(size_t j=0;j<n;j++)if(ids[j]==id)return c->provider.launch(c->provider.ctx,id)?PLZ_SYSTEM_LAUNCH_REQUESTED:PLZ_SYSTEM_LAUNCH_REJECTED;
  o+=n;
 }
 return PLZ_SYSTEM_LAUNCH_NOT_FRESH;
}
