#include "../common/plaza.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
int main(void){
 PlazaPrefs p;plazaDefaults(&p);assert(p.columns==5&&p.volume==65&&p.style==PLAZA_WIIU);
 for(int style=0;style<PLAZA_STYLE_COUNT;style++)for(int rows=0;rows<=3;rows++)for(int c=4;c<=8;c++)for(int spacing=0;spacing<=2;spacing++)for(int names=0;names<=1;names++){
 p.style=style;p.rows=rows;p.columns=c;p.spacing=spacing;p.names=names;
 int cap=plazaCapacity(&p);assert(cap==c*plazaRows(&p));
 for(int k=0;k<cap;k++){PlazaRect r=plazaTile(&p,k),ir=plazaIcon(&p,r);
  PlazaRect tr=plazaTray(&p);assert(r.x>=tr.x&&r.x+r.w<=tr.x+tr.w&&r.y>=tr.y&&r.y+r.h<=tr.y+tr.h);
  for(int a=0;a<PLAZA_ACTION_COUNT;a++){PlazaRect ar=plazaActionRect(&p,a);assert(plazaActionHit(&p,ar.x+ar.w/2,ar.y+ar.h/2)==a);assert(r.x+r.w<=ar.x||ar.x+ar.w<=r.x||r.y+r.h<=ar.y||ar.y+ar.h<=r.y);}
  assert(ir.w==ir.h&&ir.w>0&&ir.x>=r.x&&ir.x+ir.w<=r.x+r.w&&ir.y>=r.y&&ir.y+ir.h<=r.y+r.h);
  if(k%c){PlazaRect prev=plazaTile(&p,k-1);assert(r.x>prev.x+prev.w&&r.y==prev.y&&r.w==prev.w&&r.h==prev.h);}
  if(k>=c){PlazaRect prev=plazaTile(&p,k-c);assert(r.x==prev.x&&r.y>prev.y+prev.h);}
  assert(plazaHit(&p,k,cap,r.x+r.w/2,r.y+r.h/2)==k);
  assert(plazaMove(&p,k,cap,0,1,0)<cap);
  assert(plazaPageStart(&p,k+cap,cap*2)==cap);
  assert(plazaHit(&p,k+cap,cap*2,r.x+r.w/2,r.y+r.h/2)==k+cap);
 }
 assert(plazaHit(&p,0,0,100,150)==-1);
 }
 plazaStylePreset(&p,PLAZA_DS);assert(p.style==PLAZA_DS&&plazaRows(&p)==2&&p.columns==6);
 assert(plazaMove(&p,5,24,1,0,0)==5);assert(plazaMove(&p,5,24,0,1,0)==11);
 assert(plazaMove(&p,5,24,0,0,1)==17);assert(plazaTray(&p).y>=320);
 char file[]="/tmp/plaza-prefs-XXXXXX";int fd=mkstemp(file);assert(fd>=0);close(fd);remove(file);
 plazaDefaults(&p);assert(plazaSave(file,&p));plazaChange(&p,0,1);p.dark=1;p.rows=3;p.columns=8;assert(plazaSave(file,&p));PlazaPrefs q;
 assert(plazaLoad(file,&q)&&q.style==PLAZA_SWITCH&&q.dark==1&&q.rows==3&&q.columns==8);
 FILE*f=fopen(file,"wb");fputs("bad",f);fclose(f);assert(plazaLoad(file,&q)&&q.style==PLAZA_WIIU);
 plazaStylePreset(&p,PLAZA_DS);assert(plazaSave(file,&p));assert(plazaLoad(file,&q)&&q.style==PLAZA_DS&&q.columns==6);
 /* PLZ1 v0.1.0 migration, preserving existing options. */
 unsigned char old[14]={'P','L','Z','1',1,6,3,0,25,1};unsigned h=2166136261u;for(int i=0;i<10;i++){h^=old[i];h*=16777619u;}for(int i=0;i<4;i++)old[10+i]=(unsigned char)(h>>(8*i));
 f=fopen(file,"wb");assert(f&&fwrite(old,1,sizeof old,f)==sizeof old);fclose(f);
 assert(plazaLoad(file,&q)&&q.layout==1&&q.columns==6&&q.palette==3&&q.volume==25&&q.style==PLAZA_WIIU&&q.gloss==2);
 assert(plazaSettingsFirst(0)==0&&plazaSettingsFirst(7)==0&&plazaSettingsFirst(13)==6);
 remove(file);char buf[256];snprintf(buf,sizeof buf,"%s.bak",file);remove(buf);
 puts("PASS: all themes/rows/columns/spacing, aligned icon hit-testing, paging, PLZ1 migration, PLZ2 recovery");
}
