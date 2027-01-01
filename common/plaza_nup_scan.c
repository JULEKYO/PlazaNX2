/* Read-only original Plaza-NX2 inventory helper. Format reference:
 * https://github.com/a55uka/nup/blob/meow/SPEC.md (MIT, NUP v1 draft)
 * This deliberately does not read the archive TOC, program bytes or credentials.
 */
#define _POSIX_C_SOURCE 200809L
#include "plaza_nup_scan.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    DIR *dir;
    char path[PLAZA_NUP_PATH_MAX];
} Frame;
struct PlazaNupScan {
    PlazaNupOptions options;
    PlazaNupStats stats;
    Frame frames[PLAZA_NUP_DEFAULT_DEPTH + 1u];
    unsigned count;
    PlazaNupProgress progress;
};

static void recordError(PlazaNupScan *s, int e) {
    ++s->stats.io_errors;
    if (!s->stats.first_errno) s->stats.first_errno = e ? e : EIO;
}
static void finish(PlazaNupScan *s, PlazaNupProgress p) {
    while (s->count) closedir(s->frames[--s->count].dir);
    s->progress = p;
}
static bool nupSuffix(const char *name) {
    size_t n = strlen(name);
    if (n < 4) return false;
    const unsigned char *p = (const unsigned char *)name + n - 4;
    return p[0] == '.' && (p[1] == 'n' || p[1] == 'N') &&
           (p[2] == 'u' || p[2] == 'U') && (p[3] == 'p' || p[3] == 'P');
}
/* Only first split part of documented schemes, reported unverified. */
static bool nupFirstPart(const char *name) {
    size_t n=strlen(name);
    size_t cut=0;
    if(n>4 && !strcmp(name+n-4,".001")) cut=4;
    else if(n>3 && !strcmp(name+n-3,".00")) cut=3;
    if(!cut || n-cut<4) return false;
    const unsigned char *p=(const unsigned char *)name+n-cut-4;
    return p[0]=='.' && (p[1]=='n'||p[1]=='N') &&
           (p[2]=='u'||p[2]=='U') && (p[3]=='p'||p[3]=='P');
}
static uint16_t le16(const unsigned char *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}
static uint32_t le32(const unsigned char *p) {
    uint32_t a=0;
    for (unsigned i=0; i<4; ++i) a |= ((uint32_t)p[i])<<(8u*i);
    return a;
}
static uint64_t le64(const unsigned char *p) {
    uint64_t a=0;
    for (unsigned i=0; i<8; ++i) a |= ((uint64_t)p[i])<<(8u*i);
    return a;
}

/* Probe a maximum of 128 bytes, never load a package file into memory.
   Suffix alone, magic alone and header plausibility do not prove compatibility. */
static PlazaNupKind probe(PlazaNupScan *s, const char *path, uint64_t *size) {
    unsigned char b[128];
    struct stat st;
    int flags=O_RDONLY;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
#ifdef O_NONBLOCK
    flags |= O_NONBLOCK; /* Avoid FIFO stalls if host file type changes. */
#endif
    int fd=open(path,flags);
    if(fd<0) { recordError(s,errno); return PLAZA_NUP_READ_ERROR; }
    if(fstat(fd,&st)<0) {
        int e=errno; close(fd); recordError(s,e); return PLAZA_NUP_READ_ERROR;
    }
    if(!S_ISREG(st.st_mode)||st.st_size<0) {
        close(fd); recordError(s,EINVAL); return PLAZA_NUP_READ_ERROR;
    }
    *size=(uint64_t)st.st_size;
    size_t n=0;
    while(n<sizeof b) {
        ssize_t got=read(fd,b+n,sizeof b-n);
        if(got<0) {
            if(errno==EINTR) continue;
            int e=errno; close(fd); recordError(s,e); return PLAZA_NUP_READ_ERROR;
        }
        if(!got) break;
        n+=(size_t)got;
    }
    close(fd);
    if(n<4 || memcmp(b,"NUP",3)) return PLAZA_NUP_MALFORMED;
    if(b[3]!=1) return PLAZA_NUP_UNSUPPORTED;
    if(n<sizeof b) return PLAZA_NUP_MALFORMED;
    if(le16(b+6)!=1) return PLAZA_NUP_UNSUPPORTED;
    uint64_t h=le16(b+4), t=le64(b+8), ts=le64(b+16), blob=le64(b+56), f=le64(b+64);
    if(h!=sizeof b || t!=h || f!=*size || t>f || ts>f-t ||
       blob<t+ts || blob>f || blob%16 || le32(b+72)==0)
        return PLAZA_NUP_MALFORMED;
    if(le32(b+76)!=0) return PLAZA_NUP_UNSUPPORTED;
    return PLAZA_NUP_HEADER_V1;
}

static DIR *openDirectory(const char *path) {
#if defined(__linux__) && defined(O_NOFOLLOW) && defined(O_DIRECTORY)
    int fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
    if(fd<0) return NULL;
    DIR *d=fdopendir(fd);
    if(!d) { int e=errno; close(fd); errno=e; }
    return d;
#else
    /* SD filesystem has no symbolic links. lstat before opendir is used by
       caller on targets where openat/fdopendir are not available. */
    return opendir(path);
#endif
}
static bool push(PlazaNupScan *s,const char *path) {
    if(strlen(path)>=sizeof s->frames[0].path || s->count>=PLAZA_NUP_DEFAULT_DEPTH+1u) {
        ++s->stats.skipped_depth_or_path; return false;
    }
    DIR *d=openDirectory(path);
    if(!d) { recordError(s,errno); return false; }
    Frame *f=&s->frames[s->count++];
    f->dir=d;
    memcpy(f->path,path,strlen(path)+1);
    ++s->stats.directories_opened;
    return true;
}
PlazaNupScan *plazaNupBegin(const char *root,const PlazaNupOptions *opts) {
    PlazaNupScan *s=calloc(1,sizeof *s);
    if(!s) return NULL;
    if(opts) s->options=*opts;
    if(!s->options.max_depth || s->options.max_depth>PLAZA_NUP_DEFAULT_DEPTH)
        s->options.max_depth=PLAZA_NUP_DEFAULT_DEPTH;
    if(!s->options.max_entries || s->options.max_entries>PLAZA_NUP_DEFAULT_ENTRY_LIMIT)
        s->options.max_entries=PLAZA_NUP_DEFAULT_ENTRY_LIMIT;
    struct stat st;
    if(!root || !*root || strlen(root)>=PLAZA_NUP_PATH_MAX)
        recordError(s,EINVAL);
    else {
        /* Normalize trailing '/', retaining root '/'. Reject root symlinks. */
        char p[PLAZA_NUP_PATH_MAX];
        memcpy(p,root,strlen(root)+1);
        size_t len=strlen(p);
        /* Keep device root sdmc:/ intact; removing slash changes semantics. */
        while(len>1 && p[len-1]=='/' && p[len-2]!=':') p[--len]=0;
        if(lstat(p,&st)<0) recordError(s,errno);
        else if(S_ISLNK(st.st_mode)) { ++s->stats.skipped_links; recordError(s,ELOOP); }
        else if(!S_ISDIR(st.st_mode)) recordError(s,ENOTDIR);
        else push(s,p);
    }
    if(!s->count) finish(s,PLAZA_NUP_PARTIAL);
    return s;
}

static void emit(PlazaNupScan *s,const char *p,uint64_t sz,PlazaNupKind k) {
    PlazaNupCandidate c={p,sz,k};
    ++s->stats.candidates;
    if(s->options.candidate) s->options.candidate(&c,s->options.arg);
}
PlazaNupProgress plazaNupStep(PlazaNupScan *s,unsigned budget) {
    if(!s) return PLAZA_NUP_PARTIAL;
    if(budget>256) budget=256;
    while(budget-- && s->progress==PLAZA_NUP_RUNNING) {
        if(!s->count) {
            finish(s,(s->stats.io_errors || s->stats.skipped_depth_or_path)?
                PLAZA_NUP_PARTIAL:PLAZA_NUP_COMPLETE);
            break;
        }
        if(s->stats.entries_seen>=s->options.max_entries) {
            finish(s,PLAZA_NUP_LIMIT);
            break;
        }
        Frame *f=&s->frames[s->count-1];
        errno=0;
        struct dirent *en=readdir(f->dir);
        if(!en) {
            if(errno) recordError(s,errno);
            closedir(f->dir); --s->count;
            continue;
        }
        const char *name=en->d_name;
        if(!strcmp(name,".")||!strcmp(name,"..")) continue;
        ++s->stats.entries_seen;
        char path[PLAZA_NUP_PATH_MAX];
        size_t len=strlen(f->path);
        int n=snprintf(path,sizeof path,"%s%s%s",f->path,f->path[len-1]=='/'?"":"/",name);
        if(n<0 || (size_t)n>=sizeof path || strchr(name,'/')) {
            ++s->stats.skipped_depth_or_path;
            continue;
        }
        struct stat st;
        if(lstat(path,&st)<0) { recordError(s,errno); continue; }
        if(S_ISLNK(st.st_mode)) { ++s->stats.skipped_links; continue; }
        bool directory=S_ISDIR(st.st_mode);
        if(s->options.exclude && s->options.exclude(path,directory,s->options.arg)) {
            ++s->stats.excluded; continue;
        }
        if(directory) {
            /* .nup directories may represent numbered parts. Never concatenate. */
            if(nupSuffix(name)) emit(s,path,0,PLAZA_NUP_SPLIT_UNVERIFIED);
            if(s->count>s->options.max_depth) ++s->stats.skipped_depth_or_path;
            else push(s,path);
        } else if(S_ISREG(st.st_mode) && nupSuffix(name)) {
            uint64_t size=st.st_size<0?0:(uint64_t)st.st_size;
            PlazaNupKind k=probe(s,path,&size);
            emit(s,path,size,k);
        } else if(S_ISREG(st.st_mode) && nupFirstPart(name)) {
            emit(s,path,st.st_size<0?0:(uint64_t)st.st_size,PLAZA_NUP_SPLIT_UNVERIFIED);
        }
    }
    return s->progress;
}
PlazaNupStats plazaNupStats(const PlazaNupScan *s) {
    PlazaNupStats zero={0};
    return s?s->stats:zero;
}
void plazaNupCancel(PlazaNupScan *s) {
    if(s && s->progress==PLAZA_NUP_RUNNING) finish(s,PLAZA_NUP_CANCELLED);
}
void plazaNupDestroy(PlazaNupScan *s) {
    if(s) { plazaNupCancel(s); free(s); }
}

/* Do not enter backend's application/profile directories. All other
 * accessible SD directories remain candidates, and exclusions are counted. */
bool plazaNupExcludeBackendData(const char *path,bool is_directory,void *arg){
    (void)arg;
    if(!path||!is_directory)return false;
    const char *roots[]={"sdmc:/switch/nx2-brerun","sdmc:/switch/nx2-brerun-test",
                        "sdmc:/iz2s/modules/nx2-brerun","sdmc:/iz2s/modules/nx2-brerun-test",
                        "sdmc:/BreRun"};
    for(unsigned i=0;i<sizeof roots/sizeof roots[0];i++){
        size_t n=strlen(roots[i]);
        if(!strncasecmp(path,roots[i],n)&&(path[n]=='/'||path[n]==0))return true;
    }
    return false;
}
