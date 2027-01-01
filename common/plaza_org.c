/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "plaza_org.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>

#ifndef PLAZA_ORG_ROOT
#define PLAZA_ORG_ROOT "sdmc:/switch"
#endif
#define CAP PLAZA_ORG_PATH_MAX
#define CATEGORY ".plaza-category"
#define HIDDEN ".plaza-hidden"
#define MAGIC "PlazaNX2 folder metadata v1\n"

static PlazaSort sortMode=PLAZA_SORT_AZ;
static bool revealHidden;
void plazaOrgSetSort(PlazaSort mode) { if ((unsigned)mode<PLAZA_SORT_COUNT) sortMode=mode; }
PlazaSort plazaOrgGetSort(void) {return sortMode;}
void plazaOrgSetReveal(bool reveal) {revealHidden=reveal;}
bool plazaOrgGetReveal(void) {return revealHidden;}

static bool nameValid(const char *s,size_t n) {
    if (!n || n>255 || s[0]=='.' || s[n-1]=='.' || s[n-1]==' ') return false;
    for (size_t i=0;i<n;++i) {
        unsigned char c=(unsigned char)s[i];
        if (c<32 || c==127 || strchr("\\/:*?\"<>|",c)) return false;
    }
    return true;
}
bool plazaOrgValidPath(const char *path) {
    if (!path || strlen(path)>=CAP) return false;
    size_t r=strlen(PLAZA_ORG_ROOT);
    if (strncmp(path,PLAZA_ORG_ROOT,r)!=0 || (path[r] && path[r]!='/')) return false;
    const char *p=path+r;
    while (*p) {
        ++p;
        const char *e=strchr(p,'/');
        size_t n=e?(size_t)(e-p):strlen(p);
        if (!nameValid(p,n)) return false;
        p+=n;
    }
    return true;
}

bool plazaOrgProtectedPath(const char *path){
    if(!path)return false;
    const char *p=path;
    while(*p){
        while(*p=='/')p++;
        const char *end=strchr(p,'/');
        size_t len=end?(size_t)(end-p):strlen(p);
        if((len==10&&!strncasecmp(p,"nx2-brerun",len))||
           (len==15&&!strncasecmp(p,"nx2-brerun-test",len)))return true;
        if(len>11&&!strncasecmp(p,"brerun-",7)&&!strncasecmp(p+len-4,".nro",4))return true;
        if(!end)break;
        p=end+1;
    }
    return false;
}

static bool join(char *out,size_t cap,const char *dir,const char *name) {
    int n=snprintf(out,cap,"%s/%s",dir,name);
    return n>=0 && (size_t)n<cap;
}
static int safeStat(const char *p,struct stat *st) {
#ifdef __SWITCH2__
    return stat(p,st); /* SD filesystem has no symbolic links. */
#else
    return lstat(p,st);
#endif
}
static bool realPath(const char *p,bool wantDir) {
    if (!plazaOrgValidPath(p)) return false;
    char tmp[CAP]; strcpy(tmp,p);
    size_t r=strlen(PLAZA_ORG_ROOT);
    struct stat s;
    for (size_t i=r;i<=strlen(p);++i) {
        if (tmp[i]!='/' && tmp[i]!=0) continue;
        char c=tmp[i];tmp[i]=0;
        bool ok=safeStat(tmp,&s)==0 && ((c || wantDir)?S_ISDIR(s.st_mode):(S_ISREG(s.st_mode)||S_ISDIR(s.st_mode)));
        tmp[i]=c;
        if(!ok)return false;
    }
    return true;
}
static bool existsOrUnknown(const char *p) {
    struct stat s; return safeStat(p,&s)==0 || errno!=ENOENT;
}
static bool markerMatches(const char *dir,const char *marker) {
    char p[CAP], data[sizeof(MAGIC)];struct stat st;
    if (!realPath(dir,true)||!join(p,sizeof(p),dir,marker) || safeStat(p,&st)!=0 ||
        !S_ISREG(st.st_mode) || st.st_size!=(off_t)(sizeof(MAGIC)-1)) return false;
    FILE *f=fopen(p,"rb");
    if(!f)return false;
    bool ok=fread(data,1,sizeof(MAGIC)-1,f)==sizeof(MAGIC)-1 && !memcmp(data,MAGIC,sizeof(MAGIC)-1);
    fclose(f);return ok;
}
static PlazaOrgResult setMarker(const char *dir,const char *marker,bool on) {
    char p[CAP];
    if(plazaOrgProtectedPath(dir)||!realPath(dir,true)||!join(p,sizeof(p),dir,marker)) return PLAZA_ORG_INVALID;
    if(markerMatches(dir,marker)) {
        if (on) return PLAZA_ORG_OK;
        return unlink(p)==0?PLAZA_ORG_OK:PLAZA_ORG_IO; /* only our verified metadata */
    }
    if(existsOrUnknown(p))return PLAZA_ORG_EXISTS;
    if(!on)return PLAZA_ORG_OK;
    int fd=open(p,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0) return errno==EEXIST?PLAZA_ORG_EXISTS:PLAZA_ORG_IO;
    bool ok=write(fd,MAGIC,sizeof(MAGIC)-1)==(ssize_t)(sizeof(MAGIC)-1);
    if(close(fd)!=0)ok=false;
    if(!ok){unlink(p);return PLAZA_ORG_IO;} /* only the file just created by us */
    return PLAZA_ORG_OK;
}
PlazaOrgResult plazaOrgCreateFolder(const char *currentDir,const char *name) {
    char p[CAP];
    if(!name||!nameValid(name,strlen(name))||plazaOrgProtectedPath(currentDir)||!realPath(currentDir,true)||
       !join(p,sizeof(p),currentDir,name)||plazaOrgProtectedPath(p)) return PLAZA_ORG_INVALID;
    if (mkdir(p,0777)!=0) return errno==EEXIST?PLAZA_ORG_EXISTS:PLAZA_ORG_IO;
    PlazaOrgResult r=setMarker(p,CATEGORY,true);
    if(r!=PLAZA_ORG_OK && rmdir(p)!=0)return PLAZA_ORG_PARTIAL;
    return r;
}
bool plazaOrgIsCategory(const char *folder) {return markerMatches(folder,CATEGORY);}
bool plazaOrgIsHidden(const char *folder) {return markerMatches(folder,HIDDEN);}
PlazaOrgResult plazaOrgSetHidden(const char *folder,bool hidden) {
    if (!folder || !strcmp(folder,PLAZA_ORG_ROOT)) return PLAZA_ORG_INVALID;
    return setMarker(folder,HIDDEN,hidden);
}
bool plazaOrgSelectedObject(const char *currentDir,const char *selectedPath,char *out,size_t cap) {
    if(!out||!cap||plazaOrgProtectedPath(currentDir)||plazaOrgProtectedPath(selectedPath)||!realPath(currentDir,true)||!realPath(selectedPath,false)) return false;
    size_t n=strlen(currentDir);
    if(strncmp(currentDir,selectedPath,n)||selectedPath[n]!='/'||!selectedPath[n+1])return false;
    const char *slash=strchr(selectedPath+n+1,'/');
    size_t len=slash?(size_t)(slash-selectedPath):strlen(selectedPath);
    if(len>=cap) return false;
    memcpy(out,selectedPath,len);out[len]=0;
    struct stat st;
    if(safeStat(out,&st)!=0)return false;
    if(S_ISDIR(st.st_mode))return true;
    const char *ext=strrchr(out,'.');
    return S_ISREG(st.st_mode)&&ext&&!strcasecmp(ext,".nro");
}
static bool starPath(char *out,const char *obj) {
    const char *base=strrchr(obj,'/');
    if(!base)return false;
    int n=snprintf(out,CAP,"%.*s/.%s.star",(int)(base-obj),obj,base+1);
    return n>=0&&n<CAP;
}
static bool canBeCategory(const char *p) {
    if(!strcmp(p,PLAZA_ORG_ROOT)||plazaOrgIsCategory(p))return true;
    DIR *d=opendir(p);if(!d)return false;
    bool ok=true;struct dirent *e;
    while((e=readdir(d))) {
        const char *x=strrchr(e->d_name,'.');
        if(x&&!strcasecmp(x,".nro")) {ok=false;break;}
    }
    closedir(d);return ok;
}
PlazaOrgResult plazaOrgMove(const char *currentDir,const char *selectedPath,const char *destinationDir) {
#ifdef __SWITCH2__
    /* Do not move real directories in a launcher whose intended
       organization is virtual. A parent directory may contain saved data. */
    (void)currentDir;(void)selectedPath;(void)destinationDir;
    return PLAZA_ORG_INVALID;
#endif
    char src[CAP],dst[CAP],srcStar[CAP],dstStar[CAP];
    if(!plazaOrgSelectedObject(currentDir,selectedPath,src,sizeof(src)) || plazaOrgProtectedPath(destinationDir)||!realPath(destinationDir,true))return PLAZA_ORG_INVALID;
    size_t len=strlen(src);
    if(!strncmp(destinationDir,src,len)&&(destinationDir[len]=='/'||destinationDir[len]==0))return PLAZA_ORG_INVALID;
    if(!join(dst,sizeof(dst),destinationDir,strrchr(src,'/')+1)||!plazaOrgValidPath(dst))return PLAZA_ORG_INVALID;
    if(existsOrUnknown(dst))return PLAZA_ORG_EXISTS;
    if(!starPath(srcStar,src)||!starPath(dstStar,dst))return PLAZA_ORG_INVALID;
    struct stat st;
    bool star=safeStat(srcStar,&st)==0;
    if(star && !S_ISREG(st.st_mode)) return PLAZA_ORG_INVALID;
    if(!star && errno!=ENOENT) return PLAZA_ORG_IO;
    if(existsOrUnknown(dstStar)) return PLAZA_ORG_EXISTS;
    bool newCategory=strcmp(destinationDir,PLAZA_ORG_ROOT) && !plazaOrgIsCategory(destinationDir);
    if(newCategory && !canBeCategory(destinationDir))return PLAZA_ORG_INVALID;
    if(newCategory){
        PlazaOrgResult r=setMarker(destinationDir,CATEGORY,true);
        if(r!=PLAZA_ORG_OK)return r;
    }
    /* Check for collisions before any metadata or data movement. No copy/delete.
     * Nintendo FAT storage is case-insensitive; a same-name alias is rejected too. */
    if(star && rename(srcStar,dstStar)!=0){
        if(newCategory && setMarker(destinationDir,CATEGORY,false)!=PLAZA_ORG_OK)return PLAZA_ORG_PARTIAL;
        return PLAZA_ORG_IO;
    }
    if(rename(src,dst)!=0){
        bool partial=star && (existsOrUnknown(srcStar)||rename(dstStar,srcStar)!=0);
        if(newCategory && setMarker(destinationDir,CATEGORY,false)!=PLAZA_ORG_OK)partial=true;
        return partial?PLAZA_ORG_PARTIAL:PLAZA_ORG_IO;
    }
    return PLAZA_ORG_OK;
}
const char *plazaOrgResultText(PlazaOrgResult r) {
    switch(r){
        case PLAZA_ORG_OK:return "Done";
        case PLAZA_ORG_INVALID:return "Invalid path or selection";
        case PLAZA_ORG_EXISTS:return "Destination already exists";
        case PLAZA_ORG_NOT_FOUND:return "Not found";
        case PLAZA_ORG_PARTIAL:return "Check source and destination; metadata rollback failed";
        default:return "Storage operation failed";
    }
}

bool plazaOrgCanOrganize(const char *dir){return !plazaOrgProtectedPath(dir)&&realPath(dir,true);}
bool plazaOrgLoad(const char *path) {
    unsigned mode=0, reveal=0;char extra;
    FILE *f=fopen(path,"rb");if(!f)return false;
    bool ok=fscanf(f,"PlazaNX2 org v1\n%u %u %c",&mode,&reveal,&extra)==2 &&
            mode<PLAZA_SORT_COUNT && reveal<=1;
    fclose(f);
    if(ok){sortMode=(PlazaSort)mode;revealHidden=reveal!=0;}
    return ok;
}
bool plazaOrgSave(const char *path) {
    if(!path || strlen(path)>CAP-5)return false;
    char tmp[CAP];snprintf(tmp,sizeof(tmp),"%s.tmp",path);
    int fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;
    char data[64];int n=snprintf(data,sizeof(data),"PlazaNX2 org v1\n%u %u\n",(unsigned)sortMode,(unsigned)revealHidden);
    bool ok=n>0&&write(fd,data,(size_t)n)==n;
    if(close(fd)!=0)ok=false;
    if(ok && rename(tmp,path)==0)return true;
    unlink(tmp);return false;
}
static bool walk(const char *folder,PlazaOrgFolderVisitor cb,void *arg,size_t *count,size_t limit,unsigned depth) {
    if(*count>=limit || depth>16)return false;
    ++*count;if(!cb(folder,arg))return false;
    DIR *d=opendir(folder);if(!d)return true;
    struct dirent *e;
    while((e=readdir(d))){
        char p[CAP];
        if(!nameValid(e->d_name,strlen(e->d_name)) || !join(p,sizeof(p),folder,e->d_name) || plazaOrgProtectedPath(p)||!realPath(p,true))continue;
        /* Existing app containers are not destinations; created category dirs are. */
        if(!canBeCategory(p))continue;
        if(!revealHidden && plazaOrgIsHidden(p))continue;
        if(!walk(p,cb,arg,count,limit,depth+1)){closedir(d);return false;}
    }
    closedir(d);return true;
}
size_t plazaOrgWalkFolders(PlazaOrgFolderVisitor visitor,void *arg,size_t limit){
    size_t n=0;if(visitor&&limit&&realPath(PLAZA_ORG_ROOT,true))walk(PLAZA_ORG_ROOT,visitor,arg,&n,limit,0);
    return n;
}
