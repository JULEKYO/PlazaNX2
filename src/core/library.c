/* SPDX-License-Identifier: ISC */
#include "library.h"
#include <stdlib.h>
#include <string.h>
struct PlzLibrary { PlzEntry *entries; size_t count,capacity,folder_count; uint32_t next_folder; PlzFolder folders[PLZ_FOLDER_MAX]; };
static size_t bounded_len(const char *s,size_t cap){size_t n=0;if(!s)return cap;while(n<cap&&s[n])n++;return n;}
static unsigned char fold(unsigned char x){return x>='A'&&x<='Z'?(unsigned char)(x+32):x;}
static bool equal_fold(const char *a,const char *b){while(*a&&*b)if(fold((unsigned char)*a++)!=fold((unsigned char)*b++))return false;return *a==*b;}
static bool valid_name(const char *s){size_t n=bounded_len(s,PLZ_NAME_CAP);if(!n||n==PLZ_NAME_CAP)return false;for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32||(unsigned char)s[i]==127||s[i]=='/'||s[i]=='\\')return false;return true;}
static bool valid_path(const char *p,PlzEntryKind k){
 size_t n=bounded_len(p,PLZ_PATH_CAP);if(n<10||n>=PLZ_PATH_CAP||memcmp(p,"sdmc:/",6))return false;
 size_t start=6;
 for(size_t i=6;i<=n;i++){
  unsigned char c=(unsigned char)p[i];
  if(c=='/'||!c){size_t l=i-start;if(!l||(l==1&&p[start]=='.')||(l==2&&p[start]=='.'&&p[start+1]=='.')||p[i-1]==' '||p[i-1]=='.')return false;start=i+1;}
  else if(c<32||c==127||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return false;
 }
 if(k==PLZ_HOME_BREW)return equal_fold(p+n-4,".nro");
 if(k==PLZ_NUP_INVENTORY)return equal_fold(p+n-4,".nup");
 return false;
}
PlzLibrary *plz_library_new(size_t cap){if(!cap||cap>PLZ_LIBRARY_MAX)return NULL;PlzLibrary*l=calloc(1,sizeof*l);if(!l)return NULL;l->entries=calloc(cap,sizeof*l->entries);if(!l->entries){free(l);return NULL;}l->capacity=cap;l->next_folder=1;return l;}
void plz_library_free(PlzLibrary*l){if(l){free(l->entries);free(l);}}
size_t plz_entry_count(const PlzLibrary*l){return l?l->count:0;}
size_t plz_folder_count(const PlzLibrary*l){return l?l->folder_count:0;}
const PlzEntry *plz_entry_at(const PlzLibrary*l,size_t i){return l&&i<l->count?&l->entries[i]:NULL;}
const PlzFolder *plz_folder_at(const PlzLibrary*l,size_t i){return l&&i<l->folder_count?&l->folders[i]:NULL;}
static ptrdiff_t find_index(const PlzLibrary*l,const char*p){if(!l||!p||bounded_len(p,PLZ_PATH_CAP)>=PLZ_PATH_CAP)return -1;for(size_t i=0;i<l->count;i++)if(equal_fold(l->entries[i].path,p))return (ptrdiff_t)i;return -1;}
const PlzEntry *plz_entry_find(const PlzLibrary*l,const char*p){ptrdiff_t i=find_index(l,p);return i<0?NULL:&l->entries[i];}
PlzResult plz_entry_discover(PlzLibrary*l,const char*p,const char*n,PlzEntryKind k){if(!l||!valid_path(p,k)||!valid_name(n))return PLZ_INVALID;ptrdiff_t i=find_index(l,p);
 if(i>=0){/* Refresh metadata only. Never lose user organization. */if(l->entries[i].kind!=k)return PLZ_INVALID;strcpy(l->entries[i].name,n);return PLZ_OK;}
 if(l->count==l->capacity)return PLZ_LIMIT;
 PlzEntry*e=&l->entries[l->count++];strcpy(e->path,p);strcpy(e->name,n);e->kind=k;return PLZ_OK;
}
static ptrdiff_t folder_index(const PlzLibrary*l,uint32_t id){if(!l||!id)return -1;for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].id==id)return(ptrdiff_t)i;return -1;}
static bool folder_name_exists(const PlzLibrary*l,const char*n,uint32_t ignore){for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].id!=ignore&&equal_fold(l->folders[i].name,n))return true;return false;}
PlzResult plz_folder_create(PlzLibrary*l,const char*n,uint32_t color,uint32_t*id){if(!l||!id||!valid_name(n))return PLZ_INVALID;if(folder_name_exists(l,n,0))return PLZ_EXISTS;if(l->folder_count==PLZ_FOLDER_MAX||l->next_folder==0)return PLZ_LIMIT;PlzFolder*f=&l->folders[l->folder_count++];f->id=l->next_folder++;strcpy(f->name,n);f->color=color;*id=f->id;return PLZ_OK;}
PlzResult plz_folder_rename(PlzLibrary*l,uint32_t id,const char*n){if(!l||!valid_name(n)||!id)return PLZ_INVALID;ptrdiff_t i=folder_index(l,id);if(i<0)return PLZ_NOT_FOUND;if(folder_name_exists(l,n,id))return PLZ_EXISTS;strcpy(l->folders[i].name,n);return PLZ_OK;}
PlzResult plz_folder_delete(PlzLibrary*l,uint32_t id){if(!l||!id)return PLZ_INVALID;ptrdiff_t n=folder_index(l,id);if(n<0)return PLZ_NOT_FOUND;for(size_t i=0;i<l->count;i++)if(l->entries[i].folder==id)l->entries[i].folder=0;memmove(&l->folders[n],&l->folders[n+1],(l->folder_count-(size_t)n-1)*sizeof(PlzFolder));l->folder_count--;return PLZ_OK;}
PlzResult plz_entry_folder(PlzLibrary*l,const char*p,uint32_t id){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;if(id&&folder_index(l,id)<0)return PLZ_NOT_FOUND;l->entries[i].folder=id;return PLZ_OK;}
PlzResult plz_entry_favourite(PlzLibrary*l,const char*p,bool v){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;l->entries[i].favourite=v;return PLZ_OK;}
PlzResult plz_entry_hidden(PlzLibrary*l,const char*p,bool v){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;l->entries[i].hidden=v;return PLZ_OK;}
