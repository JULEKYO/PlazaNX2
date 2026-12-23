/* SPDX-License-Identifier: ISC */
#include "plaza_theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#define MAX_NAMES 128
#define NAME 96
typedef struct {char text[NAME];} ThemeName;
static char root[PLAZA_THEME_PATH_MAX],active[NAME],slotNames[PLAZA_THEME_SLOTS][NAME];
static ThemeName themes[MAX_NAMES],images[MAX_NAMES];
static size_t nt,ni;
static unsigned generation;
static const char *slots[]={"background","folder","empty","tile","selected","settings","library","new-folder","reveal","hide"};
static bool valid(const char *name){size_t n=strnlen(name,NAME);if(!n||n>=NAME||name[0]=='.'||name[0]=='@')return false;for(size_t i=0;i<n;i++){unsigned char c=name[i];if(c<32||c==127||c=='/'||c=='\\'||c==':'||c=='|'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>')return false;}return name[n-1]!=' '&&name[n-1]!='.';}
static bool image(const char*n){const char*p=strrchr(n,'.');return valid(n)&&p&&(!strcasecmp(p,".png")||!strcasecmp(p,".jpg")||!strcasecmp(p,".jpeg"));}
static bool path(char*out,size_t cap,const char*folder,const char*name){int n=snprintf(out,cap,"%s/%s/%s",root,folder,name);return n>=0&&(size_t)n<cap;}
static bool status(const char *p, bool dir){struct stat s;
#ifdef __SWITCH__
if(stat(p,&s))return false;
#else
if(lstat(p,&s))return false;
#endif
return dir?S_ISDIR(s.st_mode):(S_ISREG(s.st_mode)&&s.st_size>0&&s.st_size<=16*1024*1024);}
static int cmp(const void*a,const void*b){return strcmp(((const ThemeName*)a)->text,((const ThemeName*)b)->text);}
static bool listed(ThemeName*n,size_t count,const char*s){for(size_t i=0;i<count;i++)if(!strcmp(n[i].text,s))return true;return false;}
static size_t scan(const char *folder,bool dir,ThemeName*names){char p[PLAZA_THEME_PATH_MAX];if(!path(p,sizeof p,folder,""))return 0;DIR*d=opendir(p);if(!d)return 0;size_t count=0,seen=0;struct dirent*e;while(seen++<8192&&(e=readdir(d))){if(!(dir?valid(e->d_name)&&strcmp(e->d_name,"images"):image(e->d_name))||!path(p,sizeof p,folder,e->d_name)||!status(p,dir))continue;if(count<MAX_NAMES)strcpy(names[count++].text,e->d_name);else{size_t max=0;for(size_t i=1;i<count;i++)if(strcmp(names[max].text,names[i].text)<0)max=i;if(strcmp(e->d_name,names[max].text)<0)strcpy(names[max].text,e->d_name);}}closedir(d);qsort(names,count,sizeof *names,cmp);return count;}
static bool writeLines(const char*folder,const char*name,const char*const*lines,size_t count){char p[PLAZA_THEME_PATH_MAX],tmp[PLAZA_THEME_PATH_MAX],t[NAME];if(snprintf(t,sizeof t,"%s.tmp",name)>=(int)sizeof t||!path(p,sizeof p,folder,name)||!path(tmp,sizeof tmp,folder,t))return false;FILE*f=fopen(tmp,"wb");if(!f)return false;bool ok=true;for(size_t i=0;i<count;i++)if(fprintf(f,"%s\n",lines[i])<0)ok=false;if(fclose(f))ok=false;if(ok&&!rename(tmp,p))return true;remove(tmp);return false;}
static void readSlots(void){memset(slotNames,0,sizeof slotNames);if(!active[0])return;char p[PLAZA_THEME_PATH_MAX],folder[NAME+10];snprintf(folder,sizeof folder,"themes/%s",active);if(!path(p,sizeof p,folder,"slots.conf"))return;FILE*f=fopen(p,"rb");if(!f)return;char line[NAME+2];for(unsigned i=0;i<PLAZA_THEME_SLOTS;i++){if(!fgets(line,sizeof line,f))break;size_t l=strlen(line);if(!l||line[l-1]!='\n')break;line[l-1]=0;if(image(line))strcpy(slotNames[i],line);}fclose(f);}
static bool saveActive(void){const char*lines[]={active};return writeLines("themes","active.conf",lines,1);}
bool plazaThemeRefresh(void){if(!root[0])return false;nt=scan("themes",true,themes);ni=scan("themes/images",false,images);if(!listed(themes,nt,active))active[0]=0;readSlots();generation++;return true;}
bool plazaThemeInit(const char*base){if(!base||strlen(base)>sizeof root-2*NAME-32)return false;strcpy(root,base);char p[PLAZA_THEME_PATH_MAX];if(!path(p,sizeof p,"themes",""))return false;mkdir(p,0777);if(!path(p,sizeof p,"themes","images"))return false;mkdir(p,0777);active[0]=0;if(path(p,sizeof p,"themes","active.conf")){FILE*f=fopen(p,"rb");if(f){char line[NAME+2];if(fgets(line,sizeof line,f)){size_t l=strlen(line);if(l&&line[l-1]=='\n'){line[l-1]=0;if(valid(line))strcpy(active,line);}}fclose(f);}}return plazaThemeRefresh();}
const char*plazaThemeName(void){return active[0]?active:"Built-in";}
unsigned plazaThemeGeneration(void){return generation;}
static bool selectTheme(const char*name){char old[NAME];strcpy(old,active);strcpy(active,name);if(!saveActive()){strcpy(active,old);return false;}readSlots();generation++;return true;}
bool plazaThemeCycle(int direction){if(!direction)return false;size_t i=0;for(size_t j=0;j<nt;j++)if(!strcmp(active,themes[j].text)){i=j+1;break;}i=direction>0?(i+1)%(nt+1):(i+nt)%(nt+1);return selectTheme(i?themes[i-1].text:"");}
bool plazaThemeCreate(const char*name){if(!valid(name)||!strcasecmp(name,"images")||!strcasecmp(name,"Built-in"))return false;char p[PLAZA_THEME_PATH_MAX];if(!path(p,sizeof p,"themes",name)||mkdir(p,0777))return false;plazaThemeRefresh();if(!listed(themes,nt,name))return false;return selectTheme(name);}
const char*plazaThemeSlotName(unsigned slot){if(slot>=PLAZA_THEME_SLOTS)return "";return slotNames[slot][0]?slotNames[slot]:active[0]?"Package / default":"Built-in";}
bool plazaThemeSlotCycle(unsigned slot,int direction){if(slot>=PLAZA_THEME_SLOTS||!active[0]||!direction)return false;size_t i=0;for(size_t j=0;j<ni;j++)if(!strcmp(slotNames[slot],images[j].text)){i=j+1;break;}i=direction>0?(i+1)%(ni+1):(i+ni)%(ni+1);char old[NAME],folder[NAME+10];strcpy(old,slotNames[slot]);strcpy(slotNames[slot],i?images[i-1].text:"");const char*lines[PLAZA_THEME_SLOTS];for(unsigned j=0;j<PLAZA_THEME_SLOTS;j++)lines[j]=slotNames[j];snprintf(folder,sizeof folder,"themes/%s",active);if(!writeLines(folder,"slots.conf",lines,PLAZA_THEME_SLOTS)){strcpy(slotNames[slot],old);return false;}generation++;return true;}
bool plazaThemePath(unsigned slot,char*out,size_t cap){if(slot>=PLAZA_THEME_SLOTS||!active[0]||!out||!cap)return false;out[0]=0;if(slotNames[slot][0]&&listed(images,ni,slotNames[slot])&&path(out,cap,"themes/images",slotNames[slot])&&status(out,false))return true;char folder[NAME+10],file[NAME];snprintf(folder,sizeof folder,"themes/%s",active);const char*ext[]={".png",".jpg",".jpeg"};for(unsigned i=0;i<3;i++){snprintf(file,sizeof file,"%s%s",slots[slot],ext[i]);if(path(out,cap,folder,file)&&status(out,false))return true;}out[0]=0;return false;}
