/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "addon_package.h"
#include "sha256.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void join(char *out,size_t cap,const char *a,const char *b){
 int n=snprintf(out,cap,"%s/%s",a,b);assert(n>0&&(size_t)n<cap);
}
static char *digest(const char *s,char hex[65]){
 unsigned char d[32];PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,s,strlen(s));plz_sha256_final(&h,d);
 for(size_t i=0;i<32;i++)snprintf(hex+i*2,3,"%02x",d[i]);
 return hex;
}
static void package(const char *path,const char *id,const char *version,
 const char *member,const char *content,const char *extra,const char *dep){
 FILE *f=fopen(path,"wb");assert(f);char h[65];digest(content,h);
 fprintf(f,"PLZADDON1\nid %s\nversion %s\nname Test addon\ndescription Offline safe fixture\ntarget nx2\n",id,version);
 if(dep)fprintf(f,"depends %s\n",dep);
 fprintf(f,"file %zu %s %s\n",strlen(content),h,member);
 if(extra)fputs(extra,f);
 fputs("end\n",f);fputs(content,f);assert(!fclose(f));
}
static void expect_read(const char *root,const char *id,const char *expected){
 char b[64];size_t n;assert(plz_addon_read(root,id,"assets/hello.txt",b,sizeof(b),&n)==PLZ_ADDON_OK);
 assert(n==strlen(expected)&&!memcmp(b,expected,n));
}
static void plain(const char *path,const char *s){FILE *f=fopen(path,"wb");assert(f);assert(fputs(s,f)>=0);assert(!fclose(f));}
int main(void){
 char tmp[]="/tmp/plz-addons-XXXXXX";assert(mkdtemp(tmp));char root[256],p[256],outside[256],d[256],q[400];
 join(root,sizeof(root),tmp,"addons");join(p,sizeof(p),tmp,"sample");join(outside,sizeof(outside),tmp,"save");
 plain(outside,"do not change");PlzAddonInfo *o=malloc(sizeof(*o));assert(o);
 char h1[65],h2[65],hc[65];PlzAddonState s;size_t n;char b[64];
 package(p,"demo","1.0","assets/hello.txt","one",NULL,NULL);
 assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);strcpy(h1,o->sha256);
 assert(plz_addon_install(root,p,h1,false)==PLZ_ADDON_CONFIRM_REQUIRED);
 assert(access(root,F_OK)!=0);
 assert(plz_addon_install(root,p,"0000000000000000000000000000000000000000000000000000000000000000",true)==PLZ_ADDON_CHANGED);
 assert(access(root,F_OK)!=0);
 assert(plz_addon_install(root,p,h1,true)==PLZ_ADDON_OK);expect_read(root,"demo","one");
 assert(plz_addon_state(root,"demo",&s)==PLZ_ADDON_OK&&!strcmp(s.current,h1)&&s.enabled&&!s.previous[0]);
 assert(plz_addon_read(root,"demo","assets/hello.txt",b,2,&n)==PLZ_ADDON_TOO_LARGE&&n==0);
 assert(plz_addon_read(root,"demo","../save",b,sizeof(b),&n)==PLZ_ADDON_INVALID);
 assert(plz_addon_set_enabled(root,"demo",false,false)==PLZ_ADDON_CONFIRM_REQUIRED);
 assert(plz_addon_set_enabled(root,"demo",false,true)==PLZ_ADDON_OK);
 assert(plz_addon_read(root,"demo","assets/hello.txt",b,sizeof(b),&n)==PLZ_ADDON_DISABLED);
 assert(plz_addon_set_enabled(root,"demo",true,true)==PLZ_ADDON_OK);expect_read(root,"demo","one");
 package(p,"demo","2.0","assets/hello.txt","two",NULL,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);strcpy(h2,o->sha256);
 assert(plz_addon_install(root,p,h2,true)==PLZ_ADDON_OK);expect_read(root,"demo","two");
 assert(plz_addon_state(root,"demo",&s)==PLZ_ADDON_OK&&!strcmp(s.previous,h1));
 assert(plz_addon_rollback(root,"demo",false)==PLZ_ADDON_CONFIRM_REQUIRED);
 assert(plz_addon_rollback(root,"demo",true)==PLZ_ADDON_OK);expect_read(root,"demo","one");
 assert(plz_addon_rollback(root,"demo",true)==PLZ_ADDON_OK);expect_read(root,"demo","two");
 assert(plz_addon_remove(root,"demo",true)==PLZ_ADDON_OK);
 assert(plz_addon_read(root,"demo","assets/hello.txt",b,sizeof(b),&n)==PLZ_ADDON_DISABLED);
 assert(plz_addon_rollback(root,"demo",true)==PLZ_ADDON_OK);expect_read(root,"demo","two");
 package(p,"child","1.0","assets/hello.txt","kid",NULL,"demo@1.0");
 assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);strcpy(hc,o->sha256);
 assert(plz_addon_install(root,p,hc,true)==PLZ_ADDON_DEPENDENCY);
 package(p,"child","1.0","assets/hello.txt","kid",NULL,"demo@2.0");
 assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);strcpy(hc,o->sha256);
 assert(plz_addon_install(root,p,hc,true)==PLZ_ADDON_OK);expect_read(root,"child","kid");
 assert(plz_addon_set_enabled(root,"demo",false,true)==PLZ_ADDON_OK);
 assert(plz_addon_read(root,"child","assets/hello.txt",b,sizeof(b),&n)==PLZ_ADDON_DEPENDENCY);
 assert(plz_addon_set_enabled(root,"demo",true,true)==PLZ_ADDON_OK);expect_read(root,"child","kid");
 PlzAddonListing list[8];assert(plz_addon_list(root,list,8,&n)==PLZ_ADDON_OK&&n==2);assert(plz_addon_list(root,list,1,&n)==PLZ_ADDON_TOO_LARGE&&n==1);
 assert(plz_addon_active_info(root,"child",o)==PLZ_ADDON_OK&&!strcmp(o->version,"1.0"));
 package(p,"demo","3.0","assets/hello.txt","cycle",NULL,"child@1.0");
 assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);assert(plz_addon_install(root,p,o->sha256,true)==PLZ_ADDON_DEPENDENCY);
 expect_read(root,"demo","two");
 const char *bad[]={"../save","/absolute","a/../../save","a\\escape","a//b","a/","a/.","a/..","a/UPPER","C:/root","a/space here","a/foo."};
 for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++){package(p,"bad","1.0",bad[i],"x",NULL,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);}
 char h[65],extra[256];digest("x",h);
 snprintf(extra,sizeof(extra),"file 1 %s a\n",h);
 package(p,"bad","1.0","a","x",extra,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);
 snprintf(extra,sizeof(extra),"file 1 %s a/b\n",h);
 package(p,"bad","1.0","a","x",extra,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);
 snprintf(extra,sizeof(extra),"file 67108865 %s b\n",h);
 package(p,"bad","1.0","a","x",extra,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);
 package(p,"bad","1.0","a","x",NULL,"bad@1.0");assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);
 package(p,"../bad","1.0","a","x",NULL,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);
 package(p,"bad","1.0","a","x",NULL,NULL);FILE*f=fopen(p,"ab");assert(f);fputc('!',f);fclose(f);assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);
 package(p,"bad","1.0","a","x",NULL,NULL);f=fopen(p,"r+b");assert(f);assert(!fseek(f,-1,SEEK_END));fputc('y',f);fclose(f);assert(plz_addon_inspect(p,o)==PLZ_ADDON_CHANGED);
 join(d,sizeof(d),tmp,"link");assert(!symlink(root,d));package(p,"demo","4.0","a","x",NULL,NULL);
 assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);assert(plz_addon_install(d,p,o->sha256,true)==PLZ_ADDON_INVALID);
 join(d,sizeof(d),root,"evil");assert(!symlink(tmp,d));package(p,"evil","1.0","a","x",NULL,NULL);
 assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);assert(plz_addon_install(root,p,o->sha256,true)==PLZ_ADDON_INVALID);
 assert(!unlink(p));assert(!symlink(outside,p));assert(plz_addon_inspect(p,o)==PLZ_ADDON_INVALID);assert(!unlink(p));
 join(d,sizeof(d),root,"demo");join(q,sizeof(q),d,"incoming.tmp");plain(q,"unknown staged bytes");
 package(p,"demo","4.0","assets/hello.txt","four",NULL,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);
 assert(plz_addon_install(root,p,o->sha256,true)==PLZ_ADDON_CONFLICT);expect_read(root,"demo","two");
 f=fopen(q,"rb");assert(f);assert(fgets(b,sizeof(b),f)&&!strcmp(b,"unknown staged bytes"));fclose(f);assert(!unlink(q));
 /* Verify corrupted live generation cannot be read; retained generation supports rollback. */
 snprintf(q,sizeof(q),"%s/%s.pkg",d,h2);f=fopen(q,"ab");assert(f);fputc('!',f);fclose(f);
 assert(plz_addon_read(root,"demo","assets/hello.txt",b,sizeof(b),&n)!=PLZ_ADDON_OK);
 /* Current predecessor may be empty after reversible remove, but old generation is still intact. */
 package(p,"demo","1.0","assets/hello.txt","one",NULL,NULL);assert(plz_addon_inspect(p,o)==PLZ_ADDON_OK);
 assert(plz_addon_install(root,p,h1,true)==PLZ_ADDON_OK);expect_read(root,"demo","one");
 f=fopen(outside,"rb");assert(f);assert(fgets(b,sizeof(b),f)&&!strcmp(b,"do not change"));fclose(f);
 free(o);printf("PASS addon package: install, update, rollback, remove, dependencies, limits, path checks, symlink rejection, corrupt archive, conflict, preservation (%s)\n",tmp);
 return 0;
}
