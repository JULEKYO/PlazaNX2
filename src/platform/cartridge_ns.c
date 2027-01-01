/* SPDX-License-Identifier: ISC */
#include "cartridge_ns.h"
#include <switch.h>
/* NS reads only; application IDs are not card serials. Do not mount or read the card. */
bool plz_card_ns_snapshot(void*ctx,PlzCardSnapshot*out){
 if(!ctx||!out)return false;
 bool inserted=false,after=false;
 if(R_FAILED(nsIsGameCardInserted(&inserted)))return false;
 if(!inserted){*out=(PlzCardSnapshot){.presence=PLZ_CARD_EMPTY};return true;}
 PlzCardSnapshot s={.presence=PLZ_CARD_PRESENT};s32 n=0;
 if(R_FAILED(nsListApplicationIdOnGameCard(s.ids,PLZ_CARD_LIMIT,&n))||n<=0||n>(s32)PLZ_CARD_LIMIT||R_FAILED(nsIsGameCardInserted(&after))||!after)return false;
 s.count=(size_t)n;*out=s;return true;
}
PlzCardSource plz_card_ns_source(void*ctx,uint64_t id){
 if(!ctx||!id)return PLZ_CARD_SOURCE_UNKNOWN;
 s32 total=0;if(R_FAILED(nsCountApplicationContentMeta(id,&total))||total<1||total>512)return PLZ_CARD_SOURCE_UNKNOWN;
 bool card=false,installed=false;
 for(s32 offset=0;offset<total;){
  NsApplicationContentMetaStatus meta[16]={0};s32 count=0,want=total-offset<16?total-offset:16;
  if(R_FAILED(nsListApplicationContentMetaStatus(id,offset,meta,want,&count))||count<=0||count>want)return PLZ_CARD_SOURCE_UNKNOWN;
  for(s32 i=0;i<count;i++){
   if(meta[i].application_id!=id||meta[i].meta_type!=NcmContentMetaType_Application)continue;
   if(meta[i].storageID==NcmStorageId_GameCard)card=true;
   else if(meta[i].storageID==NcmStorageId_BuiltInUser||meta[i].storageID==NcmStorageId_SdCard)installed=true;
  }
  offset+=count;
 }
 return card?(installed?PLZ_CARD_SOURCE_BOTH:PLZ_CARD_SOURCE_PHYSICAL):(installed?PLZ_CARD_SOURCE_INSTALLED:PLZ_CARD_SOURCE_UNKNOWN);
}
