/* Synthetic device-returned control metadata, not game artwork or hardware evidence. */
#include "installed_ns.h"
#include "icon_decode.h"
#include "icon_fixtures.h"
#include "installed_ns_compressed_fixture.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>
static unsigned calls,closed;
Result nsInitialize(void){return 0;}
Result pdmqryInitialize(void){return 0;}void pdmqryExit(void){}
Result pdmqryQueryLastPlayTime(bool flag,PdmLastPlayTime*p,const u64*id,s32 count,s32*n){assert(!flag&&count==1);*n=1;*p=(PdmLastPlayTime){.application_id=*id,.last_played_minutes=123,.flag=1};if(*id==2)p->application_id=3;if(*id==3)p->flag=0;if(*id==4)*n=2;if(*id==6)return 1;return 0;}
void nsExit(void){closed++;}
Result nsListApplicationRecord(NsApplicationRecord*r,s32 cap,s32 offset,s32*out){(void)r;(void)cap;(void)offset;*out=0;return 0;}
AppletType appletGetAppletType(void){return AppletType_Application;}
Result appletRequestLaunchApplication(u64 id,AppletStorage*s){(void)id;(void)s;return 1;}
Result nsGetApplicationDesiredLanguage(NacpStruct*n,NacpLanguageEntry**entry){assert(n->titles_data_format==0);*entry=&n->lang_data.lang[3];return 0;}
static void pack(NsApplicationControlData*d,const unsigned char*b,size_t n){assert(n<=sizeof d->nacp.lang_data.compressed_data.buffer);d->nacp.titles_data_format=1;d->nacp.lang_data.compressed_data.buffer_size=(uint16_t)n;memcpy(d->nacp.lang_data.compressed_data.buffer,b,n);}
static void image(NsApplicationControlData*d,u64*a,const unsigned char*b,size_t n){memcpy(d->icon,b,n);*a=sizeof(NacpStruct)+n;}
Result nsGetApplicationControlData2(NsApplicationControlSource src,u64 id,NsApplicationControlData*d,size_t cap,uint8_t flag,uint8_t idx,u64*a,u32*u){
 assert(cap==sizeof*d&&flag<=1&&idx<=1);calls++;*u=0;*a=sizeof(NacpStruct);d->nacp.apparent_platform=1;strcpy(d->nacp.display_version,"2.0");
 switch(id){
 case 1:pack(d,compressed,sizeof compressed);if(flag==1&&idx==0)image(d,a,jpeg,sizeof jpeg);else if(!flag&&!idx)image(d,a,jpeg,170);break;
 case 2:pack(d,extended,sizeof extended);if(idx==1&&!flag)image(d,a,png,sizeof png);break;
 case 3:pack(d,compressed,sizeof compressed);d->nacp.lang_data.compressed_data.buffer_size=65535;image(d,a,png,sizeof png);break;
 case 4:if(src!=NsApplicationControlSource_StorageOnly)return 1;strcpy(d->nacp.lang_data.lang[3].name,"Fresh title");image(d,a,jpeg,sizeof jpeg);break;
 case 5:pack(d,short_stream,sizeof short_stream);image(d,a,jpeg,3);break;
 case 6:*a=sizeof*d+1;return 0;
 case 7:pack(d,oversized,sizeof oversized);break;
 case 10:if(!idx){d->nacp.apparent_platform=0;strcpy(d->nacp.lang_data.lang[3].name,"Base Switch title");image(d,a,jpeg,sizeof jpeg);}else{strcpy(d->nacp.lang_data.lang[3].name,"Switch 2 Edition title");image(d,a,png,sizeof png);}break;
 case 11:d->nacp.apparent_platform=99;strcpy(d->nacp.lang_data.lang[3].name,"Unknown platform");image(d,a,jpeg,sizeof jpeg);break;
 case 8:strcpy(d->nacp.lang_data.lang[3].name,"Unsupported image");image(d,a,(const unsigned char*)"GIF89a\x01\x00\x01\x00",10);break;
 default:return 1;
 }return 0;
}
Result nsGetApplicationControlData(NsApplicationControlSource src,u64 id,NsApplicationControlData*d,size_t cap,u64*a){calls++;if(id==9){strcpy(d->nacp.lang_data.lang[3].name,"Legacy localized title");image(d,a,jpeg,sizeof jpeg);return 0;}(void)src;(void)cap;return 1;}
int main(void){
 PlzInstalledProvider p;PlzInstalledNs*ns=plz_installed_ns_open(&p);assert(ns);PlzInstalledMetadata m;unsigned char*raw=malloc(0x20000);PlzIcon*ico=malloc(sizeof*ico);assert(raw&&ico);size_t n;
 assert(p.metadata(p.ctx,1,&m)&&!strcmp(m.name,"Localized title")&&!strcmp(m.publisher,"Localized publisher")&&!strcmp(m.version,"2.0")&&m.platform==PLZ_PLATFORM_SWITCH2&&m.icon_available&&m.play_age_known&&m.play_age_minutes==123);
 assert(plz_installed_ns_icon(ns,1,raw,0x20000,&n)&&n==sizeof jpeg&&plz_icon_decode(raw,n,ico)&&ico->w==16);
 assert(p.metadata(p.ctx,2,&m)&&!strcmp(m.name,"Extended language 27")&&!strcmp(m.publisher,"Extended publisher")&&m.icon_available&&!m.play_age_known);
 assert(plz_installed_ns_icon(ns,2,raw,0x20000,&n)&&n==sizeof png&&plz_icon_decode(raw,n,ico)&&ico->h==21);
 assert(p.metadata(p.ctx,3,&m)&&!m.name[0]&&m.icon_available&&!m.play_age_known);
 assert(p.metadata(p.ctx,4,&m)&&!strcmp(m.name,"Fresh title")&&m.icon_available&&!m.play_age_known);
 assert(p.metadata(p.ctx,5,&m)&&!m.name[0]&&!m.icon_available);
 assert(!plz_installed_ns_icon(ns,5,raw,0x20000,&n)&&n==0);
 assert(!p.metadata(p.ctx,6,&m));
 assert(p.metadata(p.ctx,7,&m)&&!m.name[0]&&!m.icon_available);
 assert(p.metadata(p.ctx,8,&m)&&!strcmp(m.name,"Unsupported image")&&!m.icon_available);
 assert(!plz_installed_ns_icon(ns,8,raw,0x20000,&n)&&n==0);
 assert(p.metadata(p.ctx,10,&m)&&!strcmp(m.name,"Switch 2 Edition title")&&m.platform==PLZ_PLATFORM_SWITCH2&&m.icon_available);
 assert(plz_installed_ns_icon(ns,10,raw,0x20000,&n)&&n==sizeof png);
 PlzInstalledNs*worker=plz_installed_ns_open_icons();assert(worker&&plz_installed_ns_decode_icon(worker,10,ico)&&ico->h==21&&ico->w==7);assert(!plz_installed_ns_decode_icon(worker,8,ico)&&!ico->w);plz_installed_ns_close(worker);
 assert(p.metadata(p.ctx,11,&m)&&m.platform==PLZ_PLATFORM_UNKNOWN);
 assert(p.metadata(p.ctx,9,&m)&&!strcmp(m.name,"Legacy localized title")&&m.icon_available);
 assert(plz_installed_ns_icon(ns,9,raw,0x20000,&n)&&n==sizeof jpeg);
 assert(!plz_installed_ns_icon(ns,1,raw,8,&n)&&n==0);
 unsigned char*data=malloc(0x6000);assert(data);assert(!plz_nacp_inflate_titles(compressed,sizeof compressed,data,0x5fff));assert(plz_nacp_inflate_titles(compressed,sizeof compressed,data,0x6000));assert(!plz_nacp_inflate_titles(short_stream,sizeof short_stream,data,0x6000));assert(!plz_nacp_inflate_titles(oversized,sizeof oversized,data,0x6000));
 free(data);free(raw);free(ico);plz_installed_ns_close(ns);assert(closed==2&&calls<300);
 puts("PASS compressed localized and extended NACP titles, invalid sizes, icon decode fallback legacy/alternate/174/fresh storage, PNG and unsupported formats");
}
