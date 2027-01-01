/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "tutorial.h"
#include "../core/config_replace.h"
#include <string.h>
#define PATH_CAP 2048
#define TUT_SIZE 13
#define TUT_PAGES PLZ_TUTORIAL_PAGES
static uint32_t crc(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c^UINT32_MAX;}
static bool path(char*out,const char*d,const char*n){
 if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;
 int len=snprintf(out,PATH_CAP,"%s/%s",d,n);return len>0&&len<PATH_CAP;
}
static PlzTutorialResult read_pref(const char*p,PlzTutorialPreferences*out){
 struct stat st;if(plz_config_stat(p,&st))return errno==ENOENT?PLZ_TUTORIAL_MISSING:PLZ_TUTORIAL_IO;
 if(!S_ISREG(st.st_mode)||st.st_size!=TUT_SIZE)return PLZ_TUTORIAL_INVALID;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_TUTORIAL_IO;unsigned char b[TUT_SIZE];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF;
 bool io=ferror(f);if(fclose(f))io=true;if(io)return PLZ_TUTORIAL_IO;
 if(!ok||memcmp(b,"PLZTUT01",8)||b[8]>1)return PLZ_TUTORIAL_INVALID;
 uint32_t sum=0;for(unsigned i=0;i<4;i++)sum|=(uint32_t)b[9+i]<<(i*8);
 if(sum!=crc(b,9))return PLZ_TUTORIAL_INVALID;
 out->dismissed=b[8]!=0;return PLZ_TUTORIAL_OK;
}
static PlzReplaceState validator(const char*p){PlzTutorialPreferences x;PlzTutorialResult r=read_pref(p,&x);return r==PLZ_TUTORIAL_OK?PLZ_REPLACE_VALID:r==PLZ_TUTORIAL_MISSING?PLZ_REPLACE_MISSING:r==PLZ_TUTORIAL_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;}
PlzTutorialResult plz_tutorial_load(const char*d,PlzTutorialPreferences*out){
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP];if(!out||!path(p,d,"tutorial.v1")||!path(bak,d,"tutorial.v1.bak")||!path(tmp,d,"tutorial.v1.tmp"))return PLZ_TUTORIAL_IO;
 PlzTutorialResult r=read_pref(p,out);if(r!=PLZ_TUTORIAL_INVALID&&r!=PLZ_TUTORIAL_MISSING)return r;
 PlzTutorialResult b=read_pref(bak,out);if(b==PLZ_TUTORIAL_OK)return b;
 if(r==PLZ_TUTORIAL_MISSING&&b==PLZ_TUTORIAL_MISSING&&read_pref(tmp,out)==PLZ_TUTORIAL_OK)return PLZ_TUTORIAL_OK;
 return b==PLZ_TUTORIAL_MISSING?r:b;
}
PlzTutorialResult plz_tutorial_save(const char*d,const PlzTutorialPreferences*prefs){
 if(!prefs)return PLZ_TUTORIAL_INVALID;
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP],q[PATH_CAP];
 if(!path(p,d,"tutorial.v1")||!path(bak,d,"tutorial.v1.bak")||!path(tmp,d,"tutorial.v1.tmp")||!path(q,d,"tutorial.v1.corrupt"))return PLZ_TUTORIAL_IO;
 PlzReplaceState prepared=plz_config_prepare(d,p,bak,tmp,q,validator);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_TUTORIAL_INVALID:PLZ_TUTORIAL_IO;
 unsigned char b[TUT_SIZE];memcpy(b,"PLZTUT01",8);b[8]=prefs->dismissed?1:0;uint32_t sum=crc(b,9);for(unsigned i=0;i<4;i++)b[9+i]=(unsigned char)(sum>>(i*8));
 FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_TUTORIAL_IO;bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_TUTORIAL_IO;}
 return plz_config_commit(d,p,bak,tmp,q,validator)?PLZ_TUTORIAL_OK:PLZ_TUTORIAL_IO;
}
bool plz_tutorial_should_offer(const PlzTutorialPreferences*p){return p&&!p->dismissed;}
void plz_tutorial_open(PlzTutorialScreen*s,bool first){if(s)*s=(PlzTutorialScreen){.active=true,.prompt=first,.page=0};}
PlzTutorialOutcome plz_tutorial_command(PlzTutorialScreen*s,PlzTutorialPreferences*p,PlzTutorialCommand cmd){
 if(!s||!p||!s->active||(unsigned)cmd>PLZ_TUTORIAL_NEXT)return PLZ_TUTORIAL_STAY;
 if(cmd==PLZ_TUTORIAL_SKIP||(s->prompt&&cmd==PLZ_TUTORIAL_BACK)||(!s->prompt&&!s->page&&cmd==PLZ_TUTORIAL_BACK)){
  p->dismissed=true;s->active=false;return PLZ_TUTORIAL_DONE;
 }
 if(s->prompt){if(cmd==PLZ_TUTORIAL_ACCEPT||cmd==PLZ_TUTORIAL_NEXT)s->prompt=false;return PLZ_TUTORIAL_STAY;}
 if(cmd==PLZ_TUTORIAL_PREVIOUS||cmd==PLZ_TUTORIAL_BACK){if(s->page)s->page--;return PLZ_TUTORIAL_STAY;}
 if(cmd==PLZ_TUTORIAL_ACCEPT||cmd==PLZ_TUTORIAL_NEXT){if(s->page+1<TUT_PAGES)s->page++;else{p->dismissed=true;s->active=false;return PLZ_TUTORIAL_DONE;}}
 return PLZ_TUTORIAL_STAY;
}
static void rect(const PlzPaint*p,int x,int y,int w,int h,int radius,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},radius,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int px,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},px,c,PLZ_TEXT_LEFT,s);}
void plz_tutorial_paint(const PlzTutorialScreen*s,const PlzControls*c,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!s||!s->active||s->page>=TUT_PAGES||!p||!p->text||!p->rect)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT);
 const char*open=plz_controls_action_button_name(c,PLZ_CONTROL_OPEN),*back=plz_controls_action_button_name(c,PLZ_CONTROL_BACK);
 const char*opts=plz_controls_action_button_name(c,PLZ_CONTROL_OPTIONS),*fav=plz_controls_action_button_name(c,PLZ_CONTROL_FAVOURITE);
 const char*prev=plz_controls_action_button_name(c,PLZ_CONTROL_PREVIOUS),*next=plz_controls_action_button_name(c,PLZ_CONTROL_NEXT);
 const char*search=plz_controls_action_button_name(c,PLZ_CONTROL_SEARCH),*settings=plz_controls_action_button_name(c,PLZ_CONTROL_SETTINGS);
 char line[160],hint[160];const char*const titles[]={"Open and navigate","Find any application","Make virtual folders","Mark favourites","Choose your style","Use custom themes","Make the menu accessible","Arrange Home and toolbar","Manage kaiHEN safely","Music and user files","Overlays and returning"};
 rect(p,0,0,1280,720,0,bg);txt(p,64,16,1152,60,34,text,"Welcome to Plaza-NX2");
 rect(p,64,96,1152,478,16,surface);
 if(s->prompt){
  txt(p,88,122,1104,64,30,text,"Would you like a quick tour?");
  txt(p,88,225,1104,56,24,text,"Eleven quick tips for navigation, organization, and optional tools.");
  txt(p,88,295,1104,56,24,text,"Skip now or reopen this guide later in Settings.");
  snprintf(hint,sizeof hint,"A  Start tour     B  Skip");
 }else{
  txt(p,88,122,1104,64,30,text,titles[s->page]);
  switch(s->page){
  case 0:snprintf(line,sizeof line,"Use D-pad or stick to select. %s opens. %s goes back.",open,back);txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"%s / %s switch pages or scroll quickly. Watch the page indicator.",prev,next);break;
  case 1:snprintf(line,sizeof line,"%s opens Search. Type part of a name with the on-screen keyboard.",search);txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Filter Homebrew, Games, Favourites, Recent, Added or Folders.");break;
  case 2:snprintf(line,sizeof line,"%s opens Options. Create a virtual folder or move selected apps.",opts);txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Folders appear on Home. Moving entries never moves SD files.");break;
  case 3:snprintf(line,sizeof line,"%s toggles a favourite on the selected application.",fav);txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"A visible star marks favourites; Homebrew puts them first.");break;
  case 4:snprintf(line,sizeof line,"%s opens Settings. Choose Appearance to change menu styles.",settings);txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Page buttons are for navigation, not changing styles.");break;
  case 5:snprintf(line,sizeof line,"Settings > Themes applies built-in styles and supported custom assets.");txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Place compatible wallpapers, colors and audio in the theme folder.");break;
  case 6:snprintf(line,sizeof line,"Settings > Accessibility offers readable text, contrast, motion and hints.");txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Settings > Controls changes page, open, search and other button bindings.");break;
  case 7:snprintf(line,sizeof line,"Hold %s or touch a Home tile to pick it up. Release and confirm.",open);txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Settings > Toolbar edits shortcuts. Home placement has Undo and Reset.");break;
  case 8:snprintf(line,sizeof line,"Settings > kaiHEN reads actual plugin state when the service is available.");txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Confirm Start, Stop or Restart only when tools are not in use.");break;
  case 9:snprintf(line,sizeof line,"Settings > Audio > Local Music Player browses your WAV/Opus files.");txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Storage opens a read-only browser. Confirm optional guarded file actions.");break;
  default:snprintf(line,sizeof line,"Existing Ultrahand installations use their own C-button overlay.");txt(p,88,215,1104,50,24,text,line);snprintf(line,sizeof line,"Returning from games depends on their supported backend; keep saves safe.");break;
  }
  txt(p,88,285,1104,50,24,text,line);
  snprintf(line,sizeof line,"Step %u of %u",s->page+1,TUT_PAGES);txt(p,88,496,1104,44,21,text,line);
  snprintf(hint,sizeof hint,"A  %s     B  Previous / exit     X  Skip",s->page+1==TUT_PAGES?"Finish":"Next");
 }
 txt(p,64,622,1152,58,22,text,hint);
}
