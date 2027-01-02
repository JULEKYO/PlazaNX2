/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "local_playlist.h"
#include "../core/config_replace.h"
#include <stdlib.h>
#include <dirent.h>
#include <errno.h>
#include <string.h>
#define FILE_NAME "local-playlist.v1"
#define CONFIG_CAP 1024u
static unsigned char fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+32):c;}
static bool equal_fold(const char*a,const char*b){while(*a&&*b)if(fold((unsigned char)*a++)!=fold((unsigned char)*b++))return false;return *a==*b;}
bool plz_playlist_identity_valid(const char*s){
 if(!s)return false;
 size_t len=0;while(len<PLZ_LOCAL_PATH_LIMIT&&s[len])len++;if(len==PLZ_LOCAL_PATH_LIMIT)return false;
 const char*p=!strncmp(s,"Music/",6)?s+6:!strncmp(s,"switch/Plaza-NX2/music/",23)?s+23:NULL;
 if(!p||!*p)return false;
 const char*start=p;
 for(;;p++){unsigned char c=(unsigned char)*p;if(c=='/'||!c){if(p==start||*start=='.'||p[-1]=='.'||p[-1]==' ')return false;if(!c)return true;start=p+1;}
  else if(c<32||c==127||strchr("\\:?*|\"<>",c))return false;
 }
}
size_t plz_playlist_find(const PlzLocalPlaylist*p,const char*id){if(!p||!id||p->count>PLZ_LOCAL_TRACK_LIMIT)return SIZE_MAX;for(size_t i=0;i<p->count;i++)if(equal_fold(p->identity[i],id))return i;return SIZE_MAX;}
PlzPlaylistResult plz_playlist_add(PlzLocalPlaylist*p,const PlzLocalTrack*t,size_t n,size_t i){
 if(!p||!t||n>PLZ_LOCAL_TRACK_LIMIT||i>=n||!t[i].duration||!plz_playlist_identity_valid(t[i].relative))return PLZ_PLAYLIST_INVALID;
 if(plz_playlist_find(p,t[i].relative)!=SIZE_MAX)return PLZ_PLAYLIST_DUPLICATE;
 if(p->count>=PLZ_LOCAL_TRACK_LIMIT)return PLZ_PLAYLIST_FULL;
 strcpy(p->identity[p->count++],t[i].relative);return PLZ_PLAYLIST_OK;
}
PlzPlaylistResult plz_playlist_remove(PlzLocalPlaylist*p,size_t i){
 if(!p||p->count>PLZ_LOCAL_TRACK_LIMIT||i>=p->count)return PLZ_PLAYLIST_INVALID;
 --p->count;memmove(p->identity+i,p->identity+i+1,(p->count-i)*sizeof p->identity[0]);memset(p->identity[p->count],0,sizeof p->identity[0]);return PLZ_PLAYLIST_OK;
}
PlzPlaylistResult plz_playlist_move(PlzLocalPlaylist*p,size_t i,int direction){
 if(!p||p->count>PLZ_LOCAL_TRACK_LIMIT||i>=p->count||(direction!=1&&direction!=-1)||(direction<0&&!i)||(direction>0&&i+1>=p->count))return PLZ_PLAYLIST_INVALID;
 size_t j=direction<0?i-1:i+1;char tmp[PLZ_LOCAL_PATH_LIMIT];memcpy(tmp,p->identity[i],sizeof tmp);memcpy(p->identity[i],p->identity[j],sizeof tmp);memcpy(p->identity[j],tmp,sizeof tmp);return PLZ_PLAYLIST_OK;
}
size_t plz_playlist_project(const PlzLocalPlaylist*p,const PlzLocalTrack*t,size_t n,PlzLocalTrack*queue,size_t*row_catalog,size_t*row_queue,size_t*queue_row){
 if(!p||(!t&&n)||n>PLZ_LOCAL_TRACK_LIMIT||p->count>PLZ_LOCAL_TRACK_LIMIT||!queue||!row_catalog||!row_queue||!queue_row)return 0;
 size_t rows=p->selected?p->count:n,used=0;
 for(size_t i=0;i<rows;i++){
  size_t found=i;if(p->selected){found=SIZE_MAX;for(size_t j=0;j<n;j++)if(!strcmp(p->identity[i],t[j].relative)){found=j;break;}}
  row_catalog[i]=found;row_queue[i]=SIZE_MAX;
  if(found!=SIZE_MAX){row_queue[i]=used;queue_row[used]=i;queue[used++]=t[found];}
 }
 return used;
}
typedef struct {FILE*f;uint32_t crc;bool ok;} Codec;
static void bytes(Codec*c,void*p,size_t n,bool write){if(!c->ok)return;c->ok=write?fwrite(p,1,n,c->f)==n:fread(p,1,n,c->f)==n;if(!c->ok)return;for(size_t i=0;i<n;i++){c->crc^=((unsigned char*)p)[i];for(unsigned j=0;j<8;j++)c->crc=(c->crc>>1)^((0u-(c->crc&1u))&0xedb88320u);}}
static uint32_t u32(Codec*c,uint32_t x,bool write){unsigned char b[4];for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(x>>(8*i));bytes(c,b,4,write);return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
static bool valid(const PlzLocalPlaylist*p){if(!p||p->count>PLZ_LOCAL_TRACK_LIMIT)return false;for(size_t i=0;i<p->count;i++){if(!plz_playlist_identity_valid(p->identity[i]))return false;for(size_t j=0;j<i;j++)if(equal_fold(p->identity[j],p->identity[i]))return false;}return true;}
static bool codec(FILE*f,PlzLocalPlaylist*p,bool write){
 Codec c={f,UINT32_MAX,true};char magic[8]="PLZLST01";bytes(&c,magic,8,write);uint32_t version=u32(&c,1,write),selected=u32(&c,p->selected?1u:0u,write),n=u32(&c,(uint32_t)p->count,write);
 if(!c.ok||memcmp(magic,"PLZLST01",8)||version!=1||selected>1||n>PLZ_LOCAL_TRACK_LIMIT)return false;
 if(!write){p->selected=selected!=0;p->count=n;}
 for(size_t i=0;i<n;i++){uint32_t len=u32(&c,write?(uint32_t)strlen(p->identity[i]):0,write);if(!c.ok||!len||len>=PLZ_LOCAL_PATH_LIMIT)return false;bytes(&c,p->identity[i],len,write);if(!c.ok||memchr(p->identity[i],0,len))return false;if(!write)p->identity[i][len]=0;}
 uint32_t crc=~c.crc,stored=u32(&c,crc,write);return c.ok&&stored==crc&&(write||(!ferror(f)&&fgetc(f)==EOF&&valid(p)));
}
static PlzReplaceState decode(const char*path,PlzLocalPlaylist*out){
 PlzReplaceState state=plz_config_file_state(path);if(state!=PLZ_REPLACE_VALID)return state;
 FILE*f=fopen(path,"rb");if(!f)return PLZ_REPLACE_IO;
 bool ok=codec(f,out,false);if(fclose(f))return PLZ_REPLACE_IO;
 return ok?PLZ_REPLACE_VALID:PLZ_REPLACE_INVALID;
}
static PlzReplaceState validate(const char*path){PlzLocalPlaylist*p=calloc(1,sizeof *p);if(!p)return PLZ_REPLACE_IO;PlzReplaceState r=decode(path,p);free(p);return r;}
static bool paths(const char*d,char*p,char*b,char*t,char*q){
 if(!d||!*d||strlen(d)>CONFIG_CAP-64)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;
 snprintf(p,CONFIG_CAP,"%s/" FILE_NAME,d);snprintf(b,CONFIG_CAP,"%s/" FILE_NAME ".bak",d);snprintf(t,CONFIG_CAP,"%s/" FILE_NAME ".tmp",d);snprintf(q,CONFIG_CAP,"%s/" FILE_NAME ".corrupt",d);return true;
}
PlzPlaylistResult plz_playlist_load(PlzLocalPlaylist*p,const char*d){
 char a[CONFIG_CAP],b[CONFIG_CAP],t[CONFIG_CAP],q[CONFIG_CAP];if(!p||!paths(d,a,b,t,q))return PLZ_PLAYLIST_IO;
 PlzLocalPlaylist*next=calloc(1,sizeof *next);if(!next)return PLZ_PLAYLIST_IO;
 PlzReplaceState r=decode(a,next);PlzPlaylistResult result=r==PLZ_REPLACE_VALID?PLZ_PLAYLIST_OK:r==PLZ_REPLACE_IO?PLZ_PLAYLIST_IO:PLZ_PLAYLIST_INVALID;
 if(r==PLZ_REPLACE_MISSING||r==PLZ_REPLACE_INVALID){memset(next,0,sizeof *next);PlzReplaceState backup=decode(b,next);if(backup==PLZ_REPLACE_VALID)result=PLZ_PLAYLIST_BACKUP;else if(r==PLZ_REPLACE_MISSING&&backup==PLZ_REPLACE_MISSING){memset(next,0,sizeof *next);PlzReplaceState temp=decode(t,next);result=temp==PLZ_REPLACE_VALID?PLZ_PLAYLIST_BACKUP:temp==PLZ_REPLACE_MISSING?PLZ_PLAYLIST_MISSING:temp==PLZ_REPLACE_IO?PLZ_PLAYLIST_IO:PLZ_PLAYLIST_INVALID;}}
 if(result==PLZ_PLAYLIST_OK||result==PLZ_PLAYLIST_BACKUP||result==PLZ_PLAYLIST_MISSING){if(result==PLZ_PLAYLIST_MISSING)memset(next,0,sizeof *next);*p=*next;}free(next);return result;
}
PlzPlaylistResult plz_playlist_save(const PlzLocalPlaylist*p,const char*d){
 char a[CONFIG_CAP],b[CONFIG_CAP],t[CONFIG_CAP],q[CONFIG_CAP];if(!valid(p))return PLZ_PLAYLIST_INVALID;if(!paths(d,a,b,t,q))return PLZ_PLAYLIST_IO;
 PlzReplaceState state=plz_config_prepare(d,a,b,t,q,validate);if(state!=PLZ_REPLACE_VALID)return state==PLZ_REPLACE_INVALID?PLZ_PLAYLIST_INVALID:PLZ_PLAYLIST_IO;
 FILE*f=fopen(t,"wbx");if(!f)return PLZ_PLAYLIST_IO;
 bool ok=codec(f,(PlzLocalPlaylist*)p,true);if(ok&&fflush(f))ok=false;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;if(!ok){remove(t);return PLZ_PLAYLIST_IO;}
 return plz_config_commit(d,a,b,t,q,validate)?PLZ_PLAYLIST_OK:PLZ_PLAYLIST_IO;
}

/* The import picker sees only ordinary bounded M3U/M3U8 files in the
 * explicit app-owned inbox. No directory creation or recursive browsing. */
static bool import_name(const char*s){
 if(!s||!*s||*s=='.'||strlen(s)>=PLZ_IMPORT_NAME)return false;
 for(const unsigned char*p=(const unsigned char*)s;*p;p++)if(*p<32||*p==127||strchr("/\\:?*|\"<>",*p))return false;
 const char*dot=strrchr(s,'.');return dot&&(equal_fold(dot,".m3u")||equal_fold(dot,".m3u8"));
}
static PlzImportResult inbox_path(const char*sd,char out[PLZ_LOCAL_PATH_LIMIT]){
 if(!sd||!*sd)return PLZ_IMPORT_INVALID;
 struct stat st;if(lstat(sd,&st)||!S_ISDIR(st.st_mode))return PLZ_IMPORT_IO;
 const char*dir[]={"switch","switch/Plaza-NX2",PLZ_IMPORT_DIR};
 for(unsigned i=0;i<3;i++){int n=snprintf(out,PLZ_LOCAL_PATH_LIMIT,"%s/%s",sd,dir[i]);if(n<0||(size_t)n>=PLZ_LOCAL_PATH_LIMIT)return PLZ_IMPORT_INVALID;
  if(lstat(out,&st))return errno==ENOENT?PLZ_IMPORT_EMPTY:PLZ_IMPORT_IO;
  if(!S_ISDIR(st.st_mode))return PLZ_IMPORT_INVALID;
 }
 return PLZ_IMPORT_OK;
}
static int import_cmp(const void*a,const void*b){return strcmp(a,b);}
PlzImportResult plz_playlist_import_list(const char*sd,PlzImportFiles*out){
 if(!out)return PLZ_IMPORT_INVALID;
 memset(out,0,sizeof *out);char root[PLZ_LOCAL_PATH_LIMIT],full[PLZ_LOCAL_PATH_LIMIT];
 PlzImportResult r=inbox_path(sd,root);if(r!=PLZ_IMPORT_OK)return r;
 DIR*d=opendir(root);if(!d)return PLZ_IMPORT_IO;size_t visited=0;
 for(;;){
  errno=0;struct dirent*e=readdir(d);if(!e){if(errno)r=PLZ_IMPORT_IO;break;}
  if(++visited>1024){r=PLZ_IMPORT_LIMIT;break;}if(!import_name(e->d_name))continue;
  int n=snprintf(full,sizeof full,"%s/%s",root,e->d_name);struct stat st;
  if(n<0||(size_t)n>=sizeof full||lstat(full,&st)||!S_ISREG(st.st_mode))continue;
  if(out->count==PLZ_IMPORT_FILES){r=PLZ_IMPORT_LIMIT;break;}
  strcpy(out->name[out->count++],e->d_name);
 }
 if(closedir(d)&&r==PLZ_IMPORT_OK)r=PLZ_IMPORT_IO;
 qsort(out->name,out->count,sizeof out->name[0],import_cmp);
 return r==PLZ_IMPORT_OK&&!out->count?PLZ_IMPORT_EMPTY:r;
}
typedef struct {const char*root;const PlzLocalTrack*tracks;size_t count;PlzLocalPlaylist*list;PlzImportResult error;} Import;
static PlzLocalResult import_entry(void*ctx,const char*path){
 Import*i=ctx;
 if(!plz_playlist_identity_valid(path)){i->error=PLZ_IMPORT_INVALID;return PLZ_LOCAL_INVALID;}
 size_t row=SIZE_MAX;for(size_t n=0;n<i->count;n++)if(!strcmp(i->tracks[n].relative,path)){row=n;break;}
 if(row==SIZE_MAX||plz_local_probe_identity(i->root,path)!=PLZ_LOCAL_OK){i->error=PLZ_IMPORT_MISSING;return PLZ_LOCAL_INVALID;}
 PlzPlaylistResult r=plz_playlist_add(i->list,i->tracks,i->count,row);
 if(r==PLZ_PLAYLIST_OK)return PLZ_LOCAL_OK;
 i->error=r==PLZ_PLAYLIST_FULL?PLZ_IMPORT_LIMIT:PLZ_IMPORT_INVALID;return PLZ_LOCAL_INVALID;
}
PlzImportResult plz_playlist_import_preview(const char*sd,const char*file,const PlzLocalTrack*t,size_t n,PlzLocalPlaylist*out){
 if(!out||!import_name(file)||(!t&&n)||n>PLZ_LOCAL_TRACK_LIMIT)return PLZ_IMPORT_INVALID;
 char root[PLZ_LOCAL_PATH_LIMIT],relative[PLZ_LOCAL_PATH_LIMIT];PlzImportResult r=inbox_path(sd,root);if(r!=PLZ_IMPORT_OK)return r;
 int len=snprintf(relative,sizeof relative,PLZ_IMPORT_DIR "/%s",file);if(len<0||(size_t)len>=sizeof relative)return PLZ_IMPORT_INVALID;
 PlzLocalPlaylist*next=calloc(1,sizeof *next);if(!next)return PLZ_IMPORT_IO;
 Import i={sd,t,n,next,PLZ_IMPORT_OK};PlzLocalResult result=plz_local_m3u_read(sd,relative,import_entry,&i);
 r=i.error;if(r==PLZ_IMPORT_OK){if(result==PLZ_LOCAL_FULL)r=PLZ_IMPORT_LIMIT;else if(result==PLZ_LOCAL_IO)r=PLZ_IMPORT_IO;else if(result!=PLZ_LOCAL_OK)r=PLZ_IMPORT_INVALID;else if(!next->count)r=PLZ_IMPORT_EMPTY;}
 if(r==PLZ_IMPORT_OK){next->selected=true;*out=*next;}
 free(next);return r;
}
