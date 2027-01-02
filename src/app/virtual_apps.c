/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "virtual_apps.h"
#include "../core/config_replace.h"
#include <string.h>
static const PlzVirtualApp apps[]={
 {PLZ_VAPP_SPOTIFY,"spotify","Spotify","Companion and official account information",PLZ_VAPP_ROUTE_SPOTIFY},
 {PLZ_VAPP_HISTORY,"history","Time Capsule","Offline museum archive",PLZ_VAPP_ROUTE_HISTORY},
 {PLZ_VAPP_FILES,"files","File Manager","SD browser and private workspace",PLZ_VAPP_ROUTE_FILE_BROWSER},
 {PLZ_VAPP_MONITOR,"monitor","System Monitor","Read-only measured system diagnostics",PLZ_VAPP_ROUTE_DIAGNOSTICS},
 {PLZ_VAPP_STORE,"store","Homebrew Store","Browse independent and local package catalogs",PLZ_VAPP_ROUTE_STORE_CATALOG},
 {PLZ_VAPP_THEMES,"themes","Theme Studio","Live layout previews and local appearance editor",PLZ_VAPP_ROUTE_THEME_ASSETS},
 {PLZ_VAPP_CONTROLLER,"controller","Controller Manager","Read-only controller status and live input test",PLZ_VAPP_ROUTE_CONTROLLER},
 {PLZ_VAPP_UPDATES,"updates","Update Center","Official release metadata and guarded local update review",PLZ_VAPP_ROUTE_UPDATE_INFO},
 {PLZ_VAPP_ADDONS,"addons","Add-on Manager","Local verified Plaza data packages and inbox",PLZ_VAPP_ROUTE_ADDONS},
 {PLZ_VAPP_PC_CENTER,"pc-center","PC Gaming Center","Read-only local compatibility and separate PC streaming evidence",PLZ_VAPP_ROUTE_PC_CENTER},
 {PLZ_VAPP_STEAM_LIBRARY,"steam-library","Steam Library","Explicitly imported read-only desktop metadata snapshot",PLZ_VAPP_ROUTE_STEAM_LIBRARY},
 {PLZ_VAPP_DISCORD,"discord","Discord","Community and authorized companion status",PLZ_VAPP_ROUTE_DISCORD},
 {PLZ_VAPP_MOONLIGHT,"moonlight","Moonlight","Verified installed streaming client handoff",PLZ_VAPP_ROUTE_MOONLIGHT},
 {PLZ_VAPP_TRANSFER,"transfer","FTP & USB","Local transfer status and supported connection tools",PLZ_VAPP_ROUTE_TRANSFER},
 {PLZ_VAPP_RUNTIME,"runtime","PC Runtime Manager","Review and open verified installed local runtime ports",PLZ_VAPP_ROUTE_RUNTIME}
};
PlzVirtualOrganization plz_virtual_org_defaults(void){return (PlzVirtualOrganization){.home=PLZ_VAPP_HOME_ALL};}
size_t plz_virtual_app_count(void){return sizeof apps/sizeof apps[0];}
const PlzVirtualApp*plz_virtual_app_at(size_t i){return i<plz_virtual_app_count()?&apps[i]:NULL;}
const PlzVirtualApp*plz_virtual_app_find(PlzVirtualAppId id){for(size_t i=0;i<plz_virtual_app_count();i++)if(apps[i].id==id)return &apps[i];return NULL;}
bool plz_virtual_app_activate(PlzVirtualAppId id,bool recovery,PlzVirtualAppOpen open,void*ctx){
 const PlzVirtualApp*a=plz_virtual_app_find(id);return a&&!recovery&&open&&open(ctx,a->route);
}

/* Published virtual IDs retain their pin bits; new IDs append to the registry. Pin mask is
 * stable versioned metadata, not a physical file identity. */
unsigned plz_virtual_app_home_bit(PlzVirtualAppId id){for(size_t i=0;i<plz_virtual_app_count();i++)if(apps[i].id==id)return 1u<<(unsigned)i;return 0;}
static size_t app_index(PlzVirtualAppId id){for(size_t i=0;i<plz_virtual_app_count();i++)if(apps[i].id==id)return i;return SIZE_MAX;}
bool plz_virtual_org_favourite(const PlzVirtualOrganization*o,PlzVirtualAppId id){return o&&(o->favourites&plz_virtual_app_home_bit(id));}
uint32_t plz_virtual_org_folder(const PlzVirtualOrganization*o,PlzVirtualAppId id){size_t i=app_index(id);return o&&i<PLZ_VAPP_COUNT?o->folder[i]:0;}
bool plz_virtual_org_toggle_favourite(PlzVirtualOrganization*o,PlzVirtualAppId id){unsigned bit=plz_virtual_app_home_bit(id);if(!o||!bit)return false;o->favourites^=bit;return true;}
bool plz_virtual_org_pin(PlzVirtualOrganization*o,PlzVirtualAppId id,bool pinned){size_t i=app_index(id);if(!o||i>=PLZ_VAPP_COUNT)return false;unsigned bit=1u<<(unsigned)i;o->folder[i]=0;if(pinned)o->home|=bit;else o->home&=~bit;return true;}
bool plz_virtual_org_move(PlzVirtualOrganization*o,PlzVirtualAppId id,const PlzLibrary*l,uint32_t folder){size_t i=app_index(id);if(!o||!l||i>=PLZ_VAPP_COUNT||folder>=PLZ_FOLDER_AUTO_EMULATORS)return false;if(!folder)return plz_virtual_org_pin(o,id,true);
 bool found=false;for(size_t j=0;j<plz_folder_count(l);j++){const PlzFolder*f=plz_folder_at(l,j);if(f&&f->id==folder){found=true;break;}}if(!found)return false;
 o->folder[i]=folder;o->home&=~(1u<<(unsigned)i);return true;}
bool plz_virtual_org_folder_deleted(PlzVirtualOrganization*o,uint32_t folder){if(!o||!folder||folder>=PLZ_FOLDER_AUTO_EMULATORS)return false;bool changed=false;for(size_t i=0;i<PLZ_VAPP_COUNT;i++)if(o->folder[i]==folder){o->folder[i]=0;o->home|=1u<<(unsigned)i;changed=true;}return changed;}
size_t plz_virtual_org_folder_count(const PlzVirtualOrganization*o,uint32_t folder){if(!o||!folder)return 0;size_t n=0;for(size_t i=0;i<PLZ_VAPP_COUNT;i++)n+=o->folder[i]==folder;return n;}
static bool valid_org(const PlzVirtualOrganization*o){if(!o||((o->home|o->favourites)&~PLZ_VAPP_HOME_ALL))return false;for(size_t i=0;i<PLZ_VAPP_COUNT;i++)if(o->folder[i]>=PLZ_FOLDER_AUTO_EMULATORS||(o->folder[i]&&(o->home&(1u<<(unsigned)i))))return false;return true;}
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
#define VP_RECORD_BYTES 12u
#define VP_MAX_BYTES (16u+VP_RECORD_BYTES*PLZ_VAPP_COUNT)
static PlzReplaceState read_org(const char*path,PlzVirtualOrganization*out){
 struct stat st;if(plz_config_stat(path,&st))return errno==ENOENT?PLZ_REPLACE_MISSING:PLZ_REPLACE_IO;if(!S_ISREG(st.st_mode)||st.st_size<16||st.st_size>VP_MAX_BYTES)return PLZ_REPLACE_INVALID;
 FILE*f=fopen(path,"rb");if(!f)return PLZ_REPLACE_IO;unsigned char b[VP_MAX_BYTES]={0};size_t n=(size_t)st.st_size;bool ok=fread(b,1,n,f)==n&&fgetc(f)==EOF;bool io=ferror(f);if(fclose(f))io=true;
 if(io)return PLZ_REPLACE_IO;
 if(!ok||get32(b+n-4)!=crc32(b,n-4))return PLZ_REPLACE_INVALID;
 PlzVirtualOrganization o={0};bool legacy=n==16;
 if(n==16){unsigned bits=get32(b+8);bool old=!memcmp(b,"PLZVAPP1",8),v2=!memcmp(b,"PLZVAPP2",8),v3=!memcmp(b,"PLZVAPP3",8);if((!old&&!v2&&!v3)||(bits&~(old?3u:v2?15u:63u)))return PLZ_REPLACE_INVALID;o.home=bits;}
 else{uint32_t count=get32(b+8);if(memcmp(b,"PLZVAPP4",8)||!count||count>PLZ_VAPP_COUNT||n!=16u+VP_RECORD_BYTES*count)return PLZ_REPLACE_INVALID;
  legacy=count<PLZ_VAPP_COUNT;unsigned seen=0;for(size_t j=0;j<count;j++){size_t at=12+j*VP_RECORD_BYTES;size_t i=app_index(get32(b+at));uint32_t flags=get32(b+at+4);if(i>=PLZ_VAPP_COUNT||(flags&~3u)||(seen&(1u<<(unsigned)i)))return PLZ_REPLACE_INVALID;unsigned bit=1u<<(unsigned)i;seen|=bit;if(flags&1)o.home|=bit;if(flags&2)o.favourites|=bit;o.folder[i]=get32(b+at+8);}
 }
 if(!valid_org(&o))return PLZ_REPLACE_INVALID;
 /* Migrate earlier pin-only/all-only catalogs once, retaining folder and favourite metadata. */
 if(legacy)for(size_t i=0;i<PLZ_VAPP_COUNT;i++)if(!o.folder[i])o.home|=1u<<(unsigned)i;
 if(out)*out=o;
 return PLZ_REPLACE_VALID;
}
static PlzReplaceState validate(const char*p){return read_org(p,NULL);}
static PlzConfigResult translate(PlzReplaceState r){return r==PLZ_REPLACE_VALID?PLZ_CONFIG_OK:r==PLZ_REPLACE_MISSING?PLZ_CONFIG_MISSING:r==PLZ_REPLACE_INVALID?PLZ_CONFIG_INVALID:PLZ_CONFIG_IO;}
PlzConfigResult plz_virtual_org_load(const char*d,PlzVirtualOrganization*out){char p[VP_PATH],b[VP_PATH];if(!out||!make_path(p,d,VP_FILE)||!make_path(b,d,VP_FILE ".bak"))return PLZ_CONFIG_IO;
 PlzReplaceState a=read_org(p,out);if(a==PLZ_REPLACE_VALID)return PLZ_CONFIG_OK;if(a==PLZ_REPLACE_IO)return PLZ_CONFIG_IO;PlzReplaceState r=read_org(b,out);return r==PLZ_REPLACE_VALID?PLZ_CONFIG_BACKUP:translate(r==PLZ_REPLACE_MISSING?a:r);
}
PlzConfigResult plz_virtual_org_save(const char*d,const PlzVirtualOrganization*o){char p[VP_PATH],b[VP_PATH],t[VP_PATH],bad[VP_PATH];
 if(!valid_org(o)||!make_path(p,d,VP_FILE)||!make_path(b,d,VP_FILE ".bak")||!make_path(t,d,VP_FILE ".tmp")||!make_path(bad,d,VP_FILE ".corrupt"))return PLZ_CONFIG_INVALID;
 PlzReplaceState prep=plz_config_prepare(d,p,b,t,bad,validate);if(prep!=PLZ_REPLACE_VALID)return translate(prep);
 unsigned char data[VP_MAX_BYTES]={0};size_t n=VP_MAX_BYTES;
 memcpy(data,"PLZVAPP4",8);put32(data+8,PLZ_VAPP_COUNT);
 for(size_t i=0;i<PLZ_VAPP_COUNT;i++){size_t at=12+i*VP_RECORD_BYTES;unsigned bit=1u<<(unsigned)i;put32(data+at,apps[i].id);put32(data+at+4,(o->home&bit?1u:0u)|(o->favourites&bit?2u:0u));put32(data+at+8,o->folder[i]);}
 put32(data+n-4,crc32(data,n-4));
 FILE*f=fopen(t,"wbx");if(!f)return PLZ_CONFIG_IO;bool ok=fwrite(data,1,n,f)==n;if(ok&&fflush(f))ok=false;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;if(!ok){remove(t);return PLZ_CONFIG_IO;}return plz_config_commit(d,p,b,t,bad,validate)?PLZ_CONFIG_OK:PLZ_CONFIG_IO;
}
/* Compatibility API retains other organization metadata rather than dropping it. */
PlzConfigResult plz_virtual_home_load(const char*d,unsigned*mask){if(!mask)return PLZ_CONFIG_IO;PlzVirtualOrganization o={0};PlzConfigResult r=plz_virtual_org_load(d,&o);if(r==PLZ_CONFIG_OK||r==PLZ_CONFIG_BACKUP)*mask=o.home;return r;}
PlzConfigResult plz_virtual_home_save(const char*d,unsigned mask){if(mask&~PLZ_VAPP_HOME_ALL)return PLZ_CONFIG_INVALID;PlzVirtualOrganization o={0};PlzConfigResult r=plz_virtual_org_load(d,&o);if(r!=PLZ_CONFIG_OK&&r!=PLZ_CONFIG_BACKUP&&r!=PLZ_CONFIG_MISSING)return r;o.home=mask;return plz_virtual_org_save(d,&o);}
