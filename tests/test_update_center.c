#include "update_center.h"
#include "update_view.h"
#include "release_check.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void r(void*c,PlzRect b,int rad,uint32_t rgb){(void)c;(void)rad;(void)rgb;assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
typedef struct {PlzRect boxes[32];size_t n;} TextBoxes;
static void t(void*c,PlzRect b,int f,uint32_t rgb,PlzTextAlign a,const char*s){
 (void)a;assert(f>0&&s);r(c,b,0,rgb);
 TextBoxes*x=c;assert(x&&x->n<32);
 for(size_t i=0;i<x->n;i++){PlzRect o=x->boxes[i];assert(b.x>=o.x+o.w||o.x>=b.x+b.w||b.y>=o.y+o.h||o.y>=b.y+b.h);}
 x->boxes[x->n++]=b;
}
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
 puts("PASS official release source catalog, safe version comparisons, unknown/error status, scoped settings and update screen");
}
