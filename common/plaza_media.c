/* SPDX-License-Identifier: ISC */
#include "plaza_media.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/stat.h>
#include <dirent.h>
#define MAX_ASSETS 64
#define SETTINGS_MAGIC "PLZM001"
#define CLICK_LIMIT (48000u*2u*2u+4096u)
typedef struct {char name[PLAZA_MEDIA_NAME_MAX];} Entry;
typedef struct {Entry entries[MAX_ASSETS]; size_t count; char selected[PLAZA_MEDIA_NAME_MAX];unsigned gen;} Category;
static Category categories[PLAZA_MEDIA_COUNT];
static char base[PLAZA_MEDIA_PATH_MAX];
static const char *dirs[]={"wallpapers", "music", "sfx"};
static const char *defaults[]={"wallpaper.jpg", "menu.opus", "click.wav"};
static const size_t limits[]={16u*1024u*1024u,64u*1024u*1024u,CLICK_LIMIT};
static bool validKind(PlazaMediaKind k){return k>=0 && k<PLAZA_MEDIA_COUNT;}
static bool sameExt(const char *s,const char *ext){while(*s&&*ext&&tolower((unsigned char)*s)==tolower((unsigned char)*ext)){s++;ext++;} return !*s&&!*ext;}
static bool validName(PlazaMediaKind k,const char *n){
 size_t len=strnlen(n,PLAZA_MEDIA_NAME_MAX);if(!len||len==PLAZA_MEDIA_NAME_MAX||n[0]=='.')return false;
 for(size_t i=0;i<len;i++){unsigned char c=n[i];if(c<32||c==127||c=='/'||c=='\\'||c==':'||c=='|')return false;}
 const char *dot=strrchr(n,'.');if(!dot)return false;
 if(k==PLAZA_MEDIA_WALLPAPER)return sameExt(dot,".jpg")||sameExt(dot,".jpeg")||sameExt(dot,".png");
 return sameExt(dot,k==PLAZA_MEDIA_MUSIC?".opus":".wav");
}
static bool makePath(char *out,size_t cap,PlazaMediaKind k,const char *name){
 int n=!strcmp(name,"@default")?snprintf(out,cap,"%s/%s",base,defaults[k]):snprintf(out,cap,"%s/%s/%s",base,dirs[k],name);
 return n>=0&&(size_t)n<cap;
}
static bool regularAsset(const char *path,PlazaMediaKind k){struct stat s;
#ifdef __SWITCH__
 return !stat(path,&s)&&S_ISREG(s.st_mode)
#else
 return !lstat(path,&s)&&S_ISREG(s.st_mode)
#endif
 &&s.st_size>0&&(uint64_t)s.st_size<=limits[k];}
static int cmpEntry(const void *a,const void *b){return strcmp(((const Entry*)a)->name,((const Entry*)b)->name);}
static bool listed(PlazaMediaKind k,const char *name){if(!strcmp(name,"@default")||!strcmp(name,"@none"))return true;for(size_t i=0;i<categories[k].count;i++)if(!strcmp(categories[k].entries[i].name,name))return true;return false;}
static bool writeSettings(void){char path[PLAZA_MEDIA_PATH_MAX],tmp[PLAZA_MEDIA_PATH_MAX];int n=snprintf(path,sizeof path,"%s/media.conf",base);if(n<0||(size_t)n>=sizeof path)return false;n=snprintf(tmp,sizeof tmp,"%s/media.tmp",base);if(n<0||(size_t)n>=sizeof tmp)return false;
 FILE *f=fopen(tmp,"wb");if(!f)return false;bool ok=fprintf(f,"%s\n",SETTINGS_MAGIC)>0;for(int k=0;k<PLAZA_MEDIA_COUNT;k++)ok=(fprintf(f,"%s\n",categories[k].selected)>0)&&ok;if(fclose(f))ok=false;
 if(ok&&!rename(tmp,path))return true;
 remove(tmp);return false;
}
static void readSettings(void){char path[PLAZA_MEDIA_PATH_MAX],line[PLAZA_MEDIA_NAME_MAX+3];if(snprintf(path,sizeof path,"%s/media.conf",base)>=(int)sizeof path)return;FILE *f=fopen(path,"rb");if(!f)return;
 if(!fgets(line,sizeof line,f)||strcmp(line,SETTINGS_MAGIC "\n")){fclose(f);return;}
 char result[PLAZA_MEDIA_COUNT][PLAZA_MEDIA_NAME_MAX];for(int k=0;k<PLAZA_MEDIA_COUNT;k++){if(!fgets(line,sizeof line,f)){fclose(f);return;}size_t len=strlen(line);if(!len||line[len-1]!='\n'||len>PLAZA_MEDIA_NAME_MAX){fclose(f);return;}line[len-1]=0;if(strcmp(line,"@default")&&strcmp(line,"@none")&&!validName(k,line)){fclose(f);return;}strcpy(result[k],line);}if(fgetc(f)!=EOF){fclose(f);return;}fclose(f);for(int k=0;k<PLAZA_MEDIA_COUNT;k++)strcpy(categories[k].selected,result[k]);
}
bool plazaMediaRefresh(void){if(!base[0])return false;
 for(int k=0;k<PLAZA_MEDIA_COUNT;k++){Category *c=&categories[k];char folder[PLAZA_MEDIA_PATH_MAX],file[PLAZA_MEDIA_PATH_MAX];int n=snprintf(folder,sizeof folder,"%s/%s",base,dirs[k]);if(n<0||(size_t)n>=sizeof folder)return false;c->count=0;DIR *dir=opendir(folder);if(dir){struct dirent *e;size_t examined=0;while(examined++<4096&&(e=readdir(dir))){if(!validName(k,e->d_name)||!makePath(file,sizeof file,k,e->d_name)||!regularAsset(file,k))continue;
 if(c->count<MAX_ASSETS)strcpy(c->entries[c->count++].name,e->d_name);else {size_t largest=0;for(size_t i=1;i<c->count;i++)if(strcmp(c->entries[i].name,c->entries[largest].name)>0)largest=i;if(strcmp(e->d_name,c->entries[largest].name)<0)strcpy(c->entries[largest].name,e->d_name);}}
 closedir(dir);}qsort(c->entries,c->count,sizeof c->entries[0],cmpEntry);c->gen++;}
 return true;
}
bool plazaMediaInit(const char *root){if(!root||strlen(root)>=sizeof base-PLAZA_MEDIA_NAME_MAX-32)return false;strcpy(base,root);size_t l=strlen(base);while(l>1&&base[l-1]=='/')base[--l]=0;memset(categories,0,sizeof categories);for(int k=0;k<PLAZA_MEDIA_COUNT;k++)strcpy(categories[k].selected,"@default");mkdir(base,0777);char folder[PLAZA_MEDIA_PATH_MAX];for(int k=0;k<PLAZA_MEDIA_COUNT;k++){int n=snprintf(folder,sizeof folder,"%s/%s",base,dirs[k]);if(n>0&&(size_t)n<sizeof folder)mkdir(folder,0777);}readSettings();return plazaMediaRefresh();}
size_t plazaMediaCount(PlazaMediaKind k){return validKind(k)?categories[k].count+2:0;}
bool plazaMediaCycle(PlazaMediaKind k,int direction){if(!validKind(k)||!direction||!base[0])return false;Category *c=&categories[k];size_t at=0;if(!strcmp(c->selected,"@none"))at=1;else for(size_t i=0;i<c->count;i++)if(!strcmp(c->entries[i].name,c->selected)){at=i+2;break;}size_t total=c->count+2;at=direction>0?(at+1)%total:(at+total-1)%total;char old[PLAZA_MEDIA_NAME_MAX];strcpy(old,c->selected);strcpy(c->selected,at==0?"@default":at==1?"@none":c->entries[at-2].name);if(!writeSettings()){strcpy(c->selected,old);return false;}c->gen++;return true;}
const char *plazaMediaName(PlazaMediaKind k){if(!validKind(k))return "";const char *s=categories[k].selected;if(!*s||!strcmp(s,"@default"))return "Default";if(!strcmp(s,"@none"))return "None";return s;}
bool plazaMediaPath(PlazaMediaKind k,char *out,size_t cap){if(!validKind(k)||!out||!cap||!base[0])return false;out[0]=0;const char *s=categories[k].selected;if(!*s||!strcmp(s,"@none")||!listed(k,s)||!makePath(out,cap,k,s)||!regularAsset(out,k)){out[0]=0;return false;}return true;}
unsigned plazaMediaGeneration(PlazaMediaKind k){return validKind(k)?categories[k].gen:0;}
static uint16_t le16(const unsigned char *p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}
static uint32_t le32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
bool plazaMediaReadClick(const char *path,int16_t **pcm,size_t *frames){if(!path||!pcm||!frames)return false;*pcm=NULL;*frames=0;if(!regularAsset(path,PLAZA_MEDIA_SFX))return false;FILE *f=fopen(path,"rb");if(!f)return false;if(fseek(f,0,SEEK_END)){fclose(f);return false;}long len=ftell(f);if(len<12||len>CLICK_LIMIT||fseek(f,0,SEEK_SET)){fclose(f);return false;}unsigned char *b=malloc((size_t)len);if(!b){fclose(f);return false;}bool ok=fread(b,1,(size_t)len,f)==(size_t)len;fclose(f);if(!ok||memcmp(b,"RIFF",4)||memcmp(b+8,"WAVE",4)||le32(b+4)!=(uint32_t)len-8){free(b);return false;}
 size_t end=(size_t)len,fmt=0,dat=0,bytes=0;for(size_t p=12;p+8<=end;){size_t n=le32(b+p+4);if(n>end-p-8||n+(n&1)>end-p-8){free(b);return false;}if(!memcmp(b+p,"fmt ",4)&&n>=16)fmt=p+8;if(!memcmp(b+p,"data",4)){dat=p+8;bytes=n;}p+=8+n+(n&1);}
 if(!fmt||!dat||le16(b+fmt)!=1||le32(b+fmt+4)!=48000||le16(b+fmt+14)!=16){free(b);return false;}unsigned ch=le16(b+fmt+2);if((ch!=1&&ch!=2)||le16(b+fmt+12)!=2*ch||le32(b+fmt+8)!=48000*2*ch||bytes%(2*ch)||!bytes){free(b);return false;}size_t count=bytes/(2*ch);if(count>48000){free(b);return false;}int16_t *p=malloc(count*4);if(!p){free(b);return false;}for(size_t i=0;i<count;i++){p[2*i]=(int16_t)le16(b+dat+i*2*ch);p[2*i+1]=ch==2?(int16_t)le16(b+dat+i*2*ch+2):p[2*i];}free(b);*frames=count;*pcm=p;return true;}
