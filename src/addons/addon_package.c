/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "addon_package.h"
#include "sha256.h"
#include "config_replace.h"
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define PATHBUF 1024
#define LINEBUF 512
static bool lowernum(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }
static bool hex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }
static bool hash_ok(const char *s) {
    if (!s || strlen(s) != 64) return false;
    for (; *s; ++s) if (!hex(*s)) return false;
    return true;
}
static bool id_ok(const char *s) {
    if (!s || !lowernum(*s) || strlen(s) >= PLZ_ADDON_ID_CAP) return false;
    for (; *s; ++s) if (!lowernum(*s) && *s != '-' && *s != '_') return false;
    return true;
}
static bool version_ok(const char *s) {
    if (!s || !lowernum(*s) || strlen(s) >= PLZ_ADDON_VERSION_CAP) return false;
    for (; *s; ++s) if (!lowernum(*s) && *s != '.' && *s != '-' && *s != '_') return false;
    return true;
}
static bool path_ok(const char *s) {
    if (!s || !*s || strlen(s) >= PLZ_ADDON_PATH_CAP) return false;
    const char *p=s;
    while (*p) {
        if (!lowernum(*p)) return false;
        while (*p && *p != '/') {
            if (!lowernum(*p) && *p != '-' && *p != '_' && *p != '.') return false;
            p++;
        }
        if (p[-1]=='.') return false;
        if (*p) { p++; if (!*p) return false; }
    }
    return true;
}
static bool prefix_conflict(const char *a, const char *b) {
    size_t na=strlen(a), nb=strlen(b), n=na<nb?na:nb;
    return memcmp(a,b,n)==0 && (na==nb || (na==n ? b[n]=='/' : a[n]=='/'));
}
static bool field(char *out,size_t cap,const char *s) {
    size_t n=strlen(s); if (!n || n>=cap) return false;
    for(size_t i=0;i<n;i++) if ((unsigned char)s[i]<32 || (unsigned char)s[i]>126) return false;
    memcpy(out,s,n+1); return true;
}
static void hex_digest(PlzSha256 *s, char out[65]) {
    const char digits[]="0123456789abcdef"; unsigned char raw[32];
    plz_sha256_final(s,raw);
    for(size_t i=0;i<32;i++){out[i*2]=digits[raw[i]>>4];out[i*2+1]=digits[raw[i]&15];}
    out[64]=0;
}
static PlzAddonResult status_missing(void) { return errno==ENOENT?PLZ_ADDON_NOT_FOUND:PLZ_ADDON_IO; }
/* Strict ordinary-file check and nofollow on host; SD FAT has no symlinks. */
static PlzAddonResult regular_open(const char *path,FILE **out) {
    struct stat st; *out=NULL;
    if(plz_config_stat(path,&st)) return status_missing();
    if(!S_ISREG(st.st_mode)) return PLZ_ADDON_INVALID;
    int flags=O_RDONLY;
#ifndef __SWITCH__
    flags|=O_NOFOLLOW;
#endif
    int fd=open(path,flags);
    if(fd<0) return status_missing();
    if(fstat(fd,&st) || !S_ISREG(st.st_mode)) {close(fd);return PLZ_ADDON_INVALID;}
    FILE *f=fdopen(fd,"rb");if(!f){close(fd);return PLZ_ADDON_IO;}
    *out=f;return PLZ_ADDON_OK;
}
/* Read one canonical LF ASCII line including bytes in whole-package hash. */
static bool line(FILE *f, PlzSha256 *s,char out[LINEBUF]) {
    size_t n=0; int c;
    while((c=fgetc(f))!=EOF){
        unsigned char u=(unsigned char)c; if(s)plz_sha256_update(s,&u,1);
        if(c=='\n'){out[n]=0;return true;}
        if(c<32 || c>126 || n+1>=LINEBUF)return false;
        out[n++]=(char)c;
    }
    return false;
}
static bool take(char *l,const char *key,char *out,size_t cap) {
    size_t n=strlen(key);
    return !strncmp(l,key,n) && l[n]==' ' && field(out,cap,l+n+1);
}
static bool read_header(FILE *f,PlzSha256 *whole,PlzAddonInfo *o) {
    char l[LINEBUF]; uint64_t total=0;
    if(!line(f,whole,l)||strcmp(l,"PLZADDON1"))return false;
    if(!line(f,whole,l)||!take(l,"id",o->id,sizeof(o->id))||!id_ok(o->id))return false;
    if(!line(f,whole,l)||!take(l,"version",o->version,sizeof(o->version))||!version_ok(o->version))return false;
    if(!line(f,whole,l)||!take(l,"name",o->name,sizeof(o->name)))return false;
    if(!line(f,whole,l)||!take(l,"description",o->description,sizeof(o->description)))return false;
    if(!line(f,whole,l)||strcmp(l,"target nx2"))return false;
    while(line(f,whole,l)) {
        if(!strcmp(l,"end")){
            long off=ftell(f);if(off<0||!o->files)return false;
            uint64_t cursor=(uint64_t)off;
            for(size_t i=0;i<o->files;i++){o->file[i].offset=cursor;cursor+=o->file[i].size;}
            return true;
        }
        if(!strncmp(l,"depends ",8)) {
            if(o->deps>=PLZ_ADDON_MAX_DEPS || o->files)return false;
            char *v=strchr(l+8,'@');if(!v)return false;*v++=0;
            if(!id_ok(l+8)||!version_ok(v)||!strcmp(o->id,l+8))return false;
            for(size_t i=0;i<o->deps;i++)if(!strcmp(o->dependency[i].id,l+8))return false;
            PlzAddonDependency *d=&o->dependency[o->deps++];
            strcpy(d->id,l+8);strcpy(d->version,v);continue;
        }
        if(strncmp(l,"file ",5)||o->files>=PLZ_ADDON_MAX_FILES)return false;
        char *sz=l+5,*h=strchr(sz,' ');if(!h)return false;*h++=0;
        char *p=strchr(h,' ');if(!p)return false;*p++=0;
        if(!*sz||!hash_ok(h)||!path_ok(p))return false;
        uint64_t length=0;
        for(char *q=sz;*q;q++){
            if(*q<'0'||*q>'9'||length>PLZ_ADDON_MAX_BYTES/10u)return false;
            length=length*10u+(unsigned)(*q-'0');
            if(length>PLZ_ADDON_MAX_BYTES)return false;
        }
        if(length>PLZ_ADDON_MAX_BYTES-total)return false;
        for(size_t i=0;i<o->files;i++)if(prefix_conflict(o->file[i].path,p))return false;
        PlzAddonFile *m=&o->file[o->files++];strcpy(m->path,p);strcpy(m->sha256,h);m->size=length;total+=length;
    }
    return false;
}
static PlzAddonResult inspect_open(FILE *f,PlzAddonInfo *out) {
    memset(out,0,sizeof(*out));
    PlzSha256 whole;plz_sha256_init(&whole);
    if(!read_header(f,&whole,out))return PLZ_ADDON_INVALID;
    unsigned char buf[16384];char digest[65];
    for(size_t i=0;i<out->files;i++){
        PlzSha256 one;plz_sha256_init(&one);
        uint64_t remain=out->file[i].size;
        while(remain){
            size_t n=remain>sizeof(buf)?sizeof(buf):(size_t)remain;
            if(fread(buf,1,n,f)!=n)return PLZ_ADDON_INVALID;
            plz_sha256_update(&one,buf,n);plz_sha256_update(&whole,buf,n);remain-=n;
        }
        hex_digest(&one,digest);
        if(strcmp(digest,out->file[i].sha256))return PLZ_ADDON_CHANGED;
    }
    if(fgetc(f)!=EOF || ferror(f))return PLZ_ADDON_INVALID;
    long size=ftell(f);if(size<0)return PLZ_ADDON_IO;out->package_bytes=(uint64_t)size;
    hex_digest(&whole,out->sha256);return PLZ_ADDON_OK;
}
PlzAddonResult plz_addon_inspect(const char *package,PlzAddonInfo *out) {
    if(!package||!out)return PLZ_ADDON_INVALID;
    FILE *f;PlzAddonResult r=regular_open(package,&f);
    if(r!=PLZ_ADDON_OK)return r;
    r=inspect_open(f,out);
    if(fclose(f)&&r==PLZ_ADDON_OK)r=PLZ_ADDON_IO;
    return r;
}
static bool joined(char out[PATHBUF],const char *a,const char *b) {
    if(!a||!b||!*a)return false;
    int n=snprintf(out,PATHBUF,"%s/%s",a,b);
    return n>0&&n<PATHBUF;
}
static PlzAddonResult dir(const char *p,bool create) {
    struct stat st;
    if(!plz_config_stat(p,&st))return S_ISDIR(st.st_mode)?PLZ_ADDON_OK:PLZ_ADDON_INVALID;
    if(errno!=ENOENT||!create)return status_missing();
    if(mkdir(p,0700))return PLZ_ADDON_IO;
    return PLZ_ADDON_OK;
}
/* Root belongs to Plaza; host checks each path ancestor for symlinks.
 * Input absolute root is mandatory to avoid installing into cwd or SD root. */
static PlzAddonResult root_dir(const char *root,bool create) {
    if(!root || strlen(root)>=PATHBUF-PLZ_ADDON_ID_CAP-80)return PLZ_ADDON_INVALID;
#ifdef __SWITCH__
    const char *prefix="sdmc:/switch/Plaza-NX2/addons";
    if(strcmp(root,prefix))return PLZ_ADDON_INVALID;
    return dir(root,create);
#else
    if(root[0]!='/'||!root[1]||root[strlen(root)-1]=='/')return PLZ_ADDON_INVALID;
    char part[PATHBUF];strcpy(part,root);
    for(char *q=part+1;;q++){
        if(*q=='/'||!*q){
            char c=*q;*q=0;
            const char *segment=strrchr(part,'/')+1;
            if(!*segment||!strcmp(segment,".")||!strcmp(segment,".."))return PLZ_ADDON_INVALID;
            PlzAddonResult r=dir(part,!c&&create);if(r!=PLZ_ADDON_OK)return r;
            *q=c;if(!c)break;
        }
    }
    return PLZ_ADDON_OK;
#endif
}
static PlzAddonResult addon_dir(const char *root,const char *id,char out[PATHBUF],bool create) {
    if(!id_ok(id)||!joined(out,root,id))return PLZ_ADDON_INVALID;
    PlzAddonResult r=root_dir(root,create);return r==PLZ_ADDON_OK?dir(out,create):r;
}
static bool generation(char out[PATHBUF],const char *d,const char *hash) {
    if(!hash_ok(hash))return false;
    char name[70];snprintf(name,sizeof(name),"%s.pkg",hash);
    return joined(out,d,name);
}
static bool parse_state(FILE *f,PlzAddonState *o) {
    char l[LINEBUF];memset(o,0,sizeof(*o));
    if(!line(f,NULL,l)||strcmp(l,"PLZSTATE1"))return false;
    if(!line(f,NULL,l)||strncmp(l,"current ",8))return false;
    if(strcmp(l+8,"-")){if(!hash_ok(l+8))return false;strcpy(o->current,l+8);}
    if(!line(f,NULL,l)||strncmp(l,"previous ",9))return false;
    if(strcmp(l+9,"-")){if(!hash_ok(l+9))return false;strcpy(o->previous,l+9);}
    if(!line(f,NULL,l))return false;
    if(!strcmp(l,"enabled 1"))o->enabled=true;else if(strcmp(l,"enabled 0"))return false;
    return (!o->enabled||o->current[0])&&(!o->current[0]||strcmp(o->current,o->previous))&&fgetc(f)==EOF&&!ferror(f);
}
static PlzReplaceState validate_state(const char *p) {
    FILE *f;PlzAddonResult r=regular_open(p,&f);
    if(r==PLZ_ADDON_NOT_FOUND)return PLZ_REPLACE_MISSING;
    if(r==PLZ_ADDON_INVALID)return PLZ_REPLACE_INVALID;
    if(r!=PLZ_ADDON_OK)return PLZ_REPLACE_IO;
    PlzAddonState s;bool ok=parse_state(f,&s);if(fclose(f))return PLZ_REPLACE_IO;
    return ok?PLZ_REPLACE_VALID:PLZ_REPLACE_INVALID;
}
static PlzAddonResult load_state(const char *d,PlzAddonState *out) {
    char p[PATHBUF],b[PATHBUF];
    if(!joined(p,d,"active")||!joined(b,d,"active.bak"))return PLZ_ADDON_INVALID;
    FILE *f;PlzAddonResult r=regular_open(p,&f);
    if(r==PLZ_ADDON_NOT_FOUND)r=regular_open(b,&f);
    if(r!=PLZ_ADDON_OK)return r;
    bool ok=parse_state(f,out);if(fclose(f))return PLZ_ADDON_IO;
    return ok?PLZ_ADDON_OK:PLZ_ADDON_INVALID;
}
PlzAddonResult plz_addon_state(const char *root,const char *id,PlzAddonState *out) {
    if(!out)return PLZ_ADDON_INVALID;
    char d[PATHBUF];PlzAddonResult r=addon_dir(root,id,d,false);
    return r==PLZ_ADDON_OK?load_state(d,out):r;
}
static PlzAddonResult commit_state(const char *d,const PlzAddonState *s) {
    char p[PATHBUF],b[PATHBUF],t[PATHBUF],q[PATHBUF];
    if(!joined(p,d,"active")||!joined(b,d,"active.bak")||!joined(t,d,"active.tmp")||!joined(q,d,"active.bad"))
        return PLZ_ADDON_INVALID;
    PlzReplaceState prep=plz_config_prepare(d,p,b,t,q,validate_state);
    if(prep!=PLZ_REPLACE_VALID)return PLZ_ADDON_CONFLICT;
    int fd=open(t,O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return PLZ_ADDON_IO;
    FILE *f=fdopen(fd,"wb");if(!f){close(fd);return PLZ_ADDON_IO;}
    bool ok=fprintf(f,"PLZSTATE1\ncurrent %s\nprevious %s\nenabled %d\n",
                    s->current[0]?s->current:"-",s->previous[0]?s->previous:"-",s->enabled?1:0)>0;
    if(fflush(f))ok=false;
#ifndef __SWITCH__
    if(fsync(fd))ok=false;
#endif
    if(fclose(f))ok=false;
    if(!ok||!plz_config_commit(d,p,b,t,q,validate_state))return PLZ_ADDON_IO;
    return PLZ_ADDON_OK;
}
static PlzAddonResult inspect_generation(const char *d,const char *id,const char *sha,PlzAddonInfo *o) {
    char p[PATHBUF];if(!generation(p,d,sha))return PLZ_ADDON_INVALID;
    PlzAddonResult r=plz_addon_inspect(p,o);
    return r==PLZ_ADDON_OK&&(strcmp(o->sha256,sha)||strcmp(o->id,id))?PLZ_ADDON_CHANGED:r;
}
PlzAddonResult plz_addon_active_info(const char *root,const char *id,PlzAddonInfo *out) {
    if(!out)return PLZ_ADDON_INVALID;
    char d[PATHBUF];PlzAddonResult r=addon_dir(root,id,d,false);if(r!=PLZ_ADDON_OK)return r;
    PlzAddonState s;r=load_state(d,&s);if(r!=PLZ_ADDON_OK)return r;
    if(!s.current[0])return PLZ_ADDON_NOT_FOUND;
    return inspect_generation(d,id,s.current,out);
}
PlzAddonResult plz_addon_list(const char *root,PlzAddonListing *rows,size_t cap,size_t *count){
    if(!rows||!count)return PLZ_ADDON_INVALID;
    *count=0;
    PlzAddonResult r=root_dir(root,false);
    if(r==PLZ_ADDON_NOT_FOUND)return PLZ_ADDON_OK;
    if(r!=PLZ_ADDON_OK)return r;
    DIR *dirp=opendir(root);if(!dirp)return PLZ_ADDON_IO;
    PlzAddonInfo *info=malloc(sizeof(*info));if(!info){closedir(dirp);return PLZ_ADDON_IO;}
    struct dirent *entry;
    for(;;){
        errno=0;entry=readdir(dirp);
        if(!entry){if(errno)r=PLZ_ADDON_IO;break;}
        if(!id_ok(entry->d_name))continue;
        if(*count>=cap){r=PLZ_ADDON_TOO_LARGE;break;}
        PlzAddonListing *item=&rows[(*count)++];memset(item,0,sizeof(*item));strcpy(item->id,entry->d_name);
        item->status=plz_addon_state(root,item->id,&item->state);
        if(item->status==PLZ_ADDON_OK&&item->state.current[0]){
            item->status=plz_addon_active_info(root,item->id,info);
            if(item->status==PLZ_ADDON_OK){strcpy(item->name,info->name);strcpy(item->version,info->version);}
        }
    }
    free(info);if(closedir(dirp)&&r==PLZ_ADDON_OK)r=PLZ_ADDON_IO;
    return r;
}
/* Check immediate and transitive dependencies. Cycles, disabled/missing or changed package reject. */
static PlzAddonResult check_deps(const char *root,const PlzAddonInfo *o,char chain[16][PLZ_ADDON_ID_CAP],size_t depth,size_t *budget) {
    if(depth>=16||!*budget)return PLZ_ADDON_DEPENDENCY;
    for(size_t i=0;i<depth;i++)if(!strcmp(chain[i],o->id))return PLZ_ADDON_DEPENDENCY;
    --*budget;strcpy(chain[depth],o->id);
    for(size_t i=0;i<o->deps;i++){
        const PlzAddonDependency *dep=&o->dependency[i];
        char d[PATHBUF];PlzAddonState s;
        if(addon_dir(root,dep->id,d,false)!=PLZ_ADDON_OK||load_state(d,&s)!=PLZ_ADDON_OK||!s.enabled)return PLZ_ADDON_DEPENDENCY;
        PlzAddonInfo *child=malloc(sizeof(*child));if(!child)return PLZ_ADDON_IO;
        PlzAddonResult r=inspect_generation(d,dep->id,s.current,child);
        if(r==PLZ_ADDON_OK&&strcmp(child->version,dep->version))r=PLZ_ADDON_DEPENDENCY;
        if(r==PLZ_ADDON_OK)r=check_deps(root,child,chain,depth+1,budget);
        free(child);if(r!=PLZ_ADDON_OK)return PLZ_ADDON_DEPENDENCY;
    }
    return PLZ_ADDON_OK;
}
static PlzAddonResult verified_deps(const char *root,const PlzAddonInfo *o) {
    char chain[16][PLZ_ADDON_ID_CAP];size_t budget=64;return check_deps(root,o,chain,0,&budget);
}
static PlzAddonResult copy_stage(const char *src,const char *t) {
    FILE *in;PlzAddonResult r=regular_open(src,&in);if(r!=PLZ_ADDON_OK)return r;
    int fd=open(t,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0){int e=errno;fclose(in);return e==EEXIST?PLZ_ADDON_CONFLICT:PLZ_ADDON_IO;}
    FILE *out=fdopen(fd,"wb");if(!out){close(fd);fclose(in);return PLZ_ADDON_IO;}
    unsigned char buf[16384];size_t n,total=0;
    while((n=fread(buf,1,sizeof(buf),in))>0){
        if(n>PLZ_ADDON_MAX_BYTES+65536u-total){r=PLZ_ADDON_TOO_LARGE;break;}
        total+=n;if(fwrite(buf,1,n,out)!=n){r=PLZ_ADDON_IO;break;}
    }
    if(ferror(in)||fflush(out))r=PLZ_ADDON_IO;
#ifndef __SWITCH__
    if(fsync(fd))r=PLZ_ADDON_IO;
#endif
    if(fclose(in))r=PLZ_ADDON_IO;
    if(fclose(out))r=PLZ_ADDON_IO;
    if(r!=PLZ_ADDON_OK)(void)remove(t); /* This call created it exclusively. */
    return r;
}
PlzAddonResult plz_addon_install(const char *root,const char *package,const char *expected,bool confirmed) {
    if(!confirmed)return PLZ_ADDON_CONFIRM_REQUIRED;
    if(!hash_ok(expected)||!package)return PLZ_ADDON_INVALID;
    PlzAddonInfo *o=malloc(sizeof(*o));if(!o)return PLZ_ADDON_IO;
    PlzAddonResult r=plz_addon_inspect(package,o);
    if(r!=PLZ_ADDON_OK)goto done;
    if(strcmp(expected,o->sha256)){r=PLZ_ADDON_CHANGED;goto done;}
    r=verified_deps(root,o);if(r!=PLZ_ADDON_OK)goto done;
    char d[PATHBUF],g[PATHBUF],t[PATHBUF],id[PLZ_ADDON_ID_CAP];strcpy(id,o->id);
    r=addon_dir(root,id,d,true);if(r!=PLZ_ADDON_OK)goto done;
    if(!generation(g,d,expected)||!joined(t,d,"incoming.tmp")){r=PLZ_ADDON_INVALID;goto done;}
    PlzAddonState s;memset(&s,0,sizeof(s));r=load_state(d,&s);
    if(r!=PLZ_ADDON_OK&&r!=PLZ_ADDON_NOT_FOUND)goto done;
    r=inspect_generation(d,id,expected,o);
    if(r==PLZ_ADDON_NOT_FOUND){
        r=copy_stage(package,t);if(r!=PLZ_ADDON_OK)goto done;
        r=plz_addon_inspect(t,o);
        if(r==PLZ_ADDON_OK&&(strcmp(expected,o->sha256)||strcmp(id,o->id)))r=PLZ_ADDON_CHANGED;
        if(r!=PLZ_ADDON_OK){(void)remove(t);goto done;}
        /* Destination must still be vacant; there is one Plaza writer. */
        if(plz_config_file_state(g)!=PLZ_REPLACE_MISSING||rename(t,g)||!plz_config_sync_dir(d)){
            r=PLZ_ADDON_CONFLICT;goto done; /* Preserve candidate on ambiguous commit. */
        }
    }else if(r!=PLZ_ADDON_OK)goto done;
    if(strcmp(s.current,expected)){
        if(s.current[0])strcpy(s.previous,s.current);
        else if(!strcmp(s.previous,expected))s.previous[0]=0;
        strcpy(s.current,expected);
    }
    s.enabled=true;r=commit_state(d,&s);
done:free(o);return r;
}
static PlzAddonResult change_state(const char *root,const char *id,bool confirmed,int mode) {
    if(!confirmed)return PLZ_ADDON_CONFIRM_REQUIRED;
    char d[PATHBUF];PlzAddonResult r=addon_dir(root,id,d,false);if(r!=PLZ_ADDON_OK)return r;
    PlzAddonState s;r=load_state(d,&s);if(r!=PLZ_ADDON_OK)return r;
    if(mode==2){if(!s.previous[0])return PLZ_ADDON_NOT_FOUND;char tmp[65];strcpy(tmp,s.current);strcpy(s.current,s.previous);strcpy(s.previous,tmp);s.enabled=true;}
    else if(mode==3){if(!s.current[0])return PLZ_ADDON_NOT_FOUND;strcpy(s.previous,s.current);s.current[0]=0;s.enabled=false;}
    else { if(!s.current[0])return PLZ_ADDON_NOT_FOUND;s.enabled=(mode==1); }
    if(s.enabled){
        PlzAddonInfo *o=malloc(sizeof(*o));if(!o)return PLZ_ADDON_IO;
        r=inspect_generation(d,id,s.current,o);
        if(r==PLZ_ADDON_OK)r=verified_deps(root,o);
        free(o);if(r!=PLZ_ADDON_OK)return r;
    }
    return commit_state(d,&s);
}
PlzAddonResult plz_addon_set_enabled(const char *r,const char *id,bool e,bool c){return change_state(r,id,c,e?1:0);}
PlzAddonResult plz_addon_rollback(const char *r,const char *id,bool c){return change_state(r,id,c,2);}
PlzAddonResult plz_addon_remove(const char *r,const char *id,bool c){return change_state(r,id,c,3);}
PlzAddonResult plz_addon_read(const char *root,const char *id,const char *member,void *buffer,size_t cap,size_t *written) {
    if(!written||!buffer||!path_ok(member))return PLZ_ADDON_INVALID;
    *written=0;char d[PATHBUF],p[PATHBUF];PlzAddonResult r=addon_dir(root,id,d,false);
    if(r!=PLZ_ADDON_OK)return r;
    PlzAddonState s;r=load_state(d,&s);if(r!=PLZ_ADDON_OK)return r;
    if(!s.enabled)return PLZ_ADDON_DISABLED;
    if(!generation(p,d,s.current))return PLZ_ADDON_INVALID;
    FILE *f;r=regular_open(p,&f);if(r!=PLZ_ADDON_OK)return r;
    PlzAddonInfo *o=malloc(sizeof(*o));if(!o){fclose(f);return PLZ_ADDON_IO;}
    r=inspect_open(f,o);
    if(r==PLZ_ADDON_OK&&(strcmp(o->sha256,s.current)||strcmp(o->id,id)))r=PLZ_ADDON_CHANGED;
    if(r==PLZ_ADDON_OK)r=verified_deps(root,o);
    if(r==PLZ_ADDON_OK){
        r=PLZ_ADDON_NOT_FOUND;
        for(size_t i=0;i<o->files;i++)if(!strcmp(member,o->file[i].path)){
            PlzAddonFile *m=&o->file[i];
            if(m->size>cap){r=PLZ_ADDON_TOO_LARGE;break;}
            if(fseek(f,(long)m->offset,SEEK_SET)||fread(buffer,1,(size_t)m->size,f)!=(size_t)m->size){r=PLZ_ADDON_IO;break;}
            PlzSha256 one;char h[65];plz_sha256_init(&one);plz_sha256_update(&one,buffer,(size_t)m->size);hex_digest(&one,h);
            if(strcmp(h,m->sha256)){r=PLZ_ADDON_CHANGED;break;}
            *written=(size_t)m->size;r=PLZ_ADDON_OK;break;
        }
    }
    free(o);if(fclose(f)&&r==PLZ_ADDON_OK)r=PLZ_ADDON_IO;
    return r;
}
const char *plz_addon_result_name(PlzAddonResult r) {
    static const char *const names[]={"OK","Not found","Invalid package or path","I/O error","Confirmation required","Checksum changed","Conflict; original preserved","Dependency unavailable","Disabled","Size limit"};
    return (unsigned)r<sizeof(names)/sizeof(*names)?names[r]:"Unknown";
}
