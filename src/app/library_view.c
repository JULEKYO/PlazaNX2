/* SPDX-License-Identifier: ISC */
#include "library_view.h"
#include <string.h>
static int folded_compare(const char*a,const char*b){
 while(*a&&*b){unsigned char x=(unsigned char)*a++,y=(unsigned char)*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return x<y?-1:1;}
 return (*a!=0)-(*b!=0);
}
static bool folder_exists(const PlzLibrary*l,uint32_t id){for(size_t i=0;i<plz_folder_count(l);i++)if(plz_folder_at(l,i)->id==id)return true;return false;}
#define AUTO_SW1 UINT32_MAX
#define AUTO_SW2 (UINT32_MAX-1u)
#define AUTO_UNKNOWN (UINT32_MAX-2u)
#define AUTO_INDEX1 ((size_t)PLZ_FOLDER_MAX)
#define AUTO_INDEX2 ((size_t)PLZ_FOLDER_MAX+1u)
#define AUTO_INDEX_UNKNOWN ((size_t)PLZ_FOLDER_MAX+2u)
#define HOME_FOLDER_BASE ((size_t)PLZ_LIBRARY_MAX)
static const PlzFolder automatic1={.id=AUTO_SW1,.name="Switch games",.color=0xc43b3b,.manual_order=0,.icon=1};
static const PlzFolder automatic2={.id=AUTO_SW2,.name="Switch 2 games",.color=0x488ba8,.manual_order=0,.icon=1};
static const PlzFolder automatic_unknown={.id=AUTO_UNKNOWN,.name="Unknown games",.color=0x6a757e,.manual_order=0,.icon=1};
bool plz_library_view_is_auto_folder(uint32_t id){return id==AUTO_SW1||id==AUTO_SW2||id==AUTO_UNKNOWN;}
static const PlzFolder*folder_at_index(const PlzLibrary*l,size_t i){return i==AUTO_INDEX1?&automatic1:i==AUTO_INDEX2?&automatic2:i==AUTO_INDEX_UNKNOWN?&automatic_unknown:plz_folder_at(l,i);}
static bool include(const PlzLibraryView*v,const PlzEntry*e){
 if(!e)return false;
 if((e->kind==PLZ_NUP_INVENTORY||e->kind==PLZ_ARCHIVE_INVENTORY)&&!plz_inventory_path_allowed(e->path))return false;
 if(v->kind==PLZ_VIEW_HIDDEN)return e->hidden;
 if(e->hidden)return false;
 switch(v->kind){
 case PLZ_VIEW_ALL:return true;
 case PLZ_VIEW_HOME:return e->kind==PLZ_HOME_BREW?e->folder==0:!e->content_only&&e->on_home;
 case PLZ_VIEW_HOMEBREW:return e->kind==PLZ_HOME_BREW;
 case PLZ_VIEW_GAMES:return e->kind!=PLZ_HOME_BREW;
 case PLZ_VIEW_SWITCH1:return e->kind!=PLZ_HOME_BREW&&e->platform==PLZ_PLATFORM_SWITCH1;
 case PLZ_VIEW_SWITCH2:return e->kind!=PLZ_HOME_BREW&&e->platform==PLZ_PLATFORM_SWITCH2;
 case PLZ_VIEW_UNKNOWN_GAMES:return e->kind!=PLZ_HOME_BREW&&e->platform==PLZ_PLATFORM_UNKNOWN;
 case PLZ_VIEW_FAVOURITES:return e->favourite;
 case PLZ_VIEW_FOLDER:return e->folder==v->folder;
 default:return false;
 }
}
void plz_library_view_init(PlzLibraryView*v){if(v){memset(v,0,sizeof*v);v->kind=PLZ_VIEW_ALL;v->sort=PLZ_SORT_NAME_ASC;}}
const PlzEntry *plz_library_view_entry(const PlzLibraryView*v,const PlzLibrary*l,size_t row){return v&&l&&v->kind!=PLZ_VIEW_FOLDERS&&row<v->count&&v->index[row]<PLZ_LIBRARY_MAX?plz_entry_at(l,v->index[row]):NULL;}
const PlzFolder *plz_library_view_folder(const PlzLibraryView*v,const PlzLibrary*l,size_t row){if(!v||!l||row>=v->count)return NULL;
 if(v->kind==PLZ_VIEW_FOLDERS)return folder_at_index(l,v->index[row]);
 return v->kind==PLZ_VIEW_HOME&&v->index[row]>=HOME_FOLDER_BASE?folder_at_index(l,v->index[row]-HOME_FOLDER_BASE):NULL;}
static int compare(const PlzLibraryView*v,const PlzLibrary*l,size_t a,size_t b){
 int order;
 if(v->kind==PLZ_VIEW_HOME){
  bool af=a>=HOME_FOLDER_BASE,bf=b>=HOME_FOLDER_BASE;if(af!=bf)return af?-1:1;
  if(af){
   size_t ai=a-HOME_FOLDER_BASE,bi=b-HOME_FOLDER_BASE;
   if(ai>=AUTO_INDEX1||bi>=AUTO_INDEX1){if(ai>=AUTO_INDEX1&&bi>=AUTO_INDEX1)return (ai>bi)-(ai<bi);return ai>=AUTO_INDEX1?-1:1;}
   const PlzFolder*pa=folder_at_index(l,ai),*pb=folder_at_index(l,bi);order=folded_compare(pa->name,pb->name);
  }else{
   const PlzEntry*pa=plz_entry_at(l,a),*pb=plz_entry_at(l,b);
   bool ah=pa->kind==PLZ_HOME_BREW,bh=pb->kind==PLZ_HOME_BREW;if(ah!=bh)return ah?-1:1;
   if(pa->favourite!=pb->favourite)return pa->favourite?-1:1;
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
  if(v->sort==PLZ_SORT_CATEGORY&&pa->platform!=pb->platform)return pa->platform<pb->platform?-1:1;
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
 if(v->kind==PLZ_VIEW_FOLDERS||v->kind==PLZ_VIEW_HOME){
  bool sw1=false,sw2=false,unknown=false;size_t base=v->kind==PLZ_VIEW_HOME?HOME_FOLDER_BASE:0;for(size_t i=0;i<plz_entry_count(l);i++){
   const PlzEntry*e=plz_entry_at(l,i);if(!e||e->hidden||e->kind==PLZ_HOME_BREW)continue;
   if((e->kind==PLZ_ARCHIVE_INVENTORY||e->kind==PLZ_NUP_INVENTORY)&&!plz_inventory_path_allowed(e->path))continue;
   sw1|=e->platform==PLZ_PLATFORM_SWITCH1;sw2|=e->platform==PLZ_PLATFORM_SWITCH2;unknown|=e->platform==PLZ_PLATFORM_UNKNOWN;
  }
  if(sw1&&!folder_exists(l,AUTO_SW1))v->index[v->count++]=base+AUTO_INDEX1;
  if(sw2&&!folder_exists(l,AUTO_SW2))v->index[v->count++]=base+AUTO_INDEX2;
  if(base&&unknown&&!folder_exists(l,AUTO_UNKNOWN))v->index[v->count++]=base+AUTO_INDEX_UNKNOWN;
  for(size_t i=0;i<plz_folder_count(l);i++)v->index[v->count++]=base+i;
 }
 if(v->kind!=PLZ_VIEW_FOLDERS)for(size_t i=0;i<plz_entry_count(l);i++)if(include(v,plz_entry_at(l,i)))v->index[v->count++]=i;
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
 if(!plz_library_view_is_auto_folder(id))return false;
 if(!plz_library_view_select(v,l,id==AUTO_SW1?PLZ_VIEW_SWITCH1:id==AUTO_SW2?PLZ_VIEW_SWITCH2:PLZ_VIEW_UNKNOWN_GAMES,0))return false;
 v->generated_folder=true;v->home_origin=from_home;return true;
}
bool plz_library_view_sort(PlzLibraryView*v,const PlzLibrary*l,PlzSortMode s){if(!v||!l||(unsigned)s>=PLZ_SORT_COUNT)return false;if(v->kind==PLZ_VIEW_HOME)return false;v->sort=s;if(v->kind==PLZ_VIEW_HOMEBREW){v->homebrew_sort_known=true;v->homebrew_sort=s;}return plz_library_view_rebuild(v,l);}
bool plz_library_view_choose(PlzLibraryView*v,size_t row){if(!v||row>=v->count)return false;v->selected=row;return true;}
PlzResult plz_library_view_reorder(PlzLibraryView*v,PlzLibrary*l,int d){
 if(!v||!l||v->kind==PLZ_VIEW_HOME||v->sort!=PLZ_SORT_DISCOVERY||!v->count||!d||v->selected>=v->count)return PLZ_INVALID;
 size_t a=v->selected;if((d<0&&!a)||(d>0&&a+1>=v->count))return PLZ_INVALID;
 size_t b=d<0?a-1:a+1;PlzResult r;
 if(v->kind==PLZ_VIEW_FOLDERS){if(v->index[a]>=AUTO_INDEX1||v->index[b]>=AUTO_INDEX1)return PLZ_INVALID;r=plz_folder_swap_order(l,plz_library_view_folder(v,l,a)->id,plz_library_view_folder(v,l,b)->id);}
 else r=plz_entry_swap_order(l,plz_library_view_entry(v,l,a)->path,plz_library_view_entry(v,l,b)->path);
 if(r==PLZ_OK)plz_library_view_rebuild(v,l);
 return r;
}
PlzResult plz_library_view_toggle_favourite(PlzLibraryView*v,PlzLibrary*l){
 const PlzEntry*e=v?plz_library_view_entry(v,l,v->selected):NULL;if(!e)return PLZ_NOT_FOUND;
 PlzResult r=plz_entry_favourite(l,e->path,!e->favourite);if(r==PLZ_OK)plz_library_view_rebuild(v,l);return r;
}
PlzResult plz_library_view_toggle_hidden(PlzLibraryView*v,PlzLibrary*l){
 const PlzEntry*e=v?plz_library_view_entry(v,l,v->selected):NULL;if(!e)return PLZ_NOT_FOUND;
 PlzResult r=plz_entry_hidden(l,e->path,!e->hidden);if(r==PLZ_OK)plz_library_view_rebuild(v,l);return r;
}
PlzResult plz_library_view_move_to_folder(PlzLibraryView*v,PlzLibrary*l,uint32_t folder){
 const PlzEntry*e=v?plz_library_view_entry(v,l,v->selected):NULL;if(!e)return PLZ_NOT_FOUND;
 PlzResult r=plz_entry_folder(l,e->path,folder);if(r==PLZ_OK)plz_library_view_rebuild(v,l);return r;
}
