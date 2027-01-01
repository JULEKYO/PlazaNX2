/* SPDX-License-Identifier: ISC */
#include "installed_ns.h"
#include "../ui/icon_decode.h"
#include <switch.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
struct PlzInstalledNs {NsApplicationControlData *data; NacpStruct *plain; unsigned char *titles;bool pdm;};
static bool list(void*context,size_t offset,uint64_t*ids,size_t cap,size_t*out){
 (void)context;if(!ids||!out||cap>PLZ_INSTALLED_PAGE||offset>PLZ_INSTALLED_LIMIT)return false;
 NsApplicationRecord rec[PLZ_INSTALLED_PAGE]={0};s32 n=0;
 if(R_FAILED(nsListApplicationRecord(rec,(s32)cap,(s32)offset,&n))||n<0||(size_t)n>cap)return false;
 for(s32 i=0;i<n;i++)ids[i]=rec[i].application_id;
 *out=(size_t)n;return true;
}
static bool valid_data(u64 actual){return actual>=sizeof(NacpStruct)&&actual<=sizeof(NsApplicationControlData);}
/* Default full-size ACD (including native SW2 editions) first, then legacy,
   then alternate edition and documented smaller icon. StorageOnly permits
   a fresh retry if the normal Storage source returns stale/incomplete data. */
static bool control(PlzInstalledNs*ns,uint64_t id,unsigned attempt,u64*actual){
 memset(ns->data,0,sizeof*ns->data);*actual=0;u32 unk=0;
 NsApplicationControlSource source=attempt>=5?NsApplicationControlSource_StorageOnly:NsApplicationControlSource_Storage;
 unsigned variant=attempt%5;Result rc;
 if(variant==1)rc=nsGetApplicationControlData(source,id,ns->data,sizeof*ns->data,actual);
 else rc=nsGetApplicationControlData2(source,id,ns->data,sizeof*ns->data,variant>=3?1:0,(variant==2||variant==4)?1:0,actual,&unk);
 return R_SUCCEEDED(rc)&&valid_data(*actual);
}
static bool copy_title(PlzInstalledMetadata*out,const NacpLanguageEntry*chosen){
 if(!chosen)return false;
 plz_installed_display_text(out->name,sizeof out->name,chosen->name,sizeof chosen->name);
 if(!out->name[0])return false;
 plz_installed_display_text(out->publisher,sizeof out->publisher,chosen->author,sizeof chosen->author);return true;
}
static bool title(PlzInstalledNs*ns,PlzInstalledMetadata*out){
 NacpStruct*n=&ns->data->nacp;const NacpLanguageEntry*entries;unsigned count;
 if(n->titles_data_format==0){entries=n->lang_data.lang;count=16;}
 else if(n->titles_data_format==1){
  if(!plz_nacp_inflate_titles(n->lang_data.compressed_data.buffer,n->lang_data.compressed_data.buffer_size,ns->titles,0x6000))return false;
  entries=(const NacpLanguageEntry*)ns->titles;count=32;
  /* Desired-language API expects a plain NACP and may return an offset into
     its 16-entry table. Extended language entries remain valid fallbacks. */
  memcpy(ns->plain,n,sizeof*ns->plain);memcpy(ns->plain->lang_data.lang,entries,sizeof ns->plain->lang_data.lang);ns->plain->titles_data_format=0;n=ns->plain;
 }else return false;
 NacpLanguageEntry*chosen=NULL;
 if(R_SUCCEEDED(nsGetApplicationDesiredLanguage(n,&chosen))&&chosen){
  uintptr_t base=(uintptr_t)&n->lang_data.lang[0],addr=(uintptr_t)chosen,extent=sizeof n->lang_data.lang;
  if(addr>=base&&addr-base<extent&&(addr-base)%sizeof*chosen==0&&copy_title(out,chosen))return true;
 }
 for(unsigned i=0;i<count;i++)if(copy_title(out,&entries[i]))return true;
 return false;
}
static size_t available_icon(PlzInstalledNs*ns,u64 actual,bool full){
 size_t count=(size_t)actual-sizeof(NacpStruct);
 return count<=sizeof ns->data->icon&&plz_icon_encoded_valid(ns->data->icon,count,full)?count:0;
}
static bool metadata(void*context,uint64_t id,PlzInstalledMetadata*out){
 PlzInstalledNs*ns=context;if(!ns||!out)return false;memset(out,0,sizeof*out);bool found=false;
 for(unsigned attempt=0;attempt<10;++attempt){
  u64 actual;if(!control(ns,id,attempt,&actual))continue;
  NacpStruct*n=&ns->data->nacp;
  if(!found){out->platform=n->apparent_platform==0?PLZ_PLATFORM_SWITCH1:n->apparent_platform==1?PLZ_PLATFORM_SWITCH2:PLZ_PLATFORM_UNKNOWN;plz_installed_display_text(out->version,sizeof out->version,n->display_version,sizeof n->display_version);found=true;}
  if(!out->name[0])title(ns,out);
  if(!out->icon_available)out->icon_available=available_icon(ns,actual,false)!=0;
  if(out->name[0]&&out->icon_available)break;
 }
 /* A Switch 2 Edition may have ordinary Switch 1 metadata at ACD index 0.
    Query documented index 1 even when index 0 has a usable name and cover.
    Upgrade classification only on an explicit returned ApparentPlatform=1. */
 if(!found||out->platform!=PLZ_PLATFORM_SWITCH2){
  u64 actual;for(unsigned attempt=2;attempt<=7;attempt+=5){
   if(!control(ns,id,attempt,&actual)||ns->data->nacp.apparent_platform!=1)continue;
   NacpStruct*n=&ns->data->nacp;PlzInstalledMetadata edition={0};
   if(title(ns,&edition)){memcpy(out->name,edition.name,sizeof out->name);memcpy(out->publisher,edition.publisher,sizeof out->publisher);}
   plz_installed_display_text(edition.version,sizeof edition.version,n->display_version,sizeof n->display_version);
   if(edition.version[0])memcpy(out->version,edition.version,sizeof out->version);
   out->platform=PLZ_PLATFORM_SWITCH2;out->icon_available|=available_icon(ns,actual,false)!=0;found=true;break;
  }
 }
 if(ns->pdm){
  PdmLastPlayTime play={0};s32 returned=0;
  /* Do not opt into restricted PlayLogPolicy entries or read per-user logs. */
  if(R_SUCCEEDED(pdmqryQueryLastPlayTime(false,&play,&id,1,&returned))&&returned==1&&play.application_id==id&&play.flag==1){out->play_age_known=true;out->play_age_minutes=play.last_played_minutes;}
 }
 return found||out->play_age_known;
}
static bool launch(void*context,uint64_t id){
 (void)context;if(!id)return false;
 AppletType t=appletGetAppletType();
 if(t!=AppletType_Application&&t!=AppletType_SystemApplication&&t!=AppletType_LibraryApplet)return false;
 return R_SUCCEEDED(appletRequestLaunchApplication(id,NULL));
}
static PlzInstalledNs*open_ns(bool metadata_needed){
 if(R_FAILED(nsInitialize()))return NULL;
 PlzInstalledNs*ns=calloc(1,sizeof*ns);if(ns){ns->data=calloc(1,sizeof*ns->data);if(metadata_needed){ns->plain=calloc(1,sizeof*ns->plain);ns->titles=malloc(0x6000);}}
 if(!ns||!ns->data||(metadata_needed&&(!ns->plain||!ns->titles))){if(ns){free(ns->data);free(ns->plain);free(ns->titles);free(ns);}nsExit();return NULL;}
 if(metadata_needed)ns->pdm=R_SUCCEEDED(pdmqryInitialize());
 return ns;
}
PlzInstalledNs*plz_installed_ns_open(PlzInstalledProvider*out){
 if(!out)return NULL;
 memset(out,0,sizeof*out);PlzInstalledNs*ns=open_ns(true);if(!ns)return NULL;
 *out=(PlzInstalledProvider){list,metadata,launch,ns};return ns;
}
PlzInstalledNs*plz_installed_ns_open_icons(void){return open_ns(false);}
void plz_installed_ns_close(PlzInstalledNs*ns){if(ns){if(ns->pdm)pdmqryExit();free(ns->data);free(ns->plain);free(ns->titles);free(ns);nsExit();}}

bool plz_installed_ns_icon(PlzInstalledNs*ns,uint64_t id,unsigned char*out,size_t cap,size_t*n){
 if(n)*n=0;
 if(!ns||!id||!out||!n)return false;
 /* Prefer a genuine Switch 2 Edition icon when the OS supplies one. */
 for(unsigned attempt=2;attempt<=7;attempt+=5){
  u64 actual;if(!control(ns,id,attempt,&actual)||ns->data->nacp.apparent_platform!=1)continue;
  size_t count=available_icon(ns,actual,true);if(!count||count>cap)continue;
  memcpy(out,ns->data->icon,count);*n=count;return true;
 }
 for(unsigned attempt=0;attempt<10;attempt++){
  u64 actual;if(!control(ns,id,attempt,&actual))continue;
  size_t count=available_icon(ns,actual,true);if(!count||count>cap)continue;
  memcpy(out,ns->data->icon,count);*n=count;return true;
 }
 return false;
}

bool plz_installed_ns_decode_icon(PlzInstalledNs*ns,uint64_t id,PlzIcon*out){
 if(!out)return false;
 out->w=out->h=0;if(!ns||!id)return false;
 /* Alternate first only for a verified native/edition result; otherwise
    prefer normal full-size control data, then documented fallbacks. */
 for(unsigned attempt=2;attempt<=7;attempt+=5){u64 actual;if(!control(ns,id,attempt,&actual)||ns->data->nacp.apparent_platform!=1)continue;size_t count=(size_t)actual-sizeof(NacpStruct);if(plz_icon_decode(ns->data->icon,count,out))return true;}
 for(unsigned attempt=0;attempt<10;attempt++){u64 actual;if(!control(ns,id,attempt,&actual))continue;size_t count=(size_t)actual-sizeof(NacpStruct);if(plz_icon_decode(ns->data->icon,count,out))return true;}
 return false;
}
