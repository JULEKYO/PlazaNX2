/* SPDX-License-Identifier: ISC */
#include "installed_ns.h"
#include <switch.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
struct PlzInstalledNs {NsApplicationControlData *data;};
static bool list(void*context,size_t offset,uint64_t*ids,size_t cap,size_t*out){
 (void)context;if(!ids||!out||cap>PLZ_INSTALLED_PAGE||offset>PLZ_INSTALLED_LIMIT)return false;
 NsApplicationRecord rec[PLZ_INSTALLED_PAGE]={0};s32 n=0;
 if(R_FAILED(nsListApplicationRecord(rec,(s32)cap,(s32)offset,&n))||n<0||(size_t)n>cap)return false;
 for(s32 i=0;i<n;i++)ids[i]=rec[i].application_id;
 *out=(size_t)n;return true;
}
static bool valid_data(u64 actual){return actual>=sizeof(NacpStruct)&&actual<=sizeof(NsApplicationControlData);}
static bool metadata(void*context,uint64_t id,PlzInstalledMetadata*out){
 PlzInstalledNs*ns=context;if(!ns||!out)return false;memset(out,0,sizeof*out);u64 actual=0;
 memset(ns->data,0,sizeof*ns->data);
 if(R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage,id,ns->data,sizeof*ns->data,&actual))||!valid_data(actual))return false;
 /* Use only the returned NACP's apparent platform. Switch 2 Editions may
    have alternate ACDs; do not infer them from the application ID. */
 NacpStruct*n=&ns->data->nacp;
 out->platform=n->apparent_platform==0?PLZ_PLATFORM_SWITCH1:n->apparent_platform==1?PLZ_PLATFORM_SWITCH2:PLZ_PLATFORM_UNKNOWN;
 if(n->titles_data_format==0){
  NacpLanguageEntry*chosen=NULL;
  if(R_SUCCEEDED(nsGetApplicationDesiredLanguage(n,&chosen))&&chosen){
   uintptr_t base=(uintptr_t)&n->lang_data.lang[0],addr=(uintptr_t)chosen,extent=sizeof n->lang_data.lang;
   if(addr<base||addr-base>=extent||(addr-base)%sizeof*chosen)chosen=NULL;
  }else chosen=NULL;
  if(!chosen||!chosen->name[0])for(unsigned i=0;i<16;i++)if(n->lang_data.lang[i].name[0]){chosen=&n->lang_data.lang[i];break;}
  if(chosen){plz_installed_display_text(out->name,sizeof out->name,chosen->name,sizeof chosen->name);plz_installed_display_text(out->publisher,sizeof out->publisher,chosen->author,sizeof chosen->author);}
 }
 /* Compressed language tables are not reinterpreted as strings. */
 plz_installed_display_text(out->version,sizeof out->version,n->display_version,sizeof n->display_version);
 size_t icon_size=(size_t)actual-sizeof(NacpStruct);
 out->icon_available=icon_size>=3&&ns->data->icon[0]==0xff&&ns->data->icon[1]==0xd8&&ns->data->icon[2]==0xff;
 return true;
}
static bool launch(void*context,uint64_t id){
 (void)context;if(!id)return false;
 AppletType t=appletGetAppletType();
 if(t!=AppletType_Application&&t!=AppletType_SystemApplication&&t!=AppletType_LibraryApplet)return false;
 return R_SUCCEEDED(appletRequestLaunchApplication(id,NULL));
}
PlzInstalledNs*plz_installed_ns_open(PlzInstalledProvider*out){
 if(!out)return NULL;
 memset(out,0,sizeof*out);if(R_FAILED(nsInitialize()))return NULL;
 PlzInstalledNs*ns=calloc(1,sizeof*ns);if(ns)ns->data=calloc(1,sizeof*ns->data);
 if(!ns||!ns->data){if(ns)free(ns);nsExit();return NULL;}
 *out=(PlzInstalledProvider){list,metadata,launch,ns};return ns;
}
void plz_installed_ns_close(PlzInstalledNs*ns){if(ns){free(ns->data);free(ns);nsExit();}}

bool plz_installed_ns_icon(PlzInstalledNs*ns,uint64_t id,unsigned char*out,size_t cap,size_t*n){
 if(n)*n=0;
 if(!ns||!id||!out||!n)return false;
 u64 actual=0;memset(ns->data,0,sizeof*ns->data);
 if(R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage,id,ns->data,sizeof*ns->data,&actual))||!valid_data(actual))return false;
 size_t count=(size_t)actual-sizeof(NacpStruct);
 if(count<3||count>sizeof ns->data->icon||count>cap||ns->data->icon[0]!=255||ns->data->icon[1]!=216||ns->data->icon[2]!=255)return false;
 memcpy(out,ns->data->icon,count);*n=count;return true;
}
