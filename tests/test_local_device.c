/* SPDX-License-Identifier: ISC
 * Host-only clocked audio-service model: actual mixer + worker, no hardware claim. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "device.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdatomic.h>
#define N 6u
#define NS_PER_BLOCK UINT64_C(21333334)
static AudioOutBuffer* queue[N];static unsigned count,submits,flushes,releases,underruns,peak;
static atomic_bool saw_theme,saw_track,saw_half,saw_silence,saw_restored;
static uint64_t deadline;static bool delayed,stopped;static const void*flushed;
static uint64_t ns(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static void sleepns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
static void*start(void*p){Thread*t=p;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*entry)(void*),void*arg,void*stack,size_t size,int priority,int cpu){(void)stack;(void)size;(void)priority;(void)cpu;t->entry=entry;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t n){if(n>0)sleepns((uint64_t)n);}
u64 armGetSystemTick(void){return ns();}u64 armTicksToNs(u64 t){return t;}
void armDCacheFlush(void*p,size_t n){assert(p&&n==4096);flushed=p;++flushes;}
Result audoutInitialize(void){return 0;}void audoutExit(void){assert(stopped);}
u32 audoutGetSampleRate(void){return 48000;}u32 audoutGetChannelCount(void){return 2;}PcmFormat audoutGetPcmFormat(void){return PcmFormat_Int16;}
Result audoutStartAudioOut(void){return 0;}Result audoutStopAudioOut(void){stopped=true;return 0;}
Result audoutAppendAudioOutBuffer(AudioOutBuffer*b){
 assert(!stopped&&count<N&&flushed==b->buffer&&b->buffer_size==4096&&b->data_size==4096);flushed=NULL;
 for(unsigned i=0;i<count;i++)assert(queue[i]!=b);
 if(!count){if(submits&&ns()>deadline)++underruns;deadline=ns()+NS_PER_BLOCK;}
 queue[count++]=b;if(count>peak)peak=count;submits++;
 int16_t*p=b->buffer;bool zero=true;for(unsigned i=0;i<2048;i++){if(p[i])zero=false;if(p[i]==1000)atomic_store(&saw_theme,true);if(p[i]==2222)atomic_store(&saw_track,true);if(p[i]==1111)atomic_store(&saw_half,true);if(p[i]==500)atomic_store(&saw_restored,true);}if(zero)atomic_store(&saw_silence,true);
 return 0;
}
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer**b,u32*n){
 /* Simulate an 80 ms worker scheduling pause during ongoing playback. */
 if(!delayed&&releases>=2){delayed=true;sleepns(UINT64_C(80000000));}
 if(!count||ns()<deadline){*b=NULL;*n=0;return 0;}
 *b=queue[0];*n=1;memmove(queue,queue+1,(--count)*sizeof queue[0]);deadline+=NS_PER_BLOCK;++releases;return 0;
}
Result audoutFlushAudioOutBuffers(bool*f){count=0;*f=true;return 0;}

static PlzLocalDeviceSnapshot snap(PlzAudioDevice*d){PlzLocalDeviceSnapshot s;plz_audio_device_local_snapshot(d,0,&s);return s;}
static PlzLocalDeviceSnapshot browse(PlzAudioDevice*d,PlzLocalBrowse*b,const char*q){
 assert(strlen(q)<sizeof b->query);strcpy(b->query,q);PlzLocalDeviceSnapshot s;plz_audio_device_local_browse(d,b,0,&s);return s;
}
static bool wait_for(PlzAudioDevice*d,int condition){
 uint64_t until=ns()+UINT64_C(3000000000);
 do{
  PlzLocalDeviceSnapshot s=snap(d);
  bool ok=condition==0?s.available:condition==1?!s.busy&&s.catalog.state==PLZ_CATALOG_DONE:condition==2?s.active&&s.current==0:condition==3?s.paused:condition==4?s.active&&!s.paused:condition==5?s.position>=480000:condition==6?s.repeat==PLZ_LOCAL_REPEAT_ALL:condition==7?s.shuffle:condition==8?!s.active:condition==9?s.active&&s.current==1:false;
  if(ok)return true;
  sleepns(10000000);
 }while(ns()<until);
 return false;
}
static void command(PlzAudioDevice*d,PlzLocalCommandKind c){assert(plz_audio_device_local_command(d,(PlzLocalCommand){.kind=c}));}
static PlzLocalDeviceSnapshot edit(PlzAudioDevice*d,PlzLocalCommandKind kind,size_t index){
 PlzLocalDeviceSnapshot before=snap(d);assert(!before.busy);
 assert(plz_audio_device_local_command(d,(PlzLocalCommand){kind,index,before.generation}));
 uint64_t deadline=ns()+UINT64_C(3000000000);
 do{PlzLocalDeviceSnapshot after=snap(d);if(!after.busy&&after.generation!=before.generation)return after;sleepns(10000000);}while(ns()<deadline);
 assert(0&&"playlist worker did not publish");return before;
}
static PlzLocalDeviceSnapshot import_wait(PlzAudioDevice*d,PlzImportStage expecting){
 uint64_t deadline=ns()+UINT64_C(3000000000);PlzLocalDeviceSnapshot s;
 do{s=snap(d);if(s.importing.stage==expecting)return s;sleepns(10000000);}while(ns()<deadline);
 assert(0&&"import worker did not publish");return s;
}
static void import_request(PlzAudioDevice*d,PlzLocalCommandKind kind,size_t row){
 PlzLocalDeviceSnapshot s=snap(d);assert(plz_audio_device_local_command(d,(PlzLocalCommand){kind,row,s.generation}));
}
static size_t import_find(const PlzLocalDeviceSnapshot*s,const char*name){
 for(size_t i=0;i<s->importing.files.count;i++)if(!strcmp(s->importing.files.name[i],name))return i;
 assert(0&&"missing import fixture");return 0;
}
static void import_file(const char*text){FILE*f=fopen("sdmc:/switch/Plaza-NX2/playlist-inbox/valid.m3u8","wb");assert(f&&fputs(text,f)>=0&&!fclose(f));}
static void play_row(PlzAudioDevice*d,size_t i){PlzLocalDeviceSnapshot s=snap(d);assert(plz_audio_device_local_command(d,(PlzLocalCommand){PLZ_LOCAL_CMD_PLAY,i,s.generation}));}
static bool wait_title(PlzAudioDevice*d,size_t index,const char*title){uint64_t deadline=ns()+UINT64_C(3000000000);do{PlzLocalDeviceSnapshot s=snap(d);if(s.active&&s.current==index&&!strcmp(s.title,title))return true;sleepns(10000000);}while(ns()<deadline);return false;}
int main(int argc,char**argv){
 PlzLocalTrack metadata={0};strcpy(metadata.title,"Signal tone");strcpy(metadata.artist,"Example artist");strcpy(metadata.album,"Test Album");strcpy(metadata.relative,"Music/Nested/fixture.wav");
 assert(plz_local_track_matches(&metadata,"sIGnAl")&&plz_local_track_matches(&metadata,"ARTist")&&plz_local_track_matches(&metadata,"ALBUM")&&plz_local_track_matches(&metadata,"fixture.WAV")&&!plz_local_track_matches(&metadata,"unknown"));
 PlzLocalTrack other={0},unknown={0},same=metadata;
 strcpy(other.title,"A track");strcpy(other.artist,"Z artist");strcpy(other.album,"A Album");strcpy(unknown.relative,"Music/Z filename.wav");
 strcpy(same.title,"sIGNAL TONE");
 assert(plz_local_track_compare(&metadata,&other,PLZ_LOCAL_SORT_TITLE)>0);
 assert(plz_local_track_compare(&metadata,&other,PLZ_LOCAL_SORT_ARTIST)<0);
 assert(plz_local_track_compare(&metadata,&other,PLZ_LOCAL_SORT_ALBUM)>0);
 assert(plz_local_track_compare(&metadata,&unknown,PLZ_LOCAL_SORT_ARTIST)<0&&plz_local_track_compare(&metadata,&unknown,PLZ_LOCAL_SORT_ALBUM)<0);
 assert(plz_local_track_compare(&metadata,&same,PLZ_LOCAL_SORT_TITLE)==0&&plz_local_track_compare(&metadata,&other,PLZ_LOCAL_SORT_QUEUE)==0);
 PlzLocalBrowse projection={0};
 bool many=argc==2&&!strcmp(argv[1],"sort_many");
 if(many){
  PlzLocalPlaylist*list=calloc(1,sizeof *list);assert(list);list->selected=true;list->count=256;
  for(size_t i=0;i<254;i++)snprintf(list->identity[i],sizeof list->identity[i],"Music/sort/Sort %03zu.wav",253-i);
  strcpy(list->identity[254],"Music/nested/A track.wav");strcpy(list->identity[255],"switch/Plaza-NX2/music/B track.wav");
  assert(plz_playlist_save(list,"sdmc:/switch/Plaza-NX2/config")==PLZ_PLAYLIST_OK);free(list);
 }
 PlzAudioDevice*d=plz_audio_device_open((PlzStyle)0,(PlzAudioPreferences){100,100,true,false});assert(d);
 assert(wait_for(d,0));sleepns(350000000);assert(plz_audio_device_local_refresh(d));
 if(many){
  uint64_t deadline=ns()+UINT64_C(5000000000);PlzLocalDeviceSnapshot q;
  do{q=snap(d);if(!q.busy&&q.catalog.state==PLZ_CATALOG_FULL)break;sleepns(10000000);}while(ns()<deadline);
  assert(!q.busy&&q.catalog.state==PLZ_CATALOG_FULL&&q.catalog.count==256&&q.playlist_selected&&!q.playlist_missing&&!strcmp(q.row[0].title,"Sort 253"));
  projection.sort=PLZ_LOCAL_SORT_TITLE;projection.anchor_pending=true;projection.anchor_generation=q.generation;projection.anchor_row=0;
  bool seen[PLZ_LOCAL_TRACK_LIMIT]={0};for(size_t first=0;first<256;first+=PLZ_LOCAL_PAGE){
   PlzLocalDeviceSnapshot page;uint64_t started=ns();plz_audio_device_local_browse(d,&projection,first,&page);
   if(first==0)printf("Host 256-track stable projection %.3f ms\n",(double)(ns()-started)/1000000.0);
   assert(page.sorted&&!page.filtered&&page.catalog.count==256&&page.first==first&&page.generation==q.generation);
   if(first==0)assert(page.selection_hint&&page.selection_position==255);
   for(size_t i=0;i<page.count;i++){size_t position=first+i,expected=position<2?254+position:255-position;
    assert(page.row_index[i]==expected&&!seen[expected]&&!page.row_missing[i]);seen[expected]=true;
   }
  }
  for(size_t i=0;i<256;i++)assert(seen[i]);
  assert(browse(d,&projection,"sort 0").catalog.count==100);
  projection.sort=PLZ_LOCAL_SORT_ARTIST;assert(browse(d,&projection,"").catalog.count==256&&projection.index[255]==0);
  projection.sort=PLZ_LOCAL_SORT_ALBUM;assert(browse(d,&projection,"").catalog.count==256&&projection.index[255]==0);
  projection.sort=PLZ_LOCAL_SORT_QUEUE;assert(!browse(d,&projection,"").sorted&&!strcmp(snap(d).row[0].title,"Sort 253"));
  plz_audio_device_close(d);puts("PASS 256 track view projection, stable paged identities, anchor and unchanged reversed playlist");return 0;
 }
 assert(wait_for(d,1));
 PlzLocalDeviceSnapshot s=snap(d);
 if(argc==2){
  assert(s.playlist_ready&&s.playlist_writable&&s.playlist_selected);
  if(!strcmp(argv[1],"import")){
   assert(s.catalog.count==1&&!strcmp(s.row[0].title,"A track"));
   play_row(d,0);assert(wait_title(d,0,"A track"));
   import_request(d,PLZ_LOCAL_CMD_IMPORT_LIST,0);s=import_wait(d,PLZ_IMPORT_FILES_READY);assert(s.importing.files.count==5);
   import_request(d,PLZ_LOCAL_CMD_IMPORT_PREVIEW,import_find(&s,"valid.m3u8"));s=import_wait(d,PLZ_IMPORT_REVIEW);
   assert(s.importing.count==2&&s.importing.rows==2&&!strcmp(s.importing.row[0],"switch/Plaza-NX2/music/B track.wav")&&s.active&&!strcmp(s.title,"A track"));
   assert(!plz_audio_device_local_command(d,(PlzLocalCommand){PLZ_LOCAL_CMD_IMPORT_APPLY,0,s.generation}));
   uint64_t before=s.position;sleepns(50000000);assert(snap(d).position>before&&!strcmp(snap(d).title,"A track"));
   import_request(d,PLZ_LOCAL_CMD_IMPORT_CANCEL,0);s=import_wait(d,PLZ_IMPORT_CLOSED);assert(s.active&&s.catalog.count==1);
   command(d,PLZ_LOCAL_CMD_STOP);assert(wait_for(d,8));
   const char*bad[]={"invalid.m3u","url.m3u","missing.m3u","duplicate.m3u"};
   for(size_t k=0;k<4;k++){
    import_request(d,PLZ_LOCAL_CMD_IMPORT_LIST,0);s=import_wait(d,PLZ_IMPORT_FILES_READY);
    import_request(d,PLZ_LOCAL_CMD_IMPORT_PREVIEW,import_find(&s,bad[k]));s=import_wait(d,PLZ_IMPORT_RESULT);
    assert(s.importing.result==(k==2?PLZ_IMPORT_MISSING:PLZ_IMPORT_INVALID)&&s.catalog.count==1&&!strcmp(s.row[0].title,"A track"));
    import_request(d,PLZ_LOCAL_CMD_IMPORT_CANCEL,0);(void)import_wait(d,PLZ_IMPORT_CLOSED);
   }
   import_request(d,PLZ_LOCAL_CMD_IMPORT_LIST,0);s=import_wait(d,PLZ_IMPORT_FILES_READY);import_request(d,PLZ_LOCAL_CMD_IMPORT_PREVIEW,import_find(&s,"valid.m3u8"));s=import_wait(d,PLZ_IMPORT_REVIEW);
   import_file("Music/nested/A track.wav\n");import_request(d,PLZ_LOCAL_CMD_IMPORT_APPLY,0);s=import_wait(d,PLZ_IMPORT_RESULT);assert(s.importing.result==PLZ_IMPORT_CHANGED&&s.catalog.count==1);
   import_file("#EXTM3U\nswitch/Plaza-NX2/music/B track.wav\nMusic/nested/A track.wav\n");
   import_request(d,PLZ_LOCAL_CMD_IMPORT_LIST,0);s=import_wait(d,PLZ_IMPORT_FILES_READY);import_request(d,PLZ_LOCAL_CMD_IMPORT_PREVIEW,import_find(&s,"valid.m3u8"));s=import_wait(d,PLZ_IMPORT_REVIEW);
   assert(!rename("sdmc:/switch/Plaza-NX2/music/B track.wav","sdmc:/switch/Plaza-NX2/music/B track.missing"));
   import_request(d,PLZ_LOCAL_CMD_IMPORT_APPLY,0);s=import_wait(d,PLZ_IMPORT_RESULT);assert(s.importing.result==PLZ_IMPORT_MISSING&&s.catalog.count==1);
   assert(!rename("sdmc:/switch/Plaza-NX2/music/B track.missing","sdmc:/switch/Plaza-NX2/music/B track.wav"));
   PlzLocalPlaylist*saved=calloc(1,sizeof *saved);assert(saved&&plz_playlist_load(saved,"sdmc:/switch/Plaza-NX2/config")==PLZ_PLAYLIST_OK&&saved->count==1&&!strcmp(saved->identity[0],"Music/nested/A track.wav"));free(saved);
   import_request(d,PLZ_LOCAL_CMD_IMPORT_LIST,0);s=import_wait(d,PLZ_IMPORT_FILES_READY);import_request(d,PLZ_LOCAL_CMD_IMPORT_PREVIEW,import_find(&s,"valid.m3u8"));s=import_wait(d,PLZ_IMPORT_REVIEW);

   import_request(d,PLZ_LOCAL_CMD_IMPORT_APPLY,0);s=import_wait(d,PLZ_IMPORT_RESULT);assert(s.importing.result==PLZ_IMPORT_OK&&s.catalog.count==2&&!strcmp(s.row[0].title,"B track")&&!strcmp(s.row[1].title,"A track"));
   saved=calloc(1,sizeof *saved);assert(saved&&plz_playlist_load(saved,"sdmc:/switch/Plaza-NX2/config")==PLZ_PLAYLIST_OK&&saved->count==2&&!strcmp(saved->identity[0],"switch/Plaza-NX2/music/B track.wav")&&!strcmp(saved->identity[1],"Music/nested/A track.wav"));free(saved);
   import_request(d,PLZ_LOCAL_CMD_IMPORT_CANCEL,0);(void)import_wait(d,PLZ_IMPORT_CLOSED);
   play_row(d,0);assert(wait_title(d,0,"B track"));command(d,PLZ_LOCAL_CMD_NEXT);assert(wait_title(d,1,"A track"));command(d,PLZ_LOCAL_CMD_STOP);assert(wait_for(d,8));
   plz_audio_device_close(d);puts("PASS local import preview while playing, explicit replace, invalid/missing/duplicate/changed/cancel unchanged, actual imported queue playback");return 0;
  }

  if(!strcmp(argv[1],"reload")){
   assert(s.catalog_total==1&&s.catalog.count==2&&s.playlist_missing==1&&s.row_missing[0]&&!s.row_missing[1]&&!strcmp(s.row[1].title,"A track"));
   assert(!plz_audio_device_local_command(d,(PlzLocalCommand){PLZ_LOCAL_CMD_PLAY,0,s.generation}));
   PlzLocalDeviceSnapshot missing=browse(d,&projection,"b TRACK");assert(missing.filtered&&missing.count==1&&missing.row_index[0]==0&&missing.row_missing[0]);
   assert(!plz_audio_device_local_command(d,(PlzLocalCommand){PLZ_LOCAL_CMD_PLAY,missing.row_index[0],missing.generation}));
   projection.sort=PLZ_LOCAL_SORT_TITLE;PlzLocalDeviceSnapshot sorted=browse(d,&projection,"");assert(sorted.sorted&&!sorted.filtered&&sorted.count==2&&sorted.row_index[0]==1&&sorted.row_index[1]==0&&sorted.row_missing[1]);
   assert(!plz_audio_device_local_command(d,(PlzLocalCommand){PLZ_LOCAL_CMD_PLAY,sorted.row_index[1],sorted.generation}));
   play_row(d,1);assert(wait_title(d,1,"A track"));command(d,PLZ_LOCAL_CMD_REPEAT);assert(wait_for(d,6));command(d,PLZ_LOCAL_CMD_NEXT);assert(wait_title(d,1,"A track"));
   command(d,PLZ_LOCAL_CMD_STOP);assert(wait_for(d,8));s=edit(d,PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE,0);assert(s.playlist_result==PLZ_PLAYLIST_OK&&s.catalog.count==1&&s.playlist_missing==0);
  }else{
   assert(!strcmp(argv[1],"reload_after")&&s.catalog_total==2&&s.catalog.count==1&&s.playlist_missing==0&&!strcmp(s.row[0].title,"A track"));
   assert(plz_audio_device_local_refresh(d)&&wait_for(d,1)&&snap(d).catalog.count==1);
  }
  plz_audio_device_close(d);puts("PASS persisted selected source, missing track guard, repeat/next available subset, remove and reindex");return 0;
 }
 assert(s.catalog.count==2&&s.count==2&&s.catalog.rejected>=2&&s.playlist_writable);
 assert(!strcmp(s.row[0].title,"A track")&&!strcmp(s.row[1].title,"B track"));
 PlzLocalDeviceSnapshot match=browse(d,&projection,"b TRack");assert(match.filtered&&match.catalog.count==1&&match.count==1&&match.row_index[0]==1&&!strcmp(match.row[0].title,"B track")&&match.generation==s.generation);
 assert(browse(d,&projection,"B track.wav").row_index[0]==1);
 assert(browse(d,&projection,"no such track").catalog.count==0);
 assert(browse(d,&projection,"").catalog.count==2);
 assert(!plz_audio_device_local_command(d,(PlzLocalCommand){.kind=PLZ_LOCAL_CMD_PLAY,.index=0,.catalog_generation=s.generation+1}));
 assert(plz_audio_device_local_command(d,(PlzLocalCommand){.kind=PLZ_LOCAL_CMD_PLAY,.index=0,.catalog_generation=s.generation}));
 assert(wait_for(d,2));assert(!plz_audio_device_local_refresh(d));sleepns(200000000);
 match=browse(d,&projection,"B TRACK");assert(match.active&&match.current==0&&!strcmp(match.current_relative,"Music/nested/A track.wav")&&match.row_index[0]==1&&match.generation==s.generation);
 uint64_t before=match.position;sleepns(50000000);match=browse(d,&projection,"no such track");assert(match.active&&match.current==0&&match.position>before&&!match.count);
 command(d,PLZ_LOCAL_CMD_PAUSE);assert(wait_for(d,3));uint64_t position=snap(d).position;sleepns(200000000);assert(snap(d).position==position);
 command(d,PLZ_LOCAL_CMD_PAUSE);assert(wait_for(d,4));
 plz_audio_device_gains(d,(PlzStyle)1,(PlzAudioPreferences){50,100,true,false});
 sleepns(200000000);assert(snap(d).active); /* theme change may not interrupt local track */
 command(d,PLZ_LOCAL_CMD_SEEK_FORWARD);assert(wait_for(d,5));command(d,PLZ_LOCAL_CMD_REPEAT);assert(wait_for(d,6));
 command(d,PLZ_LOCAL_CMD_NEXT);assert(wait_for(d,9));command(d,PLZ_LOCAL_CMD_SHUFFLE);assert(wait_for(d,7));
 command(d,PLZ_LOCAL_CMD_STOP);assert(wait_for(d,8));sleepns(400000000);assert(plz_audio_device_status(d).music_active);
 assert(plz_audio_device_local_refresh(d));assert(wait_for(d,1));assert(snap(d).generation!=s.generation);
 assert(!plz_audio_device_local_command(d,(PlzLocalCommand){.kind=PLZ_LOCAL_CMD_PLAY,.index=0,.catalog_generation=s.generation}));
 s=edit(d,PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE,0);assert(s.playlist_count==1&&s.row_member[0]);
 s=edit(d,PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE,0);assert(s.playlist_result==PLZ_PLAYLIST_DUPLICATE&&s.playlist_count==1);
 s=edit(d,PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE,1);assert(s.playlist_count==2&&s.row_member[1]);
 s=edit(d,PLZ_LOCAL_CMD_PLAYLIST_SOURCE,0);assert(s.playlist_selected&&s.catalog.count==2);
 match=browse(d,&projection,"b track");assert(match.filtered&&match.row_index[0]==1&&!strcmp(match.row[0].title,"B track"));
 s=edit(d,PLZ_LOCAL_CMD_PLAYLIST_UP,1);assert(!strcmp(s.row[0].title,"B track")&&!strcmp(s.row[1].title,"A track"));
 match=browse(d,&projection,"b track");assert(match.filtered&&match.row_index[0]==0&&match.generation==s.generation);
 projection.sort=PLZ_LOCAL_SORT_TITLE;projection.anchor_pending=true;projection.anchor_generation=s.generation;projection.anchor_row=0;
 PlzLocalDeviceSnapshot sorted=browse(d,&projection,"");assert(sorted.sorted&&!sorted.filtered&&sorted.row_index[0]==1&&sorted.row_index[1]==0&&sorted.selection_hint&&sorted.selection_position==1&&!projection.anchor_pending);
 assert(!strcmp(sorted.row[0].title,"A track")&&!strcmp(sorted.row[1].title,"B track")&&sorted.generation==s.generation);
 assert(!browse(d,&projection,"").selection_hint&&!strcmp(snap(d).row[0].title,"B track"));
 projection.sort=PLZ_LOCAL_SORT_ARTIST;assert(browse(d,&projection,"").row_index[0]==1);
 projection.sort=PLZ_LOCAL_SORT_ALBUM;assert(browse(d,&projection,"").row_index[0]==1);
 projection.sort=PLZ_LOCAL_SORT_QUEUE;assert(browse(d,&projection,"").row_index[0]==0);

 command(d,PLZ_LOCAL_CMD_SHUFFLE);sleepns(150000000);assert(!snap(d).shuffle);
 assert(plz_audio_device_local_command(d,(PlzLocalCommand){PLZ_LOCAL_CMD_PLAY,match.row_index[0],match.generation}));assert(wait_title(d,0,"B track"));
 assert(!plz_audio_device_local_command(d,(PlzLocalCommand){PLZ_LOCAL_CMD_PLAYLIST_SOURCE,0,s.generation}));
 projection.sort=PLZ_LOCAL_SORT_TITLE;sorted=browse(d,&projection,"");assert(sorted.active&&sorted.current==0&&!strcmp(sorted.title,"B track")&&sorted.row_index[0]==1&&sorted.row_index[1]==0);
 uint64_t active_before=sorted.position;sleepns(50000000);projection.sort=PLZ_LOCAL_SORT_ARTIST;sorted=browse(d,&projection,"");assert(sorted.active&&sorted.current==0&&sorted.position>active_before&&sorted.generation==s.generation);

 command(d,PLZ_LOCAL_CMD_NEXT);assert(wait_title(d,1,"A track"));
 command(d,PLZ_LOCAL_CMD_PREVIOUS);assert(wait_title(d,0,"B track"));
 command(d,PLZ_LOCAL_CMD_STOP);assert(wait_for(d,8));
 plz_audio_device_close(d);
 printf("samples theme=%d local=%d half=%d silence=%d\n",atomic_load(&saw_theme),atomic_load(&saw_track),atomic_load(&saw_half),atomic_load(&saw_silence));fflush(stdout);assert(atomic_load(&saw_theme)&&atomic_load(&saw_track)&&atomic_load(&saw_half)&&atomic_load(&saw_silence)&&atomic_load(&saw_restored));
 assert(peak==N&&submits==flushes&&!underruns&&stopped);
 printf("PASS device worker catalog, stale generation, actual PCM, pause/seek/next/repeat/shuffle/gains, theme preservation, stop/restore, %u underruns\n",underruns);
}
