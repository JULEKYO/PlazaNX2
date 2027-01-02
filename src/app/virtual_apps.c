/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "virtual_apps.h"
#include "../core/config_replace.h"
#include <string.h>
static const PlzVirtualApp apps[]={
 {PLZ_VAPP_MUSIC,"music","Plaza Music","Local audio library and playlist",PLZ_VAPP_ROUTE_PLAYER},
 {PLZ_VAPP_HISTORY,"history","Time Capsule","Offline museum archive",PLZ_VAPP_ROUTE_HISTORY},
 {PLZ_VAPP_FILES,"files","File Manager","Read-only SD file browser",PLZ_VAPP_ROUTE_FILE_BROWSER},
 {PLZ_VAPP_MONITOR,"monitor","System Monitor","Read-only measured system diagnostics",PLZ_VAPP_ROUTE_DIAGNOSTICS},
 {PLZ_VAPP_STORE,"store","Homebrew Store","Offline independent and local metadata catalogs",PLZ_VAPP_ROUTE_STORE_CATALOG},
 {PLZ_VAPP_THEMES,"themes","Theme Studio","Live layout previews and local appearance editor",PLZ_VAPP_ROUTE_THEME_ASSETS}
};
size_t plz_virtual_app_count(void){return sizeof apps/sizeof apps[0];}
const PlzVirtualApp*plz_virtual_app_at(size_t i){return i<plz_virtual_app_count()?&apps[i]:NULL;}
const PlzVirtualApp*plz_virtual_app_find(PlzVirtualAppId id){for(size_t i=0;i<plz_virtual_app_count();i++)if(apps[i].id==id)return &apps[i];return NULL;}
bool plz_virtual_app_activate(PlzVirtualAppId id,bool recovery,PlzVirtualAppOpen open,void*ctx){
 const PlzVirtualApp*a=plz_virtual_app_find(id);return a&&!recovery&&open&&open(ctx,a->route);
}

/* Published virtual IDs retain their pin bits; new IDs append to the registry. Pin mask is
 * stable versioned metadata, not a physical file identity. */
unsigned plz_virtual_app_home_bit(PlzVirtualAppId id){for(size_t i=0;i<plz_virtual_app_count();i++)if(apps[i].id==id)return 1u<<(unsigned)i;return 0;}
#define VP_FILE "virtual-apps.v1"
#define VP_PATH 1400u
static uint32_t crc32(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return ~c;}
static void put32(unsigned char*b,uint32_t x){for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(x>>(8*i));}
static uint32_t get32(const unsigned char*b){return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}
static bool make_path(char*out,const char*d,const char*n){if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;
 int len=snprintf(out,VP_PATH,"%s/%s",d,n);return len>0&&(unsigned)len<VP_PATH;
}
static PlzReplaceState read_pin(const char*path,unsigned*out){
 struct stat st;if(plz_config_stat(path,&st))return errno==ENOENT?PLZ_REPLACE_MISSING:PLZ_REPLACE_IO;if(!S_ISREG(st.st_mode)||st.st_size!=16)return PLZ_REPLACE_INVALID;
 FILE*f=fopen(path,"rb");if(!f)return PLZ_REPLACE_IO;unsigned char b[16];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF;bool io=ferror(f);if(fclose(f))io=true;
 if(io)return PLZ_REPLACE_IO;
 unsigned bits=get32(b+8);bool old=!memcmp(b,"PLZVAPP1",8),v2=!memcmp(b,"PLZVAPP2",8),v3=!memcmp(b,"PLZVAPP3",8);
 if(!ok||(!old&&!v2&&!v3)||get32(b+12)!=crc32(b,12)||(bits&~(old?3u:v2?15u:PLZ_VAPP_HOME_ALL)))return PLZ_REPLACE_INVALID;
 if(out)*out=get32(b+8);
 return PLZ_REPLACE_VALID;
}
static PlzReplaceState validate(const char*p){return read_pin(p,NULL);}
static PlzConfigResult translate(PlzReplaceState r){return r==PLZ_REPLACE_VALID?PLZ_CONFIG_OK:r==PLZ_REPLACE_MISSING?PLZ_CONFIG_MISSING:r==PLZ_REPLACE_INVALID?PLZ_CONFIG_INVALID:PLZ_CONFIG_IO;}
PlzConfigResult plz_virtual_home_load(const char*d,unsigned*mask){char p[VP_PATH],b[VP_PATH];if(!mask||!make_path(p,d,VP_FILE)||!make_path(b,d,VP_FILE ".bak"))return PLZ_CONFIG_IO;
 PlzReplaceState a=read_pin(p,mask);if(a==PLZ_REPLACE_VALID)return PLZ_CONFIG_OK;if(a==PLZ_REPLACE_IO)return PLZ_CONFIG_IO;PlzReplaceState r=read_pin(b,mask);return r==PLZ_REPLACE_VALID?PLZ_CONFIG_BACKUP:translate(r==PLZ_REPLACE_MISSING?a:r);
}
PlzConfigResult plz_virtual_home_save(const char*d,unsigned mask){char p[VP_PATH],b[VP_PATH],t[VP_PATH],bad[VP_PATH];
 if((mask&~PLZ_VAPP_HOME_ALL)||!make_path(p,d,VP_FILE)||!make_path(b,d,VP_FILE ".bak")||!make_path(t,d,VP_FILE ".tmp")||!make_path(bad,d,VP_FILE ".corrupt"))return PLZ_CONFIG_INVALID;
 PlzReplaceState prep=plz_config_prepare(d,p,b,t,bad,validate);if(prep!=PLZ_REPLACE_VALID)return translate(prep);
 unsigned char data[16]={0};memcpy(data,mask&~15u?"PLZVAPP3":mask&~3u?"PLZVAPP2":"PLZVAPP1",8);put32(data+8,mask);put32(data+12,crc32(data,12));
 FILE*f=fopen(t,"wbx");if(!f)return PLZ_CONFIG_IO;bool ok=fwrite(data,1,sizeof data,f)==sizeof data;if(ok&&fflush(f))ok=false;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;if(!ok){remove(t);return PLZ_CONFIG_IO;}return plz_config_commit(d,p,b,t,bad,validate)?PLZ_CONFIG_OK:PLZ_CONFIG_IO;
}
