/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "local_playlist.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int main(void){
 char dir[]="/tmp/plz-playlist-XXXXXX";assert(mkdtemp(dir));
 PlzLocalPlaylist*p=calloc(1,sizeof *p),*loaded=calloc(1,sizeof *loaded);assert(p&&loaded);
 assert(plz_playlist_load(p,dir)==PLZ_PLAYLIST_MISSING&&!p->count&&!p->selected);
 PlzLocalTrack tracks[3]={0},queue[PLZ_LOCAL_TRACK_LIMIT]={0};size_t rc[PLZ_LOCAL_TRACK_LIMIT],rq[PLZ_LOCAL_TRACK_LIMIT],qr[PLZ_LOCAL_TRACK_LIMIT];
 strcpy(tracks[0].relative,"Music/A.wav");strcpy(tracks[1].relative,"Music/sub/B.opus");strcpy(tracks[2].relative,"switch/Plaza-NX2/music/C.ogg");
 for(unsigned i=0;i<3;i++)tracks[i].duration=48000;
 assert(!plz_playlist_identity_valid("Music/../save.wav")&&!plz_playlist_identity_valid("Music/.hidden/track.wav")&&!plz_playlist_identity_valid("Music//bad.wav")&&!plz_playlist_identity_valid("sdmc:/Music/a.wav")&&!plz_playlist_identity_valid("switch/private/a.wav"));
 assert(plz_playlist_add(p,tracks,3,1)==PLZ_PLAYLIST_OK&&plz_playlist_add(p,tracks,3,0)==PLZ_PLAYLIST_OK);
 assert(plz_playlist_add(p,tracks,3,1)==PLZ_PLAYLIST_DUPLICATE&&p->count==2);
 assert(plz_playlist_add(p,tracks,3,2)==PLZ_PLAYLIST_OK);
 assert(plz_playlist_move(p,2,-1)==PLZ_PLAYLIST_OK&&plz_playlist_move(p,0,-1)==PLZ_PLAYLIST_INVALID);
 assert(!strcmp(p->identity[1],tracks[2].relative));
 p->selected=true;assert(plz_playlist_save(p,dir)==PLZ_PLAYLIST_OK&&plz_playlist_load(loaded,dir)==PLZ_PLAYLIST_OK&&loaded->count==3&&loaded->selected);
 assert(!strcmp(loaded->identity[1],tracks[2].relative));
 assert(plz_playlist_project(loaded,tracks,2,queue,rc,rq,qr)==2&&rc[0]==1&&rc[1]==SIZE_MAX&&rc[2]==0&&rq[1]==SIZE_MAX&&qr[1]==2);
 assert(!strcmp(queue[0].relative,tracks[1].relative)&&!strcmp(queue[1].relative,tracks[0].relative));
 assert(loaded->count==3); /* missing retained */
 assert(plz_playlist_project(loaded,tracks,3,queue,rc,rq,qr)==3&&!strcmp(queue[1].relative,tracks[2].relative));
 assert(plz_playlist_remove(loaded,1)==PLZ_PLAYLIST_OK&&loaded->count==2&&!strcmp(loaded->identity[1],tracks[0].relative));
 loaded->selected=false;assert(plz_playlist_project(loaded,tracks,3,queue,rc,rq,qr)==3&&qr[2]==2);
 assert(plz_playlist_save(loaded,dir)==PLZ_PLAYLIST_OK);
 /* Corrupt primary fallback retains previous valid order. */
 char path[128];snprintf(path,sizeof path,"%s/local-playlist.v1",dir);FILE*f=fopen(path,"wb");assert(f&&fwrite("BAD",1,3,f)==3&&!fclose(f));
 assert(plz_playlist_load(p,dir)==PLZ_PLAYLIST_BACKUP&&p->count==3&&p->selected);
 assert(!unlink(path));strcat(path,".bak");assert(!unlink(path));assert(!rmdir(dir));
 free(loaded);free(p);puts("PASS persistent playlist generation, duplicate/path guards, missing tracks and resolution, order, projection, CRC backup");
}
