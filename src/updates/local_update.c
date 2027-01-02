/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "local_update.h"
#include "config_replace.h"
#include "sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <inttypes.h>
#define P_CAP 1024
#define ASET_LEN 56
#define NACP_LEN 0x4000
typedef struct { char app[P_CAP],live[P_CAP],base[P_CAP],tx[P_CAP],record[P_CAP],candidate[P_CAP],previous[P_CAP],install[P_CAP],displaced[P_CAP],rollback[P_CAP],recovery[P_CAP]; } Paths;
typedef enum { FILE_ABSENT,FILE_EXACT,FILE_WRONG } Match;
static bool hexn(const char*s,size_t n){
 if(!s||strlen(s)!=n)return false;
 for(size_t i=0;i<n;i++)if(!((s[i]>='a'&&s[i]<='f')||(s[i]>='0'&&s[i]<='9')))return false;
 return true;
}
static bool join(char*out,const char*a,const char*b){
 if(!a||!b||!*a)return false;
 int n=snprintf(out,P_CAP,"%s%s%s",a,a[strlen(a)-1]=='/'?"":"/",b);
 return n>0&&n<P_CAP;
}
static PlzLuResult missing(void){return errno==ENOENT?PLZ_LU_MISSING:PLZ_LU_IO;}
static PlzLuResult directory(const char*p,bool create){
 struct stat s;
 if(!plz_config_stat(p,&s))return S_ISDIR(s.st_mode)?PLZ_LU_OK:PLZ_LU_INVALID;
 if(errno!=ENOENT||!create)return missing();
 return mkdir(p,0700)==0?PLZ_LU_OK:PLZ_LU_IO;
}
static PlzLuResult root_directory(const char*root,bool sd){
 if(!root||strlen(root)>P_CAP-256)return PLZ_LU_INVALID;
#if (defined(__SWITCH__) || defined(__SWITCH2__)) && !defined(PLZ_HOST_RECORDING)
 if(sd){if(strcmp(root,"sdmc:")&&strcmp(root,"sdmc:/"))return PLZ_LU_INVALID;}
 else if(strcmp(root,PLZ_LU_INBOX))return PLZ_LU_INVALID;
 return directory(root,false);
#else
 (void)sd;
 if(root[0]!='/'||!root[1]||root[strlen(root)-1]=='/')return PLZ_LU_INVALID;
 char path[P_CAP];strcpy(path,root);
 for(char*p=path+1;;p++)if(*p=='/'||!*p){
  char keep=*p;*p=0;const char*component=strrchr(path,'/')+1;
  if(!*component||!strcmp(component,".")||!strcmp(component,".."))return PLZ_LU_INVALID;
  PlzLuResult r=directory(path,false);if(r!=PLZ_LU_OK)return r;
  *p=keep;if(!keep)break;
 }
 return PLZ_LU_OK;
#endif
}
static PlzLuResult app_paths(const char*sd,Paths*p){
 memset(p,0,sizeof*p);PlzLuResult r=root_directory(sd,true);if(r!=PLZ_LU_OK)return r;
 char parent[P_CAP];if(!join(parent,sd,"switch")||!join(p->app,parent,"Plaza-NX2"))return PLZ_LU_INVALID;
 r=directory(parent,false);if(r!=PLZ_LU_OK)return r;
 r=directory(p->app,false);if(r!=PLZ_LU_OK)return r;
 if(!join(p->live,p->app,"Plaza-NX2.nro")||!join(p->base,p->app,".plaza-update"))return PLZ_LU_INVALID;
 return PLZ_LU_OK;
}
static bool tx_paths(Paths*p,const char*sha){
 return hexn(sha,64)&&join(p->tx,p->base,sha)&&join(p->record,p->tx,"request")&&
 join(p->candidate,p->tx,"candidate.bin")&&join(p->previous,p->tx,"previous.bin")&&
 join(p->install,p->tx,"install.tmp")&&join(p->displaced,p->tx,"displaced.bin")&&
 join(p->rollback,p->tx,"rollback.tmp")&&join(p->recovery,p->tx,"recovery.tmp");
}
static PlzLuResult regular_open(const char*p,FILE**out,uint64_t max,struct stat*st){
 *out=NULL;if(plz_config_stat(p,st))return missing();
 if(!S_ISREG(st->st_mode)||st->st_size<0||(uint64_t)st->st_size>max)return PLZ_LU_INVALID;
 int flags=O_RDONLY;
#ifndef __SWITCH__
 flags|=O_NOFOLLOW;
#endif
 int fd=open(p,flags);if(fd<0)return missing();
 if(fstat(fd,st)||!S_ISREG(st->st_mode)||st->st_size<0||(uint64_t)st->st_size>max){close(fd);return PLZ_LU_INVALID;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return PLZ_LU_IO;}
 *out=f;return PLZ_LU_OK;
}
static bool same_stat(const struct stat*a,const struct stat*b){
 return a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mtime==b->st_mtime&&a->st_ctime==b->st_ctime;
}
static bool still_regular(FILE*f,const char*p,const struct stat*before){
 struct stat open_now,path_now;
 return !fstat(fileno(f),&open_now)&&!plz_config_stat(p,&path_now)&&S_ISREG(path_now.st_mode)&&same_stat(before,&open_now)&&same_stat(before,&path_now);
}
static uint32_t le32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t le64(const unsigned char*p){return (uint64_t)le32(p)|((uint64_t)le32(p+4)<<32);}
static bool read_at(FILE*f,uint64_t p,void*b,size_t n){return p<=PLZ_LU_NRO_MAX&&!fseek(f,(long)p,SEEK_SET)&&fread(b,1,n,f)==n;}
static bool section(uint64_t off,uint64_t len,uint64_t left){return len?off>=ASET_LEN&&off<=left&&len<=left-off:off==0||off<=left;}
static bool overlap(uint64_t a,uint64_t al,uint64_t b,uint64_t bl){return al&&bl&&a<b+bl&&b<a+al;}
static bool field_equal(const unsigned char*s,size_t max,const char*expected){size_t n=strlen(expected);return n<max&&!memcmp(s,expected,n)&&s[n]==0;}
static bool metadata(FILE*f,uint64_t size,PlzLuImage*out){
 unsigned char h[128],a[ASET_LEN];
 if(size<128+ASET_LEN+NACP_LEN||!read_at(f,0,h,sizeof h)||memcmp(h+16,"NRO0",4))return false;
 uint64_t end=le32(h+24);if(end<128||end>size||size-end<ASET_LEN||!read_at(f,end,a,sizeof a)||memcmp(a,"ASET",4)||le32(a+4))return false;
 uint64_t left=size-end,io=le64(a+8),il=le64(a+16),no=le64(a+24),nl=le64(a+32),ro=le64(a+40),rl=le64(a+48);
 if(nl!=NACP_LEN||!section(io,il,left)||!section(no,nl,left)||!section(ro,rl,left)||overlap(io,il,no,nl)||overlap(io,il,ro,rl)||overlap(no,nl,ro,rl))return false;
 unsigned char nacp[NACP_LEN];if(!read_at(f,end+no,nacp,sizeof nacp)||nacp[0x3215]!=0)return false;
 bool identified=false;const char*titles[]={"Plaza-NX2 Test","Plaza-NX2","PlazaNX2"};const char*authors[]={"Plaza-NX2","JULEKYO"};
 for(size_t i=0;i<16&&!identified;i++){
  const unsigned char*p=nacp+i*0x300u;
  for(size_t j=0;j<sizeof titles/sizeof *titles&&!identified;j++)if(field_equal(p,0x200,titles[j]))
   for(size_t k=0;k<sizeof authors/sizeof *authors;k++)if(field_equal(p+0x200,0x100,authors[k])){strcpy(out->name,titles[j]);strcpy(out->publisher,authors[k]);identified=true;break;}
 }
 if(!identified)return false;
 size_t n=0;for(;n<16&&nacp[0x3060+n];n++){unsigned char c=nacp[0x3060+n];if(c<33||c>126)return false;out->version[n]=(char)c;}
 out->version[n]=0;return n>0;
}
static PlzLuResult image(const char*p,PlzLuImage*out){
 memset(out,0,sizeof*out);FILE*f;struct stat st;
 PlzLuResult r=regular_open(p,&f,PLZ_LU_NRO_MAX,&st);if(r!=PLZ_LU_OK)return r;
 out->size=(uint64_t)st.st_size;
 if(!metadata(f,out->size,out)||fseek(f,0,SEEK_SET)){fclose(f);return PLZ_LU_INVALID;}
 PlzSha256 h;plz_sha256_init(&h);unsigned char b[16384],digest[32];uint64_t remaining=out->size;
 while(remaining){size_t n=remaining>sizeof b?sizeof b:(size_t)remaining;if(fread(b,1,n,f)!=n){r=PLZ_LU_IO;break;}plz_sha256_update(&h,b,n);remaining-=n;}
 if(fgetc(f)!=EOF||ferror(f)||!still_regular(f,p,&st))r=PLZ_LU_CHANGED;
 if(fclose(f)&&r==PLZ_LU_OK)r=PLZ_LU_IO;
 if(r!=PLZ_LU_OK)return r;
 plz_sha256_final(&h,digest);for(size_t i=0;i<32;i++)snprintf(out->sha256+i*2,3,"%02x",digest[i]);
 return PLZ_LU_OK;
}
static PlzLuResult short_file(const char*p,char*b,size_t cap){
 FILE*f;struct stat st;PlzLuResult r=regular_open(p,&f,cap-1,&st);if(r!=PLZ_LU_OK)return r;
 size_t n=(size_t)st.st_size;
 if(fread(b,1,n,f)!=n||fgetc(f)!=EOF||ferror(f)||!still_regular(f,p,&st))r=PLZ_LU_CHANGED;
 if(fclose(f)&&r==PLZ_LU_OK)r=PLZ_LU_IO;
 if(r==PLZ_LU_OK){if(memchr(b,0,n))return PLZ_LU_INVALID;b[n]=0;}
 return r;
}
static PlzLuResult package_paths(const char*root,char*source,char*sha,char*commit){
 PlzLuResult r=root_directory(root,false);if(r!=PLZ_LU_OK)return r;
 char d[P_CAP],e[P_CAP],p[P_CAP],b[256];
 if(!join(d,root,"switch")||!join(e,d,"Plaza-NX2")||!join(source,e,"Plaza-NX2.nro"))return PLZ_LU_INVALID;
 r=directory(d,false);if(r!=PLZ_LU_OK)return r;r=directory(e,false);if(r!=PLZ_LU_OK)return r;
 if(!join(p,root,"SHA256SUMS.txt"))return PLZ_LU_INVALID;
 r=short_file(p,b,sizeof b);if(r!=PLZ_LU_OK)return r;
 if(strlen(b)!=64+2+strlen(PLZ_LU_RELATIVE)+1||strcmp(b+64,"  " PLZ_LU_RELATIVE "\n"))return PLZ_LU_INVALID;
 b[64]=0;if(!hexn(b,64))return PLZ_LU_INVALID;strcpy(sha,b);
 if(!join(p,root,"BUILD-COMMIT.txt"))return PLZ_LU_INVALID;
 r=short_file(p,b,sizeof b);if(r!=PLZ_LU_OK)return r;
 if(strlen(b)!=41||b[40]!='\n')return PLZ_LU_INVALID;
 b[40]=0;if(!hexn(b,40))return PLZ_LU_INVALID;strcpy(commit,b);
 return PLZ_LU_OK;
}
static PlzLuResult probe(const char*sd,const char*package,PlzLuProbe*out,Paths*p,char source[P_CAP]){
 memset(out,0,sizeof*out);PlzLuResult r=app_paths(sd,p);if(r!=PLZ_LU_OK)return r;
 char expected[65];r=package_paths(package,source,expected,out->commit);if(r!=PLZ_LU_OK)return r;
 r=image(source,&out->candidate);if(r!=PLZ_LU_OK)return r;
 if(strcmp(expected,out->candidate.sha256))return PLZ_LU_CHANGED;
 r=image(p->live,&out->current);if(r!=PLZ_LU_OK)return r;
 return !strcmp(out->current.sha256,out->candidate.sha256)?PLZ_LU_SAME_VERSION:PLZ_LU_OK;
}
PlzLuResult plz_lu_probe(const char*sd,const char*package,PlzLuProbe*out){
 if(!out)return PLZ_LU_INVALID;
 Paths*p=malloc(sizeof*p);if(!p)return PLZ_LU_IO;
 char source[P_CAP];PlzLuResult r=probe(sd,package,out,p,source);free(p);return r;
}
PlzLuResult plz_lu_current_image(const char*sd,PlzLuImage*out){
 if(!out)return PLZ_LU_INVALID;
 memset(out,0,sizeof*out);
 Paths*p=malloc(sizeof*p);if(!p)return PLZ_LU_IO;
 PlzLuResult r=app_paths(sd,p);if(r==PLZ_LU_OK)r=image(p->live,out);free(p);
 if(r!=PLZ_LU_OK)memset(out,0,sizeof*out);
 return r;
}
static PlzLuResult sync_file(FILE*f){
 bool ok=fflush(f)==0;
#ifndef __SWITCH__
 if(fsync(fileno(f)))ok=false;
#endif
 if(fclose(f))ok=false;
 return ok?PLZ_LU_OK:PLZ_LU_IO;
}
static bool vacant(const char*p){return plz_config_file_state(p)==PLZ_REPLACE_MISSING;}
static PlzLuResult move_new(const char*from,const char*to,const char*from_dir,const char*to_dir){
 if(plz_config_file_state(from)!=PLZ_REPLACE_VALID||!vacant(to))return PLZ_LU_CONFLICT;
 if(rename(from,to))return PLZ_LU_IO;
 bool synced=plz_config_sync_dir(from_dir);if(strcmp(from_dir,to_dir)&&!plz_config_sync_dir(to_dir))synced=false;
 return synced?PLZ_LU_OK:PLZ_LU_RECOVERY_REQUIRED;
}
static Match match(const char*p,const char*sha,uint64_t bytes){
 PlzLuImage i;PlzLuResult r=image(p,&i);if(r==PLZ_LU_MISSING)return FILE_ABSENT;
 return r==PLZ_LU_OK&&bytes==i.size&&!strcmp(sha,i.sha256)?FILE_EXACT:FILE_WRONG;
}
static PlzLuResult copy_known(const char*source,const char*dest,const char*sha,uint64_t bytes){
 if(!vacant(dest))return PLZ_LU_CONFLICT;
 FILE*in;struct stat st;PlzLuResult r=regular_open(source,&in,PLZ_LU_NRO_MAX,&st);
 if(r!=PLZ_LU_OK)return r;
 if((uint64_t)st.st_size!=bytes){fclose(in);return PLZ_LU_CHANGED;}
 int fd=open(dest,O_WRONLY|O_CREAT|O_EXCL,0600);
 if(fd<0){fclose(in);return PLZ_LU_CONFLICT;}
 FILE*out=fdopen(fd,"wb");if(!out){close(fd);fclose(in);return PLZ_LU_IO;}
 unsigned char b[16384];uint64_t left=bytes;while(left){size_t n=left>sizeof b?sizeof b:(size_t)left;if(fread(b,1,n,in)!=n||fwrite(b,1,n,out)!=n){r=PLZ_LU_IO;break;}left-=n;}
 if(fgetc(in)!=EOF||ferror(in)||!still_regular(in,source,&st))r=PLZ_LU_CHANGED;
 if(fclose(in)&&r==PLZ_LU_OK)r=PLZ_LU_IO;
 PlzLuResult flushed=sync_file(out);if(flushed!=PLZ_LU_OK&&r==PLZ_LU_OK)r=flushed;
 if(r==PLZ_LU_OK&&match(dest,sha,bytes)!=FILE_EXACT)r=PLZ_LU_CHANGED;
 if(r!=PLZ_LU_OK)(void)remove(dest); /* exclusively created by this call */
 return r;
}
static bool bytes_parse(const char*s,uint64_t*out){
 if(!s||!*s)return false;
 uint64_t n=0;
 for(;*s;s++){if(*s<'0'||*s>'9'||n>PLZ_LU_NRO_MAX/10u)return false;n=n*10u+(unsigned)(*s-'0');if(n>PLZ_LU_NRO_MAX)return false;}
 if(n<128+ASET_LEN+NACP_LEN)return false;
 *out=n;return true;
}
static bool split_pair(char*s,const char*prefix,char sha[65],uint64_t*bytes){
 size_t n=strlen(prefix);if(strncmp(s,prefix,n))return false;
 char*space=strchr(s+n,' ');if(!space)return false;*space++=0;
 if(!hexn(s+n,64)||!bytes_parse(space,bytes))return false;
 strcpy(sha,s+n);return true;
}
static PlzLuResult record_read(Paths*p,PlzLuStatus*out){
 char b[512];PlzLuResult r=short_file(p->record,b,sizeof b);if(r!=PLZ_LU_OK)return r;
 memset(out,0,sizeof*out);char*lines[5],*cur=b;
 for(size_t i=0;i<5;i++){lines[i]=cur;char*next=strchr(cur,'\n');if(!next)return PLZ_LU_INVALID;*next=0;cur=next+1;}
 if(*cur||strcmp(lines[0],"PLZUPD1")||strncmp(lines[1],"commit ",7)||!hexn(lines[1]+7,40)||
    !split_pair(lines[2],"old ",out->old_sha,&out->old_bytes)||!split_pair(lines[3],"new ",out->new_sha,&out->new_bytes)||strcmp(lines[4],PLZ_LU_RELATIVE)||!strcmp(out->old_sha,out->new_sha))return PLZ_LU_INVALID;
 strcpy(out->commit,lines[1]+7);
 return PLZ_LU_OK;
}
static PlzLuResult record_write(Paths*p,const PlzLuProbe*approved){
 char tmp[P_CAP];if(!join(tmp,p->tx,"request.tmp")||!vacant(tmp)||!vacant(p->record))return PLZ_LU_CONFLICT;
 int fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return PLZ_LU_CONFLICT;
 FILE*f=fdopen(fd,"wb");if(!f){close(fd);return PLZ_LU_IO;}
 bool ok=fprintf(f,"PLZUPD1\ncommit %s\nold %s %" PRIu64 "\nnew %s %" PRIu64 "\n%s\n",approved->commit,approved->current.sha256,approved->current.size,approved->candidate.sha256,approved->candidate.size,PLZ_LU_RELATIVE)>0;
 if(sync_file(f)!=PLZ_LU_OK||!ok)return PLZ_LU_IO;
 return move_new(tmp,p->record,p->tx,p->tx);
}
static PlzLuResult state(Paths*p,const char*sha,PlzLuStatus*out){
 memset(out,0,sizeof*out);PlzLuResult r=directory(p->base,false);if(r!=PLZ_LU_OK)return r;
 r=directory(p->tx,false);if(r!=PLZ_LU_OK)return r;
 r=record_read(p,out);if(r!=PLZ_LU_OK){out->phase=PLZ_LU_UNRESOLVED;return r==PLZ_LU_MISSING?PLZ_LU_CONFLICT:r;}
 if(strcmp(sha,out->new_sha)||match(p->candidate,out->new_sha,out->new_bytes)!=FILE_EXACT){out->phase=PLZ_LU_UNRESOLVED;return PLZ_LU_CHANGED;}
 Match previous=match(p->previous,out->old_sha,out->old_bytes),disp=match(p->displaced,out->new_sha,out->new_bytes);
 Match install=match(p->install,out->new_sha,out->new_bytes),rollback=match(p->rollback,out->old_sha,out->old_bytes),recover=match(p->recovery,out->old_sha,out->old_bytes);
 if(previous==FILE_WRONG||disp==FILE_WRONG||install==FILE_WRONG||rollback==FILE_WRONG||recover==FILE_WRONG){out->phase=PLZ_LU_UNRESOLVED;return PLZ_LU_CONFLICT;}
 out->have_previous=previous==FILE_EXACT;
 Match live_old=match(p->live,out->old_sha,out->old_bytes);
 Match live_new=live_old==FILE_ABSENT?FILE_ABSENT:match(p->live,out->new_sha,out->new_bytes);
 if(live_old==FILE_EXACT){
  if(previous==FILE_ABSENT&&disp==FILE_ABSENT&&rollback==FILE_ABSENT&&recover==FILE_ABSENT)out->phase=PLZ_LU_PENDING;
  else if(previous==FILE_EXACT)out->phase=PLZ_LU_ROLLED_BACK;
  else out->phase=PLZ_LU_UNRESOLVED;
 }else if(live_new==FILE_EXACT&&previous==FILE_EXACT&&disp==FILE_ABSENT&&install==FILE_ABSENT)out->phase=PLZ_LU_APPLIED;
 else if(live_old==FILE_ABSENT&&previous==FILE_EXACT)out->phase=PLZ_LU_NEEDS_RECOVERY;
 else out->phase=PLZ_LU_UNRESOLVED;
 return out->phase==PLZ_LU_UNRESOLVED?PLZ_LU_CONFLICT:PLZ_LU_OK;
}
PlzLuResult plz_lu_status(const char*sd,const char*sha,PlzLuStatus*out){
 if(!out)return PLZ_LU_INVALID;
 memset(out,0,sizeof*out);
 Paths*p=malloc(sizeof*p);if(!p)return PLZ_LU_IO;
 PlzLuResult r=app_paths(sd,p);if(r==PLZ_LU_OK)r=tx_paths(p,sha)?state(p,sha,out):PLZ_LU_INVALID;
 free(p);return r;
}
static bool same_probe(const PlzLuProbe*a,const PlzLuProbe*b){
 return memchr(a->current.sha256,0,sizeof a->current.sha256)&&memchr(a->candidate.sha256,0,sizeof a->candidate.sha256)&&memchr(a->commit,0,sizeof a->commit)&&hexn(a->current.sha256,64)&&hexn(a->candidate.sha256,64)&&hexn(a->commit,40)&&!strcmp(a->current.sha256,b->current.sha256)&&!strcmp(a->candidate.sha256,b->candidate.sha256)&&!strcmp(a->commit,b->commit)&&a->current.size==b->current.size&&a->candidate.size==b->candidate.size;
}
PlzLuResult plz_lu_stage(const char*sd,const char*package,const PlzLuProbe*approved,bool confirmed){
 if(!confirmed)return PLZ_LU_CONFIRM_REQUIRED;
 if(!approved)return PLZ_LU_INVALID;
 Paths*p=malloc(sizeof*p);if(!p)return PLZ_LU_IO;
 char source[P_CAP],tmp[P_CAP];PlzLuProbe now;PlzLuResult r=probe(sd,package,&now,p,source);if(r!=PLZ_LU_OK)goto done;
 if(!same_probe(approved,&now)){r=PLZ_LU_CHANGED;goto done;}
 if(!tx_paths(p,now.candidate.sha256)){r=PLZ_LU_INVALID;goto done;}
 r=directory(p->base,true);if(r!=PLZ_LU_OK)goto done;
 if(!plz_config_sync_dir(p->app)){r=PLZ_LU_IO;goto done;}
 struct stat st;if(!plz_config_stat(p->tx,&st)){
  if(!S_ISDIR(st.st_mode)){r=PLZ_LU_CONFLICT;goto done;}
  PlzLuStatus prior;r=state(p,now.candidate.sha256,&prior);
  if(r==PLZ_LU_OK&&prior.phase==PLZ_LU_PENDING&&!strcmp(prior.old_sha,now.current.sha256)&&!strcmp(prior.commit,now.commit)){r=PLZ_LU_OK;goto done;}
  r=PLZ_LU_CONFLICT;goto done;
 }else if(errno!=ENOENT){r=PLZ_LU_IO;goto done;}
 if(mkdir(p->tx,0700)||!plz_config_sync_dir(p->base)){r=PLZ_LU_IO;goto done;}
 if(!join(tmp,p->tx,"candidate.tmp")){r=PLZ_LU_INVALID;goto done;}
 r=copy_known(source,tmp,now.candidate.sha256,now.candidate.size);if(r!=PLZ_LU_OK)goto done;
 r=move_new(tmp,p->candidate,p->tx,p->tx);if(r!=PLZ_LU_OK)goto done;
 if(match(p->live,now.current.sha256,now.current.size)!=FILE_EXACT){r=PLZ_LU_CHANGED;goto done;}
 r=record_write(p,&now);
done:free(p);return r;
}
#if !defined(__SWITCH__) && !defined(__SWITCH2__)
static PlzLuResult staged_copy(const char*from,const char*to,const char*sha,uint64_t bytes){
 Match m=match(to,sha,bytes);return m==FILE_EXACT?PLZ_LU_OK:m==FILE_ABSENT?copy_known(from,to,sha,bytes):PLZ_LU_CONFLICT;
}
static PlzLuResult offline(const char*sd,const char*sha,bool confirmed,int mode){
 if(!confirmed)return PLZ_LU_CONFIRM_REQUIRED;
 Paths*p=malloc(sizeof*p);if(!p)return PLZ_LU_IO;
 PlzLuResult r=app_paths(sd,p);if(r!=PLZ_LU_OK)goto done;
 if(!tx_paths(p,sha)){r=PLZ_LU_INVALID;goto done;}
 PlzLuStatus s;r=state(p,sha,&s);if(r!=PLZ_LU_OK)goto done;
 if(mode==0){
  if(s.phase!=PLZ_LU_PENDING){r=s.phase==PLZ_LU_NEEDS_RECOVERY?PLZ_LU_RECOVERY_REQUIRED:PLZ_LU_CONFLICT;goto done;}
  r=staged_copy(p->candidate,p->install,s.new_sha,s.new_bytes);if(r!=PLZ_LU_OK)goto done;
  if(match(p->live,s.old_sha,s.old_bytes)!=FILE_EXACT||!vacant(p->previous)){r=PLZ_LU_CHANGED;goto done;}
  r=move_new(p->live,p->previous,p->app,p->tx);if(r!=PLZ_LU_OK)goto done;
  if(match(p->previous,s.old_sha,s.old_bytes)!=FILE_EXACT||match(p->install,s.new_sha,s.new_bytes)!=FILE_EXACT){r=PLZ_LU_RECOVERY_REQUIRED;goto done;}
  r=move_new(p->install,p->live,p->tx,p->app);
 }else if(mode==1){
  if(s.phase!=PLZ_LU_APPLIED){r=s.phase==PLZ_LU_NEEDS_RECOVERY?PLZ_LU_RECOVERY_REQUIRED:PLZ_LU_CONFLICT;goto done;}
  r=staged_copy(p->previous,p->rollback,s.old_sha,s.old_bytes);if(r!=PLZ_LU_OK)goto done;
  if(match(p->live,s.new_sha,s.new_bytes)!=FILE_EXACT||!vacant(p->displaced)){r=PLZ_LU_CHANGED;goto done;}
  r=move_new(p->live,p->displaced,p->app,p->tx);if(r!=PLZ_LU_OK)goto done;
  if(match(p->displaced,s.new_sha,s.new_bytes)!=FILE_EXACT||match(p->rollback,s.old_sha,s.old_bytes)!=FILE_EXACT){r=PLZ_LU_RECOVERY_REQUIRED;goto done;}
  r=move_new(p->rollback,p->live,p->tx,p->app);
 }else{
  if(s.phase!=PLZ_LU_NEEDS_RECOVERY||!vacant(p->live)){r=PLZ_LU_CONFLICT;goto done;}
  r=staged_copy(p->previous,p->recovery,s.old_sha,s.old_bytes);if(r!=PLZ_LU_OK)goto done;
  if(match(p->previous,s.old_sha,s.old_bytes)!=FILE_EXACT||!vacant(p->live)){r=PLZ_LU_CHANGED;goto done;}
  r=move_new(p->recovery,p->live,p->tx,p->app);
 }
 if(r==PLZ_LU_OK){PlzLuStatus verified;r=state(p,sha,&verified);if(r==PLZ_LU_OK&&verified.phase!=(mode==0?PLZ_LU_APPLIED:PLZ_LU_ROLLED_BACK))r=PLZ_LU_RECOVERY_REQUIRED;}
done:free(p);return r;
}
#else
static PlzLuResult offline(const char*sd,const char*sha,bool confirmed,int mode){(void)sd;(void)sha;(void)confirmed;(void)mode;return PLZ_LU_OFFLINE_REQUIRED;}
#endif
PlzLuResult plz_lu_apply(const char*s,const char*h,bool c){return offline(s,h,c,0);}
PlzLuResult plz_lu_rollback(const char*s,const char*h,bool c){return offline(s,h,c,1);}
PlzLuResult plz_lu_recover(const char*s,const char*h,bool c){return offline(s,h,c,2);}
const char*plz_lu_result_name(PlzLuResult r){
 static const char*names[]={"OK","Missing file or staged request","Invalid path, manifest or NRO","I/O error","Confirmation required","Approved bytes changed","Conflict; original preserved","Offline SD helper required","Interrupted; verify and recover","Identical executable"};
 return (unsigned)r<sizeof names/sizeof*names?names[r]:"Unknown";
}
const char*plz_lu_phase_name(PlzLuPhase p){
 static const char*names[]={"No staged update","Staged; not applied","Applied to offline SD; runtime not tested","Previous executable restored","Live executable missing; verified prior retained","Unresolved; no overwrite"};
 return (unsigned)p<sizeof names/sizeof*names?names[p]:"Unknown";
}
