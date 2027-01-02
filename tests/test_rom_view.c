/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "rom_view.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned checks,rects,labels;
#define CHECK(q) do{assert(q);checks++;}while(0)
/* Recording shim verifies bounds on every displayed component. */
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)ctx;(void)radius;(void)color;CHECK(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);rects++;}
static void text(void*ctx,PlzRect r,int px,uint32_t color,PlzTextAlign align,const char*s){(void)ctx;(void)align;(void)color;CHECK(s!=NULL&&px>=17&&r.x>=0&&r.y>=0&&r.x+r.w<=1280&&r.y+r.h<=720);labels++;}
static void fixture(const char*r,int i){char path[512];snprintf(path,sizeof path,"%s/roms/Game %03d.nes",r,i);FILE*f=fopen(path,"wb");CHECK(f!=NULL);unsigned char h[16]={0};memcpy(h,"NES\x1a",4);h[4]=1;CHECK(fwrite(h,1,sizeof h,f)==sizeof h&&fseeko(f,16399,SEEK_SET)==0&&fputc(0,f)!=EOF&&fclose(f)==0);}
int main(void){
    char root[]="/tmp/plz-rom-view-XXXXXX",path[512];CHECK(mkdtemp(root)!=NULL);snprintf(path,sizeof path,"%s/roms",root);CHECK(mkdir(path,0700)==0);
    for(int i=0;i<50;i++)fixture(root,i);
    PlzRomCatalog*c=plz_rom_catalog_new(root,NULL,0,100);CHECK(c!=NULL);
    PlzRomPreferences*p=plz_rom_preferences_new();PlzRomView*v=plz_rom_view_new(c,p);CHECK(v!=NULL);
    PlzRomScanState st;while((st=plz_rom_catalog_step(c,3))==PLZ_ROMSCAN_ACTIVE)CHECK(plz_rom_view_sync(v,st));CHECK(plz_rom_view_sync(v,st));CHECK(st==PLZ_ROMSCAN_DONE);
    CHECK(plz_rom_view_count(v)==PLZ_ROM_SYSTEM_COUNT+3);CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_count(v)==50);
    CHECK(!strcmp(plz_rom_view_selected(v)->title,"Game 000"));CHECK(!plz_rom_view_grid(v));CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_LAYOUT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_grid(v));
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_RIGHT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==1);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==4);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==10);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_LEFT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==9);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_UP)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==6);
    CHECK(plz_rom_view_touch(v,400,130)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==7);
    CHECK(!strcmp(plz_rom_view_selected(v)->title,"Game 007"));
    CHECK(plz_rom_view_touch(v,900,640)==PLZ_ROM_VIEW_CHANGED&&!plz_rom_view_grid(v)&&plz_rom_view_index(v)==7);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_PREV)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_index(v)==0);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_index(v)==7);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_FAVOURITE)==PLZ_ROM_VIEW_SAVE_REQUIRED);CHECK(plz_rom_view_index(v)==0);CHECK(!strcmp(plz_rom_view_selected(v)->title,"Game 007"));
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_SORT)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_alphabetical(v)&&plz_rom_view_index(v)==7);
    CHECK(!strcmp(plz_rom_view_selected(v)->title,"Game 007"));
    CHECK(plz_rom_view_touch(v,1130,640)==PLZ_ROM_VIEW_CHANGED&&!plz_rom_view_alphabetical(v)&&plz_rom_view_index(v)==0);
    CHECK(!strcmp(plz_rom_view_selected(v)->title,"Game 007"));
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_PIN)==PLZ_ROM_VIEW_SAVE_REQUIRED);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_LINK)==PLZ_ROM_VIEW_ASSOCIATE);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_ENTRY);
    CHECK(plz_rom_view_query(v,"gAmE 04"));CHECK(plz_rom_view_count(v)==10);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_index(v)==7);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_index(v)==9);
    CHECK(plz_rom_view_query(v,"not present"));CHECK(plz_rom_view_count(v)==0);
    PlzPaint paint={rect,text,NULL,NULL};
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_rom_view_paint(v,&paint,(PlzStyle)style,NULL);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_count(v)==1);
    CHECK(!strcmp(plz_rom_view_selected(v)->title,"Game 007"));
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_rom_view_paint(v,&paint,(PlzStyle)style,NULL);
    CHECK(plz_rom_view_touch(v,900,480)==PLZ_ROM_VIEW_SAVE_REQUIRED);CHECK(plz_rom_view_count(v)==0);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED);CHECK(plz_rom_view_count(v)==1);
    CHECK(plz_rom_view_touch(v,1120,480)==PLZ_ROM_VIEW_SAVE_REQUIRED);CHECK(plz_rom_view_count(v)==0);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_rom_view_paint(v,&paint,(PlzStyle)style,NULL);
    CHECK(plz_rom_view_count(v)==PLZ_ROM_SYSTEM_COUNT+3);
    /* All categories remain visible with no files. Navigate to SNES (empty). */
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_count(v)==0);
    CHECK(plz_rom_view_query(v,"Game"));CHECK(plz_rom_view_count(v)==0);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED);
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_rom_view_paint(v,&paint,(PlzStyle)style,NULL);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_BACK);
    plz_rom_view_show_apps(v);
    while(plz_rom_view_index(v)>0)CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_UP)==PLZ_ROM_VIEW_CHANGED);
    for(int i=0;i<3;i++)CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_console_focus(v)==PLZ_ROM_NES);
    CHECK(plz_rom_view_command(v,PLZ_ROM_VIEW_FAVOURITE)==PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED);
    CHECK(plz_rom_view_remembered_console(v)==PLZ_ROM_NES);
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_rom_view_paint(v,&paint,(PlzStyle)style,NULL);
    PlzRomView*restored=plz_rom_view_new(c,p);CHECK(restored&&plz_rom_view_console_focus(restored)==PLZ_ROM_NES);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_count(restored)==50);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_touch(restored,900,480)==PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED);
    CHECK(plz_rom_view_remembered_console(restored)==PLZ_ROM_UNKNOWN);
    CHECK(plz_rom_view_touch(restored,900,480)==PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED);
    PlzRomPreferences*empty=plz_rom_preferences_new();PlzRomView*deferred=plz_rom_view_new(c,empty);
    CHECK(deferred&&plz_rom_view_console_focus(deferred)==PLZ_ROM_UNKNOWN);
    CHECK(plz_rom_view_rebind(deferred,c,p,st)&&plz_rom_view_console_focus(deferred)==PLZ_ROM_NES);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_console_focus(restored)==PLZ_ROM_SNES);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_PIN)==PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED);
    CHECK(plz_rom_view_console_focus(restored)==PLZ_ROM_SNES&&plz_rom_view_index(restored)==3&&plz_rom_view_console_pinned(restored,PLZ_ROM_SNES));
    CHECK(plz_rom_view_touch(restored,920,540)==PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED);
    CHECK(plz_rom_view_console_focus(restored)==PLZ_ROM_SNES&&plz_rom_view_index(restored)==4&&!plz_rom_view_console_pinned(restored,PLZ_ROM_SNES));
    CHECK(plz_rom_view_touch(restored,920,540)==PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_console_focus(restored)==PLZ_ROM_NES);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_PIN)==PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED);
    CHECK(plz_rom_view_console_focus(restored)==PLZ_ROM_NES&&plz_rom_view_index(restored)==3&&plz_rom_view_console_pinned(restored,PLZ_ROM_SNES)&&plz_rom_view_console_pinned(restored,PLZ_ROM_NES));
    CHECK(plz_rom_view_count(restored)==PLZ_ROM_SYSTEM_COUNT+3);
    for(int style=PLZ_WII;style<PLZ_STYLE_COUNT;style++)plz_rom_view_paint(restored,&paint,(PlzStyle)style,NULL);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_count(restored)==50);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_console_focus(restored)==PLZ_ROM_SNES);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_count(restored)==0);
    plz_rom_view_show_apps(restored);
    /* Refreshing a committed preference snapshot must update category
       totals and sorted rows together, retaining the selected identity
       when favorites reorder a large page. */
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED);
    const PlzRomEntry*chosen=plz_rom_view_selected(restored);CHECK(chosen!=NULL);
    char selected_id[PLZ_ROM_ID_CAP];memcpy(selected_id,chosen->id,sizeof selected_id);
    PlzRomPreferences*updated=plz_rom_preferences_clone(p);CHECK(updated!=NULL);
    CHECK(plz_rom_preference_favourite(updated,selected_id,true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference_pin(updated,selected_id,true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_view_rebind(restored,c,updated,st));
    CHECK(plz_rom_view_index(restored)==0&&plz_rom_view_count(restored)==50);
    CHECK(!strcmp(plz_rom_view_selected(restored)->id,selected_id));
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_UP)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_count(restored)==1);
    CHECK(!strcmp(plz_rom_view_selected(restored)->id,selected_id));
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_UP)==PLZ_ROM_VIEW_CHANGED);
    CHECK(plz_rom_view_command(restored,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED&&plz_rom_view_count(restored)==1);
    CHECK(!strcmp(plz_rom_view_selected(restored)->id,selected_id));
    plz_rom_view_free(deferred);plz_rom_preferences_free(empty);plz_rom_view_free(restored);plz_rom_preferences_free(updated);
    plz_rom_view_free(v);plz_rom_preferences_free(p);plz_rom_catalog_free(c);
    printf("ROM view: %u assertions, %u bounded rectangles, %u bounded labels, six theme paints\n",checks,rects,labels);return 0;
}
