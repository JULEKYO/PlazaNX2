/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "local_update.h"
#include "sha256.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#define C 1024
#define N (128+56+0x4000)
static void path(char*out,const char*a,const char*b){int n=snprintf(out,C,"%s/%s",a,b);assert(n>0&&n<C);}
static void wr(const char*p,const void*data,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(data,1,n,f)==n&&!fclose(f));}
static void txt(const char*p,const char*s){wr(p,s,strlen(s));}
static void eq(const char*p,const void*data,size_t n){FILE*f=fopen(p,"rb");unsigned char*b=malloc(n+1);assert(f&&b&&fread(b,1,n+1,f)==n&&!memcmp(b,data,n)&&!fclose(f));free(b);}
static void u32(unsigned char*p,uint32_t v){for(int i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static void nro(unsigned char b[N],unsigned seed,const char*name,const char*author,const char*version){
 memset(b,0,N);b[0]=(unsigned char)seed;memcpy(b+16,"NRO0",4);u32(b+24,128);
 memcpy(b+128,"ASET",4);u32(b+128+24,56);u32(b+128+32,0x4000);
 memcpy(b+184,name,strlen(name));memcpy(b+184+0x200,author,strlen(author));memcpy(b+184+0x3060,version,strlen(version));
}
static void digest(const void*d,size_t n,char out[65]){PlzSha256 h;unsigned char raw[32];plz_sha256_init(&h);plz_sha256_update(&h,d,n);plz_sha256_final(&h,raw);for(size_t i=0;i<32;i++)snprintf(out+i*2,3,"%02x",raw[i]);}
static void mkapp(const char*root,char app[C],char live[C]){
 char parent[C];assert(!mkdir(root,0700));path(parent,root,"switch");assert(!mkdir(parent,0700));path(app,parent,"Plaza-NX2");assert(!mkdir(app,0700));path(live,app,"Plaza-NX2.nro");
}
static void package(const char*root,const unsigned char b[N],char payload[C]){
 char app[C],manifest[C],line[256],sha[65],commit[C];mkapp(root,app,payload);wr(payload,b,N);
 digest(b,N,sha);snprintf(line,sizeof line,"%s  %s\n",sha,PLZ_LU_RELATIVE);path(manifest,root,"SHA256SUMS.txt");txt(manifest,line);
 path(commit,root,"BUILD-COMMIT.txt");txt(commit,"1234567890abcdef1234567890abcdef12345678\n");
}
static void retained(const char*app,const PlzLuProbe*p,char tx[C]){char base[C];path(base,app,".plaza-update");path(tx,base,p->candidate.sha256);}
static void status(const char*sd,const PlzLuProbe*p,PlzLuPhase expected){PlzLuStatus s;assert(plz_lu_status(sd,p->candidate.sha256,&s)==PLZ_LU_OK&&s.phase==expected);}
int main(void){
 char tmp[]="/tmp/plz-local-upd-XXXXXX";assert(mkdtemp(tmp));char sd[C],app[C],live[C],pkg[C],src[C],p[C],q[C],tx[C],sent[C],manifest[C];
 unsigned char old[N],next[N],new2[N],new3[N],bad[N];nro(old,1,"Plaza-NX2 Test","Plaza-NX2","0.1.0");nro(next,2,"Plaza-NX2","JULEKYO","0.2.0");nro(new2,3,"PlazaNX2","JULEKYO","0.3.0");nro(new3,4,"Plaza-NX2 Test","Plaza-NX2","0.4.0");
 path(sd,tmp,"sd");mkapp(sd,app,live);wr(live,old,N);
 path(sent,sd,"hbmenu.nro");txt(sent,"original root hbmenu");
 path(p,app,"config");assert(!mkdir(p,0700));path(q,p,"settings");txt(q,"original preferences");
 path(p,app,"themes");assert(!mkdir(p,0700));path(q,p,"asset");txt(q,"user wallpaper");
 path(p,sd,"save");txt(p,"save state");
 path(pkg,tmp,"package");package(pkg,next,src);
 PlzLuProbe probe;assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_OK&&probe.current.size==N&&probe.candidate.size==N&&!strcmp(probe.candidate.version,"0.2.0"));
 assert(plz_lu_stage(sd,pkg,&probe,false)==PLZ_LU_CONFIRM_REQUIRED);path(p,app,".plaza-update");assert(access(p,F_OK));
 memcpy(bad,next,N);bad[0]=99;wr(src,bad,N);assert(plz_lu_stage(sd,pkg,&probe,true)==PLZ_LU_CHANGED);assert(access(p,F_OK));wr(src,next,N);
 PlzLuProbe wrong=probe;wrong.current.sha256[0]=wrong.current.sha256[0]=='0'?'1':'0';assert(plz_lu_stage(sd,pkg,&wrong,true)==PLZ_LU_CHANGED);
 assert(plz_lu_stage(sd,pkg,&probe,true)==PLZ_LU_OK);eq(live,old,N);status(sd,&probe,PLZ_LU_PENDING);
 assert(plz_lu_stage(sd,pkg,&probe,true)==PLZ_LU_OK);eq(live,old,N);
 retained(app,&probe,tx);path(p,tx,"candidate.bin");eq(p,next,N);
 assert(plz_lu_apply(sd,probe.candidate.sha256,false)==PLZ_LU_CONFIRM_REQUIRED);eq(live,old,N);
 assert(plz_lu_apply(sd,probe.candidate.sha256,true)==PLZ_LU_OK);eq(live,next,N);status(sd,&probe,PLZ_LU_APPLIED);
 path(p,tx,"previous.bin");eq(p,old,N);path(q,tx,"candidate.bin");eq(q,next,N);
 assert(plz_lu_rollback(sd,probe.candidate.sha256,false)==PLZ_LU_CONFIRM_REQUIRED);
 memcpy(bad,next,N);bad[0]=88;wr(live,bad,N);assert(plz_lu_rollback(sd,probe.candidate.sha256,true)==PLZ_LU_CONFLICT);eq(live,bad,N);wr(live,next,N);
 assert(plz_lu_rollback(sd,probe.candidate.sha256,true)==PLZ_LU_OK);eq(live,old,N);status(sd,&probe,PLZ_LU_ROLLED_BACK);path(p,tx,"displaced.bin");eq(p,next,N);
 assert(plz_lu_apply(sd,probe.candidate.sha256,true)==PLZ_LU_CONFLICT);
 /* Interruption between backup rename and candidate promotion. */
 path(pkg,tmp,"package2");package(pkg,new2,src);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_OK);assert(plz_lu_stage(sd,pkg,&probe,true)==PLZ_LU_OK);
 retained(app,&probe,tx);path(p,tx,"install.tmp");wr(p,new2,N);path(q,tx,"previous.bin");assert(!rename(live,q));status(sd,&probe,PLZ_LU_NEEDS_RECOVERY);
 assert(plz_lu_apply(sd,probe.candidate.sha256,true)==PLZ_LU_RECOVERY_REQUIRED);
 assert(plz_lu_recover(sd,probe.candidate.sha256,false)==PLZ_LU_CONFIRM_REQUIRED);
 txt(live,"unknown user file");assert(plz_lu_recover(sd,probe.candidate.sha256,true)==PLZ_LU_CONFLICT);eq(live,"unknown user file",17);assert(!unlink(live));
 assert(plz_lu_recover(sd,probe.candidate.sha256,true)==PLZ_LU_OK);eq(live,old,N);status(sd,&probe,PLZ_LU_ROLLED_BACK);eq(q,old,N);
 /* Interruption during rollback: missing live restored from exact retained prior. */
 path(pkg,tmp,"package3");package(pkg,new3,src);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_OK);assert(plz_lu_stage(sd,pkg,&probe,true)==PLZ_LU_OK);
 assert(plz_lu_apply(sd,probe.candidate.sha256,true)==PLZ_LU_OK);retained(app,&probe,tx);path(p,tx,"rollback.tmp");wr(p,old,N);path(q,tx,"displaced.bin");assert(!rename(live,q));
 status(sd,&probe,PLZ_LU_NEEDS_RECOVERY);assert(plz_lu_recover(sd,probe.candidate.sha256,true)==PLZ_LU_OK);eq(live,old,N);status(sd,&probe,PLZ_LU_ROLLED_BACK);
 /* Reject arbitrary manifest paths, extra lines and invalid identities even under exact hash. */
 path(pkg,tmp,"package4");memcpy(bad,next,N);bad[0]=11;package(pkg,bad,src);path(manifest,pkg,"SHA256SUMS.txt");
 char h[65],line[256];digest(bad,N,h);snprintf(line,sizeof line,"%s  hbmenu.nro\n",h);txt(manifest,line);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_INVALID);
 snprintf(line,sizeof line,"%s  %s\n%s  hbmenu.nro\n",h,PLZ_LU_RELATIVE,h);txt(manifest,line);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_INVALID);
 snprintf(line,sizeof line,"%s  %s\n",h,PLZ_LU_RELATIVE);txt(manifest,line);path(p,pkg,"BUILD-COMMIT.txt");txt(p,"fake\n");assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_INVALID);
 txt(p,"1234567890abcdef1234567890abcdef12345678\n");
 nro(bad,5,"Different app","Another author","1.0");wr(src,bad,N);digest(bad,N,h);snprintf(line,sizeof line,"%s  %s\n",h,PLZ_LU_RELATIVE);txt(manifest,line);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_INVALID);
 nro(bad,6,"Plaza-NX2","JULEKYO","0.6");u32(bad+128+24,1);wr(src,bad,N);digest(bad,N,h);snprintf(line,sizeof line,"%s  %s\n",h,PLZ_LU_RELATIVE);txt(manifest,line);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_INVALID);
 nro(bad,7,"Plaza-NX2","JULEKYO","0.7");memcpy(bad+128,"BAD!",4);wr(src,bad,N);digest(bad,N,h);snprintf(line,sizeof line,"%s  %s\n",h,PLZ_LU_RELATIVE);txt(manifest,line);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_INVALID);
 wr(src,old,N);digest(old,N,h);snprintf(line,sizeof line,"%s  %s\n",h,PLZ_LU_RELATIVE);txt(manifest,line);assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_SAME_VERSION);
 assert(!unlink(src)&&!symlink(live,src));assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_INVALID);assert(!unlink(src));
 path(p,tmp,"link");assert(!symlink(sd,p));assert(plz_lu_probe(p,pkg,&probe)==PLZ_LU_INVALID);assert(!unlink(p));
 wr(src,next,N);digest(next,N,h);snprintf(line,sizeof line,"%s  %s\n",h,PLZ_LU_RELATIVE);txt(manifest,line);
 /* A valid existing staged generation is never silently overwritten. */
 assert(plz_lu_probe(sd,pkg,&probe)==PLZ_LU_OK);assert(plz_lu_stage(sd,pkg,&probe,true)==PLZ_LU_CONFLICT);
 eq(live,old,N);eq(sent,"original root hbmenu",20);path(p,app,"config/settings");eq(p,"original preferences",20);path(p,app,"themes/asset");eq(p,"user wallpaper",14);path(p,sd,"save");eq(p,"save state",10);
 puts("PASS local updater: exact manifest/commit/asset/NACP, confirmed stage, offline apply/rollback, interrupted apply/rollback recovery, changed/live/unknown conflict, symlink rejection, root hbmenu/config/assets/save unchanged");
 return 0;
}
