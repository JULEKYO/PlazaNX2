/* SPDX-License-Identifier: ISC */
#include "cartridge.h"
#include "../core/config_replace.h"
#include <string.h>
#define PATH_CAP 1200
#define CARD_BYTES (12u+PLZ_CARD_HISTORY_LIMIT*8u+4u)
static bool includes(const uint64_t*ids,size_t n,uint64_t id){for(size_t i=0;i<n;i++)if(ids[i]==id)return true;return false;}
static bool valid_ids(const uint64_t*ids,size_t n,size_t cap){
 if(n>cap)return false;
 for(size_t i=0;i<n;i++)if(!ids[i]||includes(ids,i,ids[i]))return false;
 return true;
}
void plz_card_init(PlzCartridge*c){if(c)memset(c,0,sizeof*c);}
bool plz_card_known(const PlzCartridge*c,uint64_t id){return c&&id&&c->history.count<=PLZ_CARD_HISTORY_LIMIT&&includes(c->history.ids,c->history.count,id);}
bool plz_card_remember(PlzCartridge*c,uint64_t id){
 if(!c||!id||c->history.count>PLZ_CARD_HISTORY_LIMIT)return false;
 if(plz_card_known(c,id))return true;
 if(c->history.count==PLZ_CARD_HISTORY_LIMIT)return false;
 c->history.ids[c->history.count++]=id;c->dirty=true;return true;
}
bool plz_card_refresh(PlzCartridge*c,PlzCardRead read,void*ctx){
 if(!c)return false;
 PlzCardSnapshot s={0};
 bool ok=read&&read(ctx,&s)&&(s.presence==PLZ_CARD_EMPTY||s.presence==PLZ_CARD_PRESENT)&&
   (s.presence==PLZ_CARD_EMPTY?s.count==0:s.count>0)&&valid_ids(s.ids,s.count,PLZ_CARD_LIMIT);
 if(!ok)s=(PlzCardSnapshot){.presence=PLZ_CARD_UNAVAILABLE};
 c->card=s;
 if(ok)for(size_t i=0;i<s.count;i++)(void)plz_card_remember(c,s.ids[i]);
 return ok;
}
PlzCardStatus plz_card_status(const PlzCartridge*c,uint64_t id,PlzCardSource source){
 PlzCardStatus s={PLZ_CARD_SOURCE_UNKNOWN,PLZ_CARD_AVAIL_UNKNOWN,true};
 if(!c||!id)return s;
 bool present=c->card.presence==PLZ_CARD_PRESENT&&c->card.count<=PLZ_CARD_LIMIT&&includes(c->card.ids,c->card.count,id);
 bool physical=present||plz_card_known(c,id)||source==PLZ_CARD_SOURCE_PHYSICAL||source==PLZ_CARD_SOURCE_BOTH;
 bool installed=source==PLZ_CARD_SOURCE_INSTALLED||source==PLZ_CARD_SOURCE_BOTH;
 s.source=physical?(installed?PLZ_CARD_SOURCE_BOTH:PLZ_CARD_SOURCE_PHYSICAL):(installed?PLZ_CARD_SOURCE_INSTALLED:PLZ_CARD_SOURCE_UNKNOWN);
 if(present){s.availability=PLZ_CARD_AVAIL_PRESENT;s.block_launch=false;}
 else if(installed){s.availability=PLZ_CARD_AVAIL_INSTALLED;s.block_launch=false;} /* OS still owns launch entitlement. */
 else if(physical){
  s.block_launch=true;
  if(c->card.presence==PLZ_CARD_EMPTY)s.availability=PLZ_CARD_AVAIL_MISSING;
  else if(c->card.presence==PLZ_CARD_PRESENT)s.availability=PLZ_CARD_AVAIL_DIFFERENT;
 }
 return s;
}
PlzCardStatus plz_card_recheck(PlzCartridge*c,uint64_t id,PlzCardRead read,PlzCardReadSource source,void*ctx){
 if(!c||!id)return plz_card_status(c,id,PLZ_CARD_SOURCE_UNKNOWN);
 PlzCardSource src=source?source(ctx,id):PLZ_CARD_SOURCE_UNKNOWN;
 if(src==PLZ_CARD_SOURCE_PHYSICAL||src==PLZ_CARD_SOURCE_BOTH)(void)plz_card_remember(c,id);
 (void)plz_card_refresh(c,read,ctx);
 return plz_card_status(c,id,src);
}
static void put32(unsigned char*b,uint32_t x){for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(x>>(i*8));}
static uint32_t get32(const unsigned char*b){return(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}
static void put64(unsigned char*b,uint64_t x){put32(b,(uint32_t)x);put32(b+4,(uint32_t)(x>>32));}
static uint64_t get64(const unsigned char*b){return(uint64_t)get32(b)|((uint64_t)get32(b+4)<<32);}
static uint32_t crc(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c^UINT32_MAX;}
static bool path(char*out,const char*d,const char*n){
 if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;
 int len=snprintf(out,PATH_CAP,"%s/%s",d,n);return len>0&&len<PATH_CAP;
}
static PlzCardConfigResult read_config(const char*p,PlzCardHistory*out){
 struct stat st;if(plz_config_stat(p,&st))return errno==ENOENT?PLZ_CARD_CONFIG_MISSING:PLZ_CARD_CONFIG_IO;
 if(!S_ISREG(st.st_mode)||st.st_size!=CARD_BYTES)return PLZ_CARD_CONFIG_INVALID;
 unsigned char b[CARD_BYTES];FILE*f=fopen(p,"rb");if(!f)return PLZ_CARD_CONFIG_IO;
 bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF;bool io=ferror(f);if(fclose(f))io=true;
 if(io)return PLZ_CARD_CONFIG_IO;
 if(!ok||memcmp(b,"PLZCARD1",8)||get32(b+CARD_BYTES-4)!=crc(b,CARD_BYTES-4))return PLZ_CARD_CONFIG_INVALID;
 PlzCardHistory h={0};h.count=get32(b+8);
 if(h.count>PLZ_CARD_HISTORY_LIMIT)return PLZ_CARD_CONFIG_INVALID;
 for(size_t i=0;i<PLZ_CARD_HISTORY_LIMIT;i++){uint64_t id=get64(b+12+i*8);if(i<h.count)h.ids[i]=id;else if(id)return PLZ_CARD_CONFIG_INVALID;}
 if(!valid_ids(h.ids,h.count,PLZ_CARD_HISTORY_LIMIT))return PLZ_CARD_CONFIG_INVALID;
 *out=h;return PLZ_CARD_CONFIG_OK;
}
static PlzReplaceState validate(const char*p){PlzCardHistory h;PlzCardConfigResult r=read_config(p,&h);return r==PLZ_CARD_CONFIG_OK?PLZ_REPLACE_VALID:r==PLZ_CARD_CONFIG_MISSING?PLZ_REPLACE_MISSING:r==PLZ_CARD_CONFIG_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;}
PlzCardConfigResult plz_card_load(const char*d,PlzCartridge*c){
 char p[PATH_CAP],b[PATH_CAP],t[PATH_CAP];
 if(!c||!path(p,d,"cartridge.v1")||!path(b,d,"cartridge.v1.bak")||!path(t,d,"cartridge.v1.tmp"))return PLZ_CARD_CONFIG_IO;
 PlzCardHistory h;PlzCardConfigResult r=read_config(p,&h);
 if(r==PLZ_CARD_CONFIG_MISSING||r==PLZ_CARD_CONFIG_INVALID){PlzCardConfigResult br=read_config(b,&h);if(br==PLZ_CARD_CONFIG_OK)r=br;else if(r==PLZ_CARD_CONFIG_MISSING&&br==PLZ_CARD_CONFIG_MISSING)r=read_config(t,&h);else if(br!=PLZ_CARD_CONFIG_MISSING)r=br;}
 if(r==PLZ_CARD_CONFIG_OK){c->history=h;c->dirty=false;}
 return r;
}
PlzCardConfigResult plz_card_save(const char*d,PlzCartridge*c){
 if(!c||!valid_ids(c->history.ids,c->history.count,PLZ_CARD_HISTORY_LIMIT))return PLZ_CARD_CONFIG_INVALID;
 if(!c->dirty)return PLZ_CARD_CONFIG_OK;
 char p[PATH_CAP],b[PATH_CAP],t[PATH_CAP],q[PATH_CAP];
 if(!path(p,d,"cartridge.v1")||!path(b,d,"cartridge.v1.bak")||!path(t,d,"cartridge.v1.tmp")||!path(q,d,"cartridge.v1.corrupt"))return PLZ_CARD_CONFIG_IO;
 PlzReplaceState r=plz_config_prepare(d,p,b,t,q,validate);if(r!=PLZ_REPLACE_VALID)return r==PLZ_REPLACE_INVALID?PLZ_CARD_CONFIG_INVALID:PLZ_CARD_CONFIG_IO;
 unsigned char raw[CARD_BYTES]={0};memcpy(raw,"PLZCARD1",8);put32(raw+8,(uint32_t)c->history.count);
 for(size_t i=0;i<c->history.count;i++)put64(raw+12+i*8,c->history.ids[i]);
 put32(raw+CARD_BYTES-4,crc(raw,CARD_BYTES-4));FILE*f=fopen(t,"wbx");if(!f)return PLZ_CARD_CONFIG_IO;
 bool ok=fwrite(raw,1,sizeof raw,f)==sizeof raw&&fflush(f)==0;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;
 if(!ok){remove(t);return PLZ_CARD_CONFIG_IO;}
 if(!plz_config_commit(d,p,b,t,q,validate))return PLZ_CARD_CONFIG_IO;
 c->dirty=false;return PLZ_CARD_CONFIG_OK;
}
