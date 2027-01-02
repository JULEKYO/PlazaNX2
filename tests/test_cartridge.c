/* SPDX-License-Identifier: ISC */
#include "../src/app/cartridge.h"
#include "../src/platform/cartridge_ns.h"
#include <switch.h>
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
static bool inserted,remove_during_query,bad_presence,bad_list,bad_meta;
static u64 cards[PLZ_CARD_LIMIT];static s32 card_count,meta_count;
static NsApplicationContentMetaStatus metadata[32];
static unsigned rename_count,overwrite_count;
int __real_rename(const char*,const char*);
int __wrap_rename(const char*a,const char*b){struct stat st;rename_count++;if(!lstat(b,&st)){overwrite_count++;errno=EEXIST;return -1;}return __real_rename(a,b);}
Result nsIsGameCardInserted(bool*out){*out=inserted;return bad_presence?1:0;}
Result nsListApplicationIdOnGameCard(u64*out,s32 cap,s32*n){*n=card_count;for(s32 i=0;i<card_count&&i<cap;i++)out[i]=cards[i];if(remove_during_query)inserted=false;return bad_list?1:0;}
Result nsCountApplicationContentMeta(u64 id,s32*out){(void)id;*out=meta_count;return bad_meta?1:0;}
Result nsListApplicationContentMetaStatus(u64 id,s32 offset,NsApplicationContentMetaStatus*out,s32 cap,s32*n){(void)id;*n=meta_count-offset<cap?meta_count-offset:cap;memcpy(out,metadata+offset,(size_t)*n*sizeof*out);return bad_meta?1:0;}
static void meta(size_t i,uint64_t id,unsigned type,unsigned storage){metadata[i]=(NsApplicationContentMetaStatus){.meta_type=(uint8_t)type,.storageID=(uint8_t)storage,.application_id=id};}
static void expect(PlzCardStatus s,PlzCardSource source,PlzCardAvailability av,bool block){assert(s.source==source);assert(s.availability==av);assert(s.block_launch==block);}
int main(void){
 int ctx=1;PlzCartridge c;plz_card_init(&c);
 expect(plz_card_recheck(&c,1,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_UNKNOWN,PLZ_CARD_AVAIL_UNKNOWN,true);
 bad_meta=true;expect(plz_card_recheck(&c,9,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_UNKNOWN,PLZ_CARD_AVAIL_UNKNOWN,true);bad_meta=false;
 bad_presence=true;expect(plz_card_recheck(&c,9,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_UNKNOWN,PLZ_CARD_AVAIL_UNKNOWN,true);bad_presence=false;
 inserted=true;cards[0]=1;cards[1]=2;card_count=2;
 assert(plz_card_refresh(&c,plz_card_ns_snapshot,&ctx));assert(c.dirty&&plz_card_known(&c,1)&&plz_card_known(&c,2));
 expect(plz_card_status(&c,1,PLZ_CARD_SOURCE_UNKNOWN),PLZ_CARD_SOURCE_PHYSICAL,PLZ_CARD_AVAIL_PRESENT,false);
 inserted=false;
 expect(plz_card_recheck(&c,1,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_PHYSICAL,PLZ_CARD_AVAIL_MISSING,true);
 inserted=true;cards[0]=3;card_count=1;
 expect(plz_card_recheck(&c,1,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_PHYSICAL,PLZ_CARD_AVAIL_DIFFERENT,true);
 bad_presence=true;
 expect(plz_card_recheck(&c,1,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_PHYSICAL,PLZ_CARD_AVAIL_UNKNOWN,true);
 bad_presence=false;bad_list=true;assert(!plz_card_refresh(&c,plz_card_ns_snapshot,&ctx));bad_list=false;
 cards[0]=0;assert(!plz_card_refresh(&c,plz_card_ns_snapshot,&ctx));cards[0]=3;cards[1]=3;card_count=2;assert(!plz_card_refresh(&c,plz_card_ns_snapshot,&ctx));
 card_count=PLZ_CARD_LIMIT+1;assert(!plz_card_refresh(&c,plz_card_ns_snapshot,&ctx));card_count=1;remove_during_query=true;assert(!plz_card_refresh(&c,plz_card_ns_snapshot,&ctx));remove_during_query=false;
 meta_count=1;meta(0,4,NcmContentMetaType_Application,NcmStorageId_GameCard);
 expect(plz_card_recheck(&c,4,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_PHYSICAL,PLZ_CARD_AVAIL_MISSING,true);assert(plz_card_known(&c,4));
 meta(0,4,NcmContentMetaType_Patch,NcmStorageId_SdCard);
 expect(plz_card_recheck(&c,4,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_PHYSICAL,PLZ_CARD_AVAIL_MISSING,true);
 meta(0,4,NcmContentMetaType_Application,NcmStorageId_SdCard);
 expect(plz_card_recheck(&c,4,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_BOTH,PLZ_CARD_AVAIL_INSTALLED,false);
 meta(0,5,NcmContentMetaType_Application,NcmStorageId_BuiltInUser);
 expect(plz_card_recheck(&c,5,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_INSTALLED,PLZ_CARD_AVAIL_INSTALLED,false);assert(!plz_card_known(&c,5));
 meta_count=17;for(size_t i=0;i<16;i++)meta(i,6,NcmContentMetaType_Patch,NcmStorageId_GameCard);meta(16,6,NcmContentMetaType_Application,NcmStorageId_SdCard);
 assert(plz_card_ns_source(&ctx,6)==PLZ_CARD_SOURCE_INSTALLED);bad_meta=true;assert(plz_card_ns_source(&ctx,6)==PLZ_CARD_SOURCE_UNKNOWN);bad_meta=false;
 char dir[]="/tmp/plz-cartridge-XXXXXX";assert(mkdtemp(dir));assert(plz_card_save(dir,&c)==PLZ_CARD_CONFIG_OK&&!c.dirty);
 assert(plz_card_remember(&c,7));assert(plz_card_save(dir,&c)==PLZ_CARD_CONFIG_OK&&!c.dirty);assert(rename_count>=3&&overwrite_count==0);
 PlzCartridge loaded;plz_card_init(&loaded);assert(plz_card_load(dir,&loaded)==PLZ_CARD_CONFIG_OK&&!loaded.dirty);assert(plz_card_known(&loaded,1)&&plz_card_known(&loaded,7)&&!plz_card_known(&loaded,5));
 inserted=false;meta_count=0;expect(plz_card_recheck(&loaded,7,plz_card_ns_snapshot,plz_card_ns_source,&ctx),PLZ_CARD_SOURCE_PHYSICAL,PLZ_CARD_AVAIL_MISSING,true);
 char primary[256],backup[256];snprintf(primary,sizeof primary,"%s/cartridge.v1",dir);snprintf(backup,sizeof backup,"%s/cartridge.v1.bak",dir);
 FILE*f=fopen(primary,"wb");assert(f);assert(fputs("corrupted",f)>=0&&!fclose(f));
 plz_card_init(&loaded);assert(plz_card_load(dir,&loaded)==PLZ_CARD_CONFIG_OK&&plz_card_known(&loaded,1)&&!plz_card_known(&loaded,7));
 assert(unlink(primary)==0&&unlink(backup)==0&&rmdir(dir)==0);
 puts("Cartridge: inserted/exact multi-ID, empty, wrong card, removal race, invalid/failed API, patches ignored, installed base vs physical, persistence/FAT generations PASS");
}
