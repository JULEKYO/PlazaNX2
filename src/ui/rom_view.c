/* SPDX-License-Identifier: ISC */
#include "rom_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RV_ROWS 7u
#define RV_APPS 8u
#define RV_GRID 6u
#define RV_GRID_COLS 3u
#define RV_ALL (-1)
#define RV_FAV (-2)
#define RV_PIN (-3)
#define RV_UNCERTAIN (-4)
typedef struct {int key;size_t count;} Category;
typedef struct {const PlzRomEntry*e;bool favourite;} Row;
struct PlzRomView{
    PlzRomCatalog*catalog;PlzRomPreferences*prefs;
    bool folders,grid,category_touched,alphabetical;
    Category categories[PLZ_ROM_SYSTEM_COUNT+4];
    size_t category_count,category_selected,selected,count,capacity;
    Row*rows;char query[PLZ_ROM_TITLE_CAP],active_id[PLZ_ROM_ID_CAP];
    int category;PlzRomScanState scan;PlzRomStats progress;char notice[160];
};
static unsigned char fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+32):c;}
static int title_cmp(const char*a,const char*b){while(*a&&*b&&fold((unsigned char)*a)==fold((unsigned char)*b)){a++;b++;}return (int)fold((unsigned char)*a)-(int)fold((unsigned char)*b);}
static bool contains(const char*s,const char*q){if(!*q)return true;for(;*s;s++){const char*a=s,*b=q;while(*a&&*b&&fold((unsigned char)*a)==fold((unsigned char)*b)){a++;b++;}if(!*b)return true;}return false;}
static int row_cmp_alpha(const void*a,const void*b){const Row*x=a,*y=b;int n=title_cmp(x->e->title,y->e->title);return n?n:strcmp(x->e->id,y->e->id);}
static int row_cmp(const void*a,const void*b){const Row*x=a,*y=b;if(x->favourite!=y->favourite)return x->favourite?-1:1;return row_cmp_alpha(a,b);}
static void resort_rows(PlzRomView*v){
    if(v->count>1)qsort(v->rows,v->count,sizeof *v->rows,v->alphabetical?row_cmp_alpha:row_cmp);
    if(v->selected>=v->count)v->selected=v->count?v->count-1:0;
    if(v->active_id[0])for(size_t i=0;i<v->count;i++)if(!strcmp(v->active_id,v->rows[i].e->id)){v->selected=i;break;}
    if(v->count)memcpy(v->active_id,v->rows[v->selected].e->id,sizeof v->active_id);else v->active_id[0]=0;
}
static const char*category_name(int key){switch(key){case RV_ALL:return "All recognized ROMs";case RV_FAV:return "Favorites";case RV_PIN:return "Pinned ROMs";case RV_UNCERTAIN:return "Needs identification";default:return plz_rom_system_name((PlzRomSystem)key);}}
static const char*status_name(PlzRomStatus s){switch(s){case PLZ_ROM_RECOGNIZED:return "Header recognized";case PLZ_ROM_AMBIGUOUS:return "Unidentified";case PLZ_ROM_MALFORMED:return "Invalid header";default:return "Unreadable";}}
static bool in_group(const PlzRomView*v,const PlzRomEntry*e,const PlzRomPreference*p){
    if(v->category==RV_FAV)return p&&p->favourite;
    if(v->category==RV_PIN)return p&&p->pinned;
    if(v->category==RV_UNCERTAIN)return e->status!=PLZ_ROM_RECOGNIZED;
    return (v->category==RV_ALL&&(v->query[0]||e->status==PLZ_ROM_RECOGNIZED))||(e->status==PLZ_ROM_RECOGNIZED&&(int)e->system==v->category);
}
static void restore_console(PlzRomView*v){
    PlzRomSystem console=plz_rom_preference_console(v->prefs);
    if(console!=PLZ_ROM_UNKNOWN)for(size_t i=0;i<v->category_count;i++)if(v->categories[i].key==(int)console){v->category_selected=i;return;}
}
PlzRomSystem plz_rom_view_console_focus(const PlzRomView*v){
    if(!v||!v->folders||v->category_selected>=v->category_count)return PLZ_ROM_UNKNOWN;
    int k=v->categories[v->category_selected].key;
    return k>PLZ_ROM_UNKNOWN&&k<PLZ_ROM_SYSTEM_COUNT?(PlzRomSystem)k:PLZ_ROM_UNKNOWN;
}
PlzRomSystem plz_rom_view_remembered_console(const PlzRomView*v){return v?plz_rom_preference_console(v->prefs):PLZ_ROM_UNKNOWN;}
bool plz_rom_view_console_pinned(const PlzRomView*v,PlzRomSystem system){return v&&plz_rom_preference_console_pinned(v->prefs,system);}
PlzRomView*plz_rom_view_new(PlzRomCatalog*c,PlzRomPreferences*p){
    if(!c||!p)return NULL;
    PlzRomView*v=calloc(1,sizeof *v);if(!v)return NULL;
    v->catalog=c;v->prefs=p;v->folders=true;v->category=RV_ALL;
    if(!plz_rom_view_sync(v,PLZ_ROMSCAN_ACTIVE)){plz_rom_view_free(v);return NULL;}restore_console(v);return v;
}
void plz_rom_view_free(PlzRomView*v){if(v){free(v->rows);free(v);}}
bool plz_rom_view_sync(PlzRomView*v,PlzRomScanState state){
    if(!v)return false;
    size_t total=plz_rom_catalog_count(v->catalog);
    if(total>v->capacity){Row*rows=realloc(v->rows,total*sizeof *rows);if(!rows)return false;v->rows=rows;v->capacity=total;}
    v->scan=state;v->progress=plz_rom_catalog_stats(v->catalog);
    size_t by_system[PLZ_ROM_SYSTEM_COUNT]={0},fav=0,pin=0,unknown=0;
    /* Category totals and matching rows are independent outputs of the
       same committed catalog snapshot. One traversal and preference
       lookup per entry; filtering, ordering and selection below stay exact. */
    v->count=0;
    for(size_t i=0;i<total;i++){const PlzRomEntry*e=plz_rom_catalog_at(v->catalog,i);const PlzRomPreference*p=plz_rom_preference(v->prefs,e->id);
        if(p&&p->favourite)fav++;
        if(p&&p->pinned)pin++;
        if(e->status==PLZ_ROM_RECOGNIZED&&e->system>PLZ_ROM_UNKNOWN&&e->system<PLZ_ROM_SYSTEM_COUNT)by_system[e->system]++;else unknown++;
        if(in_group(v,e,p)&&contains(e->title,v->query))v->rows[v->count++]=(Row){e,p&&p->favourite};
    }
    int selected_category=v->category_count?v->categories[v->category_selected].key:RV_ALL;
    v->category_count=0;v->categories[v->category_count++]=(Category){RV_ALL,total-unknown};v->categories[v->category_count++]=(Category){RV_FAV,fav};
    v->categories[v->category_count++]=(Category){RV_PIN,pin};
    /* Aggregate collections stay first; pinned console categories are stable
     * within their own family ordering, with no duplicate tiles. */
    for(int group=1;group>=0;group--)for(int i=1;i<PLZ_ROM_SYSTEM_COUNT;i++)if(plz_rom_preference_console_pinned(v->prefs,(PlzRomSystem)i)==(group!=0))v->categories[v->category_count++]=(Category){i,by_system[i]};
    v->categories[v->category_count++]=(Category){RV_UNCERTAIN,unknown};
    v->category_selected=0;for(size_t i=0;i<v->category_count;i++)if(v->categories[i].key==selected_category)v->category_selected=i;
    resort_rows(v);
    return true;
}
bool plz_rom_view_rebind(PlzRomView*v,PlzRomCatalog*c,PlzRomPreferences*p,PlzRomScanState state){
    if(!v||!c||!p)return false;
    PlzRomCatalog*old=v->catalog;PlzRomPreferences*oldp=v->prefs;v->catalog=c;v->prefs=p;
    if(!plz_rom_view_sync(v,state)){v->catalog=old;v->prefs=oldp;return false;}if(p!=oldp&&v->folders&&!v->category_touched)restore_console(v);return true;
}
void plz_rom_view_progress(PlzRomView*v,PlzRomScanState state,PlzRomStats stats){if(v){v->scan=state;v->progress=stats;}}
void plz_rom_view_notice(PlzRomView*v,const char*s){if(v)snprintf(v->notice,sizeof v->notice,"%s",s?s:"");}
bool plz_rom_view_query(PlzRomView*v,const char*q){
    if(!v||!q)return false;
    size_t n=0;while(n<sizeof v->query&&q[n]){if((unsigned char)q[n]<32)return false;n++;}
    if(n==sizeof v->query)return false;
    memcpy(v->query,q,n+1);if(v->folders)v->category=RV_ALL;v->folders=false;v->selected=0;v->active_id[0]=0;return plz_rom_view_sync(v,v->scan);
}
void plz_rom_view_show_apps(PlzRomView*v){
 if(v){v->folders=true;v->query[0]=0;v->active_id[0]=0;v->category=RV_ALL;v->selected=0;(void)plz_rom_view_sync(v,v->scan);restore_console(v);}
}
bool plz_rom_view_focus(PlzRomView*v,const char*id){
 if(!v||!id||!plz_rom_catalog_find(v->catalog,id))return false;
 v->folders=false;v->category=RV_PIN;v->query[0]=0;snprintf(v->active_id,sizeof v->active_id,"%s",id);
 return plz_rom_view_sync(v,v->scan)&&v->count&&!strcmp(v->rows[v->selected].e->id,id);
}
const PlzRomEntry*plz_rom_view_selected(const PlzRomView*v){return v&&!v->folders&&v->selected<v->count?v->rows[v->selected].e:NULL;}
size_t plz_rom_view_count(const PlzRomView*v){return v?(v->folders?v->category_count:v->count):0;}
size_t plz_rom_view_index(const PlzRomView*v){return v?(v->folders?v->category_selected:v->selected):0;}
bool plz_rom_view_grid(const PlzRomView*v){return v&&!v->folders&&v->grid;}
bool plz_rom_view_alphabetical(const PlzRomView*v){return v&&v->alphabetical;}
static bool has_backend(const PlzRomEntry*e){for(size_t i=0;i<plz_rom_backend_count();i++)if(plz_rom_backend_compatible(plz_rom_backend_at(i),e))return true;return false;}
static size_t page_size(const PlzRomView*v){return v->folders?RV_APPS:v->grid?RV_GRID:RV_ROWS;}
/* Only console ordering changes on a preference toggle. Keep every catalog
 * row/count and the exact selected category; don't re-sort thousands of ROMs. */
static void reorder_console_tiles(PlzRomView*v){
    size_t counts[PLZ_ROM_SYSTEM_COUNT]={0};
    int key=v->categories[v->category_selected].key;
    for(size_t i=3;i+1<v->category_count;i++){
        int k=v->categories[i].key;
        if(k>0&&k<PLZ_ROM_SYSTEM_COUNT)counts[k]=v->categories[i].count;
    }
    size_t at=3;
    for(int group=1;group>=0;group--)for(int k=1;k<PLZ_ROM_SYSTEM_COUNT;k++)if(plz_rom_preference_console_pinned(v->prefs,(PlzRomSystem)k)==(group!=0)){
        v->categories[at]=(Category){k,counts[k]};if(k==key)v->category_selected=at;at++;
    }
}
static bool choose(PlzRomView*v,size_t index){if(index>=plz_rom_view_count(v))return false;if(v->folders){v->category_selected=index;v->category_touched=true;}else{v->selected=index;memcpy(v->active_id,v->rows[index].e->id,sizeof v->active_id);}return true;}
PlzRomViewAction plz_rom_view_command(PlzRomView*v,PlzRomViewCommand cmd){
    if(!v)return PLZ_ROM_VIEW_NONE;
    size_t n=plz_rom_view_count(v),i=plz_rom_view_index(v),page=page_size(v);
    switch(cmd){
    case PLZ_ROM_VIEW_UP:if(!v->folders&&v->grid){if(i>=RV_GRID_COLS)choose(v,i-RV_GRID_COLS);}else if(i)choose(v,i-1);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_DOWN:if(!v->folders&&v->grid){if(i+RV_GRID_COLS<n)choose(v,i+RV_GRID_COLS);else if(i/RV_GRID_COLS<(n?n-1:0)/RV_GRID_COLS)choose(v,n-1);}else if(i+1<n)choose(v,i+1);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_LEFT:if(!v->folders&&v->grid&&i%RV_GRID_COLS)choose(v,i-1);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_RIGHT:if(!v->folders&&v->grid&&i%RV_GRID_COLS+1<RV_GRID_COLS&&i+1<n)choose(v,i+1);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_LAYOUT:if(v->folders)return PLZ_ROM_VIEW_NONE;v->grid=!v->grid;return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_SORT:if(v->folders)return PLZ_ROM_VIEW_NONE;v->alphabetical=!v->alphabetical;resort_rows(v);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_PAGE_PREV:if(n)choose(v,i>=page?i-page:0);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_PAGE_NEXT:if(n)choose(v,i+page<n?i+page:n-1);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_OPEN:
        if(!n)return PLZ_ROM_VIEW_NONE;
        if(!v->folders)return PLZ_ROM_VIEW_ENTRY;
        v->category=v->categories[i].key;v->folders=false;v->query[0]=0;v->active_id[0]=0;v->selected=0;(void)plz_rom_view_sync(v,v->scan);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_CANCEL:
        if(v->folders)return PLZ_ROM_VIEW_BACK;
        v->folders=true;v->query[0]=0;(void)plz_rom_view_sync(v,v->scan);return PLZ_ROM_VIEW_CHANGED;
    case PLZ_ROM_VIEW_FIND:return PLZ_ROM_VIEW_SEARCH;
    case PLZ_ROM_VIEW_RESCAN:return PLZ_ROM_VIEW_REFRESH;
    case PLZ_ROM_VIEW_LINK:return has_backend(plz_rom_view_selected(v))?PLZ_ROM_VIEW_ASSOCIATE:PLZ_ROM_VIEW_NONE;
    case PLZ_ROM_VIEW_FAVOURITE:case PLZ_ROM_VIEW_PIN:{
        if(v->folders){
            PlzRomSystem console=plz_rom_view_console_focus(v);
            if(console==PLZ_ROM_UNKNOWN)return PLZ_ROM_VIEW_NONE;
            if(cmd==PLZ_ROM_VIEW_PIN){
                bool value=!plz_rom_preference_console_pinned(v->prefs,console);
                if(plz_rom_preference_pin_console(v->prefs,console,value)!=PLZ_ROM_PREF_OK)return PLZ_ROM_VIEW_NONE;
                reorder_console_tiles(v);return PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED;
            }
            PlzRomSystem next=plz_rom_preference_console(v->prefs)==console?PLZ_ROM_UNKNOWN:console;
            return plz_rom_preference_remember_console(v->prefs,next)==PLZ_ROM_PREF_OK?PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED:PLZ_ROM_VIEW_NONE;
        }
        const PlzRomEntry*e=plz_rom_view_selected(v);if(!e)return PLZ_ROM_VIEW_NONE;
        const PlzRomPreference*p=plz_rom_preference(v->prefs,e->id);
        PlzRomPrefResult r=cmd==PLZ_ROM_VIEW_FAVOURITE?plz_rom_preference_favourite(v->prefs,e->id,!(p&&p->favourite)):plz_rom_preference_pin(v->prefs,e->id,!(p&&p->pinned));
        if(r!=PLZ_ROM_PREF_OK)return PLZ_ROM_VIEW_NONE;
        (void)plz_rom_view_sync(v,v->scan);return PLZ_ROM_VIEW_SAVE_REQUIRED;}
    }
    return PLZ_ROM_VIEW_NONE;
}
static const PlzRect back={28,618,140,48},search={180,618,140,48},refresh={332,618,140,48},prev={487,618,140,48},next={641,618,140,48};
static const PlzRect layout_button={804,618,236,48},sort_button={1048,618,204,48};
static const PlzRect remember_button={804,458,448,48},console_pin_button={804,518,448,48};
static const PlzRect favourite={804,458,198,48},pin={1016,458,236,48},link={804,518,448,48};
static PlzRect row_rect(size_t row){return (PlzRect){28,112+(int)row*68,744,60};}
static PlzRect app_rect(size_t i){return (PlzRect){28+(int)(i%2)*376,112+(int)(i/2)*122,368,112};}
static PlzRect grid_rect(size_t i){return (PlzRect){28+(int)(i%RV_GRID_COLS)*250,112+(int)(i/RV_GRID_COLS)*244,244,232};}
static void label(const PlzPaint*p,PlzRect r,int font,uint32_t c,const char*s){p->text(p->ctx,r,font,c,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,12,bg);p->text(p->ctx,r,20,fg,PLZ_TEXT_CENTER,s);}
/* Original graphic console silhouettes from primitives, not brand marks. */
typedef struct {uint32_t color; unsigned shape; const char *initials;} AppArt;
static AppArt app_art(int k){
    static const AppArt a[PLZ_ROM_SYSTEM_COUNT]={
      [PLZ_ROM_NES]={0x9f384d,0,"NES"},[PLZ_ROM_SNES]={0x7261a6,0,"SNES"},
      [PLZ_ROM_N64]={0x368a66,1,"N64"},[PLZ_ROM_GB]={0x748c51,2,"GB"},
      [PLZ_ROM_GBC]={0x9c5caf,2,"GBC"},[PLZ_ROM_GBA]={0x4b77a9,3,"GBA"},
      [PLZ_ROM_NDS]={0x51637a,4,"DS"},[PLZ_ROM_3DS]={0xb75c57,4,"3DS"},
      [PLZ_ROM_GENESIS]={0x545e80,0,"MD"},[PLZ_ROM_SMS]={0xaf5d38,0,"SMS"},
      [PLZ_ROM_GG]={0x438781,3,"GG"},[PLZ_ROM_ATARI2600]={0xa77b4a,0,"2600"},
      [PLZ_ROM_PS1]={0x787d94,5,"PS1"},[PLZ_ROM_PS2]={0x48467b,5,"PS2"},
      [PLZ_ROM_PSP]={0x3f869c,3,"PSP"},[PLZ_ROM_GAMECUBE]={0x7862b4,1,"GC"},
      [PLZ_ROM_WII]={0x417cb0,5,"Wii"}};
    if(k>0&&k<PLZ_ROM_SYSTEM_COUNT)return a[k];
    return (AppArt){0x59748e,6,k==RV_ALL?"ALL":k==RV_FAV?"FAV":k==RV_PIN?"PIN":"?"};
}
static int console_art_id(int k){
 switch(k){
 case PLZ_ROM_NES:return 0;case PLZ_ROM_SNES:return 1;case PLZ_ROM_N64:return 2;
 case PLZ_ROM_GAMECUBE:return 3;case PLZ_ROM_WII:return 4;case PLZ_ROM_NDS:return 5;
 case PLZ_ROM_3DS:return 6;case PLZ_ROM_GB:return 7;case PLZ_ROM_GBC:return 8;
 case PLZ_ROM_GBA:return 9;case PLZ_ROM_PS1:return 10;case PLZ_ROM_PS2:return 11;
 case PLZ_ROM_PSP:return 12;case PLZ_ROM_GENESIS:return 13;case PLZ_ROM_ATARI2600:return 14;
 case RV_ALL:return 15;
 default:return -1; /* No fabricated artwork for SMS/GG, favorites, pin or uncertain. */
 }
}
static void app_icon(const PlzPaint*p,int x,int y,int k,bool color_art){

    AppArt a=app_art(k);uint32_t ink=0xf5f7fb,shadow=0x202c40;
    p->rect(p->ctx,(PlzRect){x,y,88,88},15,a.color);
    int id=console_art_id(k);
    if(color_art&&id>=0&&p->image){
        const uint8_t*art=plz_console_icon_art((unsigned)id);
        if(art){p->image(p->ctx,(PlzRect){x+3,y+1,82,82},0,art,PLZ_POLISHED_ART_SIDE,PLZ_POLISHED_ART_SIDE);return;}
    }

    switch(a.shape){
    case 0:p->rect(p->ctx,(PlzRect){x+12,y+17,64,43},7,shadow);p->rect(p->ctx,(PlzRect){x+21,y+23,46,9},3,ink);break;
    case 1:p->rect(p->ctx,(PlzRect){x+19,y+13,50,48},8,shadow);p->rect(p->ctx,(PlzRect){x+29,y+20,30,17},8,ink);break;
    case 2:p->rect(p->ctx,(PlzRect){x+28,y+9,32,55},6,shadow);p->rect(p->ctx,(PlzRect){x+33,y+15,22,22},3,ink);break;
    case 3:p->rect(p->ctx,(PlzRect){x+9,y+20,70,37},10,shadow);p->rect(p->ctx,(PlzRect){x+26,y+25,36,26},4,ink);break;
    case 4:p->rect(p->ctx,(PlzRect){x+22,y+7,44,55},6,shadow);p->rect(p->ctx,(PlzRect){x+28,y+13,32,19},3,ink);p->rect(p->ctx,(PlzRect){x+28,y+38,32,19},3,ink);break;
    case 5:p->rect(p->ctx,(PlzRect){x+30,y+10,28,51},5,shadow);p->rect(p->ctx,(PlzRect){x+36,y+17,5,34},2,ink);break;
    default:p->rect(p->ctx,(PlzRect){x+15,y+16,58,43},8,shadow);p->rect(p->ctx,(PlzRect){x+23,y+23,42,7},3,ink);p->rect(p->ctx,(PlzRect){x+23,y+36,31,7},3,ink);break;
    }
    p->text(p->ctx,(PlzRect){x+4,y+65,80,20},17,ink,PLZ_TEXT_CENTER,a.initials);
}
/* A card is a local file, not a game cover. Use the existing immutable
 * console-family mark (or conservative fallback) and explicitly say when
 * title-specific art is unavailable. No network or file reads in painting. */
static size_t title_chunk(const char*s,size_t n,unsigned budget){
 size_t i=0,last_space=0;unsigned used=0;while(i<n){unsigned char c=(unsigned char)s[i];size_t bytes=c<128?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:1;
  if(i+bytes>n)break;
  unsigned weight=bytes>=3?100:bytes==2?72:c==' '||strchr("ilI.,!|:;'",c)?33:strchr("MW@%#",c)?95:66;
  if(used+weight>budget&&i)break;
  if(c==' ')last_space=i;
  used+=weight;i+=bytes;
 }
 if(i==n)return i;
 if(last_space&&last_space>=i/2)return last_space;
 return i;
}
static void title_lines(const PlzPaint*p,PlzRect r,const char*s,unsigned lines,int font,uint32_t fg,PlzTextAlign align){
 size_t start=0,n=strlen(s);int h=r.h/(int)lines;int max_px=font*140/100,cap=h*48/57;if(max_px>cap)max_px=cap;if(max_px<1)max_px=1;
 unsigned budget=(unsigned)r.w*100u/(unsigned)max_px;
 for(unsigned i=0;i<lines&&start<n;i++){while(start<n&&s[start]==' ')start++;if(start==n)break;
  size_t take=title_chunk(s+start,n-start,budget);if(!take)break;
  if(i+1==lines&&start+take<n&&budget>120)take=title_chunk(s+start,n-start,budget-120);
  char out[PLZ_ROM_TITLE_CAP+5];if(take>=sizeof out)take=sizeof out-1;memcpy(out,s+start,take);size_t end=take;start+=take;
  if(i+1==lines&&start<n){out[end++]='.';out[end++]='.';out[end++]='.';}out[end]=0;
  p->text(p->ctx,(PlzRect){r.x,r.y+(int)i*h,r.w,h},font,fg,align,out);
 }
}
static const char*card_status(PlzRomStatus s){switch(s){case PLZ_ROM_RECOGNIZED:return "Recognized";case PLZ_ROM_AMBIGUOUS:return "Unidentified";case PLZ_ROM_MALFORMED:return "Invalid header";default:return "Unreadable";}}
static void game_card(const PlzPaint*p,PlzRect r,const Row*row,uint32_t surface,uint32_t fg){
 const PlzRomEntry*e=row->e;app_icon(p,r.x+(r.w-88)/2,r.y+12,e->status==PLZ_ROM_RECOGNIZED?(int)e->system:RV_UNCERTAIN,surface!=0x202020&&surface!=0x000000);
 p->text(p->ctx,(PlzRect){r.x+12,r.y+103,r.w-24,24},17,fg,PLZ_TEXT_CENTER,"Cover unavailable");
 title_lines(p,(PlzRect){r.x+12,r.y+132,r.w-24,54},e->title,2,20,fg,PLZ_TEXT_CENTER);
 p->text(p->ctx,(PlzRect){r.x+10,r.y+190,r.w-20,32},18,fg,PLZ_TEXT_CENTER,card_status(e->status));
 if(row->favourite)p->text(p->ctx,(PlzRect){r.x+r.w-40,r.y+9,28,30},21,fg,PLZ_TEXT_CENTER,"★");
}
#include "showcase/console_rooms.h"
static PlzRect item_rect(const PlzRomView*v,size_t i){return in_room(v)?shelf(v,i):v->folders?app_rect(i):v->grid?grid_rect(i):row_rect(i);}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
PlzRomViewAction plz_rom_view_touch(PlzRomView*v,int x,int y){
    if(!v)return PLZ_ROM_VIEW_NONE;
    if(hit(back,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_CANCEL);
    if(hit(search,x,y))return PLZ_ROM_VIEW_SEARCH;
    if(hit(refresh,x,y))return PLZ_ROM_VIEW_REFRESH;
    if(hit(prev,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_PREV);
    if(hit(next,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT);
    if(!v->folders&&hit(layout_button,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_LAYOUT);
    if(!v->folders&&hit(sort_button,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_SORT);
    if(v->folders&&plz_rom_view_console_focus(v)!=PLZ_ROM_UNKNOWN){if(hit(remember_button,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_FAVOURITE);if(hit(console_pin_button,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_PIN);}
    if(!v->folders&&plz_rom_view_selected(v)){
        if(hit(in_room(v)?room_action(0):favourite,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_FAVOURITE);
        if(hit(in_room(v)?room_action(1):pin,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_PIN);
        if(hit(in_room(v)?room_action(2):link,x,y))return plz_rom_view_command(v,PLZ_ROM_VIEW_LINK);
    }
    size_t selected=plz_rom_view_index(v),page=page_size(v),start=selected/page*page,n=plz_rom_view_count(v);
    for(size_t i=0;i<page&&start+i<n;i++)if(hit(item_rect(v,i),x,y)){bool same=selected==start+i;choose(v,start+i);return same?plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN):PLZ_ROM_VIEW_CHANGED;}
    return PLZ_ROM_VIEW_NONE;
}
void plz_rom_view_paint(const PlzRomView*v,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal){
    if(!v||!p||!p->text||!p->rect)return;
    if(in_room(v)){system_library(v,p);return;}
    uint32_t bg=plz_theme_color(style,pal,PLZ_BG),surface=plz_theme_color(style,pal,PLZ_SURFACE),fg=plz_theme_color(style,pal,PLZ_TEXT),accent=plz_theme_color(style,pal,PLZ_ACCENT);
    p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);label(p,(PlzRect){28,18,1200,52},34,fg,v->folders?"Emulators":v->query[0]?"ROM search results":category_name(v->category));
    char line[180];size_t n=plz_rom_view_count(v),selected=plz_rom_view_index(v),page=page_size(v),start=selected/page*page;
    snprintf(line,sizeof line,"%zu items | Page %zu of %zu%s",n,n?start/page+1:0,(n+page-1)/page,v->folders?"":v->alphabetical?" | Sort: A-Z":" | Sort: Favorites first");label(p,(PlzRect){28,76,744,28},20,fg,line);
    for(size_t i=0;i<page&&start+i<n;i++){
        PlzRect r=item_rect(v,i);p->rect(p->ctx,r,11,start+i==selected?accent:surface);
        if(start+i==selected)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},9,surface);
        if(v->folders){Category c=v->categories[start+i];app_icon(p,r.x+10,r.y+12,c.key,surface!=0x202020&&surface!=0x000000);
            label(p,(PlzRect){r.x+108,r.y+10,r.w-120,42},21,fg,category_name(c.key));
            snprintf(line,sizeof line,"%zu local titles",c.count);label(p,(PlzRect){r.x+108,r.y+52,r.w-120,24},18,fg,line);
            bool remembered=c.key==(int)plz_rom_preference_console(v->prefs),pinned=c.key>0&&plz_rom_preference_console_pinned(v->prefs,(PlzRomSystem)c.key);
            label(p,(PlzRect){r.x+108,r.y+78,r.w-120,24},17,fg,c.key>0?(pinned?(remembered?"Pinned + remembered":"Pinned console library"):remembered?"Remembered console":"Library | Runtime unverified"):"Collection");continue;}
        else if(v->grid){game_card(p,r,&v->rows[start+i],surface,fg);continue;}
        else{const Row*row=&v->rows[start+i];label(p,(PlzRect){r.x+20,r.y+4,470,31},22,fg,row->e->title);
            label(p,(PlzRect){r.x+20,r.y+35,620,22},17,fg,status_name(row->e->status));const char*ext=strrchr(row->e->path,'.');
            snprintf(line,sizeof line,"%s%s",row->favourite?"★ ":"",ext?ext+1:"");}
        p->text(p->ctx,(PlzRect){r.x+630,r.y+5,94,r.h-10},21,fg,PLZ_TEXT_RIGHT,line);
    }
    if(!n)label(p,(PlzRect){45,270,710,60},24,fg,v->scan==PLZ_ROMSCAN_ACTIVE?"Discovering local ROMs…":"No matching ROMs.");
    p->rect(p->ctx,(PlzRect){794,112,458,482},15,surface);
    const PlzRomEntry*e=plz_rom_view_selected(v);
    if(e){const PlzRomPreference*pref=plz_rom_preference(v->prefs,e->id);
        if(v->grid){title_lines(p,(PlzRect){814,126,418,84},e->title,3,20,fg,PLZ_TEXT_LEFT);label(p,(PlzRect){814,211,418,26},20,fg,plz_rom_system_name(e->system));}
        else {label(p,(PlzRect){814,128,418,45},26,fg,e->title);label(p,(PlzRect){814,184,418,36},23,fg,plz_rom_system_name(e->system));}
        label(p,(PlzRect){814,v->grid?239:226,418,v->grid?26:35},19,fg,status_name(e->status));if(e->container!=PLZ_ROM_CONTAINER_NONE)snprintf(line,sizeof line,"%llu bytes | %u members",(unsigned long long)e->bytes,e->member_count);else snprintf(line,sizeof line,"%llu bytes",(unsigned long long)e->bytes);label(p,(PlzRect){814,267,418,35},19,fg,line);
        label(p,(PlzRect){814,314,418,36},21,fg,pref&&pref->backend_id[0]?"Backend preference retained":"No selected backend");
        label(p,(PlzRect){814,353,418,32},18,fg,pref&&pref->backend_id[0]?pref->backend_id:has_backend(e)?(v->grid?"Compatible backend profile":"Associate a compatible local backend"):"Direct handoff not supported");
        const char*filename=strrchr(e->path,'/');label(p,(PlzRect){814,385,418,30},17,fg,filename?filename+1:e->path);
        label(p,(PlzRect){814,420,418,32},18,fg,v->grid?"Verify again before launch.":"Launch requires fresh verification.");
        button(p,favourite,surface,fg,pref&&pref->favourite?"★ Favorite":"☆ Favorite");button(p,pin,surface,fg,pref&&pref->pinned?"Pinned":"Pin ROM");
        button(p,link,has_backend(e)?accent:surface,fg,has_backend(e)?"Backend association":"No direct backend");
    }else{
        PlzRomStats stats=v->progress;
        label(p,(PlzRect){814,132,418,44},26,fg,v->folders?category_name(v->categories[selected].key):"Local library");
        snprintf(line,sizeof line,"%llu files visited",(unsigned long long)stats.visited);label(p,(PlzRect){814,200,418,35},22,fg,line);
        snprintf(line,sizeof line,"%llu recognized",(unsigned long long)stats.recognized);label(p,(PlzRect){814,243,418,35},22,fg,line);
        label(p,(PlzRect){814,286,418,35},20,fg,v->scan==PLZ_ROMSCAN_ACTIVE?"Scanning…":v->scan==PLZ_ROMSCAN_PARTIAL?"Partial results; review diagnostics":v->scan==PLZ_ROMSCAN_CANCELLED?"Scan cancelled":"Scan complete");
        label(p,(PlzRect){814,350,418,35},18,fg,"ROM data remains on your SD card.");
        label(p,(PlzRect){814,392,418,30},18,fg,"Library does not certify playback.");
        PlzRomSystem focus=plz_rom_view_console_focus(v);
        if(focus!=PLZ_ROM_UNKNOWN){
            bool remembered=focus==plz_rom_preference_console(v->prefs);
            button(p,remember_button,remembered?accent:surface,fg,remembered?"Y Forget console":"Y Remember console");
            bool pinned=plz_rom_preference_console_pinned(v->prefs,focus);
            button(p,console_pin_button,pinned?accent:surface,fg,pinned?"ZR Unpin library":"ZR Pin library");
            label(p,(PlzRect){814,424,418,28},17,fg,"Pinned libraries appear first.");
        }
    }
    if(v->notice[0])label(p,(PlzRect){814,570,418,23},15,fg,v->notice);
    button(p,back,surface,fg,"Back");button(p,search,surface,fg,"Search");button(p,refresh,surface,fg,"Refresh");button(p,prev,surface,fg,start?"< Previous":v->grid&&!v->folders?"First":"First page");button(p,next,surface,fg,start+page<n?"Next >":v->grid&&!v->folders?"Last":"Last page");
    if(!v->folders){button(p,layout_button,surface,fg,v->grid?"ZL List view":"ZL Grid view");button(p,sort_button,surface,fg,"R stick: Sort");}
    PlzRomSystem focus=plz_rom_view_console_focus(v);
    const char*category_hint=focus==PLZ_ROM_UNKNOWN?"A Open library   B Back   L/R Page   X Search":"A Open library   B Back   L/R Page   X Search   Y Remember/forget   ZR Pin/unpin";
    p->text(p->ctx,(PlzRect){28,676,1224,30},18,fg,PLZ_TEXT_CENTER,v->folders?category_hint:v->grid&&!v->folders?"D-pad Select   A Open / details   B Back   L/R Page   X Search   Y Favorite   ZR Pin   - Backend":"A Open / details   B Back   L/R Page   X Search   Y Favorite   ZR Pin   - Backend");
}
