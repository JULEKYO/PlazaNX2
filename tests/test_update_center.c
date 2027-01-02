#include "update_center.h"
#include "update_view.h"
#include "release_check.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void r(void*c,PlzRect b,int rad,uint32_t rgb){(void)c;(void)rad;(void)rgb;assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
typedef struct {PlzRect boxes[64];size_t n;} TextBoxes;
static void t(void*c,PlzRect b,int f,uint32_t rgb,PlzTextAlign a,const char*s){
 (void)a;assert(f>0&&s);r(c,b,0,rgb);
 TextBoxes*x=c;assert(x&&x->n<64);
 for(size_t i=0;i<x->n;i++){PlzRect o=x->boxes[i];assert(b.x>=o.x+o.w||o.x>=b.x+b.w||b.y>=o.y+o.h||o.y>=b.y+b.h);}
 x->boxes[x->n++]=b;
}
static void preview_text(void*c,PlzRect b,int f,uint32_t rgb,PlzTextAlign a,const char*s){(void)a;assert(f>0&&s);r(c,b,0,rgb);assert(b.x>=642&&b.y>=173&&b.x+b.w<=1192&&b.y+b.h<=482);}
static void preview_image(void*c,PlzRect b,int radius,const uint8_t*rgba,unsigned w,unsigned h){r(c,b,radius,0);assert(rgba&&((w<=64&&h<=64)||(w==96&&h==96&&plz_polished_art_index(rgba,w,h)>=0)));assert(b.x>=642&&b.y>=173&&b.x+b.w<=1192&&b.y+b.h<=482);}
int main(void){
 PlzUpdateCenter c;plz_update_init(&c);assert(c.row[0].status==PLZ_UPDATE_UNCHECKED);
 assert(plz_update_release(&c,PLZ_UPDATE_BRERUN,"v1.3")&&c.row[1].status==PLZ_UPDATE_UNKNOWN_INSTALLED);
 assert(plz_update_installed(&c,PLZ_UPDATE_BRERUN,"1.2")&&c.row[1].status==PLZ_UPDATE_AVAILABLE);
 assert(plz_update_installed(&c,PLZ_UPDATE_KAIHEN,"1.0")&&plz_update_release(&c,PLZ_UPDATE_KAIHEN,"1.0.0")&&c.row[2].status==PLZ_UPDATE_CURRENT);
 assert(plz_update_installed(&c,PLZ_UPDATE_KAIHEN,"20261208.1")&&c.row[2].status==PLZ_UPDATE_UNCOMPARABLE);
 assert(plz_update_installed(&c,PLZ_UPDATE_KAIHEN,"1.0.0-fork")&&c.row[2].status==PLZ_UPDATE_UNCOMPARABLE);
 assert(!plz_update_release(&c,PLZ_UPDATE_BRERUN,"https://wrong.com")&&!strcmp(c.row[1].latest,"v1.3"));
 const char *good="{\"body\":\"nested { text \\n\",\"assets\":[{\"name\":\"dummy\",\"size\":17}],\"tag_name\":\"v1.3\",\"html_url\":\"https://github.com/byizmysh/nx2-brerun/releases/tag/v1.3\",\"draft\":false,\"prerelease\":false}";
 assert(plz_release_parse(&c,PLZ_UPDATE_BRERUN,good,strlen(good)));
 assert(!plz_release_parse(&c,PLZ_UPDATE_KAIHEN,good,strlen(good)));
 const char *bad="{\"tag_name\":\"v1.3\",\"html_url\":\"https://github.com/byizmysh/nx2-brerun/releases/tag/v1.3\",\"draft\":false,\"prerelease\":true}";
 assert(!plz_release_parse(&c,PLZ_UPDATE_BRERUN,bad,strlen(bad)));
 assert(!plz_release_parse(&c,PLZ_UPDATE_BRERUN,good,strlen(good)-1));
 plz_update_error(&c,PLZ_UPDATE_BRERUN);assert(c.row[1].status==PLZ_UPDATE_ERROR&&!c.row[1].latest[0]);
 assert(!strcmp(plz_update_api(PLZ_UPDATE_PLAZA),"https://api.github.com/repos/JULEKYO/PlazaNX2/releases/latest"));
 plz_update_move(&c,-1);assert(c.selected==2);plz_update_move(&c,1);assert(c.selected==0);
 assert(!plz_update_handoff_path(PLZ_UPDATE_PLAZA)&&!plz_update_handoff_path(PLZ_UPDATE_KAIHEN)&&!strcmp(plz_update_handoff_path(PLZ_UPDATE_BRERUN),"sdmc:/switch/nx2-brerun/nx2-brerun.nro"));
 TextBoxes boxes={0};PlzPaint p={r,t,&boxes,NULL};for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){for(unsigned j=0;j<PLZ_UPDATE_COUNT;j++){c.selected=j;boxes.n=0;plz_update_paint(&c,&p,(PlzStyle)i,NULL);}boxes.n=0;plz_settings_paint(1,&p,(PlzStyle)i,NULL);}
 PlzSettingsSummary summary={0};for(unsigned k=0;k<PLZ_SETTINGS_COUNT;k++)snprintf(summary.value[k],64,"Current value %u",k);for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned k=0;k<PLZ_SETTINGS_COUNT;k++){boxes.n=0;plz_settings_paint_summary(k,&summary,"Saved",&p,(PlzStyle)st,NULL);assert(boxes.n>=33);if(plz_settings_can_reset(k)){boxes.n=0;plz_settings_reset_paint(k,&p,(PlzStyle)st,NULL);assert(boxes.n==6);}}
 PlzPaint pp={r,preview_text,NULL,preview_image};PlzVisualEntry sample[50]={0};static const uint8_t forbidden_art[4]={0};for(unsigned k=0;k<50;k++){sample[k].name="Application";sample[k].symbol="HB";sample[k].icon_rgba=forbidden_art;sample[k].icon_w=sample[k].icon_h=128;}for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){plz_settings_style_preview(&pp,(PlzRect){642,173,550,309},(PlzStyle)st,NULL,NULL,sample,50);plz_settings_style_preview(&pp,(PlzRect){642,173,550,309},(PlzStyle)st,NULL,NULL,NULL,0);}
 PlzSettingsPanel panel={0};panel.count=16;panel.selected=9;panel.active=true;for(size_t i=0;i<panel.count;i++){snprintf(panel.row[i].name,sizeof panel.row[i].name,"Option %zu",i);snprintf(panel.row[i].value,sizeof panel.row[i].value,"100%%");panel.row[i].adjustable=true;}strcpy(panel.hint_a,"A Save");strcpy(panel.hint_b,"B Categories");for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned c=0;c<PLZ_SETTINGS_COUNT;c++){panel.category=c;boxes.n=0;plz_settings_split_paint(&panel,&p,(PlzStyle)st,NULL);assert(plz_settings_split_hit(&panel,80,92+40*(int)plz_settings_row(c)+15).kind==PLZ_SETTINGS_HIT_CATEGORY);PlzSettingsHit h=plz_settings_split_hit(&panel,400,142+53+20);assert(h.kind==PLZ_SETTINGS_HIT_ROW&&h.index==9);assert(plz_settings_split_hit(&panel,1200,142+53+20).kind==PLZ_SETTINGS_HIT_INCREASE);}
 puts("PASS official release source catalog, safe version comparisons, unknown/error status, scoped settings and update screen");
}
