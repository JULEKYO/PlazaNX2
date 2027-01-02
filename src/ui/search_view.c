/* SPDX-License-Identifier: ISC */
#include "search_view.h"
#include <stdio.h>
#include <string.h>
#define KEY_COLS 7u
#define KEY_COUNT 42u
static const char*const keys[KEY_COUNT]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9","Space","-","'","Clear","Back","Results"};
static char jump_letter(size_t n){return n?(char)('A'+n-1):'#';}
static bool refresh(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l){return plz_library_view_search(v,l,p->text,p->filter);}
bool plz_search_panel_open(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l){
 if(!p||!v||!l)return false;
 memset(p,0,sizeof*p);p->prior=*v;p->active=true;p->focus=PLZ_SEARCH_FOCUS_KEYBOARD;p->filter=PLZ_SEARCH_ALL;
 if(!refresh(p,v,l)){p->active=false;*v=p->prior;return false;}return true;
}
static size_t shifted(size_t i,int d,size_t n){if(!n)return 0;if(d<0)return i?i-1:0;if(d>0)return i+1<n?i+1:n-1;return i;}
static void page(PlzLibraryView*v,int direction){if(!v->count)return;size_t n=v->selected;if(direction<0)n=n>=PLZ_SEARCH_PAGE_ROWS?n-PLZ_SEARCH_PAGE_ROWS:0;else if(direction>0)n=n+PLZ_SEARCH_PAGE_ROWS<v->count?n+PLZ_SEARCH_PAGE_ROWS:v->count-1;v->selected=n;}
void plz_search_panel_move(PlzSearchPanel*p,PlzLibraryView*v,int dx,int dy){
 if(!p||!p->active||!v)return;
 if(p->focus==PLZ_SEARCH_FOCUS_KEYBOARD){if(dx)p->key=shifted(p->key,dx,KEY_COUNT);if(dy){size_t n=p->key;if(dy<0)n=n>=KEY_COLS?n-KEY_COLS:n;else n=n+KEY_COLS<KEY_COUNT?n+KEY_COLS:n;p->key=n;}}
 else if(p->focus==PLZ_SEARCH_FOCUS_RESULTS){if(dx)page(v,dx);if(dy)v->selected=shifted(v->selected,dy,v->count);}
 else {if(dx)p->jump=shifted(p->jump,dx,27);if(dy){if(dy<0&&p->jump>=14)p->jump-=14;else if(dy>0&&p->jump+14<27)p->jump+=14;}}
}
static void backspace(PlzSearchPanel*p){size_t n=strlen(p->text);if(n){do{n--;}while(n&&((unsigned char)p->text[n]&0xc0)==0x80);p->text[n]=0;}}
static bool type_key(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l){
 if(p->key>=KEY_COUNT)return false;
 if(p->key==41){p->focus=PLZ_SEARCH_FOCUS_RESULTS;return true;}
 if(p->key==39)p->text[0]=0;else if(p->key==40)backspace(p);else{
  const char*k=p->key==36?" ":keys[p->key];size_t n=strlen(p->text),m=strlen(k);if(m>=sizeof p->text-n)return false;memcpy(p->text+n,k,m+1);
 }
 return refresh(p,v,l);
}
PlzSearchAction plz_search_panel_command(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l,PlzSearchCommand command){
 if(!p||!p->active||!v||!l)return PLZ_SEARCH_STAY;
 switch(command){
 case PLZ_SEARCH_ACCEPT:
  if(p->focus==PLZ_SEARCH_FOCUS_RESULTS){if(v->count&&v->selected<v->count){p->active=false;return PLZ_SEARCH_OPEN_SELECTED;}return PLZ_SEARCH_STAY;}
  if(p->focus==PLZ_SEARCH_FOCUS_JUMP){if(plz_library_view_jump(v,l,jump_letter(p->jump)))p->focus=PLZ_SEARCH_FOCUS_RESULTS;return PLZ_SEARCH_STAY;}
  (void)type_key(p,v,l);break;
 case PLZ_SEARCH_CANCEL:p->active=false;*v=p->prior;(void)plz_library_view_rebuild(v,l);return PLZ_SEARCH_CANCELLED;
 case PLZ_SEARCH_BACKSPACE:backspace(p);(void)refresh(p,v,l);break;
 case PLZ_SEARCH_CLEAR:p->text[0]=0;(void)refresh(p,v,l);break;
 case PLZ_SEARCH_FOCUS_NEXT:p->focus=(PlzSearchFocus)(((unsigned)p->focus+1)%3);break;
 case PLZ_SEARCH_FILTER_PREV:case PLZ_SEARCH_FILTER_NEXT:p->filter=(PlzSearchFilter)(((unsigned)p->filter+(command==PLZ_SEARCH_FILTER_PREV?PLZ_SEARCH_FILTER_COUNT-1:1))%PLZ_SEARCH_FILTER_COUNT);(void)refresh(p,v,l);break;
 case PLZ_SEARCH_PAGE_PREV:case PLZ_SEARCH_PAGE_NEXT:page(v,command==PLZ_SEARCH_PAGE_PREV?-1:1);break;
 }
 return PLZ_SEARCH_STAY;
}
static PlzRect key_rect(size_t i){return (PlzRect){44+(int)(i%KEY_COLS)*82,175+(int)(i/KEY_COLS)*62,76,54};}
static PlzRect jump_rect(size_t i){return (PlzRect){44+(int)(i%14)*41,574+(int)(i/14)*38,37,34};}
static PlzRect result_rect(size_t i){return (PlzRect){650,175+(int)i*58,586,53};}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static const PlzRect pointer_back={650,586,90,36},pointer_prev={748,586,54,36},pointer_next={962,586,54,36},pointer_open={1024,586,212,36};
PlzSearchPointerAction plz_search_panel_pointer_action(const PlzSearchPanel*p,const PlzLibraryView*v,int x,int y){
 if(!p||!p->active||!v)return PLZ_SEARCH_POINTER_NONE;
 if(inside(pointer_back,x,y))return PLZ_SEARCH_POINTER_BACK;
 size_t start=v->selected/PLZ_SEARCH_PAGE_ROWS*PLZ_SEARCH_PAGE_ROWS;
 if(start&&inside(pointer_prev,x,y))return PLZ_SEARCH_POINTER_PREV;
 if(start+PLZ_SEARCH_PAGE_ROWS<v->count&&inside(pointer_next,x,y))return PLZ_SEARCH_POINTER_NEXT;
 if(p->focus==PLZ_SEARCH_FOCUS_RESULTS&&v->selected<v->count&&inside(pointer_open,x,y))return PLZ_SEARCH_POINTER_OPEN;
 return PLZ_SEARCH_POINTER_NONE;
}
bool plz_search_panel_touch(PlzSearchPanel*p,PlzLibraryView*v,const PlzLibrary*l,int x,int y){
 if(!p||!p->active||!v||!l)return false;
 for(size_t i=0;i<KEY_COUNT;i++)if(inside(key_rect(i),x,y)){p->focus=PLZ_SEARCH_FOCUS_KEYBOARD;p->key=i;(void)type_key(p,v,l);return true;}
 for(size_t i=0;i<27;i++)if(inside(jump_rect(i),x,y)){p->focus=PLZ_SEARCH_FOCUS_JUMP;p->jump=i;if(plz_library_view_jump(v,l,jump_letter(i)))p->focus=PLZ_SEARCH_FOCUS_RESULTS;return true;}
 if(inside((PlzRect){650,83,56,52},x,y)){(void)plz_search_panel_command(p,v,l,PLZ_SEARCH_FILTER_PREV);return true;}
 if(inside((PlzRect){1180,83,56,52},x,y)){(void)plz_search_panel_command(p,v,l,PLZ_SEARCH_FILTER_NEXT);return true;}
 size_t start=(v->selected/PLZ_SEARCH_PAGE_ROWS)*PLZ_SEARCH_PAGE_ROWS;
 for(size_t i=0;i<PLZ_SEARCH_PAGE_ROWS&&start+i<v->count;i++)if(inside(result_rect(i),x,y)){p->focus=PLZ_SEARCH_FOCUS_RESULTS;v->selected=start+i;return true;}
 return false;
}
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){p->text(p->ctx,r,size,color,align,s);}
static void button(const PlzPaint*p,PlzRect r,bool active,uint32_t bg,uint32_t fg,uint32_t accent,const char*s,int size){
 p->rect(p->ctx,r,8,active?accent:bg);if(active)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},6,bg);
 text(p,(PlzRect){r.x+5,r.y+2,r.w-10,r.h-4},size,fg,PLZ_TEXT_CENTER,s);
}
void plz_search_panel_paint(const PlzSearchPanel*s,const PlzLibraryView*v,const PlzLibrary*l,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!s||!s->active||!v||!l||!p||!p->rect||!p->text)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);text(p,(PlzRect){44,20,1192,48},32,fg,PLZ_TEXT_LEFT,"Plaza-NX2 / Search library");
 p->rect(p->ctx,(PlzRect){44,83,568,52},10,surface);text(p,(PlzRect){57,87,542,44},24,fg,PLZ_TEXT_LEFT,*s->text?s->text:"Type an application or game name");
 button(p,(PlzRect){650,83,56,52},false,surface,fg,accent,"<",24);button(p,(PlzRect){1180,83,56,52},false,surface,fg,accent,">",24);
 text(p,(PlzRect){713,83,460,52},24,fg,PLZ_TEXT_CENTER,plz_search_filter_name(s->filter));
 char stat[96];snprintf(stat,sizeof stat,"%zu results / %zu indexed in category (%zu apps, %zu folders)",v->count,v->search_total,v->search_apps,v->search_folders);
 text(p,(PlzRect){650,139,586,30},17,fg,PLZ_TEXT_LEFT,stat);
 text(p,(PlzRect){44,139,568,30},18,fg,PLZ_TEXT_LEFT,s->focus==PLZ_SEARCH_FOCUS_KEYBOARD?"Keyboard [selected]":"Keyboard");
 for(size_t i=0;i<KEY_COUNT;i++)button(p,key_rect(i),s->focus==PLZ_SEARCH_FOCUS_KEYBOARD&&s->key==i,surface,fg,accent,keys[i],i>=36?16:22);
 text(p,(PlzRect){44,549,568,22},17,fg,PLZ_TEXT_LEFT,s->focus==PLZ_SEARCH_FOCUS_JUMP?"Quick alphabetical jump [selected]":"Quick alphabetical jump");
 for(size_t i=0;i<27;i++){char k[]={jump_letter(i),0};button(p,jump_rect(i),s->focus==PLZ_SEARCH_FOCUS_JUMP&&s->jump==i,surface,fg,accent,k,18);}
 if(!v->count){p->rect(p->ctx,(PlzRect){650,175,586,400},12,surface);text(p,(PlzRect){670,260,546,60},26,fg,PLZ_TEXT_CENTER,v->search_total?"No matching results":"Nothing indexed in this category");text(p,(PlzRect){670,330,546,80},18,fg,PLZ_TEXT_CENTER,v->search_total?"Try a shorter name or clear the query.":"Select another category or refresh the library.");}
 size_t start=(v->selected/PLZ_SEARCH_PAGE_ROWS)*PLZ_SEARCH_PAGE_ROWS;
 for(size_t i=0;i<PLZ_SEARCH_PAGE_ROWS&&start+i<v->count;i++){size_t row=start+i;const PlzEntry*e=plz_library_view_entry(v,l,row);const PlzFolder*f=plz_library_view_folder(v,l,row);const PlzVirtualApp*app=plz_library_view_virtual(v,row);PlzRect r=result_rect(i);bool active=s->focus==PLZ_SEARCH_FOCUS_RESULTS&&v->selected==row;
  p->rect(p->ctx,r,8,active?accent:surface);if(active)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},6,surface);
  text(p,(PlzRect){r.x+12,r.y+2,r.w-24,28},20,fg,PLZ_TEXT_LEFT,app?app->title:e?plz_entry_display_name(e):f?f->name:"Unknown");
  const char*kind=app?"Plaza application":f?"Folder":e&&e->kind==PLZ_HOME_BREW?"Homebrew":e&&e->kind==PLZ_INSTALLED_TITLE?"Installed game":"Game inventory";
  char detail[100];snprintf(detail,sizeof detail,"%s%s%s",active?"> ":"",kind,(e&&e->favourite)||(app&&plz_library_view_virtual_favourite(v,app->id))?" | Favourite":"");text(p,(PlzRect){r.x+12,r.y+29,r.w-24,21},15,fg,PLZ_TEXT_LEFT,detail);
 }
 snprintf(stat,sizeof stat,"Page %zu of %zu",v->count?start/PLZ_SEARCH_PAGE_ROWS+1:0,(v->count+PLZ_SEARCH_PAGE_ROWS-1)/PLZ_SEARCH_PAGE_ROWS);text(p,(PlzRect){806,588,152,28},16,fg,PLZ_TEXT_CENTER,stat);
 button(p,pointer_back,false,surface,fg,accent,"Back",17);button(p,pointer_prev,false,surface,start?fg:plz_theme_color(st,pal,PLZ_MUTED),accent,"<",20);button(p,pointer_next,false,surface,start+PLZ_SEARCH_PAGE_ROWS<v->count?fg:plz_theme_color(st,pal,PLZ_MUTED),accent,">",20);
 bool open=s->focus==PLZ_SEARCH_FOCUS_RESULTS&&v->selected<v->count;button(p,pointer_open,false,open?accent:surface,open?bg:plz_theme_color(st,pal,PLZ_MUTED),accent,"Open selected",17);
 if(s->filter==PLZ_SEARCH_ADDED)text(p,(PlzRect){650,622,586,32},16,fg,PLZ_TEXT_LEFT,"Order first indexed, not installation date.");
 else if(s->filter==PLZ_SEARCH_RECENT)text(p,(PlzRect){650,622,586,32},16,fg,PLZ_TEXT_LEFT,"OS play history, then local launch requests.");
 text(p,(PlzRect){44,668,1192,36},20,fg,PLZ_TEXT_CENTER,"A Select   B Back   Y Focus   X Backspace   + Clear   L/R Page   ZL/ZR Filter");
}
