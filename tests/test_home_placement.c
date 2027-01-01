/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "home_placement.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static size_t rows[PLZ_HOME_SLOT_MAX],count;
static void build(PlzHomePlacement*p,PlzStyle s,PlzLibraryView*v,PlzLibrary*l){bool changed=false;assert(plz_home_placement_build(p,s,v,l,rows,&count,&changed));bool seen[PLZ_VIEW_MAX]={0};size_t visible=0;for(size_t i=0;i<count;i++)if(rows[i]!=SIZE_MAX){assert(rows[i]<v->count&&!seen[rows[i]]);seen[rows[i]]=true;visible++;}assert(visible==v->count);}
static size_t app_slot(PlzLibraryView*v,PlzLibrary*l,const char*path){for(size_t i=0;i<count;i++)if(rows[i]!=SIZE_MAX){const PlzEntry*e=plz_library_view_entry(v,l,rows[i]);if(e&&!strcmp(e->path,path))return i;}return SIZE_MAX;}
static size_t folder_slot(PlzLibraryView*v,PlzLibrary*l,uint32_t id){for(size_t i=0;i<count;i++)if(rows[i]!=SIZE_MAX){const PlzFolder*f=plz_library_view_folder(v,l,rows[i]);if(f&&f->id==id)return i;}return SIZE_MAX;}
static void home(PlzLibraryView*v,PlzLibrary*l){assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0));}
static void add(PlzLibrary*l,const char*path,const char*name){assert(plz_entry_discover(l,path,name,PLZ_HOME_BREW)==PLZ_OK);}
static void remove_config(const char*d){const char*s[]={"", ".bak", ".tmp", ".corrupt"};for(unsigned i=0;i<4;i++){char path[512];snprintf(path,sizeof path,"%s/%s%s",d,PLZ_HOME_PLACEMENT_FILE,s[i]);unlink(path);}assert(!rmdir(d));}
int main(void){
 PlzLibrary*l=plz_library_new(PLZ_LIBRARY_MAX);PlzLibraryView*v=malloc(sizeof*v);PlzHomePlacement*p=plz_home_placement_new();assert(l&&v&&p);plz_library_view_init(v);
 const char*a="sdmc:/switch/a.nro",*b="sdmc:/switch/b.nro",*z="sdmc:/switch/z.nro",*n="sdmc:/switch/new.nro";
 add(l,a,"Alpha");add(l,b,"Bravo");add(l,z,"Zulu");assert(plz_entry_favourite(l,z,true)==PLZ_OK);uint32_t folder;assert(plz_folder_create(l,"Tools",0,&folder)==PLZ_OK);home(v,l);
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  PlzStyle style=(PlzStyle)s;assert(plz_home_placement_mode(p,style)==PLZ_HOME_AUTOMATIC);build(p,style,v,l);assert(count==4&&app_slot(v,l,z)==0&&folder_slot(v,l,folder)==1&&app_slot(v,l,a)==2);
  assert(plz_home_placement_set_mode(p,style,PLZ_HOME_MANUAL,v,l)==PLZ_OK);build(p,style,v,l);assert(count==4);
  /* Pickup/cancel is UI-only: no operation until move. */
  size_t picked=app_slot(v,l,z);build(p,style,v,l);assert(app_slot(v,l,z)==picked);
  assert(plz_home_placement_move(p,style,v,l,picked,48+s)==PLZ_OK);build(p,style,v,l);assert(count==49+s&&rows[0]==SIZE_MAX&&app_slot(v,l,z)==48+s);
  assert(plz_home_placement_move(p,style,v,l,48+s,1)==PLZ_OK);build(p,style,v,l);assert(app_slot(v,l,z)==1&&folder_slot(v,l,folder)==48+s);
  assert(plz_home_placement_can_undo(p,style)&&plz_home_placement_undo(p,style));build(p,style,v,l);assert(app_slot(v,l,z)==48+s&&folder_slot(v,l,folder)==1);
 }
 /* Each style has its own one-step undo even after edits to another style. */
 assert(plz_home_placement_move(p,PLZ_WII,v,l,48,80)==PLZ_OK);
 assert(plz_home_placement_move(p,PLZ_SWITCH,v,l,52,81)==PLZ_OK);
 assert(plz_home_placement_can_undo(p,PLZ_WII)&&plz_home_placement_undo(p,PLZ_WII));build(p,PLZ_WII,v,l);assert(app_slot(v,l,z)==48);
 assert(plz_home_placement_undo(p,PLZ_SWITCH));build(p,PLZ_SWITCH,v,l);assert(app_slot(v,l,z)==52);
 /* New discoveries do not shuffle manual styles, even if favourited. */
 add(l,n,"A new favourite");assert(plz_entry_favourite(l,n,true)==PLZ_OK);home(v,l);
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){build(p,(PlzStyle)s,v,l);assert(app_slot(v,l,z)==48+s&&app_slot(v,l,n)==49+s&&rows[0]==SIZE_MAX);}
 assert(plz_entry_hidden(l,z,true)==PLZ_OK);home(v,l);build(p,PLZ_WII,v,l);assert(rows[48]==SIZE_MAX);
 assert(plz_home_placement_move(p,PLZ_WII,v,l,2,48)==PLZ_OK);build(p,PLZ_WII,v,l);assert(app_slot(v,l,a)==48);
 assert(plz_entry_hidden(l,z,false)==PLZ_OK);home(v,l);build(p,PLZ_WII,v,l);assert(app_slot(v,l,z)==2);
 assert(plz_home_placement_undo(p,PLZ_WII));build(p,PLZ_WII,v,l);assert(app_slot(v,l,z)==48&&app_slot(v,l,a)==2);
 assert(plz_entry_folder(l,b,folder)==PLZ_OK);home(v,l);build(p,PLZ_WII,v,l);assert(app_slot(v,l,b)==SIZE_MAX);
 assert(plz_folder_delete(l,folder)==PLZ_OK);home(v,l);build(p,PLZ_WII,v,l);assert(rows[1]==SIZE_MAX&&app_slot(v,l,b)==3&&plz_entry_find(l,b)->folder==0);
 /* Independent Hybrid arrangement keeps hole, automatic fill, then Manual freeze. */
 assert(plz_home_placement_reset(p,PLZ_DS)==PLZ_OK);build(p,PLZ_DS,v,l);assert(count==4&&app_slot(v,l,n)==0);assert(plz_home_placement_undo(p,PLZ_DS));build(p,PLZ_DS,v,l);assert(app_slot(v,l,z)==49);
 assert(plz_home_placement_reset(p,PLZ_DS)==PLZ_OK&&plz_home_placement_set_mode(p,PLZ_DS,PLZ_HOME_HYBRID,v,l)==PLZ_OK);build(p,PLZ_DS,v,l);assert(plz_home_placement_move(p,PLZ_DS,v,l,0,20)==PLZ_OK);build(p,PLZ_DS,v,l);assert(rows[0]==SIZE_MAX&&app_slot(v,l,n)==20);
 size_t old_a=app_slot(v,l,a),old_b=app_slot(v,l,b),old_z=app_slot(v,l,z);assert(plz_home_placement_set_mode(p,PLZ_DS,PLZ_HOME_MANUAL,v,l)==PLZ_OK);build(p,PLZ_DS,v,l);assert(app_slot(v,l,a)==old_a&&app_slot(v,l,b)==old_b&&app_slot(v,l,z)==old_z&&app_slot(v,l,n)==20);
 assert(plz_home_placement_set_mode(p,PLZ_DS,PLZ_HOME_AUTOMATIC,v,l)==PLZ_OK);build(p,PLZ_DS,v,l);assert(count==4&&app_slot(v,l,n)==0);assert(plz_home_placement_set_mode(p,PLZ_DS,PLZ_HOME_MANUAL,v,l)==PLZ_OK);build(p,PLZ_DS,v,l);assert(app_slot(v,l,n)==20&&rows[0]==SIZE_MAX);
 /* Persist all independent maps and recover known-good backup after corruption. */
 char dir[]="/tmp/plz-placement-XXXXXX";assert(mkdtemp(dir));assert(plz_home_placement_save(p,dir)==PLZ_CONFIG_OK);PlzHomePlacement*q=plz_home_placement_new();assert(q&&plz_home_placement_load(q,dir)==PLZ_CONFIG_OK);
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){build(q,(PlzStyle)s,v,l);assert(app_slot(v,l,s==PLZ_DS?n:z)==(s==PLZ_DS?20:48+s));}
 assert(plz_home_placement_move(q,PLZ_SWITCH_2,v,l,53,70)==PLZ_OK&&plz_home_placement_save(q,dir)==PLZ_CONFIG_OK);char path[512];snprintf(path,sizeof path,"%s/%s",dir,PLZ_HOME_PLACEMENT_FILE);FILE*f=fopen(path,"r+b");assert(f&&fseek(f,12,SEEK_SET)==0&&fputc(0xff,f)!=EOF&&!fclose(f));assert(plz_home_placement_load(q,dir)==PLZ_CONFIG_BACKUP);build(q,PLZ_SWITCH_2,v,l);assert(app_slot(v,l,z)==53);
 remove_config(dir);plz_home_placement_free(q);plz_home_placement_free(p);plz_library_free(l);
 /* Maximum compact library plus cross-page hole, no duplicate/drop. */
 l=plz_library_new(PLZ_LIBRARY_MAX);p=plz_home_placement_new();assert(l&&p);for(unsigned i=0;i<PLZ_LIBRARY_MAX;i++){char file[64],name[32];snprintf(file,sizeof file,"sdmc:/switch/%04u.nro",i);snprintf(name,sizeof name,"App %04u",i);add(l,file,name);}for(unsigned i=0;i<PLZ_FOLDER_MAX;i++){char name[32];uint32_t id;snprintf(name,sizeof name,"Folder %03u",i);assert(plz_folder_create(l,name,0,&id)==PLZ_OK);}home(v,l);assert(v->count==PLZ_LIBRARY_MAX+PLZ_FOLDER_MAX);
 assert(plz_home_placement_set_mode(p,PLZ_SWITCH_2,PLZ_HOME_MANUAL,v,l)==PLZ_OK);build(p,PLZ_SWITCH_2,v,l);assert(plz_home_placement_move(p,PLZ_SWITCH_2,v,l,0,PLZ_HOME_SLOT_MAX-1)==PLZ_OK);build(p,PLZ_SWITCH_2,v,l);assert(count==PLZ_HOME_SLOT_MAX&&rows[0]==SIZE_MAX&&rows[count-1]!=SIZE_MAX);plz_home_placement_free(p);plz_library_free(l);free(v);
 puts("PASS all six independent virtual placements, cross-page swaps/holes, discovery, hidden/dormant identities, folder deletion, hybrid freeze, undo/reset, CRC/FAT restart and maximum library");
}
