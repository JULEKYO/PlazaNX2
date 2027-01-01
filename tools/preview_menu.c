/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include "appearance.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)ctx;printf("R %d %d %d %d %d %06x\n",r.x,r.y,r.w,r.h,radius,color);}
static void text(void*ctx,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*label){(void)ctx;printf("T %d %d %d %d %d %06x %d %s\n",r.x,r.y,r.w,r.h,size,color,align,label);}
int main(int argc,char**argv){
 if(argc<2||argc>3)return 1;
 int style=atoi(argv[1]);if(style<0||style>=PLZ_STYLE_COUNT)return 1;
 PlzVisualEntry examples[]={
  {"Homebrew Store","Homebrew",0x507be2,"H",false,NULL,0,0,0},{"Vanilla-NX2","Homebrew",0x168fbc,"V",true,NULL,0,0,0},{"File Manager","Homebrew",0xd89534,"F",false,NULL,0,0,0},
  {"BreRun","Homebrew shortcut",0x744bac,"B",false,NULL,0,0,0},{"Media Player","Homebrew",0xda626c,"M",false,NULL,0,0,0},{"Settings","Homebrew",0x6a7c91,"S",false,NULL,0,0,0},
  {"Retro Library","Folder",0x35a28b,"R",true,NULL,0,0,1},{"Diagnostics","Homebrew",0x345f89,"D",false,NULL,0,0,0},{"Theme Studio","Homebrew",0xce6fa5,"T",false,NULL,0,0,0},
  {"Gallery","Homebrew",0x5aab61,"G",false,NULL,0,0,0},{"Audio Tools","Folder",0xc2774b,"A",false,NULL,0,0,1},{"Game Library","Folder",0x6a5abd,"L",false,NULL,0,0,1},
  {"Network Tools","Homebrew",0x6889b5,"N",false,NULL,0,0,0},{"Utilities","Folder",0x88919c,"U",false,NULL,0,0,1},{"Demo Scene","Homebrew",0x6f94a4,"D",false,NULL,0,0,0},
  {"Example One","Homebrew",0x6a807d,"E",false,NULL,0,0,0}
 };
 if(argc==3&&!strcmp(argv[2],"folder-panel"))for(size_t i=0;i<sizeof examples/sizeof examples[0];i++)if(examples[i].folder_shape)examples[i].folder_shape=2;
 if(argc==3&&(!strcmp(argv[2],"long")||!strcmp(argv[2],"layout-long")))examples[1].name="An extremely long homebrew application title that must never overlap adjacent menu items or escape the assigned title area";
 PlzCustomColors color={0};
 if(argc==3&&!strcmp(argv[2],"custom")){plz_custom_color_set(&color,PLZ_BG,"#21152F");plz_custom_color_set(&color,PLZ_SURFACE,"#322643");plz_custom_color_set(&color,PLZ_ACCENT,"#FFB84C");plz_custom_color_set(&color,PLZ_TEXT,"#FFF4E8");plz_custom_color_set(&color,PLZ_MUTED,"#D0A9DC");}
 PlzLayoutSpec spec;plz_layout_defaults(&spec);bool layout=argc==3&&(!strcmp(argv[2],"layout")||!strcmp(argv[2],"layout-long"));if(layout){spec.enabled=true;spec.cols=6;}
 PlzMenuLayout l;if(!plz_menu_layout_config((PlzStyle)style,sizeof examples/sizeof examples[0],1,&spec,&l))return 1;
 PlzPaint p={rect,text,NULL,NULL};
 if(argc==3&&!strcmp(argv[2],"editor")){PlzAppearance app;PlzColorEditor ed;plz_appearance_defaults(&app);plz_appearance_style(&app,(PlzStyle)style);plz_color_editor_start(&ed);plz_color_editor_paint(&app,&ed,&p);}
 else plz_menu_paint(&l,&color,examples,sizeof examples/sizeof examples[0],&p);
 return 0;
}
