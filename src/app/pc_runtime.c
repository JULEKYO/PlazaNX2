/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "pc_runtime.h"
#include "sha256.h"
#include "config_replace.h"
#include "scan.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
static const PlzRuntimeDescriptor table[]={
 {PLZ_RUNTIME_BUTTERSCOTCH,PLZ_RT_UPSTREAM_ARTIFACT,"Butterscotch (GameMaker bytecode)","https://github.com/ButterscotchRunner/Butterscotch","sdmc:/switch/butterscotch/butterscotch.nro","sdmc:/switch/butterscotch/data.win","Upstream Switch 2 artifact exists. Undertale/Deltarune compatibility depends on game revision; hardware unverified.",NULL},
 {PLZ_RUNTIME_XASH3D,PLZ_RT_PORT_CANDIDATE,"Half-Life / Xash3D","https://github.com/FWGS/xash3d-fwgs",NULL,NULL,"Upstream Switch 1 port; Switch 2 rebuild and game libraries must be tested separately.",NULL},
 {PLZ_RUNTIME_TERRARIA,PLZ_RT_PORT_CANDIDATE,"Terraria / tModLoader","https://github.com/tModLoader/tModLoader",NULL,NULL,"Linux ARM64 support is not a native Switch 2 runtime.",NULL},
 {PLZ_RUNTIME_SOURCE1,PLZ_RT_UNAVAILABLE,"Half-Life 2","https://github.com/NaGaa95/hl2_nx",NULL,NULL,"Native wrapper exists but needs proprietary Android engine libraries; no authorized runtime established.",NULL},
 {PLZ_RUNTIME_PORTAL,PLZ_RT_UNAVAILABLE,"Portal","https://github.com/ValveSoftware/source-sdk-2013",NULL,NULL,"No authorized native PC runtime verified.",NULL},
 {PLZ_RUNTIME_PORTAL2,PLZ_RT_UNAVAILABLE,"Portal 2","https://github.com/ValveSoftware/source-sdk-2013",NULL,NULL,"No authorized native PC runtime verified.",NULL},
 {PLZ_RUNTIME_MEGABONK,PLZ_RT_UNAVAILABLE,"Megabonk","https://store.steampowered.com/app/3405340/Megabonk/",NULL,NULL,"No verified Switch 2 PC runtime.",NULL},
 {PLZ_RUNTIME_CRAB_CHAMPIONS,PLZ_RT_UNAVAILABLE,"Crab Champions","https://store.steampowered.com/app/774801/Crab_Champions/",NULL,NULL,"No verified Switch 2 PC runtime.",NULL},
 {PLZ_RUNTIME_DOOM,PLZ_RT_UPSTREAM_ARTIFACT,"Chocolate Doom (Doom II IWAD)","https://github.com/kurumuz/chocolate-doom-nx/releases/tag/20261114","sdmc:/switch/doom/doom.nro","sdmc:/switch/doom/doom2.wad","Pinned Switch 2 release; local Doom II IWAD and both cfg files required; hardware unverified.","fead81ce9a3c6303f874453c6e402a62a350c9b42a9b5a3384b3fbfb56310108"},
 {PLZ_RUNTIME_USER_PORT,PLZ_RT_USER_REVIEW,"User-installed native port",NULL,NULL,NULL,"User must verify source, authorized files and runtime compatibility. Plaza only hands off an existing NRO.",NULL}
};
const PlzRuntimeDescriptor*plz_runtime_descriptor(PlzRuntimeKind k){return (unsigned)k<PLZ_RUNTIME_COUNT?&table[k]:NULL;}
const char*plz_runtime_result_text(PlzRuntimeResult r){static const char*const text[]={"Local file review ready; compatibility unverified","No supported native runtime established","Unsafe or wrong local path","Ordinary NRO missing or not revalidated","Required user asset missing","Required user asset not a regular nonempty file","Runtime NRO exceeds review limit","Local read failed","Reviewed local files changed; review again","Explicit Open confirmation required","Review cancelled","Runtime release SHA-256 mismatch","Required default.cfg or chocolate-doom.cfg missing/invalid","Invalid Doom II IWAD metadata"};return (unsigned)r<sizeof text/sizeof text[0]?text[r]:"Unknown runtime result";}
static bool safe(const char*p){if(!p)return false;size_t n=strnlen(p,PLZ_RUNTIME_PATH_CAP);if(n<14||n>=PLZ_RUNTIME_PATH_CAP||strncmp(p,"sdmc:/switch/",13)||plz_inventory_reserved_relative(p+6)||plz_inventory_private_relative(p+6))return false;size_t start=6;for(size_t i=6;i<=n;i++){unsigned char c=p[i];if(c=='/'||!c){size_t m=i-start;if(!m||(m==1&&p[start]=='.')||(m==2&&p[start]=='.'&&p[start+1]=='.')||p[i-1]==' '||p[i-1]=='.')return false;start=i+1;}else if(c<32||c==127||c=='\\'||c==':'||c=='"')return false;}return true;}
static bool ends(const char*p,const char*s){size_t a=strlen(p),b=strlen(s);return a>=b&&!strcmp(p+a-b,s);}
/* Verify each directory component, never walk links on host. FAT has no
 * symlinks. Session root is the caller's existing trusted SD mount. */
static PlzRuntimeResult stat_path(const char*root,const char*p,char out[PLZ_PATH_CAP+PLZ_RUNTIME_PATH_CAP],struct stat*st,bool marker){if(!root||!safe(p))return PLZ_RT_INVALID_PATH;size_t n=strlen(root);int m=snprintf(out,PLZ_PATH_CAP+PLZ_RUNTIME_PATH_CAP,"%s%s%s",root,n&&root[n-1]=='/'?"":"/",p+6);if(m<0||(unsigned)m>=PLZ_PATH_CAP+PLZ_RUNTIME_PATH_CAP)return PLZ_RT_INVALID_PATH;size_t base=n+(n&&root[n-1]=='/'?0:1);for(char*q=out+base;*q;q++)if(*q=='/'){*q=0;struct stat d;int rc=plz_config_stat(out,&d);*q='/';if(rc)return marker?PLZ_RT_MARKER_MISSING:PLZ_RT_NRO_MISSING_OR_STALE;if(!S_ISDIR(d.st_mode))return PLZ_RT_INVALID_PATH;}if(plz_config_stat(out,st))return marker?PLZ_RT_MARKER_MISSING:PLZ_RT_NRO_MISSING_OR_STALE;if(!S_ISREG(st->st_mode)||st->st_size<=0)return marker?PLZ_RT_INVALID_MARKER:PLZ_RT_NRO_MISSING_OR_STALE;return PLZ_RT_OK;}
static bool same_stat(const struct stat*a,const struct stat*b){return a->st_size==b->st_size&&a->st_mtime==b->st_mtime&&a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&S_ISREG(b->st_mode);}
static uint32_t le32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static bool digest_is(const uint8_t*d,const char*expected){static const char hex[]="0123456789abcdef";for(unsigned i=0;i<32;i++)if(expected[i*2]!=hex[d[i]>>4]||expected[i*2+1]!=hex[d[i]&15])return false;return true;}
/* No lump contents are read. Check the original low-cost IWAD container
   metadata and three canonical Doom II lump names, not game playability. */
static PlzRuntimeResult doom_metadata(const char*path,const struct stat*st,PlzRuntimeCancel cancel,void*ctx,uint8_t digest[32]){
 FILE*f=fopen(path,"rb");if(!f)return PLZ_RT_IO;struct stat now;uint8_t b[16];PlzRuntimeResult r=PLZ_RT_INVALID_WAD;PlzSha256 h;plz_sha256_init(&h);
 if(!fstat(fileno(f),&now)&&same_stat(st,&now)&&fread(b,1,12,f)==12&&!memcmp(b,"IWAD",4)){
  uint32_t count=le32(b+4),off=le32(b+8);uint64_t size=(uint64_t)st->st_size;
  plz_sha256_update(&h,b,12);
  if(count>=3&&count<=65536&&off>=12&&off<=size&&(uint64_t)count*16<=size-off&&(uint64_t)(off_t)off==off&&!fseeko(f,(off_t)off,SEEK_SET)){
   unsigned names=0;bool valid=true;
   for(uint32_t i=0;i<count;i++){
    if((i%512)==0&&cancel&&cancel(ctx)){r=PLZ_RT_CANCELLED;valid=false;break;}
    if(fread(b,1,16,f)!=16){valid=false;break;}
    uint32_t pos=le32(b),len=le32(b+4);
    if((uint64_t)pos>size||(uint64_t)len>size-pos||(len&&(pos<12||(uint64_t)pos+len>off))){valid=false;break;}
    if(!memcmp(b+8,"MAP01\0\0\0",8))names|=1;
    if(len&&!memcmp(b+8,"PLAYPAL\0",8))names|=2;
    if(len&&!memcmp(b+8,"COLORMAP",8))names|=4;
    plz_sha256_update(&h,b,16);
   }
   if(valid&&names==7&&!fstat(fileno(f),&now)&&same_stat(st,&now)){plz_sha256_final(&h,digest);r=PLZ_RT_OK;}
  }
 }
 if(fclose(f)&&r==PLZ_RT_OK)r=PLZ_RT_IO;
 return r;
}
static const char*doom_aux[]={"sdmc:/switch/doom/default.cfg","sdmc:/switch/doom/chocolate-doom.cfg"};
PlzRuntimeResult plz_runtime_review_root(const char*root,PlzRuntimeKind k,const char*nro,const char*marker,PlzRuntimeCancel cancel,void*ctx,PlzRuntimeReview*out){if(!out)return PLZ_RT_IO;memset(out,0,sizeof*out);const PlzRuntimeDescriptor*d=plz_runtime_descriptor(k);if(!root||!d||(d->evidence!=PLZ_RT_UPSTREAM_ARTIFACT&&d->evidence!=PLZ_RT_USER_REVIEW))return PLZ_RT_NOT_SUPPORTED;if(d->native_nro){if(nro&&strncmp(nro,d->native_nro,PLZ_RUNTIME_PATH_CAP))return PLZ_RT_INVALID_PATH;nro=d->native_nro;}if(d->required_marker){if(marker&&strncmp(marker,d->required_marker,PLZ_RUNTIME_PATH_CAP))return PLZ_RT_INVALID_PATH;marker=d->required_marker;}if(!safe(nro)||!safe(marker)||!ends(nro,".nro")||!strcmp(nro,marker)||ends(marker,".nro")||ends(marker,".exe")||ends(marker,".dll")||ends(marker,".nup"))return PLZ_RT_INVALID_PATH;
 char host[PLZ_PATH_CAP+PLZ_RUNTIME_PATH_CAP],asset[PLZ_PATH_CAP+PLZ_RUNTIME_PATH_CAP];struct stat ns,as;PlzRuntimeResult r=stat_path(root,nro,host,&ns,false);if(r!=PLZ_RT_OK)return r;if((uint64_t)ns.st_size>PLZ_RUNTIME_MAX_NRO)return PLZ_RT_NRO_TOO_LARGE;if(cancel&&cancel(ctx))return PLZ_RT_CANCELLED;if(!plz_scan_revalidate_nro(root,nro))return PLZ_RT_NRO_MISSING_OR_STALE;r=stat_path(root,marker,asset,&as,true);if(r!=PLZ_RT_OK)return r;
 /* Only the runner is fully SHA-256 hashed; Butterscotch stays stat-only.
    Doom format review reads bounded header/directory metadata, not lump contents. */
 FILE*f=fopen(host,"rb");if(!f)return PLZ_RT_IO;struct stat opened;bool ok=!fstat(fileno(f),&opened)&&same_stat(&ns,&opened);PlzSha256 h;plz_sha256_init(&h);uint8_t buf[8192];uint64_t left=(uint64_t)ns.st_size;while(ok&&left){if(cancel&&cancel(ctx)){fclose(f);return PLZ_RT_CANCELLED;}size_t n=left>sizeof buf?sizeof buf:(size_t)left;if(fread(buf,1,n,f)!=n){ok=false;break;}plz_sha256_update(&h,buf,n);left-=n;}if(ok&&(fgetc(f)!=EOF||ferror(f)||fstat(fileno(f),&opened)||!same_stat(&ns,&opened)))ok=false;if(fclose(f))ok=false;if(!ok)return PLZ_RT_IO;
 uint8_t nro_digest[32],metadata[32]={0};plz_sha256_final(&h,nro_digest);
 if(d->expected_sha256&&!digest_is(nro_digest,d->expected_sha256)){
#if defined(PLZ_HOST_RECORDING) && !defined(__SWITCH__)
  /* Exactly one synthetic 128-byte NRO used only by recording tests. */
  if(k!=PLZ_RUNTIME_DOOM||!digest_is(nro_digest,"8e14aae351c2e1b706045a9f80c25a23b07cf25ab009a317990df1d7fbf43a3e"))return PLZ_RT_NRO_HASH_MISMATCH;
#else
  return PLZ_RT_NRO_HASH_MISMATCH;
#endif
 }
 struct stat aux[2],fresh;memset(aux,0,sizeof aux);
 if(k==PLZ_RUNTIME_DOOM){
  char unused[PLZ_PATH_CAP+PLZ_RUNTIME_PATH_CAP];for(unsigned i=0;i<2;i++)if(stat_path(root,doom_aux[i],unused,&aux[i],true)!=PLZ_RT_OK)return PLZ_RT_AUX_MISSING;
  r=doom_metadata(asset,&as,cancel,ctx,metadata);if(r!=PLZ_RT_OK)return r;
  for(unsigned i=0;i<2;i++)if(stat_path(root,doom_aux[i],unused,&fresh,true)!=PLZ_RT_OK||!same_stat(&aux[i],&fresh))return PLZ_RT_CHANGED;
 }
 if(stat_path(root,marker,asset,&fresh,true)!=PLZ_RT_OK||!same_stat(&as,&fresh)||stat_path(root,nro,host,&fresh,false)!=PLZ_RT_OK||!same_stat(&ns,&fresh))return PLZ_RT_CHANGED;
 out->kind=k;strcpy(out->nro,nro);strcpy(out->marker,marker);out->nro_size=(uint64_t)ns.st_size;out->marker_size=(uint64_t)as.st_size;out->marker_mtime=(int64_t)as.st_mtime;
 memcpy(out->nro_digest,nro_digest,32);memcpy(out->marker_metadata_digest,metadata,32);for(unsigned i=0;i<2;i++){out->aux_size[i]=(uint64_t)aux[i].st_size;out->aux_mtime[i]=(int64_t)aux[i].st_mtime;}return PLZ_RT_OK;
}
bool plz_runtime_review_matches(const PlzRuntimeReview*a,const PlzRuntimeReview*b){return a&&b&&a->kind==b->kind&&!strncmp(a->nro,b->nro,sizeof a->nro)&&!strncmp(a->marker,b->marker,sizeof a->marker)&&a->nro_size==b->nro_size&&a->marker_size==b->marker_size&&a->marker_mtime==b->marker_mtime&&!memcmp(a->nro_digest,b->nro_digest,32)&&!memcmp(a->marker_metadata_digest,b->marker_metadata_digest,32)&&!memcmp(a->aux_size,b->aux_size,sizeof a->aux_size)&&!memcmp(a->aux_mtime,b->aux_mtime,sizeof a->aux_mtime);}
PlzRuntimeResult plz_runtime_review(PlzSession*s,PlzRuntimeKind k,const char*nro,const char*marker,PlzRuntimeReview*out){PlzRuntimeResult r=plz_runtime_review_root(plz_session_sd_root(s),k,nro,marker,NULL,NULL,out);if(r!=PLZ_RT_OK)return r;const PlzEntry*entry=plz_entry_find(plz_session_library(s),out->nro);char valid[PLZ_RUNTIME_PATH_CAP];if(!entry||entry->hidden||!plz_session_homebrew_path(s,out->nro,valid,sizeof valid)||strcmp(valid,out->nro)){memset(out,0,sizeof*out);return PLZ_RT_NRO_MISSING_OR_STALE;}return PLZ_RT_OK;}
PlzRuntimeResult plz_runtime_launch(PlzSession*s,const PlzRuntimeReview*review,bool confirmed,const PlzLoader*loader,PlzLaunchResult*out){if(!out)return PLZ_RT_IO;*out=PLZ_LAUNCH_NOT_HOME_BREW;if(!review||!confirmed)return PLZ_RT_CONFIRM_REQUIRED;PlzRuntimeReview fresh;PlzRuntimeResult r=plz_runtime_review(s,review->kind,review->nro,review->marker,&fresh);if(r!=PLZ_RT_OK)return r;if(!plz_runtime_review_matches(review,&fresh))return PLZ_RT_CHANGED;*out=plz_launch_homebrew(s,fresh.nro,loader);return *out==PLZ_LAUNCH_NOT_HOME_BREW?PLZ_RT_NRO_MISSING_OR_STALE:PLZ_RT_OK;}
