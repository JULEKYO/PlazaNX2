/* SPDX-License-Identifier: ISC */
#include "plaza_media.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void write_file(const char *root,const char *name,const void *data,size_t n){char p[512];snprintf(p,sizeof p,"%s/%s",root,name);FILE*f=fopen(p,"wb");assert(f);assert(fwrite(data,1,n,f)==n);assert(!fclose(f));}
int main(void){char root[]="/tmp/plaza-test-XXXXXX";assert(mkdtemp(root));assert(plazaMediaInit(root));assert(plazaMediaCount(PLAZA_MEDIA_MUSIC)==2);assert(!strcmp(plazaMediaName(PLAZA_MEDIA_MUSIC),"Default"));char p[512];assert(!plazaMediaPath(PLAZA_MEDIA_MUSIC,p,sizeof p));
 write_file(root,"menu.opus","a",1);write_file(root,"music/z.opus","b",1);write_file(root,"music/A.OPUS","c",1);write_file(root,"music/b.wav","d",1);assert(plazaMediaRefresh());assert(plazaMediaCount(PLAZA_MEDIA_MUSIC)==4);assert(plazaMediaPath(PLAZA_MEDIA_MUSIC,p,sizeof p)&&strstr(p,"menu.opus"));assert(plazaMediaCycle(PLAZA_MEDIA_MUSIC,1));assert(!strcmp(plazaMediaName(PLAZA_MEDIA_MUSIC),"None"));assert(!plazaMediaPath(PLAZA_MEDIA_MUSIC,p,sizeof p));assert(plazaMediaCycle(PLAZA_MEDIA_MUSIC,1));assert(!strcmp(plazaMediaName(PLAZA_MEDIA_MUSIC),"A.OPUS"));assert(plazaMediaInit(root));assert(!strcmp(plazaMediaName(PLAZA_MEDIA_MUSIC),"A.OPUS"));assert(plazaMediaPath(PLAZA_MEDIA_MUSIC,p,sizeof p)&&strstr(p,"music/A.OPUS"));assert(plazaMediaCycle(PLAZA_MEDIA_MUSIC,-1));assert(!strcmp(plazaMediaName(PLAZA_MEDIA_MUSIC),"None"));
 const unsigned char wave[]={ 'R','I','F','F',40,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,0x80,0xbb,0,0,0,0x77,1,0,2,0,16,0,'d','a','t','a',4,0,0,0,0x34,0x12,0x00,0x80};write_file(root,"click.wav",wave,sizeof wave);assert(plazaMediaPath(PLAZA_MEDIA_SFX,p,sizeof p));int16_t *pcm;size_t frames;assert(plazaMediaReadClick(p,&pcm,&frames));assert(frames==2&&pcm[0]==0x1234&&pcm[1]==0x1234&&pcm[2]==-32768&&pcm[3]==-32768);free(pcm);write_file(root,"click.wav",wave,sizeof wave-1);assert(!plazaMediaReadClick(p,&pcm,&frames));
 const char bad[]="PLZM001\n../bad.jpg\n@default\n@default\n";write_file(root,"media.conf",bad,sizeof bad-1);assert(plazaMediaInit(root));assert(!strcmp(plazaMediaName(PLAZA_MEDIA_MUSIC),"Default"));assert(!strcmp(plazaMediaName(PLAZA_MEDIA_WALLPAPER),"Default"));puts("PASS discovery, cycling, persistence, invalid preference and PCM bounds");return 0;}
