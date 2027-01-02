/* SPDX-License-Identifier: ISC — real local player CPU/Mesa painter. */
#define _POSIX_C_SOURCE 200809L
#include "local_player_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef PLZ_TEST_GPU_MUSIC_SEARCH
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
#define BYTES ((size_t)W*H*4)
static uint8_t*pixels;
#ifdef PLZ_TEST_GPU_MUSIC_SEARCH
static PlzGpuPaint*gpu;static EGLDisplay display;static EGLContext context;static EGLSurface surface;
#else
static PlzRaster raster;
#endif
static void init(void){
 pixels=malloc(BYTES);assert(pixels);
#ifdef PLZ_TEST_GPU_MUSIC_SEARCH
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(display!=EGL_NO_DISPLAY&&eglInitialize(display,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(display,attr,&cfg,1,&n)&&n);
 const EGLint sa[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};surface=eglCreatePbufferSurface(display,cfg,sa);context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ca);assert(surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context));gpu=plz_gpu_paint_new();assert(gpu);
#else
 assert(plz_raster_init(&raster,pixels,W*4,W,H));
#endif
}
static uint64_t render(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s,PlzStyle st){
#ifdef PLZ_TEST_GPU_MUSIC_SEARCH
 assert(plz_gpu_begin(gpu,W,H,0x141d2a));PlzPaint paint=plz_gpu_paint_callbacks(gpu);
#else
 plz_raster_clear(&raster,0x141d2a);PlzPaint paint=plz_raster_paint(&raster);
#endif
 plz_local_view_paint(v,s,75,&paint,st,NULL);
#ifdef PLZ_TEST_GPU_MUSIC_SEARCH
 PlzGpuStats stats=plz_gpu_end(gpu);assert(!stats.error&&!stats.dropped&&!stats.glyph_deferred&&stats.draws);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);
#endif
 uint64_t hash=UINT64_C(1469598103934665603);size_t changed=0;
 for(size_t i=0;i<BYTES;i+=4){assert(pixels[i+3]==255);if(pixels[i]!=pixels[0]||pixels[i+1]!=pixels[1]||pixels[i+2]!=pixels[2])changed++;for(unsigned c=0;c<3;c++){hash^=pixels[i+c];hash*=UINT64_C(1099511628211);}}
 assert(changed>W*H/10);return hash;
}
static void save(const char*p){FILE*f=fopen(p,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
#ifdef PLZ_TEST_GPU_MUSIC_SEARCH
 unsigned row=H-1-y;
#else
 unsigned row=y;
#endif
 assert(fwrite(pixels+((size_t)row*W+x)*4,1,3,f)==3);
 }assert(!fclose(f));}
static void shutdown(void){
#ifdef PLZ_TEST_GPU_MUSIC_SEARCH
 plz_gpu_paint_free(gpu);eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
#endif
 free(pixels);
}
int main(int argc,char**argv){
 init();PlzLocalView v;plz_local_view_open(&v);strcpy(v.browse.query,"LAB");
 PlzLocalDeviceSnapshot s={.catalog={.state=PLZ_CATALOG_DONE,.count=2},.generation=12,.active=true,.available=true,.filtered=true,.count=2,.current=3,.duration=48000*180,.position=48000*42};
 s.row_index[0]=6;s.row_index[1]=9;s.playlist_count=3;s.row_member[1]=true;
 strcpy(s.title,"Workshop recording");strcpy(s.artist,"Local session");strcpy(s.album,"Test fixture");strcpy(s.current_relative,"Music/current.wav");
 strcpy(s.row[0].title,"Lab ambience");strcpy(s.row[0].artist,"Example artist");strcpy(s.row[0].album,"Test archive");s.row[0].duration=48000*200;
 strcpy(s.row[1].title,"Lab session B");s.row[1].duration=48000*185;
 for(int st=0;st<PLZ_STYLE_COUNT;st++){
  v.selected=0;v.controls=false;v.keyboard=false;
  uint64_t list=render(&v,&s,(PlzStyle)st);if(st==PLZ_SWITCH_2&&argc>1)save(argv[1]);
  assert(plz_local_view_touch(&v,&s,650,90).kind==PLZ_PLAYER_NONE&&v.keyboard);
  uint64_t keyboard=render(&v,&s,(PlzStyle)st);assert(keyboard!=list);if(st==PLZ_SWITCH_2&&argc>2)save(argv[2]);
  assert(plz_local_view_command(&v,&s,0,0,0,false,true).kind==PLZ_PLAYER_NONE&&!v.keyboard);
  PlzLocalDeviceSnapshot none=s;none.catalog.count=none.count=0;assert(render(&v,&none,(PlzStyle)st)!=list);
  /* Group picker uses the selected row's exact tags, never the active track. */
  assert(plz_local_group_match(&s.row[0],PLZ_GROUP_ARTIST,"Example artist","")&&!plz_local_group_match(&s.row[0],PLZ_GROUP_ARTIST,"Example","")&&!plz_local_group_match(&s.row[1],PLZ_GROUP_ARTIST,"Example artist",""));
  assert(plz_local_group_match(&s.row[0],PLZ_GROUP_ALBUM,"Example artist","Test archive")&&!plz_local_group_match(&s.row[0],PLZ_GROUP_ALBUM,"Someone else","Test archive"));
  v.selected=0;v.controls=false;assert(plz_local_view_command(&v,&s,-1,0,0,false,false).kind==PLZ_PLAYER_NONE);assert(plz_local_view_command(&v,&s,0,0,0,true,false).kind==PLZ_PLAYER_NONE&&v.group_picker);
  assert(render(&v,&s,(PlzStyle)st)!=list);assert(plz_local_view_command(&v,&s,0,0,0,true,false).kind==PLZ_PLAYER_NONE&&!v.group_picker&&v.browse.group==PLZ_GROUP_ARTIST&&!strcmp(v.browse.group_artist,"Example artist")&&v.browse.anchor_pending&&v.browse.anchor_row==6);
  assert(plz_local_view_touch(&v,&s,180,680).kind==PLZ_PLAYER_NONE&&v.group_picker);assert(plz_local_view_touch(&v,&s,600,315).kind==PLZ_PLAYER_NONE&&!v.group_picker&&v.browse.group==PLZ_GROUP_ALBUM&&!strcmp(v.browse.group_album,"Test archive"));
  assert(plz_local_view_touch(&v,&s,180,680).kind==PLZ_PLAYER_NONE&&v.group_picker);assert(plz_local_view_touch(&v,&s,600,420).kind==PLZ_PLAYER_NONE&&!v.group_picker&&v.browse.group==PLZ_GROUP_NONE&&!strcmp(v.browse.query,"LAB"));
  v.selected=1;v.controls=false;assert(plz_local_view_touch(&v,&s,180,680).kind==PLZ_PLAYER_NONE&&v.group_picker);assert(plz_local_view_touch(&v,&s,600,215).kind==PLZ_PLAYER_NONE&&v.group_picker&&v.browse.group==PLZ_GROUP_NONE);assert(plz_local_view_command(&v,&s,0,0,0,false,true).kind==PLZ_PLAYER_NONE&&!v.group_picker);v.selected=0;v.controls=false;
  assert(plz_local_view_touch(&v,&s,60,195).kind==PLZ_PLAYER_NONE&&v.selected==1);
  PlzPlayerAction a=plz_local_view_touch(&v,&s,60,195);assert(a.kind==PLZ_PLAYER_COMMAND&&a.command.index==9&&a.command.catalog_generation==12);
  assert(s.current==3&&!strcmp(s.current_relative,"Music/current.wav"));
  assert(plz_local_view_touch(&v,&s,950,40).kind==PLZ_PLAYER_NONE&&v.browse.sort==PLZ_LOCAL_SORT_TITLE&&v.browse.anchor_pending);
  PlzLocalDeviceSnapshot sorted=s;sorted.filtered=false;sorted.sorted=true;sorted.selection_hint=true;sorted.selection_position=0;sorted.row_index[0]=9;sorted.row_index[1]=6;
  plz_local_view_sync(&v,&sorted);assert(v.selected==0);
  uint64_t ordered=render(&v,&sorted,(PlzStyle)st);assert(ordered!=list);
  assert(plz_local_view_touch(&v,&sorted,950,40).kind==PLZ_PLAYER_NONE&&v.browse.sort==PLZ_LOCAL_SORT_ARTIST);uint64_t artist=render(&v,&sorted,(PlzStyle)st);assert(artist!=ordered);
  assert(plz_local_view_touch(&v,&sorted,950,40).kind==PLZ_PLAYER_NONE&&v.browse.sort==PLZ_LOCAL_SORT_ALBUM);uint64_t album=render(&v,&sorted,(PlzStyle)st);assert(album!=artist);if(st==PLZ_SWITCH_2&&argc>3)save(argv[3]);
  assert(plz_local_view_touch(&v,&sorted,950,40).kind==PLZ_PLAYER_NONE&&v.browse.sort==PLZ_LOCAL_SORT_QUEUE);
  PlzLocalDeviceSnapshot imported=s;imported.importing.stage=PLZ_IMPORT_FILES_READY;imported.importing.files.count=2;strcpy(imported.importing.files.name[0],"demo.m3u8");strcpy(imported.importing.files.name[1],"local.m3u");
  uint64_t picker=render(&v,&imported,(PlzStyle)st);assert(picker!=list);
  PlzPlayerAction open=plz_local_view_touch(&v,&imported,80,150);assert(open.command.kind==PLZ_LOCAL_CMD_IMPORT_PREVIEW&&open.command.index==0);
  imported.importing.stage=PLZ_IMPORT_REVIEW;imported.importing.count=imported.importing.rows=2;strcpy(imported.importing.row[0],"Music/Example tone.wav");strcpy(imported.importing.row[1],"Music/Example noise.wav");
  assert(render(&v,&imported,(PlzStyle)st)!=picker);
  assert(plz_local_view_touch(&v,&imported,60,650).kind==PLZ_PLAYER_NONE);
  imported.active=false;imported.playlist_writable=true;assert(render(&v,&imported,(PlzStyle)st)!=picker);if(st==PLZ_SWITCH_2&&argc>4)save(argv[4]);
  assert(plz_local_view_touch(&v,&imported,60,650).command.kind==PLZ_LOCAL_CMD_IMPORT_APPLY);
  assert(plz_local_view_touch(&v,&imported,1100,650).command.kind==PLZ_LOCAL_CMD_IMPORT_CANCEL);
  imported.importing.stage=PLZ_IMPORT_RESULT;imported.importing.result=PLZ_IMPORT_CHANGED;assert(render(&v,&imported,(PlzStyle)st)!=picker);


 }
 shutdown();puts("PASS Plaza Music real six-palette search/empty/playback view and exact source-row controller/touch mapping");return 0;
}
