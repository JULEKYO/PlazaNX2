/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "library_view.h"
#include "organization.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void action(PlzOrganization*o,PlzOrgAction a){for(size_t i=0;i<o->count;i++)if(o->actions[i]==a){o->selected=i;return;}assert(!"missing action");}
static size_t folder_row(const PlzLibraryView*v,const PlzLibrary*l,uint32_t id){for(size_t i=0;i<v->count;i++){const PlzFolder*f=plz_library_view_folder(v,l,i);if(f&&f->id==id)return i;}return SIZE_MAX;}
static size_t entry_row(const PlzLibraryView*v,const PlzLibrary*l,const char*id){for(size_t i=0;i<v->count;i++){const PlzEntry*e=plz_library_view_entry(v,l,i);if(e&&!strcmp(e->path,id))return i;}return SIZE_MAX;}
int main(void){
 PlzLibrary*l=plz_library_new(32);assert(l);PlzLibraryView v;plz_library_view_init(&v);PlzOrganization o;
 char a[]="/tmp/plz-folders-physical-XXXXXX";int fd=mkstemp(a);assert(fd>=0&&write(fd,"asset",5)==5&&!close(fd));
 const char*one="sdmc:/switch/one.nro",*two="sdmc:/switch/two.nro",*three="sdmc:/switch/three.nro",*game="title:0000000000000001",*content="sdmc:/Games/content.nup",*private_file="sdmc:/kaiHEN/bin/private.nsp";
 assert(plz_entry_discover(l,one,"One",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_discover(l,two,"Two",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_discover(l,three,"Three",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_discover_installed(l,1,"Game",PLZ_PLATFORM_SWITCH1)==PLZ_OK&&plz_entry_on_home(l,game,true)==PLZ_OK);
 assert(plz_entry_discover(l,content,"Content",PLZ_NUP_INVENTORY)==PLZ_OK&&plz_entry_content_only(l,content,true)==PLZ_OK);
 assert(plz_entry_discover(l,private_file,"Private",PLZ_ARCHIVE_INVENTORY)==PLZ_OK);
 uint32_t first,second,third;assert(plz_folder_create(l,"Zulu folder",0,&first)==PLZ_OK&&plz_folder_create(l,"Alpha folder",0,&second)==PLZ_OK&&plz_folder_create(l,"Middle folder",0,&third)==PLZ_OK);
 const char*missing[]={one,"sdmc:/missing.nro"},*duplicate[]={one,"SDMC:/SWITCH/ONE.NRO"},*bad[]={one,private_file},*blocked[]={one,content},*batch[]={one,two,game};
 assert(plz_entries_move_to_folder(l,missing,2,first)==PLZ_NOT_FOUND&&plz_entry_find(l,one)->folder==0);
 assert(plz_entries_move_to_folder(l,duplicate,2,first)==PLZ_INVALID&&plz_entry_find(l,one)->folder==0);
 assert(plz_entries_move_to_folder(l,bad,2,first)==PLZ_INVALID&&plz_entry_find(l,one)->folder==0);
 assert(plz_entries_move_to_folder(l,blocked,2,first)==PLZ_INVALID&&plz_entry_find(l,one)->folder==0);
 assert(plz_entries_move_to_folder(l,batch,3,UINT32_MAX)==PLZ_NOT_FOUND&&plz_entry_find(l,one)->folder==0&&plz_entry_find(l,game)->on_home);
 assert(plz_entries_move_to_folder(l,batch,3,first)==PLZ_OK&&plz_entry_find(l,one)->folder==first&&plz_entry_find(l,two)->folder==first&&plz_entry_find(l,game)->folder==first&&!plz_entry_find(l,game)->on_home);
 assert(plz_entry_favourite(l,game,true)==PLZ_OK&&plz_entry_hidden(l,two,true)==PLZ_OK);
 PlzFolderSummary s;assert(plz_folder_summary(l,first,&s)&&s.visible_count==2&&s.hidden_count==1&&s.preview_count==2);
 assert(!strcmp(plz_entry_at(l,s.preview[0])->path,game)&&!strcmp(plz_entry_at(l,s.preview[1])->path,one));
 assert(plz_folder_summary(l,PLZ_FOLDER_AUTO_SWITCH1,&s)&&s.visible_count==1&&s.preview_count==1);
 /* Legacy/direct folder assignment must not expose protected or internal
    entries in summary counts, including the hidden count or preview. */
 const char*internal="sdmc:/switch/retroarch/cores/fixture_libretro.nro";
 assert(plz_entry_discover(l,internal,"Internal",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_folder(l,internal,first)==PLZ_OK&&plz_entry_folder(l,private_file,first)==PLZ_OK);
 assert(plz_entry_favourite(l,internal,true)==PLZ_OK&&plz_entry_hidden(l,private_file,true)==PLZ_OK);
 assert(plz_folder_summary(l,first,&s)&&s.visible_count==2&&s.hidden_count==1&&s.preview_count==2);
 assert(!strcmp(plz_entry_at(l,s.preview[0])->path,game)&&!strcmp(plz_entry_at(l,s.preview[1])->path,one));
 assert(plz_folder_summary(l,PLZ_FOLDER_AUTO_UNKNOWN,&s)&&s.visible_count==1&&s.preview_count==1);
 /* Restore previous fixture state for subsequent persistence checks. */
 assert(plz_entry_folder(l,private_file,0)==PLZ_OK&&plz_entry_hidden(l,private_file,false)==PLZ_OK);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&folder_row(&v,l,first)<folder_row(&v,l,second)&&entry_row(&v,l,one)==SIZE_MAX&&entry_row(&v,l,game)==SIZE_MAX);
 assert(plz_library_view_choose(&v,folder_row(&v,l,first)));plz_org_open(&o,&v,l);action(&o,PLZ_ORG_FOLDER_LATER);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&folder_row(&v,l,second)<folder_row(&v,l,first));
 assert(plz_folder_hidden(l,second,true)==PLZ_OK&&plz_library_view_rebuild(&v,l)&&folder_row(&v,l,second)==SIZE_MAX);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HIDDEN,0)&&folder_row(&v,l,second)!=SIZE_MAX&&entry_row(&v,l,two)!=SIZE_MAX);
 assert(plz_library_view_search(&v,l,"Alpha",PLZ_SEARCH_ALL)&&folder_row(&v,l,second)==SIZE_MAX);
 assert(plz_library_view_search(&v,l,"Alpha",PLZ_SEARCH_HIDDEN)&&folder_row(&v,l,second)!=SIZE_MAX);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDERS,0)&&folder_row(&v,l,second)!=SIZE_MAX);
 /* Hidden folder persisted with its contents and explicit rank. */
 char d[]="/tmp/plz-folder-state-XXXXXX";assert(mkdtemp(d));assert(plz_library_save(l,d)==PLZ_CONFIG_OK);
 PlzLibrary*loaded=plz_library_new(32);assert(loaded&&plz_library_load(loaded,d)==PLZ_CONFIG_OK);
 assert(plz_folder_at(loaded,1)->hidden&&plz_folder_at(loaded,1)->manual_order<plz_folder_at(loaded,0)->manual_order);
 assert(plz_entry_find(loaded,one)->folder==first&&plz_entry_find(loaded,two)->hidden&&!plz_entry_find(loaded,game)->on_home);
 assert(plz_library_view_select(&v,loaded,PLZ_VIEW_HIDDEN,0)&&plz_library_view_choose(&v,folder_row(&v,loaded,second)));
 plz_org_open(&o,&v,loaded);action(&o,PLZ_ORG_UNHIDE_FOLDER);assert(plz_org_accept(&o,&v,loaded)==PLZ_ORG_CHANGED&&folder_row(&v,loaded,second)==SIZE_MAX);
 assert(plz_library_view_select(&v,loaded,PLZ_VIEW_HOME,0)&&folder_row(&v,loaded,second)!=SIZE_MAX);
 assert(plz_library_view_choose(&v,folder_row(&v,loaded,first)));plz_org_open(&o,&v,loaded);action(&o,PLZ_ORG_HIDE_FOLDER);assert(plz_org_accept(&o,&v,loaded)==PLZ_ORG_CHANGED&&folder_row(&v,loaded,first)==SIZE_MAX);
 /* Custom folder deletion returns eligible contents to Home, preserves hidden
    entry flags and original file identities; only library metadata changes. */
 assert(plz_folder_delete(loaded,first)==PLZ_OK&&plz_entry_find(loaded,one)->folder==0&&plz_entry_find(loaded,two)->folder==0&&plz_entry_find(loaded,two)->hidden&&plz_entry_find(loaded,game)->on_home);
 assert(plz_library_view_rebuild(&v,loaded)&&entry_row(&v,loaded,one)!=SIZE_MAX&&entry_row(&v,loaded,game)!=SIZE_MAX&&entry_row(&v,loaded,two)==SIZE_MAX);
 assert(!strcmp(plz_entry_find(loaded,one)->path,one)&&!strcmp(plz_entry_find(loaded,game)->path,game));
 assert(plz_library_view_choose(&v,folder_row(&v,loaded,second))&&plz_library_view_toggle_hidden(&v,loaded)==PLZ_OK&&folder_row(&v,loaded,second)==SIZE_MAX);
 assert(plz_library_view_select(&v,loaded,PLZ_VIEW_HIDDEN,0)&&plz_library_view_choose(&v,folder_row(&v,loaded,second))&&plz_library_view_toggle_hidden(&v,loaded)==PLZ_OK);
 FILE*f=fopen(a,"rb");char marker[6]={0};assert(f&&fread(marker,1,5,f)==5&&!fclose(f)&&!strcmp(marker,"asset")&&!unlink(a));
 const char*single[]={three};assert(plz_entries_move_to_folder(loaded,single,1,third)==PLZ_OK&&plz_entries_move_to_folder(loaded,single,1,0)==PLZ_OK&&plz_entry_find(loaded,three)->folder==0);
 char p[512];snprintf(p,sizeof p,"%s/plz-library.v1",d);
 f=fopen(p,"rb");assert(f&&!fseek(f,0,SEEK_END));long len=ftell(f);assert(len>50&&!fseek(f,0,SEEK_SET));unsigned char*bytes=malloc((size_t)len);assert(bytes&&fread(bytes,1,(size_t)len,f)==(size_t)len&&!fclose(f)&&!memcmp(bytes,"PLZLIB07",8));
 size_t first_name_len=(size_t)bytes[40]|((size_t)bytes[41]<<8)|((size_t)bytes[42]<<16)|((size_t)bytes[43]<<24);size_t hidden_offset=44+first_name_len+8;
 assert(hidden_offset+4<(size_t)len-4);bytes[hidden_offset]=2;
 uint32_t crc=UINT32_MAX;for(long i=0;i<len-4;i++){crc^=bytes[i];for(unsigned j=0;j<8;j++)crc=(crc>>1)^((0u-(crc&1u))&0xedb88320u);}crc^=UINT32_MAX;
 for(unsigned i=0;i<4;i++)bytes[len-4+i]=(unsigned char)(crc>>(i*8));
 f=fopen(p,"wb");assert(f&&fwrite(bytes,1,(size_t)len,f)==(size_t)len&&!fclose(f));free(bytes);
 assert(plz_library_load(loaded,d)==PLZ_CONFIG_INVALID&&plz_entry_find(loaded,one)->folder==0);
 assert(!unlink(p)&&!rmdir(d));
 plz_library_free(loaded);plz_library_free(l);
 puts("PASS atomic folder bulk move, hidden/search management, manual Home order, exact counts/previews, v7 restart and non-destructive delete");
}
