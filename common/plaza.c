/* SPDX-License-Identifier: ISC */
#include "plaza.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
PlazaPrefs plazaPrefs={0,5,0,1,65,1};
void plazaDefaults(PlazaPrefs *p){*p=(PlazaPrefs){0,5,0,1,65,1};}
static bool valid(const PlazaPrefs *p){return p->layout<=1&&p->columns>=4&&p->columns<=6&&p->palette<=4&&p->names<=1&&p->volume<=100&&p->wallpaper<=1;}
static uint32_t checksum(const uint8_t *b,size_t n){uint32_t h=2166136261u;while(n--){h^=*b++;h*=16777619u;}return h;}
static bool readfile(const char *path,PlazaPrefs *p){
 uint8_t b[14];FILE *f=fopen(path,"rb");if(!f)return false;
 bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);fclose(f);
 if(!ok||memcmp(b,"PLZ1",4))return false;
 uint32_t hash=(uint32_t)b[10]|(uint32_t)b[11]<<8|(uint32_t)b[12]<<16|(uint32_t)b[13]<<24;
 PlazaPrefs v={b[4],b[5],b[6],b[7],b[8],b[9]};if(hash!=checksum(b,10)||!valid(&v))return false;*p=v;return true;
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
 uint8_t b[14]={'P','L','Z','1',p->layout,p->columns,p->palette,p->names,p->volume,p->wallpaper};uint32_t h=checksum(b,10);for(int i=0;i<4;i++)b[10+i]=(uint8_t)(h>>(8*i));
 FILE *f=fopen(temp,"wb");if(!f)return false;bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;if(fclose(f)!=0)ok=false;
 PlazaPrefs v;if(!ok||!readfile(temp,&v)){remove(temp);return false;}
 PlazaPrefs previous;if(readfile(path,&previous)){remove(backup);if(rename(path,backup)!=0){remove(temp);return false;}}
 if(rename(temp,path)!=0){remove(temp);if(readfile(backup,&previous))rename(backup,path);return false;}return true;
}
static uint8_t cycle(uint8_t v,unsigned max,int d){return (v+max+(d<0?-1:1))%max;}
void plazaChange(PlazaPrefs *p,unsigned row,int d){
 switch(row){case 0:p->layout^=1;break;case 1:p->columns=4+cycle(p->columns-4,3,d);break;case 2:p->palette=cycle(p->palette,5,d);break;case 3:p->names^=1;break;case 4:{static const uint8_t vols[]={0,25,50,65,75,100};unsigned i=0;while(i+1<sizeof vols&&vols[i]<p->volume)i++;p->volume=vols[cycle(i,sizeof vols,d)];break;}case 5:p->wallpaper^=1;break;default:break;}
}
int plazaCapacity(const PlazaPrefs*p){return 2*(p->columns>=4&&p->columns<=6?p->columns:5);}
static int clampindex(int n,int count){return count<=0?0:n<0?0:n>=count?count-1:n;}
int plazaPageStart(const PlazaPrefs*p,int selected,int count){int cap=plazaCapacity(p);return clampindex(selected,count)/cap*cap;}
int plazaMove(const PlazaPrefs*p,int selected,int count,int dx,int dy,int page){return clampindex(clampindex(selected,count)+dx+dy*(plazaCapacity(p)/2)+page*plazaCapacity(p),count);}
PlazaRect plazaTile(const PlazaPrefs*p,int slot){int cols=plazaCapacity(p)/2;int w=(1152-(cols-1)*16)/cols;int total=cols*w+(cols-1)*16;return (PlazaRect){(1280-total)/2+(slot%cols)*(w+16),136+(slot/cols)*206,w,190};}
int plazaHit(const PlazaPrefs*p,int selected,int count,int x,int y){int start=plazaPageStart(p,selected,count);for(int i=0;i<plazaCapacity(p)&&start+i<count;i++){PlazaRect r=plazaTile(p,i);if(x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h)return start+i;}return -1;}
