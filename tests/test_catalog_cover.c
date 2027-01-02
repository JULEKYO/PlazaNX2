/* SPDX-License-Identifier: ISC
 * Synthetic local cover fixtures only; no publisher artwork. */
#define _POSIX_C_SOURCE 200809L
#include "icon_override.h"
#include "icon_cache.h"
#include "icon_fixtures.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void write_file(const char*p,const void*b,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(b,1,n,f)==n&&!fclose(f));}
int main(void){
 char root[]="/tmp/plz-catalog-cover-XXXXXX";assert(mkdtemp(root));char icons[512],catalog[512],override[512];snprintf(icons,sizeof icons,"%s/icons",root);assert(!mkdir(icons,0700));
 snprintf(catalog,sizeof catalog,"%s/icons/catalog-ocarina-of-time-switch2.jpg",root);write_file(catalog,jpeg,sizeof jpeg);
 PlzLibrary*l=plz_library_new(12);assert(l);const char*first="sdmc:/roms/Ocarina of Time.nup",*split="sdmc:/roms/Zelda Ocarina of Time Remake/001",*unknown="sdmc:/roms/unknown.nup";
 assert(plz_nup_candidate_path(split)&&plz_nup_candidate_path("sdmc:/ROMS/Zelda/001"));
 assert(plz_entry_discover(l,first,"Ocarina of Time",PLZ_NUP_INVENTORY)==PLZ_OK);
 assert(plz_entry_discover(l,split,"001",PLZ_NUP_INVENTORY)==PLZ_OK);
 assert(plz_entry_discover(l,unknown,"Unrelated game",PLZ_NUP_INVENTORY)==PLZ_OK);
 const PlzEntry*e=plz_entry_find(l,first),*f=plz_entry_find(l,split),*u=plz_entry_find(l,unknown);
 assert(!strcmp(plz_entry_catalog_icon_key(e),"catalog-ocarina-of-time-switch2")&&!strcmp(plz_entry_catalog_icon_key(f),plz_entry_catalog_icon_key(e))&&!plz_entry_catalog_icon_key(u));
 unsigned char bytes[4096];size_t n=0;PlzArtworkReport report={0};assert(plz_icon_override_read_report(root,e,bytes,sizeof bytes,&n,&report)&&report.state==PLZ_ARTWORK_BYTES&&report.catalog&&!strcmp(report.filename,"catalog-ocarina-of-time-switch2.jpg")&&report.bytes==sizeof jpeg);assert(plz_icon_override_read(root,e,bytes,sizeof bytes,&n)&&n==sizeof jpeg&&!memcmp(bytes,jpeg,n));assert(plz_icon_override_read(root,f,bytes,sizeof bytes,&n)&&!memcmp(bytes,jpeg,n));
 char key[65];assert(plz_icon_key(first,key));snprintf(override,sizeof override,"%s/icons/%s.png",root,key);write_file(override,png,sizeof png);assert(plz_icon_override_read(root,e,bytes,sizeof bytes,&n)&&n==sizeof png&&!memcmp(bytes,png,n));assert(plz_icon_override_read_report(root,e,bytes,sizeof bytes,&n,&report)&&!report.catalog&&report.state==PLZ_ARTWORK_BYTES&&plz_icon_encoded_valid(bytes,n,true));char leaf[80];snprintf(leaf,sizeof leaf,"%s.png",key);assert(!strcmp(report.filename,leaf));write_file(override,"not image",9);assert(plz_icon_override_read_report(root,e,bytes,sizeof bytes,&n,&report)&&!report.catalog&&!plz_icon_encoded_valid(bytes,n,true)&&!strcmp(report.filename,leaf));assert(!unlink(override));assert(plz_icon_override_read(root,e,bytes,sizeof bytes,&n)&&n==sizeof jpeg);
 assert(plz_entry_alias(l,unknown,"Ocarina of Time")==PLZ_OK&&!plz_icon_override_read(root,u,bytes,sizeof bytes,&n));
 assert(plz_entry_game_platform(l,first,PLZ_PLATFORM_SWITCH1)==PLZ_OK&&!plz_icon_override_read(root,e,bytes,sizeof bytes,&n));
 assert(plz_entry_game_platform(l,first,PLZ_PLATFORM_SWITCH2)==PLZ_OK&&plz_icon_override_read(root,e,bytes,sizeof bytes,&n));
 assert(plz_entry_content_only(l,first,true)==PLZ_OK&&!plz_icon_override_read(root,e,bytes,sizeof bytes,&n));assert(plz_entry_content_only(l,first,false)==PLZ_OK);
 assert(plz_entry_discover_installed(l,123,"The Legend of Zelda: Ocarina of Time",PLZ_PLATFORM_SWITCH2)==PLZ_OK&&plz_icon_override_read(root,plz_entry_find(l,"title:000000000000007b"),bytes,sizeof bytes,&n));
 assert(plz_entry_discover_installed(l,124,"The Legend of Zelda: Ocarina of Time",PLZ_PLATFORM_UNKNOWN)==PLZ_OK&&!plz_icon_override_read(root,plz_entry_find(l,"title:000000000000007c"),bytes,sizeof bytes,&n));
 /* A prior missing-icon failure must be invalidated once fresh name evidence arrives. */
 PlzIconCache*c=plz_icon_cache_new();assert(c);PlzIconJob job;assert(plz_icon_cache_request_entry(c,u,true,&job));plz_icon_cache_publish(c,&job,NULL);assert(plz_icon_cache_state(c,u)==PLZ_ICON_FAILED);
 assert(plz_entry_discover(l,unknown,"Ocarina of Time",PLZ_NUP_INVENTORY)==PLZ_OK);u=plz_entry_find(l,unknown);assert(plz_icon_cache_state(c,u)==PLZ_ICON_NOT_REQUESTED&&plz_icon_cache_request_entry(c,u,true,&job));PlzIcon*image=malloc(sizeof*image);assert(image&&plz_icon_override_read(root,&job.entry,bytes,sizeof bytes,&n)&&plz_icon_decode(bytes,n,image));plz_icon_cache_publish(c,&job,image);assert(plz_icon_cache_state(c,u)==PLZ_ICON_READY);
 assert(plz_entry_game_platform(l,unknown,PLZ_PLATFORM_SWITCH1)==PLZ_OK&&plz_icon_cache_state(c,u)==PLZ_ICON_NOT_REQUESTED);
 free(image);plz_icon_cache_free(c);plz_library_free(l);
 assert(!unlink(catalog)&&!symlink("/dev/zero",catalog));l=plz_library_new(2);assert(l&&plz_entry_discover(l,first,"Ocarina of Time",PLZ_NUP_INVENTORY)==PLZ_OK&&!plz_icon_override_read(root,plz_entry_find(l,first),bytes,sizeof bytes,&n));plz_library_free(l);
 assert(!unlink(catalog));l=plz_library_new(2);assert(l&&plz_entry_discover(l,first,"Ocarina of Time",PLZ_NUP_INVENTORY)==PLZ_OK);e=plz_entry_find(l,first);assert(!plz_icon_override_read_report(root,e,bytes,sizeof bytes,&n,&report)&&report.state==PLZ_ARTWORK_MISSING);assert(!symlink("/dev/zero",override));assert(!plz_icon_override_read_report(root,e,bytes,sizeof bytes,&n,&report)&&report.state==PLZ_ARTWORK_REJECTED&&!strcmp(report.rejected,leaf));assert(!unlink(override));plz_library_free(l);
 assert(!rmdir(icons)&&!rmdir(root));puts("PASS stable offline catalog cover, /roms split identity, exact eligibility, per-path priority, symlink rejection and stale icon failure/ready invalidation");
}
