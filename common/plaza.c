/* SPDX-License-Identifier: ISC */
#include "plaza.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define DEFAULT_PREFS {0,5,0,1,65,1,PLAZA_WIIU,0,1,0,2}
PlazaPrefs plazaPrefs=DEFAULT_PREFS;
void plazaDefaults(PlazaPrefs *p){*p=(PlazaPrefs)DEFAULT_PREFS;}
static bool valid(const PlazaPrefs *p){return p->layout<=1&&p->columns>=4&&p->columns<=8&&p->palette<=4&&p->names<=1&&p->volume<=100&&p->wallpaper<=1&&p->style<PLAZA_STYLE_COUNT&&p->rows<=3&&p->spacing<=2&&p->dark<=1&&p->gloss<=2;}
const char *plazaStyleName(unsigned style){static const char *names[]={"Wii U Plaza","Switch","Switch 2","3DS","Wii Channels","Nintendo DS"};return style<PLAZA_STYLE_COUNT?names[style]:names[0];}
int plazaRows(const PlazaPrefs*p){if(p->rows>=1&&p->rows<=3)return p->rows;return p->style==PLAZA_SWITCH||p->style==PLAZA_SWITCH2?1:p->style==PLAZA_DS?2:3;}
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
 case 0:plazaStylePreset(p,cycle(p->style,PLAZA_STYLE_COUNT,d));break;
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
int plazaMove(const PlazaPrefs*p,int selected,int count,int dx,int dy,int page){
 int index=clampindex(selected,count);
 if(p->style==PLAZA_DS&&!page&&count>0){
  int cols=plazaColumns(p),start=plazaPageStart(p,index,count),local=index-start;
  int row=local/cols,col=local%cols,rows=plazaRows(p);
  col=clampindex(col+dx,cols);row=clampindex(row+dy,rows);
  return clampindex(start+row*cols+col,count);
 }
 return clampindex(index+dx+dy*plazaColumns(p)+page*plazaCapacity(p),count);
}
void plazaStylePreset(PlazaPrefs*p,unsigned style){
 static const uint8_t columns[]={5,4,4,6,4,6};
 if(style>=PLAZA_STYLE_COUNT)return;
 p->style=style;p->layout=0;p->rows=0;p->columns=columns[style];
}
PlazaRect plazaTray(const PlazaPrefs*p){
 switch(p->style){
 case PLAZA_SWITCH:case PLAZA_SWITCH2:return (PlazaRect){54,155,1172,324};
 case PLAZA_3DS:return (PlazaRect){180,150,920,405};
 case PLAZA_WII:return (PlazaRect){126,37,1028,476};
 case PLAZA_DS:return (PlazaRect){148,322,984,272};
 default:return (PlazaRect){200,112,880,426};
 }
}
PlazaRect plazaTile(const PlazaPrefs*p,int slot){
 PlazaRect a=plazaTray(p);int cols=plazaColumns(p),rows=plazaRows(p),gap=8+8*p->spacing;
 int cellw=a.w/cols,cellh=a.h/rows,w=cellw-gap,h=cellh-gap;
 if(p->style==PLAZA_WII){if(h>w*3/4)h=w*3/4;}
 else if(p->style==PLAZA_SWITCH||p->style==PLAZA_SWITCH2){
     int max=h;if(w>max)w=max;h=w;
 }else{
     int label=p->names?18:0,max=h-label;if(w>max)w=max;h=w+label;
 }
 int col=slot%cols,row=slot/cols;
 return (PlazaRect){a.x+col*cellw+(cellw-w)/2,a.y+row*cellh+(cellh-h)/2,w,h};
}
PlazaRect plazaIcon(const PlazaPrefs*p,PlazaRect tile){
 int label=p->names?20:0;
 if(p->style==PLAZA_SWITCH||p->style==PLAZA_SWITCH2)label=0;
 int sz=tile.w-12;if(sz>tile.h-label-12)sz=tile.h-label-12;if(sz<1)sz=1;
 if(p->style==PLAZA_WII&&p->names&&tile.w-tile.h>32){
     sz=tile.h-16;return (PlazaRect){tile.x+8,tile.y+(tile.h-sz)/2,sz,sz};
 }
 return (PlazaRect){tile.x+(tile.w-sz)/2,tile.y+4+(tile.h-label-4-sz)/2,sz,sz};
}
PlazaRect plazaActionRect(const PlazaPrefs*p,PlazaAction action){
 if(action>=PLAZA_ACTION_COUNT)return (PlazaRect){0,0,0,0};
 if(action==PLAZA_ACTION_BACK)return (PlazaRect){34,658,150,46};
 if(action==PLAZA_ACTION_OPEN)return (PlazaRect){1096,658,150,46};
 if(p->style==PLAZA_3DS)return (PlazaRect){36+116*action,18,106,65};
 if(p->style==PLAZA_DS)return (PlazaRect){150+198*action,606,188,42};
 if(p->style==PLAZA_WII){
     static const int x[]={33,155,875,1000,1125};
     return (PlazaRect){x[action],549,112,95};
 }
 if(p->style==PLAZA_WIIU)return (PlazaRect){275+148*action,551,138,99};
 return (PlazaRect){326+126*action,501,116,112};
}
int plazaActionHit(const PlazaPrefs*p,int x,int y){
 for(int i=0;i<PLAZA_ACTION_COUNT;i++){PlazaRect r=plazaActionRect(p,i);if(x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h)return i;}
 return -1;
}
int plazaHit(const PlazaPrefs*p,int selected,int count,int x,int y){int start=plazaPageStart(p,selected,count);for(int i=0;i<plazaCapacity(p)&&start+i<count;i++){PlazaRect r=plazaTile(p,i);if(x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h)return start+i;}return -1;}
