#include "../common/plaza.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main(void){PlazaPrefs p;plazaDefaults(&p);assert(p.columns==5&&p.volume==65);for(int c=4;c<=6;c++){p.columns=c;for(int n=0;n<100;n++){for(int k=0;k<n;k++){int s=plazaPageStart(&p,k,n),slot=k-s;PlazaRect r=plazaTile(&p,slot);assert(r.x>=0&&r.x+r.w<=1280&&r.y>=0&&r.y+r.h<=720);assert(plazaHit(&p,k,n,r.x+r.w/2,r.y+r.h/2)==k);assert(plazaMove(&p,k,n,0,1,0)<n);}if(n==0)assert(plazaHit(&p,0,0,100,150)==-1);}}char file[]="/tmp/plaza-prefs-XXXXXX";int fd=mkstemp(file);assert(fd>=0);close(fd);remove(file);plazaDefaults(&p);assert(plazaSave(file,&p));plazaChange(&p,2,1);assert(plazaSave(file,&p));PlazaPrefs q;assert(plazaLoad(file,&q)&&q.palette==1);FILE*f=fopen(file,"wb");fputs("bad",f);fclose(f);assert(plazaLoad(file,&q)&&q.palette==0);remove(file);char buf[256];snprintf(buf,sizeof buf,"%s.bak",file);remove(buf);puts("PASS: 4/5/6-column hit-testing, paging, empty lists, validated prefs and corrupt primary recovery");}
