#define _POSIX_C_SOURCE 200809L
#include "plaza_nup_scan.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void le(unsigned char *p,uint64_t v,unsigned n) {
    for(unsigned i=0;i<n;++i) { p[i]=(unsigned char)v; v>>=8; }
}
static void file(const char *name,unsigned kind) {
    unsigned char b[192]={0};
    memcpy(b,"NUP\1",4);
    le(b+4,128,2); le(b+6,1,2); le(b+8,128,8);
    le(b+16,16,8); le(b+56,144,8); le(b+64,sizeof b,8);
    le(b+72,1,4);
    if(kind==1) b[3]=3;
    if(kind==2) le(b+16,UINT64_MAX,8);
    if(kind==4) b[0]='X';
    if(kind==5) le(b+64,128,8);
    if(kind==6) le(b+76,1,4);
    FILE *f=fopen(name,"wb"); assert(f);
    size_t n=kind==3?8:sizeof b;
    assert(fwrite(b,1,n,f)==n); assert(!fclose(f));
}
struct Context { unsigned counts[5], total; };
static bool exclude(const char *path,bool dir,void *arg) {
    (void)arg;
    return dir && strstr(path,"/excluded")!=NULL;
}
static void candidate(const PlazaNupCandidate *c,void *arg) {
    struct Context *x=arg;
    assert(c->path && *c->path && !strstr(c->path,"evil") && !strstr(c->path,"excluded"));
    assert((unsigned)c->kind<5);
    ++x->counts[c->kind]; ++x->total;
}
int main(void) {
    assert(plazaNupExcludeBackendData("sdmc:/switch/nx2-brerun/contents/abc/saves",true,NULL));
    assert(plazaNupExcludeBackendData("SDMC:/IZ2S/modules/NX2-BRERUN",true,NULL));
    assert(plazaNupExcludeBackendData("sdmc:/BreRun/imports",true,NULL));
    assert(!plazaNupExcludeBackendData("sdmc:/switch/nx2-brerun-other",true,NULL));
    assert(!plazaNupExcludeBackendData("sdmc:/Games",true,NULL));

    char dir[]="/tmp/plaza-test-nup-XXXXXX";
    assert(mkdtemp(dir)); assert(!chdir(dir));
    assert(!mkdir("sub",0700)); assert(!mkdir("sub/deep",0700)); assert(!mkdir("excluded",0700));
    assert(!mkdir("split.NUP",0700));
    file("sub/A.NUP",0); file("sub/deep/B.nUp",0); file("unsupported.nup",1);
    file("overflow.nup",2); file("truncated.nup",3); file("wrong.nup",4);
    file("size.nup",5); file("flags.nup",6);
    file("excluded/no.nup",0); file("ignore.nsp",0); file("part.NuP.001",0);
    file("part.NuP.002",0); file("split.NUP/00",0);
    assert(!symlink("sub","evil-dir")); assert(!symlink("sub/A.NUP","evil.nup"));
    assert(!mkfifo("ignored-fifo.nup",0600));
    struct Context x={{0},0};
    PlazaNupOptions o={.exclude=exclude,.candidate=candidate,.arg=&x};
    PlazaNupScan *s=plazaNupBegin(".", &o); assert(s);
    assert(plazaNupStep(s,0)==PLAZA_NUP_RUNNING);
    PlazaNupProgress p; unsigned steps=0;
    do { unsigned before=x.total; p=plazaNupStep(s,1); assert(x.total-before<=1); assert(++steps<100); }
    while(p==PLAZA_NUP_RUNNING);
    assert(p==PLAZA_NUP_COMPLETE);
    assert(x.counts[PLAZA_NUP_HEADER_V1]==2);
    assert(x.counts[PLAZA_NUP_MALFORMED]==4);
    assert(x.counts[PLAZA_NUP_UNSUPPORTED]==2);
    assert(x.counts[PLAZA_NUP_READ_ERROR]==0);
    assert(x.counts[PLAZA_NUP_SPLIT_UNVERIFIED]==2);
    PlazaNupStats stat=plazaNupStats(s);
    assert(stat.candidates==10 && stat.excluded==1 && stat.skipped_links==2 && !stat.io_errors);
    plazaNupDestroy(s);
    puts("PASS incremental case/invalid/split/symlink/excluded/nonregular file discovery");
    o.max_depth=1;
    s=plazaNupBegin(".",&o); assert(s);
    while((p=plazaNupStep(s,2))==PLAZA_NUP_RUNNING) {}
    assert(p==PLAZA_NUP_PARTIAL && plazaNupStats(s).skipped_depth_or_path>0);
    plazaNupDestroy(s);
    puts("PASS depth bound partial");
    o.max_entries=1;
    s=plazaNupBegin(".",&o); assert(s);
    while((p=plazaNupStep(s,256))==PLAZA_NUP_RUNNING) {}
    assert(p==PLAZA_NUP_LIMIT && plazaNupStats(s).entries_seen==1);
    plazaNupDestroy(s);
    puts("PASS entry cap");
    s=plazaNupBegin(".",NULL); assert(s);
    plazaNupCancel(s); assert(plazaNupStep(s,10)==PLAZA_NUP_CANCELLED);
    plazaNupDestroy(s);
    puts("PASS cancellation");
    s=plazaNupBegin("evil-dir/",NULL); assert(s);
    assert(plazaNupStep(s,8)==PLAZA_NUP_PARTIAL && plazaNupStats(s).skipped_links==1);
    plazaNupDestroy(s);
    s=plazaNupBegin("absent",NULL); assert(s);
    assert(plazaNupStep(s,8)==PLAZA_NUP_PARTIAL && plazaNupStats(s).io_errors==1);
    plazaNupDestroy(s);
    puts("PASS root errors");
    assert(!unlink("sub/A.NUP")); assert(!unlink("sub/deep/B.nUp")); assert(!rmdir("sub/deep")); assert(!rmdir("sub"));
    const char *names[]={"unsupported.nup","overflow.nup","truncated.nup","wrong.nup","size.nup","flags.nup","excluded/no.nup","ignore.nsp","part.NuP.001","part.NuP.002","split.NUP/00","evil-dir","evil.nup","ignored-fifo.nup"};
    for(unsigned i=0;i<sizeof names/sizeof names[0];++i) assert(!unlink(names[i]));
    assert(!rmdir("excluded"));assert(!rmdir("split.NUP"));
    assert(!chdir("/tmp")); assert(!rmdir(dir));
    puts("RESULT 5 groups passed");
    return 0;
}
