/* SPDX-License-Identifier: ISC */
#include "library_view.h"
#include <string.h>
static int folded_compare(const char*a,const char*b){
 while(*a&&*b){unsigned char x=(unsigned char)*a++,y=(unsigned char)*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return x<y?-1:1;}
 return (*a!=0)-(*b!=0);
}
/* Small UTF-8 fold for Latin names: case- and accent-insensitive matching.
   Polish Ł/ą/etc and composed/decomposed common Latin accents agree;
   other scripts compare as their original Unicode codepoints. */
static uint32_t next_fold(const unsigned char**p){
 const unsigned char*s=*p;unsigned char c=*s;if(!c)return 0;uint32_t x=c;unsigned need=0;
 if(c>=0xc2&&c<=0xdf){need=1;x=c&31u;}else if(c>=0xe0&&c<=0xef){need=2;x=c&15u;}else if(c>=0xf0&&c<=0xf4){need=3;x=c&7u;}
 if(need){unsigned i;for(i=1;i<=need;i++){if((s[i]&0xc0u)!=0x80u)break;x=(x<<6)|(s[i]&63u);}if(i<=need){*p=s+1;return 0xfffdu;}}
 else if(c>=128)x=0xfffdu;
 *p=s+need+1;
 if(x>=0x300u&&x<=0x36fu)return next_fold(p);
 if(x>='A'&&x<='Z')return x+32;
 switch(x){
 case 0x104:case 0x105:case 0xc0:case 0xc1:case 0xc2:case 0xc3:case 0xc4:case 0xc5:case 0xe0:case 0xe1:case 0xe2:case 0xe3:case 0xe4:case 0xe5:return 'a';
 case 0x106:case 0x107:case 0xc7:case 0xe7:return 'c';
 case 0x118:case 0x119:case 0xc8:case 0xc9:case 0xca:case 0xcb:case 0xe8:case 0xe9:case 0xea:case 0xeb:return 'e';
 case 0xcc:case 0xcd:case 0xce:case 0xcf:case 0xec:case 0xed:case 0xee:case 0xef:return 'i';
 case 0x141:case 0x142:return 'l';
 case 0x143:case 0x144:case 0xd1:case 0xf1:return 'n';
 case 0xd2:case 0xd3:case 0xd4:case 0xd5:case 0xd6:case 0xd8:case 0xf2:case 0xf3:case 0xf4:case 0xf5:case 0xf6:case 0xf8:return 'o';
 case 0x15a:case 0x15b:case 0x160:case 0x161:return 's';
 case 0xd9:case 0xda:case 0xdb:case 0xdc:case 0xf9:case 0xfa:case 0xfb:case 0xfc:return 'u';
 case 0xdd:case 0xfd:case 0xff:return 'y';
 case 0x179:case 0x17a:case 0x17b:case 0x17c:case 0x17d:case 0x17e:return 'z';
 default:return x;
 }
}
static int search_compare(const char*a,const char*b){const unsigned char*p=(const unsigned char*)a,*q=(const unsigned char*)b;for(;;){uint32_t x=next_fold(&p),y=next_fold(&q);if(x!=y)return x<y?-1:1;if(!x)return 0;}}
bool plz_search_matches(const char*name,const char*query){
 if(!name||!query)return false;
 const unsigned char*n=(const unsigned char*)name,*q=(const unsigned char*)query;
 if(!next_fold(&q))return true;
 while(*n){const unsigned char*a=n,*b=(const unsigned char*)query;uint32_t x,y;
  do{y=next_fold(&b);if(!y)return true;x=next_fold(&a);}while(x&&x==y);
  (void)next_fold(&n);
 }
 return false;
}
const char*plz_search_filter_name(PlzSearchFilter f){static const char*const names[]={"All","Homebrew","Games","Favourites","Recent activity","Recently added","Folders","Hidden"};return (unsigned)f<PLZ_SEARCH_FILTER_COUNT?names[f]:"All";}
static bool folder_exists(const PlzLibrary*l,uint32_t id){for(size_t i=0;i<plz_folder_count(l);i++)if(plz_folder_at(l,i)->id==id)return true;return false;}
#define AUTO_SW1 PLZ_FOLDER_AUTO_SWITCH1
#define AUTO_SW2 PLZ_FOLDER_AUTO_SWITCH2
#define AUTO_UNKNOWN PLZ_FOLDER_AUTO_UNKNOWN
#define AUTO_INDEX1 ((size_t)PLZ_FOLDER_MAX)
#define AUTO_INDEX2 ((size_t)PLZ_FOLDER_MAX+1u)
#define AUTO_INDEX_UNKNOWN ((size_t)PLZ_FOLDER_MAX+2u)
#define AUTO_EMULATORS PLZ_FOLDER_AUTO_EMULATORS
#define AUTO_INDEX_EMULATORS ((size_t)PLZ_FOLDER_MAX+3u)
#define HOME_FOLDER_BASE ((size_t)PLZ_LIBRARY_MAX)
#define VAPP_BASE (HOME_FOLDER_BASE+PLZ_FOLDER_MAX+4u)
static const PlzVirtualApp*virtual_at_index(size_t i){return i>=VAPP_BASE?plz_virtual_app_at(i-VAPP_BASE):NULL;}
const PlzVirtualApp*plz_library_view_virtual(const PlzLibraryView*v,size_t row){return v&&row<v->count?virtual_at_index(v->index[row]):NULL;}

void plz_library_view_virtual_org(PlzLibraryView*v,const PlzVirtualOrganization*o){if(!v||!o)return;v->virtual_home=o->home;v->virtual_favourites=o->favourites;memcpy(v->virtual_folders,o->folder,sizeof v->virtual_folders);}
PlzVirtualOrganization plz_library_view_virtual_state(const PlzLibraryView*v){PlzVirtualOrganization o={0};if(v){o.home=v->virtual_home;o.favourites=v->virtual_favourites;memcpy(o.folder,v->virtual_folders,sizeof o.folder);}return o;}
bool plz_library_view_virtual_favourite(const PlzLibraryView*v,PlzVirtualAppId id){return v&&(v->virtual_favourites&plz_virtual_app_home_bit(id));}
uint32_t plz_library_view_virtual_folder_id(const PlzLibraryView*v,PlzVirtualAppId id){PlzVirtualOrganization o=plz_library_view_virtual_state(v);return plz_virtual_org_folder(&o,id);}
bool plz_library_view_virtual_on_home(const PlzLibraryView*v,const PlzLibrary*l,PlzVirtualAppId id){if(!v||!plz_virtual_app_find(id))return false;uint32_t f=plz_library_view_virtual_folder_id(v,id);return (v->virtual_home&plz_virtual_app_home_bit(id))||(f&&!folder_exists(l,f));}
PlzResult plz_library_view_virtual_action(PlzLibraryView*v,const PlzLibrary*l,PlzVirtualAppId id,unsigned action,uint32_t folder){
 if(!v||!l||!v->virtual_enabled||!plz_virtual_app_find(id))return PLZ_INVALID;
 PlzVirtualOrganization o=plz_library_view_virtual_state(v);bool ok=false;
 switch(action){case PLZ_VIRTUAL_PIN:ok=plz_virtual_org_pin(&o,id,true);break;case PLZ_VIRTUAL_UNPIN:ok=plz_virtual_org_pin(&o,id,false);break;case PLZ_VIRTUAL_FAVOURITE:ok=plz_virtual_org_toggle_favourite(&o,id);break;case PLZ_VIRTUAL_MOVE:ok=plz_virtual_org_move(&o,id,l,folder);break;}
 if(!ok)return PLZ_INVALID;
 plz_library_view_virtual_org(v,&o);return plz_library_view_rebuild(v,l)?PLZ_OK:PLZ_INVALID;
}
static const PlzFolder automatic1={.id=AUTO_SW1,.name="Switch games",.color=0xc43b3b,.manual_order=0,.icon=1};
static const PlzFolder automatic2={.id=AUTO_SW2,.name="Switch 2 games",.color=0x488ba8,.manual_order=0,.icon=1};
static const PlzFolder automatic_unknown={.id=AUTO_UNKNOWN,.name="Unknown games",.color=0x6a757e,.manual_order=0,.icon=1};
static const PlzFolder automatic_emulators={.id=AUTO_EMULATORS,.name="Emulators",.color=0x5c75bb,.manual_order=0,.icon=1};
bool plz_library_view_is_emulator_folder(const PlzFolder*f){return f==&automatic_emulators;}
bool plz_library_view_is_auto_folder(uint32_t id){return id==AUTO_SW1||id==AUTO_SW2||id==AUTO_UNKNOWN||id==AUTO_EMULATORS;}
static const PlzFolder*folder_at_index(const PlzLibrary*l,size_t i){return i==AUTO_INDEX1?&automatic1:i==AUTO_INDEX2?&automatic2:i==AUTO_INDEX_UNKNOWN?&automatic_unknown:i==AUTO_INDEX_EMULATORS?&automatic_emulators:plz_folder_at(l,i);}
/* Keep the same path admission rules for both ordinary and search views.
   Search uses this once per candidate, before evaluating its two predicates. */
static bool admitted(const PlzEntry*e){
 if(!e||(e->kind==PLZ_ROM_SHORTCUT&&!e->on_home))return false;
 if(e->kind==PLZ_HOME_BREW&&(!plz_homebrew_path_allowed(e->path)||plz_homebrew_internal_component(e->path+6)))return false;
 if((e->kind==PLZ_NUP_INVENTORY||e->kind==PLZ_ARCHIVE_INVENTORY)&&!plz_inventory_path_allowed(e->path))return false;
 return true;
}
static bool include(const PlzLibraryView*v,const PlzEntry*e){
 if(!admitted(e))return false;
 if(v->kind==PLZ_VIEW_HIDDEN)return e->hidden;
 if(e->hidden)return false;
 switch(v->kind){
 case PLZ_VIEW_ALL:return true;
 case PLZ_VIEW_HOME:return (e->kind==PLZ_HOME_BREW||e->kind==PLZ_ROM_SHORTCUT)?e->folder==0:!e->content_only&&e->on_home;
 case PLZ_VIEW_HOMEBREW:return e->kind==PLZ_HOME_BREW;
 case PLZ_VIEW_GAMES:return (e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT);
 case PLZ_VIEW_SWITCH1:return (e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT)&&plz_entry_organization_platform(e)==PLZ_PLATFORM_SWITCH1;
 case PLZ_VIEW_SWITCH2:return (e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT)&&plz_entry_organization_platform(e)==PLZ_PLATFORM_SWITCH2;
 case PLZ_VIEW_UNKNOWN_GAMES:return (e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT)&&plz_entry_organization_platform(e)==PLZ_PLATFORM_UNKNOWN;
 case PLZ_VIEW_FAVOURITES:return e->favourite;
 case PLZ_VIEW_FOLDER:return e->folder==v->folder;
 default:return false;
 }
}
void plz_library_view_init(PlzLibraryView*v){if(v){memset(v,0,sizeof*v);v->kind=PLZ_VIEW_ALL;v->sort=PLZ_SORT_NAME_ASC;}}
const PlzEntry *plz_library_view_entry(const PlzLibraryView*v,const PlzLibrary*l,size_t row){return v&&l&&v->kind!=PLZ_VIEW_FOLDERS&&row<v->count&&v->index[row]<PLZ_LIBRARY_MAX?plz_entry_at(l,v->index[row]):NULL;}
const PlzFolder *plz_library_view_folder(const PlzLibraryView*v,const PlzLibrary*l,size_t row){if(!v||!l||row>=v->count||virtual_at_index(v->index[row]))return NULL;
 if(v->kind==PLZ_VIEW_FOLDERS)return folder_at_index(l,v->index[row]);
 return (v->kind==PLZ_VIEW_HOME||v->kind==PLZ_VIEW_SEARCH||v->kind==PLZ_VIEW_HIDDEN)&&v->index[row]>=HOME_FOLDER_BASE?folder_at_index(l,v->index[row]-HOME_FOLDER_BASE):NULL;}
/* Called only after admitted() succeeds. */
static bool search_entry_visible(const PlzEntry*e,PlzSearchFilter f){
 if(f==PLZ_SEARCH_HIDDEN)return e->hidden;
 if(e->hidden)return false;
 switch(f){case PLZ_SEARCH_ALL:case PLZ_SEARCH_ADDED:return true;case PLZ_SEARCH_HOMEBREW:return e->kind==PLZ_HOME_BREW;case PLZ_SEARCH_GAMES:return (e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT);case PLZ_SEARCH_FAVOURITES:return e->favourite;case PLZ_SEARCH_RECENT:return e->play_age_known||e->last_used!=0;default:return false;}
}
static bool search_has_folders(PlzSearchFilter f){return f==PLZ_SEARCH_ALL||f==PLZ_SEARCH_FOLDERS||f==PLZ_SEARCH_HIDDEN;}
static const char*search_name(const PlzLibrary*l,size_t i){const PlzVirtualApp*app=virtual_at_index(i);if(app)return app->title;if(i>=HOME_FOLDER_BASE){const PlzFolder*f=folder_at_index(l,i-HOME_FOLDER_BASE);return f?f->name:"";}const PlzEntry*e=plz_entry_at(l,i);return e?plz_entry_display_name(e):"";}
static int compare_search(const PlzLibraryView*v,const PlzLibrary*l,size_t a,size_t b){
 if(v->search_filter==PLZ_SEARCH_ADDED)return (a<b)-(a>b); /* immutable append/index order, not file timestamp */
 if(v->search_filter==PLZ_SEARCH_RECENT){const PlzEntry*pa=plz_entry_at(l,a),*pb=plz_entry_at(l,b);
  if(pa->play_age_known!=pb->play_age_known)return pa->play_age_known?-1:1;
  if(pa->play_age_known&&pa->play_age_minutes!=pb->play_age_minutes)return pa->play_age_minutes<pb->play_age_minutes?-1:1;
  if(!pa->play_age_known&&pa->last_used!=pb->last_used)return pa->last_used>pb->last_used?-1:1;
 }
 int c=search_compare(search_name(l,a),search_name(l,b));return c?c:(a>b)-(a<b);
}
static int compare(const PlzLibraryView*v,const PlzLibrary*l,size_t a,size_t b){
 int order;
 if(v->kind==PLZ_VIEW_SEARCH)return compare_search(v,l,a,b);
 const PlzVirtualApp*ap=virtual_at_index(a),*bp=virtual_at_index(b);
 if(ap||bp){
  bool fav_a=ap?plz_library_view_virtual_favourite(v,ap->id):a<HOME_FOLDER_BASE&&plz_entry_at(l,a)->favourite;
  bool fav_b=bp?plz_library_view_virtual_favourite(v,bp->id):b<HOME_FOLDER_BASE&&plz_entry_at(l,b)->favourite;
  if(v->kind==PLZ_VIEW_HOME){
   if(fav_a!=fav_b)return fav_a?-1:1;
   if(ap&&bp)return folded_compare(ap->title,bp->title);
   size_t other=ap?b:a;if(other>=HOME_FOLDER_BASE)return ap?1:-1;
   if(fav_a&&fav_b)return folded_compare(search_name(l,a),search_name(l,b));
   return ap?-1:1;
  }
  if(v->kind==PLZ_VIEW_FOLDER||v->kind==PLZ_VIEW_FAVOURITES){
   if(v->sort==PLZ_SORT_FAVOURITES&&fav_a!=fav_b)return fav_a?-1:1;
   int c=folded_compare(search_name(l,a),search_name(l,b));if(v->sort==PLZ_SORT_NAME_DESC)c=-c;return c?c:(a>b)-(a<b);
  }
  if(ap&&bp)return folded_compare(ap->title,bp->title);
  /* Universal All retains its existing physical-first ordering. */
  return ap?1:-1;
 }

 if(v->kind==PLZ_VIEW_HOME||v->kind==PLZ_VIEW_HIDDEN){
  bool af=a>=HOME_FOLDER_BASE,bf=b>=HOME_FOLDER_BASE;
  if(v->kind==PLZ_VIEW_HOME){
   const PlzEntry*ea=af?NULL:plz_entry_at(l,a),*eb=bf?NULL:plz_entry_at(l,b);
   int ar=af?1:ea->favourite?0:ea->kind==PLZ_HOME_BREW?2:3;
   int br=bf?1:eb->favourite?0:eb->kind==PLZ_HOME_BREW?2:3;
   if(ar!=br)return ar<br?-1:1;
  }
  if(af!=bf)return af?-1:1;
  if(af){
   size_t ai=a-HOME_FOLDER_BASE,bi=b-HOME_FOLDER_BASE;
   if(ai>=AUTO_INDEX1||bi>=AUTO_INDEX1){if(ai>=AUTO_INDEX1&&bi>=AUTO_INDEX1)return (ai>bi)-(ai<bi);return ai>=AUTO_INDEX1?-1:1;}
   const PlzFolder*pa=folder_at_index(l,ai),*pb=folder_at_index(l,bi);order=(pa->manual_order>pb->manual_order)-(pa->manual_order<pb->manual_order);
  }else{
   const PlzEntry*pa=plz_entry_at(l,a),*pb=plz_entry_at(l,b);
   bool ah=pa->kind==PLZ_HOME_BREW,bh=pb->kind==PLZ_HOME_BREW;if(ah!=bh)return ah?-1:1;
   if(pa->favourite!=pb->favourite)return pa->favourite?-1:1;
   if(v->kind==PLZ_VIEW_HOME&&!ah&&!bh){
    if(pa->play_age_known!=pb->play_age_known)return pa->play_age_known?-1:1;
    if(pa->play_age_known&&pa->play_age_minutes!=pb->play_age_minutes)return pa->play_age_minutes<pb->play_age_minutes?-1:1;
    if(!pa->play_age_known&&pa->last_used!=pb->last_used)return pa->last_used>pb->last_used?-1:1;
   }
   order=folded_compare(plz_entry_display_name(pa),plz_entry_display_name(pb));if(!order)order=folded_compare(pa->path,pb->path);
  }
  return order?order:(a>b)-(a<b);
 }
 if(v->kind==PLZ_VIEW_FOLDERS){
  const PlzFolder*pa=folder_at_index(l,a),*pb=folder_at_index(l,b);if(a>=AUTO_INDEX1||b>=AUTO_INDEX1){if(a>=AUTO_INDEX1&&b>=AUTO_INDEX1)return (a>b)-(a<b);return a>=AUTO_INDEX1?-1:1;}if(v->sort==PLZ_SORT_DISCOVERY)return (pa->manual_order>pb->manual_order)-(pa->manual_order<pb->manual_order);order=folded_compare(pa->name,pb->name);
 }else{
  const PlzEntry*pa=plz_entry_at(l,a),*pb=plz_entry_at(l,b);
  if(v->sort==PLZ_SORT_DISCOVERY)return (pa->manual_order>pb->manual_order)-(pa->manual_order<pb->manual_order);
  if(v->sort==PLZ_SORT_CATEGORY){bool ah=pa->kind==PLZ_HOME_BREW,bh=pb->kind==PLZ_HOME_BREW;if(ah!=bh)return ah?-1:1;if(ah&&pa->favourite!=pb->favourite)return pa->favourite?-1:1;}
  if(v->sort==PLZ_SORT_RECENT||(v->sort==PLZ_SORT_CATEGORY&&pa->kind!=PLZ_HOME_BREW&&pb->kind!=PLZ_HOME_BREW)){
    if(pa->play_age_known!=pb->play_age_known)return pa->play_age_known?-1:1;
    if(pa->play_age_known&&pa->play_age_minutes!=pb->play_age_minutes)return pa->play_age_minutes<pb->play_age_minutes?-1:1;
    if(!pa->play_age_known&&pa->last_used!=pb->last_used)return pa->last_used>pb->last_used?-1:1;
  }
  if(v->sort==PLZ_SORT_CATEGORY&&pa->kind!=pb->kind)return pa->kind<pb->kind?-1:1;
  if(v->sort==PLZ_SORT_CATEGORY&&plz_entry_organization_platform(pa)!=plz_entry_organization_platform(pb))return plz_entry_organization_platform(pa)<plz_entry_organization_platform(pb)?-1:1;
  if(v->sort==PLZ_SORT_FAVOURITES&&pa->favourite!=pb->favourite)return pa->favourite?-1:1;
  order=folded_compare(plz_entry_display_name(pa),plz_entry_display_name(pb));if(!order)order=folded_compare(pa->path,pb->path);
 }
 if(v->sort==PLZ_SORT_NAME_DESC)order=-order;
 return order?order:(a>b)-(a<b);
}
static void merge_sort(PlzLibraryView*v,const PlzLibrary*l,size_t lo,size_t hi,size_t*temp){
 if(hi-lo<2)return;
 size_t mid=lo+(hi-lo)/2;merge_sort(v,l,lo,mid,temp);merge_sort(v,l,mid,hi,temp);
 size_t a=lo,b=mid,k=lo;while(a<mid&&b<hi){if(compare(v,l,v->index[a],v->index[b])<=0)temp[k++]=v->index[a++];else temp[k++]=v->index[b++];}
 while(a<mid)temp[k++]=v->index[a++];
 while(b<hi)temp[k++]=v->index[b++];
 memcpy(v->index+lo,temp+lo,(hi-lo)*sizeof(size_t));
}
bool plz_library_view_rebuild(PlzLibraryView*v,const PlzLibrary*l){
 if(!v||!l||(unsigned)v->kind>=PLZ_VIEW_COUNT||(unsigned)v->sort>=PLZ_SORT_COUNT)return false;
 if(v->kind==PLZ_VIEW_FOLDER&&!folder_exists(l,v->folder))return false;
 size_t prior=v->selected,prior_index=SIZE_MAX;
 if(prior<v->count)prior_index=v->index[prior];
 v->count=0;
 if(v->kind==PLZ_VIEW_SEARCH){
  v->search_total=v->search_apps=v->search_folders=0;bool sw1=false,sw2=false,unknown=false;
  bool shown_folders=search_has_folders(v->search_filter)&&v->search_filter!=PLZ_SEARCH_HIDDEN;
  for(size_t i=0;i<plz_entry_count(l);i++){const PlzEntry*e=plz_entry_at(l,i);
   if(!admitted(e))continue;
   if(shown_folders&&!e->hidden&&e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT){PlzGamePlatform platform=plz_entry_organization_platform(e);sw1|=platform==PLZ_PLATFORM_SWITCH1;sw2|=platform==PLZ_PLATFORM_SWITCH2;unknown|=platform==PLZ_PLATFORM_UNKNOWN;}
   if(!search_entry_visible(e,v->search_filter))continue;
   v->search_total++;
   const char*display=plz_entry_display_name(e);
   if(plz_search_matches(e->name,v->query)||(display!=e->name&&plz_search_matches(display,v->query))){v->index[v->count++]=i;v->search_apps++;}
  }
  if(search_has_folders(v->search_filter)){
   size_t folders[PLZ_FOLDER_MAX+3],n=0;bool hidden=v->search_filter==PLZ_SEARCH_HIDDEN;
   for(size_t i=0;i<plz_folder_count(l);i++)if(plz_folder_at(l,i)->hidden==hidden)folders[n++]=i;
   if(!hidden&&sw1&&!folder_exists(l,AUTO_SW1))folders[n++]=AUTO_INDEX1;
   if(!hidden&&sw2&&!folder_exists(l,AUTO_SW2))folders[n++]=AUTO_INDEX2;
   if(!hidden&&unknown&&!folder_exists(l,AUTO_UNKNOWN))folders[n++]=AUTO_INDEX_UNKNOWN;
   v->search_total+=n;for(size_t i=0;i<n;i++){const PlzFolder*f=folder_at_index(l,folders[i]);if(f&&plz_search_matches(f->name,v->query)){v->index[v->count++]=HOME_FOLDER_BASE+folders[i];v->search_folders++;}}
  }
 }else if(v->kind==PLZ_VIEW_FOLDERS||v->kind==PLZ_VIEW_HOME){
  bool sw1=false,sw2=false,unknown=false;size_t base=v->kind==PLZ_VIEW_HOME?HOME_FOLDER_BASE:0;for(size_t i=0;i<plz_entry_count(l);i++){
   const PlzEntry*e=plz_entry_at(l,i);if(!e||e->hidden||(e->kind==PLZ_HOME_BREW||e->kind==PLZ_ROM_SHORTCUT))continue;
   if((e->kind==PLZ_ARCHIVE_INVENTORY||e->kind==PLZ_NUP_INVENTORY)&&!plz_inventory_path_allowed(e->path))continue;
   PlzGamePlatform platform=plz_entry_organization_platform(e);sw1|=platform==PLZ_PLATFORM_SWITCH1;sw2|=platform==PLZ_PLATFORM_SWITCH2;unknown|=platform==PLZ_PLATFORM_UNKNOWN;
  }
  if(sw1&&!folder_exists(l,AUTO_SW1))v->index[v->count++]=base+AUTO_INDEX1;
  if(sw2&&!folder_exists(l,AUTO_SW2))v->index[v->count++]=base+AUTO_INDEX2;
  if(base&&unknown&&!folder_exists(l,AUTO_UNKNOWN))v->index[v->count++]=base+AUTO_INDEX_UNKNOWN;
  if(base&&v->home_emulators&&!folder_exists(l,AUTO_EMULATORS))v->index[v->count++]=base+AUTO_INDEX_EMULATORS;
  for(size_t i=0;i<plz_folder_count(l);i++)if(!base||!plz_folder_at(l,i)->hidden)v->index[v->count++]=base+i;
 }
 if(v->kind==PLZ_VIEW_HIDDEN)for(size_t i=0;i<plz_folder_count(l);i++)if(plz_folder_at(l,i)->hidden)v->index[v->count++]=HOME_FOLDER_BASE+i;
 if(v->kind!=PLZ_VIEW_FOLDERS&&v->kind!=PLZ_VIEW_SEARCH)for(size_t i=0;i<plz_entry_count(l);i++)if(include(v,plz_entry_at(l,i)))v->index[v->count++]=i;
 if(v->virtual_enabled)for(size_t i=0;i<plz_virtual_app_count();i++){const PlzVirtualApp*app=plz_virtual_app_at(i);
  bool favourite=plz_library_view_virtual_favourite(v,app->id);uint32_t folder=plz_library_view_virtual_folder_id(v,app->id);
  if(v->kind==PLZ_VIEW_ALL||(v->kind==PLZ_VIEW_HOME&&plz_library_view_virtual_on_home(v,l,app->id))||(v->kind==PLZ_VIEW_FAVOURITES&&favourite)||(v->kind==PLZ_VIEW_FOLDER&&folder==v->folder))v->index[v->count++]=VAPP_BASE+i;
  else if(v->kind==PLZ_VIEW_SEARCH&&(v->search_filter==PLZ_SEARCH_ALL||(v->search_filter==PLZ_SEARCH_FAVOURITES&&favourite))){v->search_total++;if(plz_search_matches(app->title,v->query)){v->index[v->count++]=VAPP_BASE+i;v->search_apps++;}}
 }
 {size_t temp[PLZ_VIEW_MAX];merge_sort(v,l,0,v->count,temp);}
 v->selected=v->count?(prior<v->count?prior:v->count-1):0;
 for(size_t i=0;i<v->count;i++)if(v->index[i]==prior_index){v->selected=i;break;}
 return true;
}
bool plz_library_view_select(PlzLibraryView*v,const PlzLibrary*l,PlzViewKind k,uint32_t folder){
 if(!v||!l||(unsigned)k>=PLZ_VIEW_COUNT||(k==PLZ_VIEW_FOLDER&&!folder_exists(l,folder)))return false;
 if(v->scoped_sort)v->sort=v->restore_sort;
 v->scoped_sort=false;v->home_origin=false;v->kind=k;v->generated_folder=false;v->folder=k==PLZ_VIEW_FOLDER?folder:0;
 if(k==PLZ_VIEW_HOMEBREW||k==PLZ_VIEW_GAMES||k==PLZ_VIEW_SWITCH1||k==PLZ_VIEW_SWITCH2||k==PLZ_VIEW_UNKNOWN_GAMES){
  v->restore_sort=v->sort;v->scoped_sort=true;
  v->sort=k==PLZ_VIEW_HOMEBREW?(v->homebrew_sort_known?v->homebrew_sort:PLZ_SORT_FAVOURITES):PLZ_SORT_RECENT;
 }
 v->selected=v->count=0;return plz_library_view_rebuild(v,l);
}
bool plz_library_view_open_folder(PlzLibraryView*v,const PlzLibrary*l,uint32_t id){
 if(!v||!l)return false;
 bool from_home=v->kind==PLZ_VIEW_HOME;
 if(folder_exists(l,id)){bool opened=plz_library_view_select(v,l,PLZ_VIEW_FOLDER,id);if(opened)v->home_origin=from_home;return opened;}
 if(id==AUTO_EMULATORS||!plz_library_view_is_auto_folder(id))return false;
 if(!plz_library_view_select(v,l,id==AUTO_SW1?PLZ_VIEW_SWITCH1:id==AUTO_SW2?PLZ_VIEW_SWITCH2:PLZ_VIEW_UNKNOWN_GAMES,0))return false;
 v->generated_folder=true;v->home_origin=from_home;return true;
}
bool plz_library_view_sort(PlzLibraryView*v,const PlzLibrary*l,PlzSortMode s){if(!v||!l||(unsigned)s>=PLZ_SORT_COUNT)return false;if((v->kind==PLZ_VIEW_HOME||v->kind==PLZ_VIEW_SEARCH))return false;v->sort=s;if(v->kind==PLZ_VIEW_HOMEBREW){v->homebrew_sort_known=true;v->homebrew_sort=s;}return plz_library_view_rebuild(v,l);}
bool plz_library_view_search(PlzLibraryView*v,const PlzLibrary*l,const char*query,PlzSearchFilter filter){
 if(!v||!l||!query||(unsigned)filter>=PLZ_SEARCH_FILTER_COUNT)return false;
 size_t n=0;while(n<PLZ_SEARCH_QUERY_CAP&&query[n])n++;if(n>=PLZ_SEARCH_QUERY_CAP)return false;
 char clean[PLZ_SEARCH_QUERY_CAP];plz_display_text(clean,sizeof clean,query,n);
 if(v->kind!=PLZ_VIEW_SEARCH){if(v->scoped_sort)v->sort=v->restore_sort;v->scoped_sort=false;v->kind=PLZ_VIEW_SEARCH;v->folder=0;v->generated_folder=false;v->home_origin=false;v->selected=v->count=0;}
 if(strcmp(v->query,clean)||v->search_filter!=filter)v->selected=v->count=0;
 strcpy(v->query,clean);v->search_filter=filter;return plz_library_view_rebuild(v,l);
}
bool plz_library_view_jump(PlzLibraryView*v,const PlzLibrary*l,char letter){
 if(!v||!l||!v->count)return false;
 unsigned char x=(unsigned char)letter;if(x>='A'&&x<='Z')x=(unsigned char)(x+32);if(x!='#'&&(x<'a'||x>'z'))return false;
 for(size_t i=0;i<v->count;i++){const PlzVirtualApp*app=plz_library_view_virtual(v,i);const char*n=app?app->title:v->kind==PLZ_VIEW_SEARCH?search_name(l,v->index[i]):plz_library_view_entry(v,l,i)?plz_entry_display_name(plz_library_view_entry(v,l,i)):plz_library_view_folder(v,l,i)?plz_library_view_folder(v,l,i)->name:"";const unsigned char*p=(const unsigned char*)n;uint32_t ch=next_fold(&p);if((x=='#'&&(ch<'a'||ch>'z'))||ch==x){v->selected=i;return true;}}
 return false;
}
bool plz_library_view_choose(PlzLibraryView*v,size_t row){if(!v||row>=v->count)return false;v->selected=row;return true;}
PlzResult plz_library_view_reorder(PlzLibraryView*v,PlzLibrary*l,int d){
 if(!v||!l||(v->kind==PLZ_VIEW_HOME||v->kind==PLZ_VIEW_SEARCH||v->kind==PLZ_VIEW_HIDDEN)||v->sort!=PLZ_SORT_DISCOVERY||!v->count||!d||v->selected>=v->count)return PLZ_INVALID;
 size_t a=v->selected;if((d<0&&!a)||(d>0&&a+1>=v->count))return PLZ_INVALID;
 size_t b=d<0?a-1:a+1;PlzResult r;
 if(v->kind==PLZ_VIEW_FOLDERS){if(v->index[a]>=AUTO_INDEX1||v->index[b]>=AUTO_INDEX1)return PLZ_INVALID;r=plz_folder_swap_order(l,plz_library_view_folder(v,l,a)->id,plz_library_view_folder(v,l,b)->id);}
 else{const PlzEntry*ea=plz_library_view_entry(v,l,a),*eb=plz_library_view_entry(v,l,b);if(!ea||!eb)return PLZ_INVALID;r=plz_entry_swap_order(l,ea->path,eb->path);}
 if(r==PLZ_OK)plz_library_view_rebuild(v,l);
 return r;
}
PlzResult plz_library_view_toggle_favourite(PlzLibraryView*v,PlzLibrary*l){
 const PlzEntry*e=v?plz_library_view_entry(v,l,v->selected):NULL;if(!e)return PLZ_NOT_FOUND;
 PlzResult r=plz_entry_favourite(l,e->path,!e->favourite);if(r==PLZ_OK)plz_library_view_rebuild(v,l);return r;
}
PlzResult plz_library_view_toggle_hidden(PlzLibraryView*v,PlzLibrary*l){
 const PlzEntry*e=v?plz_library_view_entry(v,l,v->selected):NULL;
 const PlzFolder*f=v?plz_library_view_folder(v,l,v->selected):NULL;
 PlzResult r=e?plz_entry_hidden(l,e->path,!e->hidden):f?plz_folder_hidden(l,f->id,!f->hidden):PLZ_NOT_FOUND;
 if(r==PLZ_OK)plz_library_view_rebuild(v,l);
 return r;
}
PlzResult plz_library_view_move_to_folder(PlzLibraryView*v,PlzLibrary*l,uint32_t folder){
 const PlzEntry*e=v?plz_library_view_entry(v,l,v->selected):NULL;if(!e)return PLZ_NOT_FOUND;
 const char*ids[]={e->path};PlzResult r=plz_entries_move_to_folder(l,ids,1,folder);if(r==PLZ_OK)plz_library_view_rebuild(v,l);return r;
}
