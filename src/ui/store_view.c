/* SPDX-License-Identifier: ISC */
#include "store_view.h"
#include "plaza_catalog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#define PAGE 6
_Static_assert(PLZ_PLAZA_COUNT<=PLZ_HPAK_CAP,"Plaza catalog exceeds filtered index capacity");
static const char*const keys[]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9","Space","-","Clear","Back","Done"};
static const char*const tabs[]={"Plaza catalog","Add-on inbox","Installed add-ons","Optional HPAK"};
/* Filter recorded provenance, never infer runtime support from a package extension.
 * No record in this metadata-only catalog carries verified hardware evidence. */
static bool compatibility(const PlzStoreView*v,size_t i){
 if(!v->catalog_only||v->compat==PLZ_COMPAT_ALL)return true;
 bool curated=v->tab==PLZ_STORE_INDEPENDENT;
 bool listed2=curated&&plz_plaza_catalog[i].switch2_documented;
 switch(v->compat){
 case PLZ_COMPAT_SWITCH1_LISTED:return curated&&!listed2;
 case PLZ_COMPAT_SWITCH2_LISTED:return listed2;
 case PLZ_COMPAT_SWITCH2_VERIFIED:return false;
 case PLZ_COMPAT_SWITCH2_UNKNOWN:return !listed2;
 default:return false;
 }
}
static const char*compat_label(PlzStoreCompat c){
 static const char*const labels[]={"All compatibility","Switch 1 listings","Switch 2 upstream listings","Switch 2 verified (none)","No Switch 2 evidence"};
 return (unsigned)c<PLZ_COMPAT_COUNT?labels[c]:labels[0];
}
static void category_refresh(PlzStoreView*v){
 char prior[64]="";if(v->category<v->category_count)strcpy(prior,v->categories[v->category]);
 v->category=0;v->category_count=1;v->categories[0][0]=0;memset(v->category_sizes,0,sizeof v->category_sizes);
 size_t n=v->tab==PLZ_STORE_INDEPENDENT?PLZ_PLAZA_COUNT:v->tab==PLZ_STORE_CATALOG&&v->snapshot?v->snapshot->catalog.count:0;
 v->category_sizes[0]=0;
 for(size_t i=0;i<n;i++){
  bool accepted=compatibility(v,i);if(accepted)v->category_sizes[0]++;
  const char*name=v->tab==PLZ_STORE_INDEPENDENT?plz_plaza_catalog[i].category:v->snapshot->catalog.row[i].category;if(!*name)continue;bool found=false;
  for(unsigned k=1;k<v->category_count;k++)if(!strcmp(v->categories[k],name)){found=true;if(accepted)v->category_sizes[k]++;break;}
  if(found)continue;
  if(v->category_count>=sizeof v->categories/sizeof v->categories[0])break;
  strcpy(v->categories[v->category_count],name);v->category_sizes[v->category_count]=accepted?1u:0u;
  if(!strcmp(prior,name))v->category=v->category_count;
  v->category_count++;
 }
}
static unsigned char lower_ascii(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c-'A'+'a'):c;}
static bool contains(const char*text,const char*query){
 if(!*query)return true;
 for(;*text;text++){
  size_t k=0;while(query[k]&&text[k]&&lower_ascii((unsigned char)query[k])==lower_ascii((unsigned char)text[k]))k++;
  if(!query[k])return true;
 }
 return false;
}
static void filter(PlzStoreView*v){
 v->count=0;
 if(v->tab==PLZ_STORE_INDEPENDENT){for(size_t i=0;i<PLZ_PLAZA_COUNT;i++)if(compatibility(v,i)&&plz_plaza_matches(&plz_plaza_catalog[i],v->query,v->categories[v->category]))v->filtered[v->count++]=i;}
 else if(v->snapshot){
  if(v->tab==PLZ_STORE_CATALOG){for(size_t i=0;i<v->snapshot->catalog.count;i++)if(compatibility(v,i)&&(!v->category||!strcmp(v->snapshot->catalog.row[i].category,v->categories[v->category]))&&plz_hpak_matches(&v->snapshot->catalog.row[i],v->query,NULL))v->filtered[v->count++]=i;}
  else if(v->tab==PLZ_STORE_INBOX){
   for(size_t i=0;i<v->snapshot->inbox_count;i++)if(contains(v->snapshot->inbox[i].filename,v->query))v->filtered[v->count++]=i;
  }else{
   for(size_t i=0;i<v->snapshot->installed_count;i++){
    const PlzAddonListing*r=&v->snapshot->installed[i];
    if(contains(r->id,v->query)||contains(r->name,v->query)||contains(r->version,v->query))v->filtered[v->count++]=i;
   }
  }
 }
 if(v->selected>=v->count)v->selected=v->count?v->count-1:0;
 if(!v->count)v->catalog_detail=false;
}
static void submit(PlzStoreView*v,PlzStoreRequest q){
 if(v->busy||(v->catalog_only&&q.op!=PLZ_STORE_REFRESH)||(v->addons_only&&q.op==PLZ_STORE_HPAK))return;
 if(plz_store_worker_request(v->worker,&q)){v->busy=true;strcpy(v->notice,"Working on background thread");}
 else strcpy(v->notice,"Worker unavailable");
}
static bool open_store(PlzStoreView*v,const char*c,const char*a,const char*sd,bool catalog_only,bool addons_only){
 if(!v||v->active)return false;
 memset(v,0,sizeof *v);v->active=true;v->catalog_only=catalog_only;v->addons_only=addons_only;if(addons_only)v->tab=PLZ_STORE_INSTALLED;category_refresh(v);filter(v);v->worker=addons_only?plz_store_worker_new_addons(c,a,sd):plz_store_worker_new(c,a,sd);
 if(v->worker)submit(v,(PlzStoreRequest){.op=PLZ_STORE_REFRESH});else strcpy(v->notice,"Background worker unavailable");
 return true;
}
bool plz_store_view_open(PlzStoreView*v,const char*c,const char*a,const char*sd){return open_store(v,c,a,sd,false,false);}
bool plz_store_view_open_catalog(PlzStoreView*v,const char*c,const char*a,const char*sd){return open_store(v,c,a,sd,true,false);}
bool plz_store_view_open_addons(PlzStoreView*v,const char*c,const char*a,const char*sd){return open_store(v,c,a,sd,false,true);}
void plz_store_view_close(PlzStoreView*v){
 if(!v)return;
 plz_store_worker_close(v->worker);free(v->snapshot);plz_store_reply_free(v->preview);memset(v,0,sizeof *v);
}
void plz_store_view_tick(PlzStoreView*v){
 if(!v||!v->active||!v->busy)return;
 PlzStoreReply*r=plz_store_worker_take(v->worker);
 if(!r){if(!plz_store_worker_busy(v->worker)){r=plz_store_worker_take(v->worker);if(!r){v->busy=false;strcpy(v->notice,"Background result unavailable");}}if(!r)return;}
 v->busy=false;snprintf(v->notice,sizeof v->notice,"%s",r->notice);
 if(r->snapshot){
  char identity[128]="";if(v->addons_only&&v->snapshot&&v->selected<v->count){
   if(v->tab==PLZ_STORE_INBOX)strcpy(identity,v->snapshot->inbox[v->filtered[v->selected]].filename);
   else if(v->tab==PLZ_STORE_INSTALLED)strcpy(identity,v->snapshot->installed[v->filtered[v->selected]].id);
  }
  free(v->snapshot);v->snapshot=r->snapshot;r->snapshot=NULL;category_refresh(v);filter(v);
  if(*identity)for(size_t i=0;i<v->count;i++){
   const char*id=v->tab==PLZ_STORE_INBOX?v->snapshot->inbox[v->filtered[i]].filename:v->snapshot->installed[v->filtered[i]].id;
   if(!strcmp(id,identity)){v->selected=i;break;}
  }
 }
 if(r->op==PLZ_STORE_INSPECT&&r->status==PLZ_ADDON_OK&&r->preview){plz_store_reply_free(v->preview);v->preview=r;return;}
 if(!v->catalog_only&&!v->addons_only&&r->op==PLZ_STORE_HPAK&&r->status==PLZ_ADDON_OK){snprintf(v->handoff,sizeof v->handoff,"%s",r->handoff);v->handoff_stamp=r->handoff_stamp;}
 plz_store_reply_free(r);
}
static size_t shift(size_t value,int d,size_t n){if(!n)return 0;if(d<0)return value?value-1:0;return value+1<n?value+1:n-1;}
static void page(PlzStoreView*v,int direction){if(direction<0)v->selected=v->selected>=PAGE?v->selected-PAGE:0;else v->selected=v->selected+PAGE<v->count?v->selected+PAGE:v->count?v->count-1:0;}
static void set_tab(PlzStoreView*v,PlzStoreTab t){if(t>PLZ_STORE_CATALOG||(v->catalog_only&&t!=PLZ_STORE_INDEPENDENT&&t!=PLZ_STORE_CATALOG)||(v->addons_only&&t!=PLZ_STORE_INSTALLED&&t!=PLZ_STORE_INBOX))return;v->tab=t;v->catalog_detail=false;v->selected=0;v->category=0;v->query[0]=0;category_refresh(v);filter(v);}
static void key_accept(PlzStoreView*v){
 if(v->key==40){v->keyboard=false;return;}
 size_t n=strlen(v->query);
 if(v->key==38)v->query[0]=0;
 else if(v->key==39){if(n)v->query[n-1]=0;}
 else if(n+1<sizeof v->query){v->query[n]=v->key==36?' ':keys[v->key][0];v->query[n+1]=0;}
 v->selected=0;filter(v);
}
static const PlzAddonListing*selected_installed(const PlzStoreView*v){return v->snapshot&&v->selected<v->count&&v->filtered[v->selected]<v->snapshot->installed_count?&v->snapshot->installed[v->filtered[v->selected]]:NULL;}
static void confirm_op(PlzStoreView*v,PlzStoreOp op){
 const PlzAddonListing*r=selected_installed(v);
 if(!r||r->status!=PLZ_ADDON_OK){strcpy(v->notice,"Selected state is not verified");return;}
 if(op==PLZ_STORE_ROLLBACK&&!r->state.previous[0]){strcpy(v->notice,"No retained rollback selected");return;}
 if(op!=PLZ_STORE_ROLLBACK&&!r->state.current[0]){strcpy(v->notice,"Not currently installed");return;}
 v->pending=(PlzStoreRequest){.op=op,.confirmed=true,.expected=r->state};strcpy(v->pending.id,r->id);v->confirm=true;
}
void plz_store_view_command(PlzStoreView*v,PlzStoreCommand cmd){
 if(!v||!v->active||(v->busy&&v->tab!=PLZ_STORE_INDEPENDENT))return;
 if(v->catalog_only&&v->catalog_detail){if(cmd==PLZ_STORE_CMD_BACK||cmd==PLZ_STORE_CMD_ACCEPT)v->catalog_detail=false;return;}
 if(v->preview){
  if(cmd==PLZ_STORE_CMD_BACK){plz_store_reply_free(v->preview);v->preview=NULL;return;}
  if(cmd==PLZ_STORE_CMD_ACCEPT){
   PlzStoreRequest q={.op=PLZ_STORE_INSTALL,.confirmed=true,.expected=v->preview->preview_state,.expected_absent=v->preview->preview_absent};
   if(v->selected>=v->count||!v->snapshot)return;
   strcpy(q.filename,v->snapshot->inbox[v->filtered[v->selected]].filename);strcpy(q.id,v->preview->preview->id);strcpy(q.sha,v->preview->preview->sha256);
   plz_store_reply_free(v->preview);v->preview=NULL;submit(v,q);
  }return;
 }
 if(v->confirm){
  if(cmd==PLZ_STORE_CMD_BACK)v->confirm=false;
  else if(cmd==PLZ_STORE_CMD_ACCEPT){v->confirm=false;submit(v,v->pending);}
  return;
 }
 if(v->keyboard){
  if(cmd==PLZ_STORE_CMD_BACK||cmd==PLZ_STORE_CMD_Y)v->keyboard=false;
  else if(cmd==PLZ_STORE_CMD_LEFT)v->key=shift(v->key,-1,sizeof keys/sizeof *keys);
  else if(cmd==PLZ_STORE_CMD_RIGHT)v->key=shift(v->key,1,sizeof keys/sizeof *keys);
  else if(cmd==PLZ_STORE_CMD_UP&&v->key>=7)v->key-=7;
  else if(cmd==PLZ_STORE_CMD_DOWN&&v->key+7<sizeof keys/sizeof *keys)v->key+=7;
  else if(cmd==PLZ_STORE_CMD_ACCEPT)key_accept(v);
  return;
 }
 switch(cmd){
 case PLZ_STORE_CMD_BACK:plz_store_view_close(v);break;
 case PLZ_STORE_CMD_PREV:set_tab(v,v->addons_only?(v->tab==PLZ_STORE_INSTALLED?PLZ_STORE_INBOX:PLZ_STORE_INSTALLED):v->catalog_only?(v->tab==PLZ_STORE_INDEPENDENT?PLZ_STORE_CATALOG:PLZ_STORE_INDEPENDENT):(PlzStoreTab)((v->tab+3)%4));break;
 case PLZ_STORE_CMD_NEXT:set_tab(v,v->addons_only?(v->tab==PLZ_STORE_INSTALLED?PLZ_STORE_INBOX:PLZ_STORE_INSTALLED):v->catalog_only?(v->tab==PLZ_STORE_INDEPENDENT?PLZ_STORE_CATALOG:PLZ_STORE_INDEPENDENT):(PlzStoreTab)((v->tab+1)%4));break;
 case PLZ_STORE_CMD_UP:if(v->catalog_only){if(v->selected>=3)v->selected-=3;}else v->selected=shift(v->selected,-1,v->count);break;
 case PLZ_STORE_CMD_DOWN:if(v->catalog_only){if(v->selected+3<v->count)v->selected+=3;}else v->selected=shift(v->selected,1,v->count);break;
 case PLZ_STORE_CMD_LEFT:if(v->catalog_only)v->selected=shift(v->selected,-1,v->count);else page(v,-1);break;
 case PLZ_STORE_CMD_PAGE_PREV:page(v,-1);break;
 case PLZ_STORE_CMD_RIGHT:if(v->catalog_only)v->selected=shift(v->selected,1,v->count);else page(v,1);break;
 case PLZ_STORE_CMD_PAGE_NEXT:page(v,1);break;
 case PLZ_STORE_CMD_REFRESH:submit(v,(PlzStoreRequest){.op=PLZ_STORE_REFRESH});break;
 case PLZ_STORE_CMD_MINUS:if(v->addons_only&&v->tab==PLZ_STORE_INSTALLED)confirm_op(v,PLZ_STORE_REMOVE);else if(v->tab==PLZ_STORE_CATALOG||v->tab==PLZ_STORE_INDEPENDENT){v->category=(v->category+1)%v->category_count;v->selected=0;filter(v);}break;
 case PLZ_STORE_CMD_Y:
  if(v->addons_only||v->tab==PLZ_STORE_CATALOG||v->tab==PLZ_STORE_INDEPENDENT){v->keyboard=true;v->key=0;}
  else if(v->tab==PLZ_STORE_INSTALLED)confirm_op(v,PLZ_STORE_REMOVE);
  break;
 case PLZ_STORE_CMD_PLUS:
  if(v->catalog_only){v->compat=(PlzStoreCompat)((v->compat+1)%PLZ_COMPAT_COUNT);v->selected=0;category_refresh(v);filter(v);break;}
  if(v->tab==PLZ_STORE_CATALOG){v->pending=(PlzStoreRequest){.op=PLZ_STORE_HPAK,.confirmed=true};v->confirm=true;}
  else if(v->tab==PLZ_STORE_INSTALLED)confirm_op(v,PLZ_STORE_ROLLBACK);
  break;
 case PLZ_STORE_CMD_ACCEPT:
  if(v->catalog_only){v->catalog_detail=v->count!=0;break;}
  if(v->tab==PLZ_STORE_INBOX&&v->snapshot&&v->selected<v->count){PlzStoreRequest q={.op=PLZ_STORE_INSPECT};strcpy(q.filename,v->snapshot->inbox[v->filtered[v->selected]].filename);submit(v,q);}
  if(v->tab==PLZ_STORE_INSTALLED){const PlzAddonListing*r=selected_installed(v);if(r)confirm_op(v,r->state.enabled?PLZ_STORE_DISABLE:PLZ_STORE_ENABLE);}
  break;
 default:break;
 }
}
static PlzRect tab_rect(size_t i){return (PlzRect){40+(int)i*300,78,290,48};}
static PlzRect catalog_tab(size_t i){return (PlzRect){40+(int)i*600,78,590,48};}
static PlzRect row_rect(size_t i){return (PlzRect){40,145+(int)i*68,565,62};}
static PlzRect key_rect(size_t i){return (PlzRect){44+(int)(i%7)*168,170+(int)(i/7)*65,158,56};}
static PlzRect footer(size_t i){return (PlzRect){40+(int)i*200,652,190,52};}
#define STORE_CATS_PAGE 9u
static PlzRect store_category(size_t i){return (PlzRect){20,128+(int)i*41,272,37};}
static PlzRect store_card(size_t i){return (PlzRect){314+(int)(i%3)*313,143+(int)(i/3)*221,301,209};}
static PlzRect store_key(size_t i){return (PlzRect){314+(int)(i%7)*135,365+(int)(i/7)*45,127,40};}
static PlzRect store_source(size_t i){return (PlzRect){20,522+(int)i*43,272,38};}
static PlzRect store_search(void){return (PlzRect){314,78,555,52};}
static PlzRect store_compat(void){return (PlzRect){880,78,361,52};}
static PlzRect store_back(void){return (PlzRect){1110,662,130,42};}
static PlzRect store_prev(void){return (PlzRect){314,591,140,41};}
static PlzRect store_next(void){return (PlzRect){1100,591,141,41};}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_store_view_touch(PlzStoreView*v,int x,int y){
 if(!v||(v->busy&&v->tab!=PLZ_STORE_INDEPENDENT))return;
 if(v->catalog_only){
  if(v->catalog_detail){if(hit(store_back(),x,y))v->catalog_detail=false;return;}
  if(v->keyboard){for(size_t i=0;i<sizeof keys/sizeof *keys;i++)if(hit(store_key(i),x,y)){v->key=i;key_accept(v);return;}if(hit(store_back(),x,y))v->keyboard=false;return;}
  if(hit(store_search(),x,y)){v->keyboard=true;v->key=0;return;}
  if(hit(store_compat(),x,y)){plz_store_view_command(v,PLZ_STORE_CMD_PLUS);return;}
  for(size_t i=0;i<2;i++)if(hit(store_source(i),x,y)){set_tab(v,i?PLZ_STORE_CATALOG:PLZ_STORE_INDEPENDENT);return;}
  size_t c0=v->category/STORE_CATS_PAGE*STORE_CATS_PAGE;
  for(size_t i=0;i<STORE_CATS_PAGE&&c0+i<v->category_count;i++)if(hit(store_category(i),x,y)){v->category=(unsigned)(c0+i);v->selected=0;filter(v);return;}
  size_t start=v->selected/PAGE*PAGE;
  for(size_t i=0;i<PAGE&&start+i<v->count;i++)if(hit(store_card(i),x,y)){bool same=v->selected==start+i;v->selected=start+i;if(same)v->catalog_detail=true;return;}
  if(hit(store_prev(),x,y))page(v,-1);else if(hit(store_next(),x,y))page(v,1);else if(hit(store_back(),x,y))plz_store_view_close(v);
  return;
 }
 if(v->confirm||v->preview){if(hit((PlzRect){200,540,420,65},x,y))plz_store_view_command(v,PLZ_STORE_CMD_ACCEPT);else if(hit((PlzRect){660,540,420,65},x,y))plz_store_view_command(v,PLZ_STORE_CMD_BACK);return;}
 if(v->keyboard){for(size_t i=0;i<sizeof keys/sizeof *keys;i++)if(hit(key_rect(i),x,y)){v->key=i;key_accept(v);return;}if(hit(footer(5),x,y))plz_store_view_command(v,PLZ_STORE_CMD_BACK);return;}
 if(v->addons_only){for(size_t i=0;i<2;i++)if(hit(catalog_tab(i),x,y)){set_tab(v,i?PLZ_STORE_INBOX:PLZ_STORE_INSTALLED);return;}}
 else if(v->catalog_only){for(size_t i=0;i<2;i++)if(hit(catalog_tab(i),x,y)){set_tab(v,i?PLZ_STORE_CATALOG:PLZ_STORE_INDEPENDENT);return;}}
 else for(size_t i=0;i<4;i++)if(hit(tab_rect(i),x,y)){set_tab(v,(PlzStoreTab)i);return;}
 size_t start=v->selected/PAGE*PAGE;
 for(size_t i=0;i<PAGE&&start+i<v->count;i++)if(hit(row_rect(i),x,y)){bool same=v->selected==start+i;v->selected=start+i;if(same)plz_store_view_command(v,PLZ_STORE_CMD_ACCEPT);return;}
 if(hit((PlzRect){40,558,180,48},x,y)){page(v,-1);return;}
 if(hit((PlzRect){425,558,180,48},x,y)){page(v,1);return;}
 static const PlzStoreCommand commands[]={PLZ_STORE_CMD_ACCEPT,PLZ_STORE_CMD_REFRESH,PLZ_STORE_CMD_Y,PLZ_STORE_CMD_PLUS,PLZ_STORE_CMD_MINUS,PLZ_STORE_CMD_BACK};
 for(size_t i=0;i<6;i++)if(hit(footer(i),x,y)){plz_store_view_command(v,commands[i]);return;}
}
static void txt(const PlzPaint*p,PlzRect r,int size,uint32_t fg,PlzTextAlign align,const char*s){p->text(p->ctx,r,size,fg,align,s);}
static void button(const PlzPaint*p,PlzRect r,bool selected,uint32_t surf,uint32_t fg,uint32_t ac,const char*s){
 p->rect(p->ctx,r,8,selected?ac:surf);if(selected)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},6,surf);
 txt(p,(PlzRect){r.x+6,r.y+4,r.w-12,r.h-8},20,fg,PLZ_TEXT_CENTER,s);
}
static void details(const PlzPaint*p,uint32_t fg,int y,const char*s){txt(p,(PlzRect){635,y,585,43},21,fg,PLZ_TEXT_LEFT,s);}
static const char*source_text(PlzStoreSource s){return s==PLZ_STORE_SOURCE_READY?"loaded":s==PLZ_STORE_SOURCE_INVALID?"invalid":"missing";}
static const char*operation(PlzStoreOp op){switch(op){case PLZ_STORE_HPAK:return "Open official HPAK 1.0.3";case PLZ_STORE_ENABLE:return "Enable add-on";case PLZ_STORE_DISABLE:return "Disable add-on";case PLZ_STORE_REMOVE:return "Reversibly remove add-on";case PLZ_STORE_ROLLBACK:return "Restore previous version";default:return "Confirm operation";}}
/* Original category marks are navigation metadata only, not project artwork. */
#include "showcase/shop.inc"
#include "showcase/projects.inc"
#include "showcase/paint.h"
static unsigned category_symbol(const char*s){
 static const struct {const char*name;unsigned id;} icons[]={
  {"Games",ART_DEVICE_GAMEPAD_2},{"Creative",ART_PALETTE},{"Media",ART_MUSIC},
  {"Development",ART_CODE},{"Simulation",ART_CPU},{"Reading",ART_LICENSE},
  {"Emulation",ART_DEVICE_NINTENDO},{"Utilities",ART_TOOLS}
 };
 for(size_t j=0;j<sizeof icons/sizeof *icons;j++)if(!strcmp(s,icons[j].name))return icons[j].id;
 return ART_APPS;
}
static void product(const PlzPaint*p,const PlzPlazaEntry*a,const char*category,int x,int y,int edge){
 /* Palette indices and runs come only from the compiled art, never a catalog. */
 static uint8_t rgba[sizeof logos/sizeof *logos][96*96*4];
 fill(p,x-1,y-1,edge+2,edge+2,16,0xc8e1eb);
 fill(p,x,y,edge,edge,15,0xffffff);
 if(a&&p->image)for(unsigned i=0;i<sizeof logos/sizeof *logos;i++){
  if(strcmp(a->title,logos[i].name))continue;
  if(!rgba[i][3]){
   const unsigned char *src=logos[i].pixels;
   for(unsigned j=0;j<96*96;){
    unsigned index=*src++,run=1;
    if(index>=128){run=index-127;index=*src++;}
    unsigned c=logos[i].palette[index];
    while(run--&&j<96*96){
     uint8_t *d=rgba[i]+4*j++;d[0]=c>>16;d[1]=c>>8;d[2]=c;d[3]=255;
    }
   }
  }
  p->image(p->ctx,(PlzRect){x,y,edge,edge},15,rgba[i],96,96);
  return;
 }
 if(a&&!strcmp(a->title,"Switch Breakout")){
  const unsigned colors[]={0xff6072,0xffac45,0xf4db64,0x27cac7};
  fill(p,x,y,edge,edge,15,0x182043);
  for(int j=0;j<4;j++)for(int k=0;k<5;k++)if(j<2||k!=3)
   fill(p,x+7+k*17,y+14+j*10,15,8,2,colors[j]);
  fill(p,x+61,y+59,8,8,4,0xffffff);fill(p,x+31,y+78,35,6,3,0x84e7ff);return;
 }
 symbol(p,category_symbol(category),x+17,y+17,edge-34,0x099fcb);
}
static void paint_store_grid(const PlzStoreView*v,const PlzPaint*p){
 const unsigned white=0xffffff,fg=0x16465b,blue=0x007fa9,cyan=0x00b7de,muted=0x436d80;
 const unsigned surf=white;
 char b[256];
 wash(p,0,0,1280,720,white,0xd5f3fd);
 fill(p,0,0,1280,5,0,cyan);
 symbol(p,ART_BUILDING_STORE,28,21,49,cyan);
 type(p,85,15,220,60,32,blue,"Plaza Store");
 const char*cat=v->category?v->categories[v->category]:"All projects";
 type(p,314,16,565,55,31,fg,cat);
 snprintf(b,sizeof b,"%zu %s   /   Offline catalog",v->count,v->count==1?"result":"results");
 p->text(p->ctx,(PlzRect){867,21,370,44},20,muted,PLZ_TEXT_RIGHT,b);
 type(p,32,83,250,34,19,muted,"-   Categories");
 size_t c0=v->category/STORE_CATS_PAGE*STORE_CATS_PAGE;
 for(size_t i=0;i<STORE_CATS_PAGE&&c0+i<v->category_count;i++){
  unsigned c=(unsigned)(c0+i);PlzRect r=store_category(i);bool sel=c==v->category;
  if(sel){p->rect(p->ctx,r,19,blue);}
  symbol(p,category_symbol(v->categories[c]),r.x+12,r.y+6,25,sel?white:blue);
  type(p,r.x+47,r.y,164,r.h,19,sel?white:fg,c?v->categories[c]:"All projects");
  snprintf(b,sizeof b,"%zu",v->category_sizes[c]);
  p->text(p->ctx,(PlzRect){r.x+214,r.y,42,r.h},17,sel?white:muted,PLZ_TEXT_RIGHT,b);
 }
 type(p,34,492,250,28,16,muted,"L / R    Catalog source");
 for(unsigned i=0;i<2;i++){
  PlzRect r=store_source(i);bool selected=(v->tab==PLZ_STORE_INDEPENDENT)==(i==0);
  p->rect(p->ctx,r,19,selected?blue:0xc2e8f4);
  center(p,r,18,selected?white:fg,i?"Local HPAK index":"Curated projects");
 }
 PlzRect sr=store_search(),cr=store_compat();
 p->rect(p->ctx,sr,26,v->keyboard?cyan:0xadd7e6);
 fill(p,sr.x+2,sr.y+2,sr.w-4,sr.h-4,24,white);
 symbol(p,ART_SEARCH,sr.x+18,sr.y+12,28,blue);
 type(p,sr.x+61,sr.y+2,sr.w-84,48,20,*v->query?fg:muted,*v->query?v->query:"Y    Search projects");
 p->rect(p->ctx,cr,26,0xb7e9f4);
 snprintf(b,sizeof b,"+    %s",compat_label(v->compat));
 center(p,cr,20,fg,b);
 if(v->catalog_detail&&v->count){
  size_t idx=v->filtered[v->selected];const PlzPlazaEntry*a=v->tab==PLZ_STORE_INDEPENDENT?&plz_plaza_catalog[idx]:NULL;
  const PlzHpakEntry*h=a?NULL:&v->snapshot->catalog.row[idx];
  p->rect(p->ctx,(PlzRect){314,144,927,492},14,surf);
  product(p,a,a?a->category:h->category,324,151,96);
  txt(p,(PlzRect){424,154,797,48},32,fg,PLZ_TEXT_LEFT,a?a->title:h->title);
  snprintf(b,sizeof b,"Developer: %s",a?a->author:h->author);txt(p,(PlzRect){424,206,797,32},20,fg,PLZ_TEXT_LEFT,b);
  txt(p,(PlzRect){338,254,880,56},21,fg,PLZ_TEXT_LEFT,a?a->description:h->description);
  snprintf(b,sizeof b,"Recorded version: %s",a?a->version:h->version);txt(p,(PlzRect){338,319,880,38},22,fg,PLZ_TEXT_LEFT,b);
  if(a){
   snprintf(b,sizeof b,"Official source: %s",a->repository);txt(p,(PlzRect){338,365,880,38},20,fg,PLZ_TEXT_LEFT,b);
   snprintf(b,sizeof b,"License: %s",a->license);txt(p,(PlzRect){338,411,880,38},21,fg,PLZ_TEXT_LEFT,b);
   txt(p,(PlzRect){338,457,880,38},20,fg,PLZ_TEXT_LEFT,a->switch2_documented?"Switch 2 listed upstream; not Plaza-tested":"Switch 1 source listing; Switch 2 unverified");
  }else{
   snprintf(b,sizeof b,"%s index | %" PRIu64 " bytes | %s",h->repo_mask==3?"Core + Community":h->repo_mask&1?"Core":"Community",h->size,h->conflict?"Conflict":"Compatibility unverified");txt(p,(PlzRect){338,365,880,38},20,fg,PLZ_TEXT_LEFT,b);
   snprintf(b,sizeof b,"Recorded SHA-256: %.32s",h->sha256);txt(p,(PlzRect){338,411,880,38},20,fg,PLZ_TEXT_LEFT,b);
   txt(p,(PlzRect){338,457,880,38},20,fg,PLZ_TEXT_LEFT,h->sha256+32);
  }
  txt(p,(PlzRect){338,510,880,40},21,fg,PLZ_TEXT_LEFT,"Recorded metadata, not a live installed/update status");
  txt(p,(PlzRect){338,560,880,40},21,fg,PLZ_TEXT_LEFT,"Download unavailable: no verified package");
 }else{
  size_t first=v->selected/PAGE*PAGE,visible=v->keyboard?3:PAGE;
  if(v->keyboard&&v->selected>=first+3)first+=3;
  for(size_t i=0;i<visible&&first+i<v->count;i++){
   size_t row=first+i,idx=v->filtered[row];const PlzPlazaEntry*a=v->tab==PLZ_STORE_INDEPENDENT?&plz_plaza_catalog[idx]:NULL;
   const PlzHpakEntry*h=a?NULL:&v->snapshot->catalog.row[idx];PlzRect r=store_card(i);
   bool focus=row==v->selected;
   int x=r.x,y=r.y;
   fill(p,x,y+5,r.w,r.h,21,focus?0x86d6e8:0xc1e2ee);
   p->rect(p->ctx,r,20,focus?cyan:0xb6dce9);
   int border=focus?5:2;
   fill(p,x+border,y+border,r.w-2*border,r.h-2*border,20-border,white);
   if(focus)fill(p,x+78,y+3,r.w-156,5,2,cyan);
   product(p,a,a?a->category:h->category,x+102,y+18,96);
   center(p,(PlzRect){x+10,y+120,r.w-20,34},23,fg,a?a->title:h->title);
   center(p,(PlzRect){x+12,y+155,r.w-24,24},17,muted,a?a->author:h->author);
   const char*status=a?(a->switch2_documented?"Switch 2 listed":"Switch 1 listed"):h->conflict?"Index conflict":"Unverified";
   center(p,(PlzRect){x+10,y+179,r.w-20,22},15,blue,status);
  }
  if(!v->count){
   const bool no_records=v->tab==PLZ_STORE_CATALOG&&(!v->snapshot||!v->snapshot->catalog.count);
   txt(p,(PlzRect){314,166,927,70},27,fg,PLZ_TEXT_CENTER,v->busy?"Reading local index...":no_records?"No local catalog records":v->compat==PLZ_COMPAT_SWITCH2_VERIFIED?"No hardware-verified entries":"No matching projects");
   if(!v->busy)txt(p,(PlzRect){314,241,927,60},20,fg,PLZ_TEXT_CENTER,no_records?"X Refresh local metadata; no online download":v->compat==PLZ_COMPAT_SWITCH2_VERIFIED?"Upstream listings are not runtime verification. + to change filter.":"Change category, search, or compatibility (+).");
  }
  if(v->keyboard){
   fill(p,304,352,951,290,19,0xc1ebf6);
   for(size_t i=0;i<sizeof keys/sizeof *keys;i++){
    PlzRect k=store_key(i);bool sel=v->key==i;
    p->rect(p->ctx,k,12,sel?blue:white);
    center(p,k,19,sel?white:fg,keys[i]);
   }
  }else if(v->count>PAGE){
   center(p,store_prev(),19,blue,"ZL  Previous");
   center(p,store_next(),19,blue,"Next  ZR");
   size_t pages=(v->count+PAGE-1)/PAGE;
   if(pages<=12){
    for(size_t i=0;i<pages;i++)fill(p,771-(int)pages*12+(int)i*24,604,13,13,7,i==first/PAGE?blue:0x96ccde);
   }else{
    snprintf(b,sizeof b,"Page %zu of %zu",first/PAGE+1,pages);
    center(p,(PlzRect){470,591,615,41},19,fg,b);
   }
  }
 }
 fill(p,0,646,1280,74,0,white);
 for(int x=0;x<1280;x+=8)fill(p,x,646,4,2,0,0x9bd5e6);
 cue(p,42,668,165,"A",v->keyboard?"Type":v->catalog_detail?"Return":"Details",blue,white,fg);
 if(!v->catalog_detail){
  cue(p,206,668,170,"Y",v->keyboard?"Hide":"Search",blue,white,fg);
  if(!v->keyboard)cue(p,377,668,172,"X","Refresh",blue,white,fg);
 }
 if(v->tab==PLZ_STORE_CATALOG&&v->snapshot)snprintf(b,sizeof b,"Core %s  /  Community %s",source_text(v->snapshot->source[0]),source_text(v->snapshot->source[1]));
 else snprintf(b,sizeof b,"Browsing only   /   No downloads");
 center(p,(PlzRect){560,656,493,54},17,muted,b);
 cue(p,1126,668,130,"B","Back",blue,white,fg);
}
void plz_store_view_paint(const PlzStoreView*v,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal){
 if(!v||!v->active||!p||!p->text||!p->rect)return;
 uint32_t bg=plz_theme_color(style,pal,PLZ_BG),surf=plz_theme_color(style,pal,PLZ_SURFACE),fg=plz_theme_color(style,pal,PLZ_TEXT),ac=plz_theme_color(style,pal,PLZ_ACCENT);
 if(v->catalog_only){paint_store_grid(v,p);return;}
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);
 if(v->addons_only){
  if(!pal||!pal->mask){bg=0x161225;surf=0x28213d;fg=0xf9f6ff;ac=0xd4a0ff;}
  fill(p,0,0,1280,720,0,bg);
  symbol(p,ART_APPS,43,22,41,ac);
 }
 txt(p,(PlzRect){v->addons_only?100:40,15,834,54},32,fg,PLZ_TEXT_LEFT,v->addons_only?"Add-on Manager":v->catalog_only?"Homebrew Store / Offline catalog":"Plaza-NX2 / Store and add-ons");
 txt(p,(PlzRect){945,15,295,54},20,fg,PLZ_TEXT_RIGHT,"L/R Tabs");
 if(v->confirm||v->preview){
  p->rect(p->ctx,(PlzRect){120,92,1040,420},12,surf);
  if(v->preview){
   const PlzAddonInfo*o=v->preview->preview;char b[128];
   txt(p,(PlzRect){150,112,980,48},28,fg,PLZ_TEXT_LEFT,o->name);
   snprintf(b,sizeof b,"%s  |  version %s  |  %" PRIu64 " bytes",o->id,o->version,v->preview->package_bytes);
   txt(p,(PlzRect){150,168,980,45},22,fg,PLZ_TEXT_LEFT,b);
   txt(p,(PlzRect){150,222,980,48},20,fg,PLZ_TEXT_LEFT,o->description);
   snprintf(b,sizeof b,"%zu members / %zu dependencies  |  SHA-256 verified locally",o->files,o->deps);
   txt(p,(PlzRect){150,278,980,42},21,fg,PLZ_TEXT_LEFT,b);
   snprintf(b,sizeof b,"SHA-256 %.32s",o->sha256);
   txt(p,(PlzRect){150,322,980,33},22,fg,PLZ_TEXT_LEFT,b);
   txt(p,(PlzRect){150,352,980,33},22,fg,PLZ_TEXT_LEFT,o->sha256+32);
   txt(p,(PlzRect){150,391,980,40},20,fg,PLZ_TEXT_LEFT,v->preview->preview_absent?"Install data-only package? No code runs.":"Replace selected active version? Previous bytes retained.");
   txt(p,(PlzRect){150,433,980,45},20,fg,PLZ_TEXT_LEFT,"Confirm only if you trust this exact package digest.");
  }else{
   txt(p,(PlzRect){150,130,980,60},29,fg,PLZ_TEXT_CENTER,operation(v->pending.op));
   txt(p,(PlzRect){150,200,980,55},23,fg,PLZ_TEXT_CENTER,v->pending.op==PLZ_STORE_HPAK?"Verify installed loader and main against pinned upstream hashes.":v->pending.id);
   txt(p,(PlzRect){150,270,980,55},20,fg,PLZ_TEXT_CENTER,v->pending.op==PLZ_STORE_HPAK?"Blocks missing, staged or legacy files to prevent automatic migration/download.":"No physical files are removed. A retained version can be restored.");
   if(v->pending.op==PLZ_STORE_HPAK)txt(p,(PlzRect){150,340,980,55},20,fg,PLZ_TEXT_CENTER,"HPAK is a separate app. It manages its own network and package actions.");
  }
  button(p,(PlzRect){200,540,420,65},true,surf,fg,ac,"A Confirm");button(p,(PlzRect){660,540,420,65},false,surf,fg,ac,"B Cancel");return;
 }
 if(v->keyboard){
  txt(p,(PlzRect){44,92,1190,60},28,fg,PLZ_TEXT_LEFT,*v->query?v->query:v->addons_only?"Search name, ID, version or filename":"Search title, author or description");
  for(size_t i=0;i<sizeof keys/sizeof *keys;i++)button(p,key_rect(i),i==v->key,surf,fg,ac,keys[i]);
  button(p,footer(5),false,surf,fg,ac,"B Done");return;
 }
 if(v->addons_only){button(p,catalog_tab(0),v->tab==PLZ_STORE_INSTALLED,surf,fg,ac,"Installed data packages");button(p,catalog_tab(1),v->tab==PLZ_STORE_INBOX,surf,fg,ac,"Local inbox");}
 else if(v->catalog_only){button(p,catalog_tab(0),v->tab==PLZ_STORE_INDEPENDENT,surf,fg,ac,"Plaza catalog");button(p,catalog_tab(1),v->tab==PLZ_STORE_CATALOG,surf,fg,ac,"Local HPAK metadata");}
 else for(size_t i=0;i<4;i++)button(p,tab_rect(i),v->tab==(PlzStoreTab)i,surf,fg,ac,tabs[i]);
 size_t start=v->selected/PAGE*PAGE;
 for(size_t i=0;i<PAGE&&start+i<v->count;i++){
  size_t row=start+i;PlzRect r=row_rect(i);const char*name="";char b[128]="";
  if(v->tab==PLZ_STORE_INDEPENDENT){const PlzPlazaEntry*e=&plz_plaza_catalog[v->filtered[row]];name=e->title;snprintf(b,sizeof b,"%s  |  %s",e->category,e->license);}
  else if(v->tab==PLZ_STORE_CATALOG){const PlzHpakEntry*e=&v->snapshot->catalog.row[v->filtered[row]];name=e->title;snprintf(b,sizeof b,"%s  |  %s%s",e->version,e->category,e->conflict?"  |  conflict":"");}
  else if(v->tab==PLZ_STORE_INBOX){const PlzStoreInbox*e=&v->snapshot->inbox[v->filtered[row]];name=e->filename;snprintf(b,sizeof b,"%" PRIu64 " bytes  |  A inspect",e->size);}
  else {const PlzAddonListing*e=&v->snapshot->installed[v->filtered[row]];name=*e->name?e->name:e->id;snprintf(b,sizeof b,"%s  |  %s",e->version,e->status!=PLZ_ADDON_OK?plz_addon_result_name(e->status):e->state.enabled?"Enabled":e->state.current[0]?"Disabled":"Removed");}
  p->rect(p->ctx,r,8,row==v->selected?ac:surf);if(row==v->selected)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},6,surf);
  int inset=v->addons_only?65:15;
  if(v->addons_only)symbol(p,v->tab==PLZ_STORE_INBOX?ART_CODE:ART_APPS,r.x+15,r.y+14,32,ac);
  txt(p,(PlzRect){r.x+inset,r.y+3,r.w-inset-15,31},22,fg,PLZ_TEXT_LEFT,name);txt(p,(PlzRect){r.x+inset,r.y+34,r.w-inset-15,24},17,fg,PLZ_TEXT_LEFT,b);
 }
 p->rect(p->ctx,(PlzRect){620,145,620,461},12,surf);char b[180];
 if(v->addons_only){
  fill(p,620,170,5,408,2,ac);
  snprintf(b,sizeof b,"Search: %.48s  |  %zu %s",*v->query?v->query:"All",v->count,v->count==1?"match":"matches");details(p,fg,148,b);
  if(v->tab==PLZ_STORE_INBOX){
   if(v->snapshot&&v->selected<v->count){
    const PlzStoreInbox*r=&v->snapshot->inbox[v->filtered[v->selected]];details(p,fg,195,r->filename);
    snprintf(b,sizeof b,"%" PRIu64 " bytes | Not yet inspected",r->size);details(p,fg,242,b);
    details(p,fg,289,"A: inspect exact package digest");
    details(p,fg,336,"Installation requires separate confirmation.");
   }else details(p,fg,195,v->busy?"Reading local inbox...":*v->query?"No matching files":"No .plzaddon / .plzpkg files");
   details(p,fg,383,"Only data archives from addon-inbox/.");
   if(v->snapshot&&v->snapshot->inbox_result!=PLZ_ADDON_OK)details(p,fg,430,plz_addon_result_name(v->snapshot->inbox_result));
  }else{
   const PlzAddonListing*r=selected_installed(v);
   if(r){
    details(p,fg,195,*r->name?r->name:r->id);
    snprintf(b,sizeof b,"ID: %s | Version: %s",r->id,*r->version?r->version:"Unknown");details(p,fg,242,b);
    if(r->status!=PLZ_ADDON_OK)snprintf(b,sizeof b,"Validation: %s",plz_addon_result_name(r->status));
    else snprintf(b,sizeof b,"%s",*r->state.current?r->state.enabled?"Validated generation / Enabled":"Validated generation / Disabled":"Removed / No active generation");
    details(p,fg,289,b);
    if(*r->state.current){snprintf(b,sizeof b,"%sSHA-256 %.32s",r->status==PLZ_ADDON_OK?"":"Recorded ",r->state.current);details(p,fg,336,b);details(p,fg,380,r->state.current+32);}
    details(p,fg,428,*r->state.previous?"Retained previous generation available":"No retained previous generation");
   }else details(p,fg,195,v->busy?"Reading installed packages...":*v->query?"No matching packages":"No installed data packages");
   if(v->snapshot&&v->snapshot->installed_result!=PLZ_ADDON_OK)details(p,fg,475,plz_addon_result_name(v->snapshot->installed_result));
  }
  details(p,fg,528,"Local data only. No executable add-ons.");
 }else if(v->tab==PLZ_STORE_INDEPENDENT){
  snprintf(b,sizeof b,"Filter: %s | Search: %.60s",*v->categories[v->category]?v->categories[v->category]:"All",*v->query?v->query:"All");details(p,fg,148,b);
  snprintf(b,sizeof b,"%zu projects | Offline curated source index",PLZ_PLAZA_COUNT);details(p,fg,195,b);
  if(v->count){const PlzPlazaEntry*e=&plz_plaza_catalog[v->filtered[v->selected]];
   details(p,fg,242,e->title);snprintf(b,sizeof b,"%s | %s",e->author,e->license);details(p,fg,289,b);
   details(p,fg,336,e->description);snprintf(b,sizeof b,"GitHub: %s",e->repository);txt(p,(PlzRect){635,383,585,43},17,fg,PLZ_TEXT_LEFT,b);
   snprintf(b,sizeof b,"Version: %s | %s",e->version,e->switch2_documented?"Switch 2 listed upstream":"Switch 1 documented");details(p,fg,430,b);
   details(p,fg,477,e->switch2_documented?"Switch 2: upstream claim; not Plaza-tested":"Switch 2 compatibility: unverified");
  }else details(p,fg,242,"No matching Plaza projects");
  details(p,fg,528,"Download unavailable: no verified package.");
 }else if(v->tab==PLZ_STORE_CATALOG){
  snprintf(b,sizeof b,"Filter: %s  |  Search: %.60s",*v->categories[v->category]?v->categories[v->category]:"All",*v->query?v->query:"All");details(p,fg,148,b);
  if(v->snapshot){snprintf(b,sizeof b,"Local indexes: core %s | community %s",source_text(v->snapshot->source[0]),source_text(v->snapshot->source[1]));details(p,fg,195,b);}
  if(v->count){const PlzHpakEntry*e=&v->snapshot->catalog.row[v->filtered[v->selected]];details(p,fg,242,e->title);snprintf(b,sizeof b,"%s  |  %.80s",e->version,e->author);details(p,fg,289,b);details(p,fg,336,e->description);snprintf(b,sizeof b,"%" PRIu64 " bytes  |  %s",e->size,e->kind==PLZ_HPAK_NRO?"NRO":e->kind==PLZ_HPAK_ZIP?"ZIP":"Other");details(p,fg,383,b);snprintf(b,sizeof b,"SHA-256 %.32s",e->sha256);details(p,fg,430,b);details(p,fg,477,e->sha256+32);}
  else{details(p,fg,245,"No matching local catalog entries");details(p,fg,292,"Save local snapshots as store/core.json and store/community.json");details(p,fg,339,"https://hpak.ouncebrew.org/core/repo.json");details(p,fg,386,"https://hpak.ouncebrew.org/community/repo.json");}
  details(p,fg,528,v->catalog_only?"Read-only. No install or download.":"Browse only. Use separate HPAK to install apps.");
 }else if(v->tab==PLZ_STORE_INBOX){
  details(p,fg,158,"Data-only Plaza optional packages");
  details(p,fg,208,"Copy .plzaddon or .plzpkg into addon-inbox/");
  details(p,fg,258,"A: inspect exact SHA-256, then confirm");
  details(p,fg,308,"No executable launch or ZIP extraction");
  if(v->snapshot&&v->snapshot->inbox_result!=PLZ_ADDON_OK)details(p,fg,358,plz_addon_result_name(v->snapshot->inbox_result));
 }else{
  details(p,fg,158,"Installed Plaza data add-ons");
  details(p,fg,208,"A: toggle enabled  |  Y: reversible remove");
  details(p,fg,258,"+: rollback retained version");
  const PlzAddonListing*r=selected_installed(v);
  if(r){details(p,fg,308,r->id);if(*r->state.current){snprintf(b,sizeof b,"SHA-256 %.32s",r->state.current);details(p,fg,358,b);details(p,fg,408,r->state.current+32);}else details(p,fg,358,"No active generation");details(p,fg,458,*r->state.previous?"Previous generation available":"No previous generation");}
  if(v->snapshot&&v->snapshot->installed_result!=PLZ_ADDON_OK)details(p,fg,458,plz_addon_result_name(v->snapshot->installed_result));
 }
 button(p,(PlzRect){40,558,180,48},false,surf,fg,ac,"ZL Previous");
 button(p,(PlzRect){425,558,180,48},false,surf,fg,ac,"ZR Next");
 snprintf(b,sizeof b,"%zu / %zu pages",v->count?start/PAGE+1:0,(v->count+PAGE-1)/PAGE);txt(p,(PlzRect){222,558,200,48},20,fg,PLZ_TEXT_CENTER,b);
 txt(p,(PlzRect){40,610,1200,35},19,fg,PLZ_TEXT_LEFT,v->busy?"Optional data loading on background thread":v->notice);
 if(v->addons_only){const PlzAddonListing*r=v->tab==PLZ_STORE_INSTALLED?selected_installed(v):NULL;
  bool active=r&&r->status==PLZ_ADDON_OK&&*r->state.current,previous=r&&r->status==PLZ_ADDON_OK&&*r->state.previous;
  const char*actions[]={v->tab==PLZ_STORE_INBOX?(v->count?"A Inspect":""):active?"A Toggle":"","X Refresh","Y Search",previous?"+ Rollback":"",active?"- Remove":"","B Back"};
  for(size_t i=0;i<6;i++)if(*actions[i])button(p,footer(i),false,surf,fg,ac,actions[i]);
  return;}
 const char*buttons[]={(v->tab==PLZ_STORE_CATALOG||v->tab==PLZ_STORE_INDEPENDENT)?"":v->tab==PLZ_STORE_INBOX?"A Inspect":"A Toggle","X Refresh",(v->tab==PLZ_STORE_CATALOG||v->tab==PLZ_STORE_INDEPENDENT)?"Y Search":v->tab==PLZ_STORE_INSTALLED?"Y Remove":"",v->tab==PLZ_STORE_CATALOG&&!v->catalog_only?"+ Open HPAK":v->tab==PLZ_STORE_INSTALLED?"+ Rollback":"",(v->tab==PLZ_STORE_CATALOG||v->tab==PLZ_STORE_INDEPENDENT)?"- Category":"","B Back"};
 for(size_t i=0;i<6;i++)if(*buttons[i]&&(i||v->tab!=PLZ_STORE_CATALOG))button(p,footer(i),false,surf,fg,ac,buttons[i]);
}
