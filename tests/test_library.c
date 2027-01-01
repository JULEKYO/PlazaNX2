#include "library.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 assert(!plz_library_new(0));assert(!plz_library_new(PLZ_LIBRARY_MAX+1));
 PlzLibrary*l=plz_library_new(3);assert(l);
 const char*a="sdmc:/switch/Tools/Tool.nro",*b="sdmc:/Games/example.nup";
 assert(plz_entry_discover(l,a,"Tool",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_discover(l,b,"Game archive (unverified)",PLZ_NUP_INVENTORY)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/switch/../escape.nro","bad",PLZ_HOME_BREW)==PLZ_INVALID);
 assert(plz_entry_discover(l,"sdmc:/switch//escape.nro","bad",PLZ_HOME_BREW)==PLZ_INVALID);
 assert(plz_entry_discover(l,b,"bad",PLZ_HOME_BREW)==PLZ_INVALID);
 uint32_t f,g;assert(plz_folder_create(l,"Retro",0x112233,&f)==PLZ_OK);
 assert(plz_folder_create(l,"retro",0,&g)==PLZ_EXISTS);
 assert(plz_folder_create(l,"Tools",0,&g)==PLZ_OK);
 assert(f!=g&&f!=0);assert(plz_folder_rename(l,g,"Retro")==PLZ_EXISTS);
 assert(plz_entry_folder(l,a,f)==PLZ_OK&&plz_entry_folder(l,b,f)==PLZ_OK);
 assert(plz_entry_favourite(l,a,true)==PLZ_OK&&plz_entry_hidden(l,b,true)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/switch/tools/tool.NRO","Updated title",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_count(l)==2);
 assert(plz_entry_find(l,a)->folder==f&&plz_entry_find(l,a)->favourite);
 assert(!strcmp(plz_entry_find(l,a)->path,a));
 assert(plz_folder_rename(l,f,"Classic")==PLZ_OK);
 assert(plz_folder_delete(l,f)==PLZ_OK);
 assert(plz_entry_count(l)==2&&plz_entry_find(l,a)->folder==0&&plz_entry_find(l,a)->favourite&&plz_entry_find(l,b)->hidden);
 assert(!strcmp(plz_entry_find(l,b)->path,b));
 assert(plz_entry_folder(l,a,f)==PLZ_NOT_FOUND);
 assert(plz_entry_discover(l,"sdmc:/switch/Other.nro","Other",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/switch/Last.nro","Last",PLZ_HOME_BREW)==PLZ_LIMIT);
 plz_library_free(l);
 puts("PASS: new virtual library: exact path identity, duplicate refresh, virtual folder move/delete, favourites, hidden state, bounds; no filesystem operations");
}
