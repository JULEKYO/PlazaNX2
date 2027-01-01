#include "installed_titles.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint64_t ids[4];size_t n;unsigned requests;bool reject,fail;} Fixture;
static bool list(void*ctx,size_t offset,uint64_t*out,size_t cap,size_t*n){Fixture*f=ctx;if(f->fail)return false;*n=0;while(offset<f->n&&*n<cap)out[(*n)++]=f->ids[offset++];return true;}
static bool metadata(void*ctx,uint64_t id,PlzInstalledMetadata*m){(void)ctx;if(id==4)return false;strcpy(m->name,"Demo / Title");strcpy(m->publisher,"Publisher");strcpy(m->version,"1.2");m->platform=id==1?PLZ_PLATFORM_SWITCH1:PLZ_PLATFORM_SWITCH2;m->icon_available=true;m->play_age_known=id==1;m->play_age_minutes=42;return true;}
static bool launch(void*ctx,uint64_t id){Fixture*f=ctx;assert(id==1);f->requests++;return !f->reject;}
int main(void){
 Fixture f={{1,2,2,4},4,0,false,false};PlzInstalledProvider p={list,metadata,launch,&f};
 PlzLibrary*l=plz_library_new(8);assert(l);PlzInstalledCatalog c;plz_installed_init(&c,&p);
 assert(plz_entry_discover_installed(l,9,"Cached title",PLZ_PLATFORM_SWITCH2)==PLZ_OK);
 for(unsigned i=0;i<20&&c.state==PLZ_INSTALLED_ACTIVE;i++)plz_installed_tick(&c,l);
 assert(c.state==PLZ_INSTALLED_DONE&&c.count==3&&plz_entry_count(l)==4&&c.revision==3);
 const char*a="title:0000000000000001",*b="title:0000000000000002",*u="title:0000000000000004",*stale="title:0000000000000009";
 const PlzEntry*e=plz_entry_find(l,a);assert(e&&!strcmp(e->name,"Demo   Title")&&!strcmp(e->publisher,"Publisher")&&!strcmp(e->version,"1.2")&&e->platform==PLZ_PLATFORM_SWITCH1&&e->icon_available&&e->play_age_known&&e->play_age_minutes==42);
 assert(!plz_entry_find(l,b)->play_age_known&&plz_entry_find(l,b)->platform==PLZ_PLATFORM_SWITCH2&&plz_entry_find(l,u)->platform==PLZ_PLATFORM_UNKNOWN);
 assert(!plz_installed_fresh(&c,stale)&&plz_installed_launch(&c,l,stale)==PLZ_SYSTEM_LAUNCH_NOT_FRESH&&f.requests==0);
 assert(plz_installed_launch(&c,l,a)==PLZ_SYSTEM_LAUNCH_REQUESTED&&f.requests==1);
 f.reject=true;assert(plz_installed_launch(&c,l,a)==PLZ_SYSTEM_LAUNCH_REJECTED&&f.requests==2);
 f.ids[0]=8;assert(plz_installed_launch(&c,l,a)==PLZ_SYSTEM_LAUNCH_NOT_FRESH&&f.requests==2);
 f.fail=true;assert(plz_installed_launch(&c,l,b)==PLZ_SYSTEM_LAUNCH_UNAVAILABLE);
 char out[5];plz_installed_display_text(out,sizeof out,"A\xe2\x82\xacX",5);assert(!strcmp(out,"A\xe2\x82\xac"));
 plz_installed_display_text(out,sizeof out,"\xf0\x80\x80\x80",4);assert(!strcmp(out,"????"));
 plz_library_free(l);puts("PASS bounded system title enumeration, metadata fallbacks and UTF-8 bounds, deduplication, stale rejection and rechecked ordinary system launch");
}
