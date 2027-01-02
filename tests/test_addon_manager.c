/* SPDX-License-Identifier: ISC — real data-package worker and CPU/Mesa app view. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "store_view.h"
#include "sha256.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
#ifdef PLZ_TEST_GPU_ADDONS
#include "gpu_paint.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#endif
#define W 1280
#define H 720
#define BYTES ((size_t)W*H*4)
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
static void path(char*out,const char*a,const char*b){int n=snprintf(out,768,"%s/%s",a,b);assert(n>0&&n<768);}
static void plain(const char*p,const char*s){FILE*f=fopen(p,"wb");assert(f&&fputs(s,f)>=0&&!fclose(f));}
static void dir(const char*p){assert(!mkdir(p,0700));}
static void pack(const char*p,const char*id,const char*name,const char*version,const char*data){
 PlzSha256 h;unsigned char d[32];char hex[65];plz_sha256_init(&h);plz_sha256_update(&h,data,strlen(data));plz_sha256_final(&h,d);for(size_t i=0;i<32;i++)snprintf(hex+i*2,3,"%02x",d[i]);
 FILE*f=fopen(p,"wb");assert(f);fprintf(f,"PLZADDON1\nid %s\nversion %s\nname %s\ndescription Example local data\ntarget nx2\nfile %zu %s assets/test.txt\nend\n%s",id,version,name,strlen(data),hex,data);assert(!fclose(f));
}
static void wait_view(PlzStoreView*v){for(size_t i=0;i<3000;i++){plz_store_view_tick(v);if(!v->busy)return;sleep_ns(1000000);}assert(!"worker timeout");}
static void command(PlzStoreView*v,PlzStoreCommand cmd){plz_store_view_command(v,cmd);}
static void query(PlzStoreView*v,unsigned key){command(v,PLZ_STORE_CMD_Y);assert(v->keyboard);plz_store_view_touch(v,44+(int)(key%7)*168+20,170+(int)(key/7)*65+20);command(v,PLZ_STORE_CMD_BACK);}
static uint8_t*pixels;
#ifdef PLZ_TEST_GPU_ADDONS
static PlzGpuPaint*gpu;static EGLDisplay display;static EGLContext context;static EGLSurface surface;
#else
static PlzRaster raster;
#endif
static void renderer_init(void){
 pixels=malloc(BYTES);assert(pixels);
#ifdef PLZ_TEST_GPU_ADDONS
 display=eglGetDisplay(EGL_DEFAULT_DISPLAY);assert(display!=EGL_NO_DISPLAY&&eglInitialize(display,NULL,NULL)&&eglBindAPI(EGL_OPENGL_ES_API));EGLConfig cfg;EGLint n=0;const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};assert(eglChooseConfig(display,attr,&cfg,1,&n)&&n);
 const EGLint sa[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE},ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};surface=eglCreatePbufferSurface(display,cfg,sa);context=eglCreateContext(display,cfg,EGL_NO_CONTEXT,ca);assert(surface!=EGL_NO_SURFACE&&context!=EGL_NO_CONTEXT&&eglMakeCurrent(display,surface,surface,context));gpu=plz_gpu_paint_new();assert(gpu);
#else
 assert(plz_raster_init(&raster,pixels,W*4,W,H));
#endif
}
static uint64_t render(const PlzStoreView*v,PlzStyle st){
#ifdef PLZ_TEST_GPU_ADDONS
 assert(plz_gpu_begin(gpu,W,H,0x141d2a));PlzPaint paint=plz_gpu_paint_callbacks(gpu);
#else
 plz_raster_clear(&raster,0x141d2a);PlzPaint paint=plz_raster_paint(&raster);
#endif
 plz_store_view_paint(v,&paint,st,NULL);
#ifdef PLZ_TEST_GPU_ADDONS
 PlzGpuStats stats=plz_gpu_end(gpu);assert(!stats.error&&!stats.dropped&&!stats.glyph_deferred&&stats.draws);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);assert(glGetError()==GL_NO_ERROR);
#endif
 uint64_t hash=UINT64_C(1469598103934665603);size_t changed=0;
 for(size_t i=0;i<BYTES;i+=4){assert(pixels[i+3]==255);if(pixels[i]!=pixels[0]||pixels[i+1]!=pixels[1]||pixels[i+2]!=pixels[2])changed++;for(unsigned c=0;c<3;c++){hash^=pixels[i+c];hash*=UINT64_C(1099511628211);}}
 assert(changed>W*H/10);return hash;
}
static void save(const char*p){FILE*f=fopen(p,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
#ifdef PLZ_TEST_GPU_ADDONS
 unsigned row=H-1-y;
#else
 unsigned row=y;
#endif
 assert(fwrite(pixels+((size_t)row*W+x)*4,1,3,f)==3);
 }assert(!fclose(f));}
static uint64_t paint(const PlzStoreView*v){uint64_t last=0;for(int s=0;s<PLZ_STYLE_COUNT;s++)last=render(v,(PlzStyle)s);return last;}
static void renderer_close(void){
#ifdef PLZ_TEST_GPU_ADDONS
 plz_gpu_paint_free(gpu);eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
#endif
 free(pixels);
}
static const PlzAddonListing*selected(const PlzStoreView*v){assert(v->selected<v->count&&v->tab==PLZ_STORE_INSTALLED);return &v->snapshot->installed[v->filtered[v->selected]];}
static void install(PlzStoreView*v,const char*id){command(v,PLZ_STORE_CMD_ACCEPT);wait_view(v);assert(v->preview&&!strcmp(v->preview->preview->id,id));paint(v);command(v,PLZ_STORE_CMD_ACCEPT);wait_view(v);assert(!v->preview&&!v->confirm&&!strcmp(v->notice,"OK"));}
int main(int argc,char**argv){
 char root[]="/tmp/plz-addon-manager-XXXXXX";assert(mkdtemp(root));char config[768],sd[768],addons[768],inbox[768],store[768],alpha[768],beta[768],p[768],sent[768];
 path(config,root,"config");path(sd,root,"sd");dir(config);dir(sd);path(addons,config,"addons");path(inbox,config,"addon-inbox");dir(inbox);path(store,config,"store");dir(store);path(p,store,"core.json");plain(p,"{malformed index must not be read}");
 path(alpha,inbox,"A-alpha.plzaddon");path(beta,inbox,"B-beta.plzpkg");pack(alpha,"alpha","Alpha colors","1.1","alpha");pack(beta,"beta","Beta sounds","2.2","beta");
 path(p,inbox,"executable.nro");plain(p,"opaque unrelated bytes");path(sent,sd,"save");plain(sent,"original save");
 renderer_init();PlzStoreView v={0};assert(plz_store_view_open_addons(&v,config,addons,sd)&&v.addons_only&&v.tab==PLZ_STORE_INSTALLED);wait_view(&v);
 assert(!v.count&&v.snapshot->source[0]==PLZ_STORE_SOURCE_MISSING&&!v.snapshot->catalog.count&&access(addons,F_OK));assert(!plz_store_worker_request(v.worker,&(PlzStoreRequest){.op=PLZ_STORE_HPAK,.confirmed=true}));
 uint64_t empty=paint(&v);command(&v,PLZ_STORE_CMD_NEXT);assert(v.tab==PLZ_STORE_INBOX&&v.count==2);uint64_t both=paint(&v);assert(empty!=both);
 query(&v,1);assert(v.count==1&&!strcmp(v.query,"B")&&!strcmp(v.snapshot->inbox[v.filtered[v.selected]].filename,"B-beta.plzpkg"));uint64_t filtered=paint(&v);assert(filtered!=both);
 command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(v.preview&&!strcmp(v.preview->preview->id,"beta"));command(&v,PLZ_STORE_CMD_BACK);assert(!v.preview&&access(addons,F_OK));
 command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(v.preview);pack(beta,"beta","Beta sounds","2.3","changed");command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(strstr(v.notice,"Checksum changed")&&access(addons,F_OK));
 install(&v,"beta");
 command(&v,PLZ_STORE_CMD_PREV);assert(v.tab==PLZ_STORE_INSTALLED&&v.count==1&&!strcmp(selected(&v)->id,"beta")&&selected(&v)->state.enabled);
 plz_store_view_touch(&v,930,98);assert(v.tab==PLZ_STORE_INBOX&&v.count==2);query(&v,0);query(&v,11);assert(v.count==1&&!strcmp(v.snapshot->inbox[v.filtered[0]].filename,"A-alpha.plzaddon"));install(&v,"alpha");
 plz_store_view_touch(&v,300,98);assert(v.tab==PLZ_STORE_INSTALLED&&v.count==2&&!strcmp(selected(&v)->id,"alpha"));
 query(&v,1);assert(v.count==1&&!strcmp(selected(&v)->id,"beta")&&!strcmp(selected(&v)->version,"2.3"));
 uint64_t installed=paint(&v);if(argc>1)save(argv[1]);assert(installed!=empty&&installed!=filtered);
 command(&v,PLZ_STORE_CMD_ACCEPT);assert(v.confirm&&!strcmp(v.pending.id,"beta"));assert(paint(&v)!=installed);command(&v,PLZ_STORE_CMD_BACK);assert(!v.confirm);
 command(&v,PLZ_STORE_CMD_ACCEPT);command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(!selected(&v)->state.enabled&&!strcmp(selected(&v)->id,"beta"));PlzAddonState state;assert(plz_addon_state(addons,"alpha",&state)==PLZ_ADDON_OK&&state.enabled);
 command(&v,PLZ_STORE_CMD_MINUS);assert(v.confirm&&v.pending.op==PLZ_STORE_REMOVE&&!strcmp(v.pending.id,"beta"));command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(!selected(&v)->state.current[0]&&selected(&v)->state.previous[0]);
 command(&v,PLZ_STORE_CMD_PLUS);assert(v.confirm&&v.pending.op==PLZ_STORE_ROLLBACK);command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(selected(&v)->state.enabled&&!strcmp(selected(&v)->id,"beta"));
 char data[20];size_t n;assert(plz_addon_read(addons,"beta","assets/test.txt",data,sizeof data,&n)==PLZ_ADDON_OK&&n==7&&!memcmp(data,"changed",7));
 path(p,addons,"beta");char leaf[70],generation[768];snprintf(leaf,sizeof leaf,"%s.pkg",selected(&v)->state.current);path(generation,p,leaf);plain(generation,"corrupt test fixture");
 command(&v,PLZ_STORE_CMD_REFRESH);wait_view(&v);assert(v.count==1&&!strcmp(selected(&v)->id,"beta")&&selected(&v)->status!=PLZ_ADDON_OK);paint(&v);command(&v,PLZ_STORE_CMD_ACCEPT);assert(!v.confirm&&strstr(v.notice,"not verified"));
 command(&v,PLZ_STORE_CMD_Y);plz_store_view_touch(&v,44+(38%7)*168+20,170+(38/7)*65+20);plz_store_view_touch(&v,44+(25%7)*168+20,170+(25/7)*65+20);command(&v,PLZ_STORE_CMD_BACK);assert(!strcmp(v.query,"Z")&&!v.count);paint(&v);
 command(&v,PLZ_STORE_CMD_BACK);assert(!v.active&&!v.worker&&!v.snapshot&&!v.handoff[0]);
 FILE*f=fopen(sent,"rb");assert(f&&fgets(data,sizeof data,f)&&!strcmp(data,"original save")&&!fclose(f));renderer_close();
 puts("PASS Add-on Manager: local-only worker, identity filtered actions, exact digest preview/changed guard, verified status, explicit cancel/install/toggle/remove/rollback, no HPAK or executable, six real pixel palettes; save unchanged");
 return 0;
}
