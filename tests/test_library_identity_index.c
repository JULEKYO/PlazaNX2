/* SPDX-License-Identifier: ISC — in-memory identity index collision/low-memory proof. */
#define _POSIX_C_SOURCE 200809L
#include "library.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static unsigned allocation_count,fail_on;
void*__real_calloc(size_t,size_t);
void*__wrap_calloc(size_t n,size_t size){allocation_count++;if(fail_on&&allocation_count==fail_on)return NULL;return __real_calloc(n,size);}
static unsigned slot(const char*s,unsigned mask){uint64_t h=UINT64_C(14695981039346656037);for(;*s;s++){unsigned char c=(unsigned char)*s;if(c>='A'&&c<='Z')c+='a'-'A';h=(h^c)*UINT64_C(1099511628211);}return (unsigned)h&mask;}
static void collision(char a[96],char b[96]){
 unsigned bucket[64]={0};for(unsigned i=1;i<200;i++){char p[96];snprintf(p,sizeof p,"sdmc:/switch/Collision%u.nro",i);unsigned h=slot(p,63);if(bucket[h]){snprintf(a,96,"sdmc:/switch/Collision%u.nro",bucket[h]);strcpy(b,p);return;}bucket[h]=i;}assert(!"no collision");
}
int main(void){
 char a[96],b[96];collision(a,b);assert(slot(a,63)==slot(b,63)&&strcmp(a,b));
 PlzLibrary*l=plz_library_new(32);assert(l&&plz_entry_index(l,a)==SIZE_MAX);
 assert(plz_entry_discover(l,a,"One",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_discover(l,b,"Two",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_index(l,a)==0&&plz_entry_index(l,b)==1);
 char upper[96];strcpy(upper,a);for(char*p=upper+6;*p;p++)if(*p>='a'&&*p<='z')*p-='a'-'A';
 assert(plz_entry_discover(l,upper,"One updated",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_count(l)==2&&plz_entry_index(l,upper)==0&&!strcmp(plz_entry_find(l,a)->path,a));
 assert(plz_entry_favourite(l,upper,true)==PLZ_OK&&plz_entry_alias(l,a,"User alias")==PLZ_OK);
 char path[2048],dir[]="/tmp/plz-identity-index-XXXXXX";assert(mkdtemp(dir));assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);
 PlzLibrary*next=plz_library_new(32);assert(next&&plz_entry_discover(next,"sdmc:/switch/Obsolete.nro","Obsolete",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_library_load(next,dir)==PLZ_CONFIG_OK&&plz_entry_index(next,a)==0&&plz_entry_index(next,b)==1&&plz_entry_index(next,"sdmc:/switch/Obsolete.nro")==SIZE_MAX&&plz_entry_find(next,upper)->favourite&&!strcmp(plz_entry_find(next,a)->alias,"User alias"));
 plz_library_free(next);plz_library_free(l);
 /* Fail ONLY optional table allocation; exact legacy lookup stays available. */
 allocation_count=0;fail_on=3;l=plz_library_new(32);fail_on=0;assert(l&&allocation_count==3);
 assert(plz_entry_discover(l,a,"One",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_discover(l,b,"Two",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_index(l,a)==0&&plz_entry_index(l,b)==1&&plz_entry_index(l,upper)==0&&plz_entry_index(l,"absent")==SIZE_MAX);
 assert(plz_library_load(l,dir)==PLZ_CONFIG_OK&&plz_entry_index(l,a)==0&&plz_entry_index(l,b)==1);plz_library_free(l);
 snprintf(path,sizeof path,"%s/plz-library.v1",dir);assert(!unlink(path)&&!rmdir(dir));
 /* Real maximum, exact absent lookup, bytewise (not locale Unicode) fold. */
 l=plz_library_new(PLZ_LIBRARY_MAX);assert(l);
 for(unsigned i=0;i<PLZ_LIBRARY_MAX;i++){snprintf(path,sizeof path,"sdmc:/switch/Tool%04u.nro",i);assert(plz_entry_discover(l,path,"Tool",PLZ_HOME_BREW)==PLZ_OK);}
 for(unsigned i=0;i<PLZ_LIBRARY_MAX;i++){snprintf(path,sizeof path,"SDMC:/SWITCH/TOOL%04u.NRO",i);assert(plz_entry_index(l,path)==i);}
 assert(plz_entry_discover(l,"sdmc:/switch/Overflow.nro","Tool",PLZ_HOME_BREW)==PLZ_LIMIT&&plz_entry_index(l,"sdmc:/switch/Overflow.nro")==SIZE_MAX);
 plz_library_free(l);puts("PASS identity index exact collisions, ASCII fold, append capacity, config adoption and optional memory fallback");
}
