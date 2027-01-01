#define _POSIX_C_SOURCE 200809L
#include "layout_config.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
typedef struct {PlzRect b[32];size_t n;} Bounds;
static void r(void*c,PlzRect b,int rad,uint32_t col){(void)c;(void)rad;(void)col;assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
static void t(void*c,PlzRect b,int sz,uint32_t col,PlzTextAlign a,const char*s){(void)a;assert(sz>0&&s);r(c,b,0,col);Bounds*x=c;assert(x->n<32);for(size_t i=0;i<x->n;i++){PlzRect q=x->b[i];assert(b.x>=q.x+q.w||q.x>=b.x+b.w||b.y>=q.y+q.h||q.y>=b.y+b.h);}x->b[x->n++]=b;}
static void write_file(const char*p,const char*s){FILE*f=fopen(p,"wb");assert(f&&fwrite(s,1,strlen(s),f)==strlen(s)&&!fclose(f));}
int main(void){
 PlzLayoutSpec s;plz_layout_defaults(&s);assert(plz_layout_valid(&s)&&!s.enabled);
 assert(plz_layout_adjust(&s,0,1)&&s.enabled&&plz_layout_adjust(&s,1,1)&&s.cols==6);
 PlzMenuLayout l;assert(plz_menu_layout_config(PLZ_SWITCH_2,80,23,&s,&l)&&l.custom&&l.cols==6&&l.rows==3&&l.capacity==18&&l.start==18);
 for(unsigned i=0;i<l.visible;i++){PlzRect b=l.tiles[i];size_t selected;assert(plz_menu_touch(&l,b.x+b.w/2,b.y+b.h/2,1280,720,&selected)&&selected==l.start+i);
  for(unsigned j=0;j<i;j++){PlzRect q=l.tiles[j];assert(b.x>=q.x+q.w||q.x>=b.x+b.w||b.y>=q.y+q.h||q.y>=b.y+b.h);}
 }
 assert(plz_menu_move_config(PLZ_SWITCH_2,80,23,0,1,0,&s)==29);
 PlzLayoutSpec bad=s;bad.info=bad.grid;assert(!plz_layout_valid(&bad)&&!plz_menu_layout_config(PLZ_SWITCH_2,80,0,&bad,&l));
 s.enabled=false;s.ds3_cols=8;s.ds3_rows=3;assert(s.ds_cols==2&&s.ds_rows==2);assert(plz_layout_adjust(&s,26,1)&&plz_layout_adjust(&s,27,1)&&s.ds_cols==3&&s.ds_rows==3);assert(plz_menu_layout_config(PLZ_DS,500,499,&s,&l)&&!l.custom&&l.capacity==9&&l.visible==5);assert(plz_menu_layout_config(PLZ_3DS,30,0,&s,&l)&&!l.custom&&l.capacity==24);
 char root[]="/tmp/plaza-layout-XXXXXX";assert(mkdtemp(root));char p[256],custom[256];snprintf(p,sizeof p,"%s/layout.v1",root);snprintf(custom,sizeof custom,"%s/layout.cfg",root);
 PlzLayoutSpec q;plz_layout_defaults(&q);assert(plz_layout_load(root,&q)==PLZ_LAYOUT_MISSING&&plz_layout_save(root,&s)==PLZ_LAYOUT_OK);
 assert(plz_layout_load(root,&q)==PLZ_LAYOUT_OK&&q.ds3_cols==8&&q.ds_cols==3&&q.ds_rows==3&&!q.enabled);
 write_file(custom,"version=1\nenabled=1\ncolumns=4\nrows=2\nicon_percent=75\n");
 assert(plz_layout_read(custom,&q)==PLZ_LAYOUT_OK&&q.enabled&&q.cols==4&&q.rows==2&&q.icon_scale==75&&q.ds_cols==2&&q.ds_rows==2);
 write_file(custom,"version=1\ncolumns=4\ncolumns=5\n");assert(plz_layout_read(custom,&q)==PLZ_LAYOUT_INVALID&&q.cols==4);
 write_file(custom,"version=1\ngrid_y=20\n");assert(plz_layout_read(custom,&q)==PLZ_LAYOUT_INVALID&&q.cols==4);
 write_file(p,"corrupt");assert(plz_layout_save(root,&s)==PLZ_LAYOUT_INVALID);
 Bounds b={0};PlzPaint paint={r,t,&b,NULL};for(size_t i=0;i<plz_layout_field_count();i++){b.n=0;plz_layout_editor_paint(&q,i,true,&paint,PLZ_SWITCH_2,NULL);}
 unlink(p);unlink(custom);rmdir(root);puts("PASS declarative custom layouts, overlap rejection, adjustable DS/3DS density and legacy defaults, scaled input and bounded saved layout editor");
}
