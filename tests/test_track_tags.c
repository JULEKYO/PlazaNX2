/* SPDX-License-Identifier: ISC */
#include "mixer.h"
#include "track_tags.h"
#include "local_catalog.h"
#include "local_player.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define TITLE "Próba — 日本語 🎵"
#define ARTIST "Józef 東京"
#define ALBUM "Łąka / 蝶"
static void path(char*out,const char*r,const char*leaf){assert(snprintf(out,1024,"%s/%s",r,leaf)>0);}
static void probe(const char*root,const char*leaf,bool tagged){char file[1024];path(file,root,leaf);PlazaAudioMusicInfo info={0};assert(plazaAudioProbeInfo(file,&info)==PLAZA_AUDIO_OK&&info.duration>0);
 if(tagged){if(strcmp(info.title,TITLE)||strcmp(info.artist,ARTIST)||strcmp(info.album,ALBUM))fprintf(stderr,"%s title=[%s] artist=[%s] album=[%s]\n",leaf,info.title,info.artist,info.album);assert(!strcmp(info.title,TITLE)&&!strcmp(info.artist,ARTIST)&&!strcmp(info.album,ALBUM));}
 else assert(!info.title[0]&&!info.artist[0]&&!info.album[0]);}
static void guard(const char*root,const char*leaf,PlzTagFormat format){char file[1024];path(file,root,leaf);FILE*f=fopen(file,"rb");assert(f&&!fseek(f,0,SEEK_END));long len=ftell(f);assert(!fseek(f,3,SEEK_SET));PlzTrackTags t;memset(&t,'x',sizeof t);assert(!plz_track_tags(f,len,format,&t));assert(!t.title[0]&&!t.artist[0]&&!t.album[0]&&ftell(f)==3&&!fclose(f));}
int main(int argc,char**argv){
 assert(argc==2);const char*r=argv[1];
 probe(r,"Music/V24.mp3",true);probe(r,"Music/V23.mp3",true);probe(r,"Music/Native.flac",true);probe(r,"Music/Vorbis.ogg",true);
#ifdef PLZ_HAVE_OPUSFILE
 probe(r,"Music/Opus.opus",true);
#endif
 probe(r,"Music/Plain.mp3",false);probe(r,"Music/Long.mp3",false);probe(r,"Music/Long.flac",false);probe(r,"Music/Corrupt.mp3",false);
 guard(r,"Music/Corrupt.mp3",PLZ_TAG_MP3);guard(r,"BadComment.flac",PLZ_TAG_FLAC);guard(r,"BadComment.ogg",PLZ_TAG_VORBIS);
 guard(r,"Music/Long.mp3",PLZ_TAG_MP3);guard(r,"Music/Long.flac",PLZ_TAG_FLAC);
 char file[1024];path(file,r,"Music/Boundary.flac");PlazaAudioMusicInfo i={0};assert(plazaAudioProbeInfo(file,&i)==PLAZA_AUDIO_OK);
 /* 42 three-byte Unicode glyphs = 126 bytes; never split glyph at cap. */
 assert(strlen(i.title)==126);for(size_t n=0;n<126;n+=3)assert(!memcmp(i.title+n,"日",3));
 assert(!strcmp(i.artist,"A B"));
 PlzLocalCatalog*c=plz_local_catalog_open(r);assert(c);PlzCatalogStatus st={0};do{st=plz_local_catalog_step(c,16);}while(st.state==PLZ_CATALOG_SCANNING);
 bool found=false,plain=false;for(size_t n=0;n<st.count;n++){const PlzLocalTrack*t=plz_local_catalog_track(c,n);
  if(!strcmp(t->relative,"Music/Vorbis.ogg")){assert(!strcmp(t->title,TITLE)&&!strcmp(t->artist,ARTIST)&&!strcmp(t->album,ALBUM));found=true;}
  if(!strcmp(t->relative,"Music/Plain.mp3")){assert(!strcmp(t->title,"Plain")&&!t->artist[0]&&!t->album[0]);plain=true;}}
 assert(found&&plain);
 PlazaAudioMixer*m=plazaAudioCreate();assert(m);PlzLocalPlayer*p=plz_local_create(m,r);assert(p);
 assert(plz_local_add(p,"Music/V24.mp3")==PLZ_LOCAL_OK&&plz_local_add(p,"Music/Plain.mp3")==PLZ_LOCAL_OK);
 const PlzLocalTrack*t=plz_local_track(p,0);assert(!strcmp(t->title,TITLE)&&!strcmp(t->artist,ARTIST)&&!strcmp(t->album,ALBUM));
 assert(plz_local_play(p,0)==PLZ_LOCAL_OK);int16_t out[2048];assert(plz_local_render(p,out,1024)==PLZ_LOCAL_OK);
 plz_local_destroy(p);plazaAudioDestroy(m);plz_local_catalog_close(c);
 puts("PASS Unicode ID3v2.3/2.4 and Vorbis-comment FLAC/Ogg tags, genuine catalog/player fields, filename fallback, field UTF8 cap, metadata corruption/oversize and descriptor position guard");
}
