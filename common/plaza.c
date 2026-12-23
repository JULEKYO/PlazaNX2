/* SPDX-License-Identifier: ISC */
#include "plaza.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define DEFAULT_PREFS {0,5,0,1,65,1,PLAZA_WIIU,0,1,0,2}
PlazaPrefs plazaPrefs=DEFAULT_PREFS;
void plazaDefaults(PlazaPrefs *p){*p=(PlazaPrefs)DEFAULT_PREFS;}
static bool valid(const PlazaPrefs *p){return p->layout<=1&&p->columns>=4&&p->columns<=8&&p->palette<=4&&p->names<=1&&p->volume<=100&&p->wallpaper<=1&&p->style<PLAZA_STYLE_COUNT&&p->rows<=3&&p->spacing<=2&&p->dark<=1&&p->gloss<=2;}
const char *plazaStyleName(unsigned style){static const char *names[]={"Wii U Plaza","Switch","Switch 2","3DS","Wii Channels"};return style<PLAZA_STYLE_COUNT?names[style]:names[0];}
int plazaRows(const PlazaPrefs*p){if(p->rows>=1&&p->rows<=3)return p->rows;return p->style==PLAZA_SWITCH||p->style==PLAZA_SWITCH2?1:p->style==PLAZA_3DS||p->style==PLAZA_WII?3:2;}
int plazaColumns(const PlazaPrefs*p){return p->columns>=4&&p->columns<=8?p->columns:5;}
int plazaSettingsFirst(unsigned row){return row>=PLAZA_APPEARANCE_VISIBLE?(int)row-PLAZA_APPEARANCE_VISIBLE+1:0;}
static uint32_t checksum(const uint8_t *b,size_t n){uint32_t h=2166136261u;while(n--){h^=*b++;h*=16777619u;}return h;}
static bool readfile(const char *path,PlazaPrefs *p){
 uint8_t b[19];FILE *f=fopen(path,"rb");if(!f)return false;
 size_t n=fread(b,1,sizeof b,f);bool ok=fgetc(f)==EOF&&!ferror(f);fclose(f);
 bool old=n==14&&!memcmp(b,"PLZ1",4),current=n==19&&!memcmp(b,"PLZ2",4);
 if(!ok||(!old&&!current))return false;
 size_t pos=n-4;uint32_t hash=(uint32_t)b[pos]|(uint32_t)b[pos+1]<<8|(uint32_t)b[pos+2]<<16|(uint32_t)b[pos+3]<<24;
 PlazaPrefs v=DEFAULT_PREFS;v.layout=b[4];v.columns=b[5];v.palette=b[6];v.names=b[7];v.volume=b[8];v.wallpaper=b[9];
 if(current){v.style=b[10];v.rows=b[11];v.spacing=b[12];v.dark=b[13];v.gloss=b[14];}
 if(hash!=checksum(b,pos)||!valid(&v))return false;
 *p=v;return true;
}
bool plazaLoad(const char *path,PlazaPrefs *p){
 plazaDefaults(p);if(readfile(path,p))return true;
 char backup[512];if(snprintf(backup,sizeof backup,"%s.bak",path)>=(int)sizeof backup)return false;
 return readfile(backup,p);
}
bool plazaSave(const char *path,const PlazaPrefs *p){
 if(!valid(p))return false;
 char temp[512],backup[512];
 if(snprintf(temp,sizeof temp,"%s.tmp",path)>=(int)sizeof temp||snprintf(backup,sizeof backup,"%s.bak",path)>=(int)sizeof backup)return false;
 uint8_t b[19]={'P','L','Z','2',p->layout,p->columns,p->palette,p->names,p->volume,p->wallpaper,p->style,p->rows,p->spacing,p->dark,p->gloss};uint32_t h=checksum(b,15);for(int i=0;i<4;i++)b[15+i]=(uint8_t)(h>>(8*i));
 FILE *f=fopen(temp,"wb");if(!f)return false;bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;if(fclose(f)!=0)ok=false;
 PlazaPrefs v;if(!ok||!readfile(temp,&v)){remove(temp);return false;}
 PlazaPrefs previous;if(readfile(path,&previous)){remove(backup);if(rename(path,backup)!=0){remove(temp);return false;}}
 if(rename(temp,path)!=0){remove(temp);if(readfile(backup,&previous))rename(backup,path);return false;}return true;
}
static uint8_t cycle(uint8_t v,unsigned max,int d){return (v+max+(d<0?-1:1))%max;}
void plazaChange(PlazaPrefs *p,unsigned row,int d){
 switch(row){
 case 0:p->style=cycle(p->style,PLAZA_STYLE_COUNT,d);p->layout=0;p->rows=0;break;
 case 1:p->layout^=1;break;
 case 2:p->columns=4+cycle(p->columns-4,5,d);break;
 case 3:p->rows=cycle(p->rows,4,d);break;
 case 4:p->spacing=cycle(p->spacing,3,d);break;
 case 5:p->palette=cycle(p->palette,5,d);break;
 case 6:p->dark^=1;break;
 case 7:p->gloss=cycle(p->gloss,3,d);break;
 case 8:p->names^=1;break;
 case 9:{static const uint8_t vols[]={0,25,50,65,75,100};unsigned i=0;while(i+1<sizeof vols&&vols[i]<p->volume)i++;p->volume=vols[cycle(i,sizeof vols,d)];break;}
 default:break;}
}
int plazaCapacity(const PlazaPrefs*p){return plazaRows(p)*plazaColumns(p);}
static int clampindex(int n,int count){return count<=0?0:n<0?0:n>=count?count-1:n;}
int plazaPageStart(const PlazaPrefs*p,int selected,int count){int cap=plazaCapacity(p);return clampindex(selected,count)/cap*cap;}
int plazaMove(const PlazaPrefs*p,int selected,int count,int dx,int dy,int page){return clampindex(clampindex(selected,count)+dx+dy*plazaColumns(p)+page*plazaCapacity(p),count);}
PlazaRect plazaTile(const PlazaPrefs*p,int slot){
 int cols=plazaColumns(p),rows=plazaRows(p),gap=8+8*p->spacing;
 int w=(1152-(cols-1)*gap)/cols,h=(436-(rows-1)*gap)/rows;
 if(p->style!=PLAZA_WII){int maxw=h-(p->names?20:0);if(w>maxw)w=maxw;h=w+(p->names?20:0);}
 else if(h>w*3/4)h=w*3/4;
 int total=cols*w+(cols-1)*gap,th=rows*h+(rows-1)*gap;
 return (PlazaRect){(1280-total)/2+(slot%cols)*(w+gap),118+(436-th)/2+(slot/cols)*(h+gap),w,h};
}
PlazaRect plazaIcon(const PlazaPrefs*p,PlazaRect tile){
 int label=p->names?24:0;int sz=tile.w-16;if(sz>tile.h-label-12)sz=tile.h-label-12;if(sz<1)sz=1;
 return (PlazaRect){tile.x+(tile.w-sz)/2,tile.y+4+(tile.h-label-4-sz)/2,sz,sz};
}
int plazaHit(const PlazaPrefs*p,int selected,int count,int x,int y){int start=plazaPageStart(p,selected,count);for(int i=0;i<plazaCapacity(p)&&start+i<count;i++){PlazaRect r=plazaTile(p,i);if(x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h)return start+i;}return -1;}
