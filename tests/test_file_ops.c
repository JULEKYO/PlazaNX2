/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "file_ops.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#ifdef PLZ_TEST_FAT
static unsigned move_count,overwrites;
int __real_rename(const char*,const char*);
int __wrap_rename(const char*a,const char*b){struct stat st;move_count++;if(!lstat(b,&st)){overwrites++;errno=EEXIST;return -1;}return __real_rename(a,b);}
#endif
static void path(char*out,size_t cap,const char*root,const char*rel){assert(snprintf(out,cap,"%s/%s",root,rel)>0);}
static void folder(const char*root,const char*rel){char p[512];path(p,sizeof p,root,rel);assert(mkdir(p,0700)==0);}
static bool exists(const char*root,const char*rel){char p[512];struct stat st;path(p,sizeof p,root,rel);return lstat(p,&st)==0;}
static void touch(const char*root,const char*rel,unsigned char seed,size_t n){char p[512];path(p,sizeof p,root,rel);FILE*f=fopen(p,"wb");assert(f);for(size_t i=0;i<n;i++)assert(fputc((unsigned char)(seed+i*17+i/13),f)!=EOF);assert(!fclose(f));}
static void verify(const char*root,const char*rel,unsigned char seed,size_t n){char p[512];path(p,sizeof p,root,rel);FILE*f=fopen(p,"rb");assert(f);for(size_t i=0;i<n;i++)assert(fgetc(f)==(unsigned char)(seed+i*17+i/13));assert(fgetc(f)==EOF&&!fclose(f));}
static PlzFileOpProgress finish(PlzFileOps*m){PlzFileOpProgress x;for(unsigned i=0;i<10000;i++){x=plz_fileops_step(m);if(x.stage==PLZ_FILE_FINISHED||x.stage==PLZ_FILE_FAILED||x.stage==PLZ_FILE_CANCELED)return x;}assert(0);return x;}
static unsigned stages(const char*root,const char*rel){char p[512];path(p,sizeof p,root,rel);DIR*d=opendir(p);assert(d);unsigned n=0;struct dirent*e;while((e=readdir(d)))if(!strncmp(e->d_name,".plaza-copy-",12))n++;assert(!closedir(d));return n;}
static void remove_file(const char*root,const char*rel){char p[512];path(p,sizeof p,root,rel);assert(!unlink(p));}
static void remove_dir(const char*root,const char*rel){char p[512];path(p,sizeof p,root,rel);assert(!rmdir(p));}
int main(void){
 char tmp[]="/tmp/plz-fileops-XXXXXX";assert(mkdtemp(tmp));
#ifdef PLZ_TEST_FAT
 assert(chdir(tmp)==0&&mkdir("sdmc:",0700)==0);const char*root="sdmc:/";
#else
 const char*root=tmp;
#endif
 folder(root,"Documents");folder(root,"Downloads");folder(root,"Music");folder(root,"switch");folder(root,"switch/Plaza-NX2");folder(root,"Documents/saves");
 touch(root,"Documents/a.txt",23,150001);touch(root,"Documents/saves/private.txt",91,12);
 const char*a="sdmc:/Documents/a.txt",*b="sdmc:/Downloads/b.txt",*c="sdmc:/Downloads/c.txt";
 PlzFileOps*m=plz_fileops_new(root);assert(m);PlzFilePlan p;
 assert(!plz_fileops_user_path("sdmc:/Nintendo/foo.txt")&&!plz_fileops_user_path("sdmc:/Documents/saves/private.txt")&&!plz_fileops_user_path("sdmc:/Documents/../Music/song.wav")&&!plz_fileops_user_path("sdmc:/Documents/.hidden.txt")&&!plz_fileops_user_path("sdmc:/Downloads/game.nup")&&!plz_fileops_user_path("sdmc:/Documents/test.txt."));
 assert(plz_fileops_plan(m,PLZ_FILE_COPY,a,b,&p)==PLZ_FILE_OK&&p.bytes==150001);
 assert(plz_fileops_confirm(m,p.token,false)==PLZ_FILE_CANCELLED&&!exists(root,"Downloads/b.txt")&&!stages(root,"Downloads"));
 assert(plz_fileops_confirm(m,p.token,true)==PLZ_FILE_INVALID);
 assert(plz_fileops_plan(m,PLZ_FILE_COPY,a,b,&p)==PLZ_FILE_OK);
 assert(plz_fileops_confirm(m,p.token+1,true)==PLZ_FILE_INVALID);
 assert(plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 PlzFileOpProgress s=plz_fileops_step(m);assert(s.stage==PLZ_FILE_COPYING&&s.processed==65536&&!exists(root,"Downloads/b.txt")&&stages(root,"Downloads")==1);
 plz_fileops_cancel(m);s=plz_fileops_progress(m);assert(s.stage==PLZ_FILE_CANCELED&&!exists(root,"Downloads/b.txt")&&!stages(root,"Downloads"));
 verify(root,"Documents/a.txt",23,150001);
 assert(plz_fileops_plan(m,PLZ_FILE_COPY,a,b,&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 s=finish(m);assert(s.result==PLZ_FILE_OK&&!stages(root,"Downloads"));verify(root,"Downloads/b.txt",23,150001);
 assert(plz_fileops_plan(m,PLZ_FILE_COPY,a,b,&p)==PLZ_FILE_EXISTS);
 assert(plz_fileops_plan(m,PLZ_FILE_COPY,a,c,&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 touch(root,"Downloads/c.txt",99,4);s=finish(m);assert(s.result==PLZ_FILE_EXISTS&&!stages(root,"Downloads"));verify(root,"Downloads/c.txt",99,4);
 assert(plz_fileops_plan(m,PLZ_FILE_RENAME,b,"sdmc:/Music/b.txt",&p)==PLZ_FILE_INVALID);
 assert(plz_fileops_plan(m,PLZ_FILE_RENAME,b,"sdmc:/Downloads/renamed.txt",&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 s=finish(m);assert(s.result==PLZ_FILE_OK&&!exists(root,"Downloads/b.txt"));verify(root,"Downloads/renamed.txt",23,150001);
 assert(plz_fileops_plan(m,PLZ_FILE_MOVE,"sdmc:/Downloads/renamed.txt","sdmc:/Music/moved.txt",&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 s=finish(m);assert(s.result==PLZ_FILE_OK&&!exists(root,"Downloads/renamed.txt"));verify(root,"Music/moved.txt",23,150001);
 assert(plz_fileops_plan(m,PLZ_FILE_TRASH,"sdmc:/Music/moved.txt",NULL,&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 s=finish(m);assert(s.result==PLZ_FILE_OK&&s.trash_id==1&&!exists(root,"Music/moved.txt"));verify(root,"switch/Plaza-NX2/trash/item-0001/payload",23,150001);
 plz_fileops_free(m);m=plz_fileops_new(root);assert(m&&plz_fileops_trash_info(m,1,&p)&&!strcmp(p.destination,"sdmc:/Music/moved.txt"));
 touch(root,"Music/moved.txt",87,8);assert(plz_fileops_plan_restore(m,1,&p)==PLZ_FILE_EXISTS);remove_file(root,"Music/moved.txt");
 assert(plz_fileops_plan_restore(m,1,&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 s=finish(m);assert(s.result==PLZ_FILE_OK&&!exists(root,"switch/Plaza-NX2/trash/item-0001/payload"));verify(root,"Music/moved.txt",23,150001);
 assert(!plz_fileops_trash_info(m,1,&p));
 assert(plz_fileops_plan(m,PLZ_FILE_TRASH,"sdmc:/Music/moved.txt",NULL,&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);s=finish(m);assert(s.result==PLZ_FILE_OK&&s.trash_id==2);
 touch(root,"switch/Plaza-NX2/trash/item-0002/payload",0,150001);
 assert(plz_fileops_plan_restore(m,2,&p)==PLZ_FILE_OK&&plz_fileops_confirm(m,p.token,true)==PLZ_FILE_OK);
 s=finish(m);assert(s.result==PLZ_FILE_CHANGED&&!exists(root,"Music/moved.txt")&&exists(root,"switch/Plaza-NX2/trash/item-0002/payload"));
 assert(plz_fileops_plan(m,PLZ_FILE_MOVE,a,b,&p)==PLZ_FILE_OK);touch(root,"Documents/a.txt",19,150000);
 assert(plz_fileops_confirm(m,p.token,true)==PLZ_FILE_CHANGED&&exists(root,"Documents/a.txt")&&!exists(root,"Downloads/b.txt"));
  #ifndef PLZ_TEST_FAT
 char aa[512],linkp[512];path(aa,sizeof aa,root,"Documents/a.txt");path(linkp,sizeof linkp,root,"Documents/link.txt");assert(!symlink(aa,linkp));
 assert(plz_fileops_plan(m,PLZ_FILE_COPY,"sdmc:/Documents/link.txt",b,&p)!=PLZ_FILE_OK);assert(!unlink(linkp));
 assert(!link(aa,linkp));assert(plz_fileops_plan(m,PLZ_FILE_TRASH,a,NULL,&p)!=PLZ_FILE_OK);assert(!unlink(linkp));
 char sub[512],target[512];path(sub,sizeof sub,root,"Documents/alias");path(target,sizeof target,root,"Documents/saves");assert(!symlink(target,sub));
 assert(plz_fileops_plan(m,PLZ_FILE_COPY,"sdmc:/Documents/alias/private.txt",b,&p)!=PLZ_FILE_OK);assert(!unlink(sub));
  #endif
 verify(root,"Documents/saves/private.txt",91,12);
 plz_fileops_free(m);
 /* Delete only synthetic fixture files created by this test. */
 remove_file(root,"Documents/a.txt");remove_file(root,"Documents/saves/private.txt");remove_dir(root,"Documents/saves");remove_dir(root,"Documents");remove_file(root,"Downloads/c.txt");remove_dir(root,"Downloads");remove_dir(root,"Music");
 remove_file(root,"switch/Plaza-NX2/trash/item-0001/manifest");remove_dir(root,"switch/Plaza-NX2/trash/item-0001");
 remove_file(root,"switch/Plaza-NX2/trash/item-0002/manifest");remove_file(root,"switch/Plaza-NX2/trash/item-0002/payload");remove_dir(root,"switch/Plaza-NX2/trash/item-0002");
 remove_dir(root,"switch/Plaza-NX2/trash");remove_dir(root,"switch/Plaza-NX2");remove_dir(root,"switch");assert(!rmdir(root));
#ifdef PLZ_TEST_FAT
 assert(move_count>=5&&overwrites==0);assert(chdir("/tmp")==0&&!rmdir(tmp));
#endif
 #ifdef PLZ_TEST_FAT
 puts("PASS simulated FAT explicit confirmation, cancel rollback, SHA copy, zero overwrite renames, reversible trash/restore, collision and protected paths");
#else
 puts("PASS explicit confirmation, cancel rollback, SHA copy, collision no overwrite, rename/move, reversible trash restart, restore corruption refusal, stale source, protected/symlink/hardlink refusal");
#endif
}
