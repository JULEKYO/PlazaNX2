/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "artwork_cache.h"
#include "icon_cache.h"
#include "icon_override.h"
#include "icon_fixtures.h"
#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>
#include <unistd.h>
static void path(char*out,const char*a,const char*b){assert(snprintf(out,2048,"%s/%s",a,b)>0);}
static void put(const char*p,const void*d,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(d,1,n,f)==n&&!fclose(f));}
static void cache_name(char*out,const char*dir,const PlzEntry*e){char key[65],name[80];assert(plz_icon_key(e->path,key));snprintf(name,sizeof name,"icon-%s.bin",key);path(out,dir,name);}
static size_t files(const char*dir){DIR*d=opendir(dir);assert(d);size_t n=0;struct dirent*e;while((e=readdir(d)))if(!strncmp(e->d_name,"icon-",5))n++;closedir(d);return n;}
static void copy(const char*a,const char*b){FILE*f=fopen(a,"rb"),*g=fopen(b,"wb");assert(f&&g);unsigned char block[4096];size_t n;while((n=fread(block,1,sizeof block,f)))assert(fwrite(block,1,n,g)==n);assert(!ferror(f)&&!fclose(f)&&!fclose(g));}
static void entry(PlzEntry*e,const char*path,const char*name){memset(e,0,sizeof*e);strcpy(e->path,path);strcpy(e->name,name);strcpy(e->publisher,"Verified publisher");strcpy(e->version,"1.0");e->kind=PLZ_HOME_BREW;e->icon_available=true;}
static void preloads(void){
 PlzIconCache*c=plz_icon_cache_new();PlzIcon*ico=malloc(sizeof*ico);PlzEntry*e=calloc(70,sizeof*e);const PlzEntry**p=calloc(70,sizeof*p);PlzVisualEntry*v=calloc(70,sizeof*v);assert(c&&ico&&e&&p&&v&&plz_icon_decode(png,sizeof png,ico));
 for(size_t i=0;i<70;i++){snprintf(e[i].path,sizeof e[i].path,"sdmc:/switch/app%zu.nro",i);e[i].icon_available=true;p[i]=&e[i];}
 PlzMenuLayout l={.start=20,.selected=23,.visible=8,.capacity=8};PlzIconJob job;
 assert(plz_icon_cache_request_preload(c,&l,p,v,70,true,&job)&&!job.preload&&!strcmp(job.entry.path,e[23].path));plz_icon_cache_publish(c,&job,ico);
 for(size_t i=1;i<8;i++){assert(plz_icon_cache_request_preload(c,&l,p,v,70,true,&job)&&!job.preload);plz_icon_cache_publish(c,&job,ico);}
 assert(plz_icon_cache_request_preload(c,&l,p,v,70,true,&job)&&job.preload&&!strcmp(job.entry.path,e[28].path));plz_icon_cache_publish(c,&job,ico);
 assert(plz_icon_cache_request_preload(c,&l,p,v,70,true,&job)&&job.preload&&!strcmp(job.entry.path,e[19].path));plz_icon_cache_publish(c,&job,ico);
 for(size_t i=2;i<16;i++){assert(plz_icon_cache_request_preload(c,&l,p,v,70,true,&job)&&job.preload);plz_icon_cache_publish(c,&job,ico);}
 assert(!plz_icon_cache_request_preload(c,&l,p,v,70,true,&job));for(size_t i=20;i<28;i++)assert(v[i].icon_w==7);
 l.start=28;l.selected=31;assert(plz_icon_cache_request_preload(c,&l,p,v,70,true,&job)&&job.preload);for(size_t i=28;i<36;i++)assert(v[i].icon_w==7);
 plz_icon_cache_clear(c);plz_icon_cache_publish(c,&job,ico);assert(plz_icon_cache_request_preload(c,&l,p,v,70,true,&job)&&!job.preload&&!strcmp(job.entry.path,e[31].path));
 plz_icon_cache_free(c);free(ico);free(e);free(p);free(v);
}
static void folder_previews(void){
 PlzIconCache*c=plz_icon_cache_new();PlzIcon*ico=malloc(sizeof*ico);assert(c&&ico&&plz_icon_decode(png,sizeof png,ico));
 PlzEntry a,b;entry(&a,"sdmc:/switch/a.nro","Preview A");entry(&b,"sdmc:/switch/b.nro","Preview B");PlzIconJob job,other;
 assert(!plz_icon_cache_lookup(c,&a)&&plz_icon_cache_request_entry(c,&a,true,&job)&&job.preload);
 assert(!plz_icon_cache_request_entry(c,&a,true,&other)&&!plz_icon_cache_request_entry(c,&b,true,&other));
 plz_icon_cache_publish(c,&job,ico);const PlzIcon*cached=plz_icon_cache_lookup(c,&a);assert(cached&&cached->w==ico->w&&cached->h==ico->h&&!memcmp(cached->rgba,ico->rgba,ico->w*ico->h*4u));
 assert(!plz_icon_cache_request_entry(c,&a,true,&other)&&plz_icon_cache_request_entry(c,&b,true,&other));
 assert(plz_icon_cache_lookup(c,&a)==cached);plz_icon_cache_publish(c,&other,NULL);assert(!plz_icon_cache_request_entry(c,&b,true,&job));
 b.icon_available=false;assert(!plz_icon_cache_request_entry(c,&b,false,&job)&&plz_icon_cache_request_entry(c,&b,true,&job));
 plz_icon_cache_clear(c);plz_icon_cache_publish(c,&job,ico);assert(!plz_icon_cache_lookup(c,&b)&&plz_icon_cache_request_entry(c,&b,true,&job));
 plz_icon_cache_publish(c,&job,ico);assert(plz_icon_cache_lookup(c,&b));plz_icon_cache_free(c);free(ico);
}
int main(void){
 preloads();folder_previews();char tmp[]="/tmp/plz-art-cache-XXXXXX";assert(mkdtemp(tmp));char sd[2048],root[2048],sw[2048],cache[2048],dir[2048],icons[2048],outside[2048],a[2048],b[2048],d[2048],f[2048],af[2048],bf[2048],df[2048],user[2048];
 path(sd,tmp,"sd");path(root,tmp,"Plaza-NX2");assert(!mkdir(sd,0700)&&!mkdir(root,0700));path(sw,sd,"switch");assert(!mkdir(sw,0700));path(icons,root,"icons");assert(!mkdir(icons,0700));path(user,icons,"user.png");put(user,"USER",4);
 path(a,sw,"a.nro");path(b,sw,"b.nro");path(d,sw,"c.nro");put(a,"A",1);put(b,"B",1);put(d,"C",1);
 PlzEntry ea,eb,ed;entry(&ea,"sdmc:/switch/a.nro","Real A");entry(&eb,"sdmc:/switch/b.nro","Real B");entry(&ed,"sdmc:/switch/c.nro","Real C");
 PlzIcon*icon=malloc(sizeof*icon),*out=malloc(sizeof*out);assert(icon&&out&&plz_icon_decode(png,sizeof png,icon));
 PlzArtworkCache*c=plz_artwork_cache_open(root,sd,2);assert(c);path(cache,root,"cache");path(dir,cache,"artwork-v2");cache_name(af,dir,&ea);cache_name(bf,dir,&eb);cache_name(df,dir,&ed);
 PlzArtworkToken ta,tb,td;PlzCachedMetadata m;assert(plz_artwork_cache_source(c,&ea,&ta)&&plz_artwork_cache_store(c,&ea,&ta,icon));
 struct stat measured;assert(!stat(af,&measured));PlzArtworkCacheStats stats=plz_artwork_cache_stats(c);assert(stats.known&&stats.complete&&stats.records==1&&stats.bytes==(uint64_t)measured.st_size);
 PlzArtworkCache*reader=plz_artwork_cache_open_readonly(root,sd);assert(reader&&plz_artwork_cache_read_metadata(reader,&ea,&m)&&m.icon_available&&!m.content_only&&!plz_artwork_cache_store(reader,&ea,&ta,icon)&&!plz_artwork_cache_clear(reader));plz_artwork_cache_close(reader);
 plz_artwork_cache_close(c);c=plz_artwork_cache_open(root,sd,2);assert(c&&plz_artwork_cache_read(c,&ea,out,&m)&&out->w==icon->w&&out->h==icon->h&&!memcmp(icon->rgba,out->rgba,icon->w*icon->h*4u)&&m.source_metadata_known&&!strcmp(m.name,"Real A"));
 struct utimbuf missing_time={0,0};assert(!utime(a,&missing_time)&&!plz_artwork_cache_source(c,&ea,&tb));
 put(a,"changed size",12);assert(!plz_artwork_cache_read(c,&ea,out,&m)&&!out->w&&!m.source_metadata_known);assert(!plz_artwork_cache_store(c,&ea,&ta,icon));assert(plz_artwork_cache_source(c,&ea,&ta)&&plz_artwork_cache_store(c,&ea,&ta,icon));
 FILE*fp=fopen(af,"r+b");assert(fp&&!fseek(fp,-1,SEEK_END));int x=fgetc(fp);assert(x!=EOF&&!fseek(fp,-1,SEEK_END)&&fputc(x^1,fp)!=EOF&&!fclose(fp));assert(!plz_artwork_cache_read(c,&ea,out,&m)&&!out->w);assert(plz_artwork_cache_read_metadata(c,&ea,&m)&&!strcmp(m.name,"Real A"));assert(plz_artwork_cache_store(c,&ea,&ta,icon));
 assert(!truncate(af,40)&&!plz_artwork_cache_read(c,&ea,out,&m)&&plz_artwork_cache_store(c,&ea,&ta,icon));
 assert(snprintf(f,sizeof f,"%s.tmp",af)>0);copy(af,f);assert(plz_artwork_cache_store(c,&ea,&ta,icon)&&access(f,F_OK)!=0);
 put(f,"user unknown",12);assert(!plz_artwork_cache_store(c,&ea,&ta,icon)&&!unlink(f));
 assert(plz_artwork_cache_read_metadata(c,&ea,&m)&&m.source_metadata_known&&!strcmp(m.publisher,"Verified publisher"));
 assert(plz_artwork_cache_store_metadata(c,&ea,&ta)&&plz_artwork_cache_read(c,&ea,out,NULL));
 /* Wrong identity in another file name is not accepted or overwritten. */
 copy(af,bf);assert(!plz_artwork_cache_read(c,&eb,out,&m));assert(plz_artwork_cache_source(c,&eb,&tb)&&!plz_artwork_cache_store(c,&eb,&tb,icon));assert(!unlink(bf));
 assert(plz_artwork_cache_store(c,&eb,&tb,icon)&&files(dir)==2);assert(plz_artwork_cache_source(c,&ed,&td)&&plz_artwork_cache_store(c,&ed,&td,icon)&&files(dir)==2&&plz_artwork_cache_read(c,&ed,out,&m));
 assert(plz_artwork_cache_clear(c)&&files(dir)==0);stats=plz_artwork_cache_stats(c);assert(stats.known&&stats.complete&&!stats.records&&!stats.bytes);put(af,"unknown short",13);stats=plz_artwork_cache_stats(c);assert(stats.known&&!stats.complete&&!stats.records&&!stats.bytes&&!unlink(af));
 eb.icon_available=false;assert(plz_artwork_cache_source(c,&eb,&tb)&&plz_artwork_cache_store_metadata(c,&eb,&tb)&&plz_artwork_cache_read_metadata(c,&eb,&m)&&!strcmp(m.name,"Real B"));
 assert(!plz_artwork_cache_read(c,&eb,out,NULL)&&!out->w);
 eb.publisher[0]=eb.version[0]=0;assert(!plz_artwork_cache_store_metadata(c,&eb,&tb));assert(plz_artwork_cache_clear(c));
 /* Shared NRO path policy now admits nonstandard nested/Unicode paths for
    persistent artwork while protecting save/system paths before any read. */
 char custom[2048],nested[2048],safe[2048],save[2048],secret[2048];path(custom,sd,"Homebrew Ω");path(nested,custom,"bin");path(safe,nested,"Tool 日本.nro");path(save,custom,"saves");path(secret,save,"Private.nro");assert(!mkdir(custom,0700)&&!mkdir(nested,0700)&&!mkdir(save,0700));put(safe,"real",4);put(secret,"PRIVATE",7);PlzEntry external,private;entry(&external,"sdmc:/Homebrew Ω/bin/Tool 日本.nro","Real external");entry(&private,"sdmc:/Homebrew Ω/saves/Private.nro","Private");assert(plz_artwork_cache_source(c,&external,&td)&&plz_artwork_cache_store(c,&external,&td,icon)&&plz_artwork_cache_read(c,&external,out,&m)&&!strcmp(m.name,"Real external"));assert(!plz_artwork_cache_source(c,&private,&td));assert(plz_artwork_cache_clear(c));assert(!unlink(safe)&&!unlink(secret)&&!rmdir(nested)&&!rmdir(save)&&!rmdir(custom));
 /* Source must still exist and cannot be a symbolic link. */
 assert(!unlink(d)&&!symlink(a,d));assert(!plz_artwork_cache_source(c,&ed,&td));assert(!unlink(d));
 path(outside,tmp,"outside");put(outside,"KEEP",4);assert(!symlink(outside,af));assert(!plz_artwork_cache_read(c,&ea,out,&m)&&!plz_artwork_cache_store(c,&ea,&ta,icon));assert(plz_artwork_cache_clear(c)&&!unlink(af));
 PlzEntry installed={0};strcpy(installed.path,"title:0000000000001111");strcpy(installed.name,"Real game");installed.kind=PLZ_INSTALLED_TITLE;installed.platform=PLZ_PLATFORM_SWITCH2;installed.icon_available=true;
 assert(!plz_artwork_cache_source(c,&installed,&td));strcpy(installed.version,"2.0");assert(plz_artwork_cache_source(c,&installed,&td)&&plz_artwork_cache_store(c,&installed,&td,icon)&&plz_artwork_cache_read(c,&installed,out,&m));strcpy(installed.version,"2.1");assert(!plz_artwork_cache_read(c,&installed,out,&m)&&!plz_artwork_cache_store(c,&installed,&td,icon));
 assert(plz_artwork_cache_clear(c));plz_artwork_cache_close(c);
 /* A symlinked cache root must never redirect into the user's icon folder. */
 assert(!rmdir(dir)&&!rmdir(cache)&&!symlink(icons,cache));assert(!plz_artwork_cache_open(root,sd,2));assert(!unlink(cache));
 fp=fopen(user,"rb");char text[5]={0};assert(fp&&fread(text,1,4,fp)==4&&!strcmp(text,"USER")&&!fclose(fp));fp=fopen(outside,"rb");assert(fp&&fread(text,1,4,fp)==4&&!strcmp(text,"KEEP")&&!fclose(fp));
 path(f,tmp,"unused");(void)f;free(icon);free(out);assert(!unlink(a)&&!unlink(b)&&!unlink(user)&&!unlink(outside)&&!rmdir(sw)&&!rmdir(sd)&&!rmdir(icons)&&!rmdir(root)&&!rmdir(tmp));
 puts("PASS persistent artwork pixels/metadata, source freshness, corrupt/wrong identity, bounded eviction, symlink safety, visible first and neighbor preloads");
}
