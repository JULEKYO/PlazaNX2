/* SPDX-License-Identifier: ISC */
#include "library_view.h"
#include <string.h>
static int folded_compare(const char*a,const char*b){
 while(*a&&*b){unsigned char x=(unsigned char)*a++,y=(unsigned char)*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return x<y?-1:1;}
 return (*a!=0)-(*b!=0);
}
static bool folder_exists(const PlzLibrary*l,uint32_t id){for(size_t i=0;i<plz_folder_count(l);i++)if(plz_folder_at(l,i)->id==id)return true;return false;}
static bool include(const PlzLibraryView*v,const PlzEntry*e){
 if(!e)return false;
 if(v->kind==PLZ_VIEW_HIDDEN)return e->hidden;
 if(e->hidden)return false;
 switch(v->kind){
 case PLZ_VIEW_ALL:return true;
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
const PlzEntry *plz_library_view_entry(const PlzLibraryView*v,const PlzLibrary*l,size_t row){return v&&l&&v->kind!=PLZ_VIEW_FOLDERS&&row<v->count?plz_entry_at(l,v->index[row]):NULL;}
const PlzFolder *plz_library_view_folder(const PlzLibraryView*v,const PlzLibrary*l,size_t row){return v&&l&&v->kind==PLZ_VIEW_FOLDERS&&row<v->count?plz_folder_at(l,v->index[row]):NULL;}
static int compare(const PlzLibraryView*v,const PlzLibrary*l,size_t a,size_t b){
 int order;
 if(v->kind==PLZ_VIEW_FOLDERS){
  const PlzFolder*pa=plz_folder_at(l,a),*pb=plz_folder_at(l,b);if(v->sort==PLZ_SORT_DISCOVERY)return (pa->manual_order>pb->manual_order)-(pa->manual_order<pb->manual_order);order=folded_compare(pa->name,pb->name);
 }else{
  const PlzEntry*pa=plz_entry_at(l,a),*pb=plz_entry_at(l,b);
  if(v->sort==PLZ_SORT_DISCOVERY)return (pa->manual_order>pb->manual_order)-(pa->manual_order<pb->manual_order);
  if(v->sort==PLZ_SORT_RECENT&&pa->last_used!=pb->last_used)return pa->last_used>pb->last_used?-1:1;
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
 if(v->kind==PLZ_VIEW_FOLDERS){for(size_t i=0;i<plz_folder_count(l);i++)v->index[v->count++]=i;}
 else for(size_t i=0;i<plz_entry_count(l);i++)if(include(v,plz_entry_at(l,i)))v->index[v->count++]=i;
 {size_t temp[PLZ_LIBRARY_MAX];merge_sort(v,l,0,v->count,temp);}
 v->selected=v->count?(prior<v->count?prior:v->count-1):0;
 for(size_t i=0;i<v->count;i++)if(v->index[i]==prior_index){v->selected=i;break;}
 return true;
}
bool plz_library_view_select(PlzLibraryView*v,const PlzLibrary*l,PlzViewKind k,uint32_t folder){
 if(!v||!l||(unsigned)k>=PLZ_VIEW_COUNT||(k==PLZ_VIEW_FOLDER&&!folder_exists(l,folder)))return false;
 v->kind=k;v->folder=k==PLZ_VIEW_FOLDER?folder:0;v->selected=v->count=0;return plz_library_view_rebuild(v,l);
}
bool plz_library_view_sort(PlzLibraryView*v,const PlzLibrary*l,PlzSortMode s){if(!v||!l||(unsigned)s>=PLZ_SORT_COUNT)return false;v->sort=s;return plz_library_view_rebuild(v,l);}
bool plz_library_view_choose(PlzLibraryView*v,size_t row){if(!v||row>=v->count)return false;v->selected=row;return true;}
PlzResult plz_library_view_reorder(PlzLibraryView*v,PlzLibrary*l,int d){
 if(!v||!l||v->sort!=PLZ_SORT_DISCOVERY||!v->count||!d||v->selected>=v->count)return PLZ_INVALID;
 size_t a=v->selected;if((d<0&&!a)||(d>0&&a+1>=v->count))return PLZ_INVALID;
 size_t b=d<0?a-1:a+1;PlzResult r;
 if(v->kind==PLZ_VIEW_FOLDERS)r=plz_folder_swap_order(l,plz_library_view_folder(v,l,a)->id,plz_library_view_folder(v,l,b)->id);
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
