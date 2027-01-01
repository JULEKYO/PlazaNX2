/* SPDX-License-Identifier: ISC */
#include "session.h"
#include <stdlib.h>
#include <string.h>
#define SESSION_PATH_CAP 1024
struct PlzSession {
 PlzLibrary *library; PlzScan *scan; uint8_t *fresh;
 size_t capacity; char root[SESSION_PATH_CAP],config[SESSION_PATH_CAP];
 PlzScanState scan_state; PlzScanStats scan_stats; PlzConfigResult load_status;bool recovery;
};
static bool copy_path(char*out,const char*value){if(!value||!*value||strlen(value)>=SESSION_PATH_CAP)return false;strcpy(out,value);return true;}
static size_t index_for(const PlzSession*s,const PlzEntry*entry){
 if(!s||!entry)return s?s->capacity:0;
 for(size_t i=0;i<plz_entry_count(s->library);i++)if(plz_entry_at(s->library,i)==entry)return i;
 return s->capacity;
}
static void on_discover(const PlzScanItem*item,void*context){
 PlzSession*s=context;
 if(item->status!=PLZ_HEADER_RECOGNIZED)return;
 bool is_new=plz_entry_find(s->library,item->path)==NULL;
 if(plz_entry_discover(s->library,item->path,item->display_name,item->kind)!=PLZ_OK)return;
 if(is_new&&item->hbmenu_favourite)(void)plz_entry_favourite(s->library,item->path,true);
 if(item->publisher&&item->version)(void)plz_entry_metadata(s->library,item->path,item->publisher,item->version,item->icon_available);
 if(item->kind==PLZ_NUP_INVENTORY)(void)plz_entry_content_only(s->library,item->path,item->content_only);
 size_t index=index_for(s,plz_entry_find(s->library,item->path));if(index<s->capacity)s->fresh[index]=1;
}
PlzSession *plz_session_new_mode(const char*sd_root,const char*config_dir,size_t capacity,bool recovery){
 if(!capacity||capacity>PLZ_LIBRARY_MAX)return NULL;
#ifdef __SWITCH__
 if(!sd_root||strcmp(sd_root,"sdmc:/")||!config_dir||strcmp(config_dir,"sdmc:/switch/Plaza-NX2/config"))return NULL;
#endif
 PlzSession*s=calloc(1,sizeof*s);if(!s)return NULL;
 s->capacity=capacity;s->scan_state=PLZ_SCAN_PARTIAL;s->recovery=recovery;
 if(!copy_path(s->root,sd_root)||!copy_path(s->config,config_dir))goto fail;
 s->library=plz_library_new(capacity);s->fresh=calloc(capacity,1);
 if(!s->library||!s->fresh)goto fail;
 /* Corrupt/missing config does not prevent an explicit read-only session.
    The library codec protects an invalid primary on subsequent save. */
 s->load_status=recovery?PLZ_CONFIG_IO:plz_library_load(s->library,s->config);
 (void)plz_session_rescan(s);
 return s;
 fail:plz_session_free(s);return NULL;
}
PlzSession *plz_session_new(const char*sd_root,const char*config_dir,size_t capacity){return plz_session_new_mode(sd_root,config_dir,capacity,false);}
void plz_session_tick(PlzSession*s,unsigned budget){
 if(!s||!s->scan)return;
 s->scan_state=plz_scan_step(s->scan,budget);s->scan_stats=plz_scan_stats(s->scan);
 if(s->scan_state!=PLZ_SCAN_ACTIVE){plz_scan_free(s->scan);s->scan=NULL;}
}
PlzLibrary *plz_session_library(PlzSession*s){return s?s->library:NULL;}
PlzScanState plz_session_scan_state(const PlzSession*s){return s?s->scan_state:PLZ_SCAN_PARTIAL;}
PlzScanStats plz_session_scan_stats(const PlzSession*s){return s?s->scan_stats:(PlzScanStats){0};}
PlzConfigResult plz_session_load_status(const PlzSession*s){return s?s->load_status:PLZ_CONFIG_IO;}
size_t plz_session_import_hbmenu_favourites(PlzSession*s){
 if(!s||s->recovery)return 0;
 size_t changed=0;
 for(size_t i=0;i<plz_entry_count(s->library);i++){
  const PlzEntry*e=plz_entry_at(s->library,i);
  if(s->fresh[i]&&e->kind==PLZ_HOME_BREW&&!e->favourite&&plz_scan_hbmenu_favourite(s->root,e->path)&&plz_entry_favourite(s->library,e->path,true)==PLZ_OK)changed++;
 }
 return changed;
}
PlzConfigResult plz_session_save(PlzSession*s){
 if(!s||s->recovery)return PLZ_CONFIG_IO;
 /* Do not replace data that was inaccessible or too large to load. */
 if(s->load_status!=PLZ_CONFIG_OK&&s->load_status!=PLZ_CONFIG_BACKUP&&s->load_status!=PLZ_CONFIG_MISSING)return s->load_status;
 PlzConfigResult r=plz_library_save(s->library,s->config);if(r==PLZ_CONFIG_OK)s->load_status=PLZ_CONFIG_OK;return r;
}
bool plz_session_homebrew_path(PlzSession*s,const char*selected,char*out,size_t cap){
 if(!s||!selected||!out||!cap)return false;
 out[0]=0;
 const PlzEntry*e=plz_entry_find(s->library,selected);
 if(!e||e->kind!=PLZ_HOME_BREW)return false;
 size_t i=index_for(s,e),n=strlen(e->path);
 if(i>=s->capacity||!s->fresh[i]||n>=cap||!plz_scan_revalidate_nro(s->root,e->path))return false;
 memcpy(out,e->path,n+1);return true;
}
bool plz_session_rescan(PlzSession*s){
 if(!s||!s->fresh)return false;
 plz_session_stop_scan(s);memset(s->fresh,0,s->capacity);
 for(size_t i=0;i<plz_entry_count(s->library);i++){const PlzEntry*e=plz_entry_at(s->library,i);if(e->kind!=PLZ_HOME_BREW)(void)plz_entry_game_platform(s->library,e->path,PLZ_PLATFORM_UNKNOWN);if(e->kind==PLZ_NUP_INVENTORY)(void)plz_entry_content_only(s->library,e->path,false);(void)plz_entry_metadata(s->library,e->path,"","",false);}
 s->scan_stats=(PlzScanStats){0};s->scan=plz_scan_new_mode(s->root,0,0,on_discover,s,s->recovery);
 s->scan_state=s->scan?PLZ_SCAN_ACTIVE:PLZ_SCAN_PARTIAL;return s->scan!=NULL;
}
void plz_session_stop_scan(PlzSession*s){
 if(!s||!s->scan)return;
 plz_scan_cancel(s->scan);s->scan_state=plz_scan_step(s->scan,0);s->scan_stats=plz_scan_stats(s->scan);
 plz_scan_free(s->scan);s->scan=NULL;
}
void plz_session_free(PlzSession*s){if(s){plz_session_stop_scan(s);plz_library_free(s->library);free(s->fresh);free(s);}}
