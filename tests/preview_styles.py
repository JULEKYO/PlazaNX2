#!/usr/bin/env python3
"""Host visual preview using the actual Plaza draw functions with stubbed GPU/font/icons.
Requires C compiler and Pillow; screenshots are illustrative, not Switch hardware captures."""
from pathlib import Path
import tempfile, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
root=Path(__file__).resolve().parents[1]
src=(root/'common/menu.c').read_text()
a=src[src.index('static void plazaColors(void)'):src.index('static void plazaSavePrefs(void)')]
b=src[src.index('static void plazaLabel('):src.index('bool menuPlazaClassicTouch')]
stub=r'''
#define _POSIX_C_SOURCE 200809L
#include "plaza.h"
#include "plaza_theme.h"
#include "plaza_theme_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
typedef unsigned u32;
typedef union {struct{uint8_t r,g,b,a;};uint32_t abgr;} color_t;
static color_t MakeColor(int r,int g,int b,int a){color_t c;c.r=r;c.g=g;c.b=b;c.a=a;return c;}
enum{interuiregular14=18,interuiregular18=24,interuimedium30=36};
static void renderRect(int x,int y,int x1,int y1,uint32_t abgr){color_t c={.abgr=abgr};printf("R %d %d %d %d %d %d %d %d\n",x,y,x1,y1,c.r,c.g,c.b,c.a);}
static void renderRoundedRect(int x,int y,int w,int h,int radius,uint32_t abgr){color_t c={.abgr=abgr};printf("Q %d %d %d %d %d %d %d %d %d\n",x,y,w,h,radius,c.r,c.g,c.b,c.a);}
static void renderSmoothGradient(int x,int y,int w,int h,uint32_t a,uint32_t b){color_t c={.abgr=a},d={.abgr=b};for(int i=0;i<h;i++){unsigned t=h>1?(unsigned)(i*255/(h-1)):0;renderRect(x,y+i,x+w,y+i+1,MakeColor((c.r*(255-t)+d.r*t)/255,(c.g*(255-t)+d.g*t)/255,(c.b*(255-t)+d.b*t)/255,255).abgr);}}
void DrawText(u32 f,u32 x,u32 y,color_t c,const char*s){printf("T %u %u %u %d %d %d %d %s\n",f,x,y,c.r,c.g,c.b,c.a,s);}
void GetTextDimensions(u32 f,const char*s,u32*w,u32*h){*w=(unsigned)(strlen(s)*f*0.52);*h=f;}
int GetTextXCoordinate(u32 f,int x,const char*s,char align){(void)align;u32 w,h;GetTextDimensions(f,s,&w,&h);return x-(int)w/2;}
void DrawTextTruncate(u32 f,u32 x,u32 y,color_t c,const char*s,u32 w,const char*e){char b[256];size_t n=(size_t)(w/(f*0.52));if(strlen(s)>n&&n>3){if(n>250)n=250;snprintf(b,sizeof b,"%.*s%s",(int)n-3,s,e);s=b;}DrawText(f,x,y,c,s);}
typedef struct {int size[2];} ThemeLayoutObject;
enum{ThemeLayoutId_MenuActiveEntryIcon=0,IMAGE_MODE_RGB24=0,ENTRY_TYPE_FOLDER=1,AssetId_background_image=0};
struct{color_t highlightColor,backgroundColor,textColor,borderColor;const char*labelStarOnText;ThemeLayoutObject layoutObjects[1];}themeCurrent;
typedef struct {uint8_t*buffer;int imageSize[2],imageMode;} assetsDataEntry;
typedef int ImageMode;
typedef struct entry {const uint8_t*icon_gfx;int icon_mode,type,starred;char name[80],path[80];struct entry*next;}menuEntry_s;
typedef struct{int nEntries,curEntry;menuEntry_s *firstEntry;}menu_s;
static PlazaThemeImage plazaWallpaper;
static uint8_t fakeIcons[24],*folder_icon_large=&fakeIcons[0],*invalid_icon_large=&fakeIcons[1];
static color_t plazaText,plazaCard,plazaAccent,plazaBg;
static const char*plazaMediaName(int x){(void)x;return "None";}
#define PLAZA_MEDIA_WALLPAPER 0
static bool plazaOrgGetReveal(void){return false;}
static bool plazaOrgIsHidden(const char*x){(void)x;return false;}
static void assetsGetData(int x,assetsDataEntry **a){(void)x;*a=NULL;}
static void drawImageScaled(int x,int y,int w,int h,const uint8_t*img,int iw,int ih,int mode){(void)iw;(void)ih;(void)mode;printf("I %d %d %d %d %u\n",x,y,w,h,(unsigned)*img);}
static void drawImage(int x,int y,int w,int h,const uint8_t*img,int mode){drawImageScaled(x,y,w,h,img,0,0,mode);}
enum {RenderImageFormat_Rgba32};
static void renderImageCover(const void *p,int iw,int ih,int x,int y,int w,int h,int f,uint32_t t){(void)t;drawImageScaled(x,y,w,h,p,iw,ih,f);}
static bool plazaDrawThemeImage(unsigned s,int x,int y,int w,int h,bool cover){(void)s;(void)x;(void)y;(void)w;(void)h;(void)cover;return false;}
static bool vectorActionDraw(unsigned s,int x,int y,int size,uint32_t tint){(void)s;(void)x;(void)y;(void)size;(void)tint;return false;}
static void drawStatus(void){DrawText(24,1038,60,themeCurrent.textColor,"11:32  Wi-Fi  96%");}
static menuEntry_s*plazaSelected(menu_s*m){menuEntry_s*e=m->firstEntry;for(int i=0;e&&i<m->curEntry;i++)e=e->next;return e;}
static bool menuPlazaSettings(void){return false;}
static void plazaDrawSettings(void){}
'''
main=r'''
int main(int argc,char**argv){
 if(argc!=2)return 1;
 plazaDefaults(&plazaPrefs);plazaStylePreset(&plazaPrefs,(unsigned)atoi(argv[1]));plazaPrefs.wallpaper=0;
 themeCurrent.highlightColor=MakeColor(47,165,204,255);themeCurrent.textColor=MakeColor(32,45,56,255);themeCurrent.labelStarOnText="*";themeCurrent.layoutObjects[0].size[0]=themeCurrent.layoutObjects[0].size[1]=256;
 const char* names[]={"App Store","Vanilla NX2","OunceShell","RetroArch","File Manager","Gallery","Checkpoint","Doom","mGBA","Themes","Tools","Music","Network","PlazaNX2","Games"};
 menuEntry_s entries[15]={0};
 for(int i=0;i<15;i++){fakeIcons[i]=i;entries[i].icon_gfx=&fakeIcons[i];snprintf(entries[i].name,sizeof entries[i].name,"%s",names[i]);entries[i].next=i==14?NULL:&entries[i+1];}
 menu_s m={15,1,entries};plazaDrawGrid(&m);
 return 0;
}
'''
output=Path(sys.argv[1]) if len(sys.argv)>1 else root/'preview'
output.mkdir(exist_ok=True,parents=True)
fontpath='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
def font(n):return ImageFont.truetype(fontpath,n)
colors=['#cc384d','#4eb3ce','#755fbd','#62a069','#e7a245','#3c667f','#608bb8','#e55a43','#8a71ab','#c986b6','#537d8b','#c99056','#8297b6','#3fa2ae','#7897be']
symbols=['A','V','>','R','F','G','C','D','M','T','+','♪','N','P','G']
def render(txt):
 im=Image.new('RGBA',(1280,720),'white');d=ImageDraw.Draw(im)
 for line in txt.splitlines():
  k,*rest=line.split(' ')
  if k=='R':
   x,y,x1,y1,r,g,b,a=map(int,rest)
   x=max(x,0);y=max(y,0);x1=min(x1,1280);y1=min(y1,720)
   if x1<=x or y1<=y:continue
   if a==255:d.rectangle((x,y,x1-1,y1-1),fill=(r,g,b,a))
   else:im.alpha_composite(Image.new('RGBA',(x1-x,y1-y),(r,g,b,a)),(x,y))
  elif k=='Q':
   x,y,w,h,radius,r,g,b,a=map(int,rest)
   if w<=0 or h<=0:continue
   layer=Image.new('RGBA',(w,h),(0,0,0,0));ImageDraw.Draw(layer).rounded_rectangle((0,0,w-1,h-1),radius=min(radius,w//2,h//2),fill=(r,g,b,a));im.alpha_composite(layer,(x,y))
  elif k=='T':
   f,x,y,r,g,b,a=map(int,rest[:7]);label=' '.join(rest[7:])
   if x<1280 and y<750:d.text((x,y),label,font=font(f),anchor='ls',fill=(r,g,b,a))
  elif k=='I':
   x,y,w,h,i=map(int,rest);i%=len(colors)
   d.rounded_rectangle((x,y,x+w-1,y+h-1),radius=max(2,w//12),fill=colors[i],outline='#ffffff',width=2)
   d.text((x+w/2,y+h/2),symbols[i],anchor='mm',font=font(max(12,min(78,h//2))),fill='white')
 return im.convert('RGB')
with tempfile.TemporaryDirectory() as tmp:
 path=Path(tmp)/'preview.c';path.write_text(stub+a+b+main)
 exe=Path(tmp)/'preview';subprocess.run(['cc','-std=c11','-O2','-iquote',str(root/'common'),str(path),str(root/'common/plaza.c'),'-lm','-o',str(exe)],check=True)
 names=['Wii U Plaza','Switch','Switch 2','3DS','Wii Channels','Nintendo DS'];imgs=[]
 for i,name in enumerate(names):
  im=render(subprocess.check_output([str(exe),str(i)],text=True));im.save(output/(name.replace(' ','-')+'.png'));imgs.append(im)
 width=1280;height=3*390+48;sheet=Image.new('RGB',(width,height),'#20242c');d=ImageDraw.Draw(sheet)
 d.text((22,15),'PlazaNX2 • host preview / sample app icons',font=font(23),fill='white')
 for i,(name,im) in enumerate(zip(names,imgs)):
  x=(i%2)*640;y=48+(i//2)*390
  d.text((x+12,y+5),name,font=font(20),fill='white')
  sheet.paste(im.resize((620,349)),(x+10,y+34))
 sheet.save(output/'PlazaNX2-style-preview.png')
