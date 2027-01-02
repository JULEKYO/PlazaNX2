/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "native_release.h"
#include "http_release.h"
#include "release_check.h"
#include <switch.h>
#include <sys/socket.h> /* SDK socket families + API, not transitive via inet.h */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#define HOST "api.github.com"
#define DNS_MS 8000u
#define OP_MS 15000u
#define WAIT_MS 100u
typedef struct { bool ok;char tag[48];PlzNativeReleaseResult result; } Reply;
struct PlzNativeRelease{Thread worker;atomic_bool stop,done,watch_exit;atomic_uint dns_handle,progress,completed;atomic_uint_fast64_t dns_deadline;PlzNativeReleaseStage start_failure;Reply reply[PLZ_UPDATE_COUNT];};
static void phase(PlzNativeRelease*t,PlzNativeReleaseStage stage,unsigned component){atomic_store_explicit(&t->progress,((unsigned)stage<<8)|(component&255u),memory_order_release);}
static uint64_t now_ms(void){return armTicksToNs(armGetSystemTick())/1000000u;}
static bool running(PlzNativeRelease*t,uint64_t end){return !atomic_load_explicit(&t->stop,memory_order_relaxed)&&now_ms()<end;}
/* Known public result mapping from official devkitPro libnx curl backend:
 * module 123 desc 204 = PR_WOULD_BLOCK_ERROR. All other errors fail closed. */
static bool retry(Result r){return R_VALUE(r)==MAKERESULT(123,204);}
static bool public_v4(const struct sockaddr_in*a){uint32_t v=ntohl(a->sin_addr.s_addr);unsigned x=v>>24,y=(v>>16)&255;return x&&x!=10&&x!=127&&x<224&&!(x==169&&y==254)&&!(x==172&&y>=16&&y<=31)&&!(x==192&&y==168)&&!(x==100&&y>=64&&y<=127);}
static const char*path_for(PlzUpdateComponent i){static const char*const paths[]={"/repos/JULEKYO/PlazaNX2/releases/latest","/repos/byizmysh/nx2-brerun/releases/latest","/repos/ouncebrew/kaihen/releases/latest"};return (unsigned)i<PLZ_UPDATE_COUNT?paths[i]:NULL;}
/* Separate watcher may issue documented resolver cancellation while the worker
 * is in synchronous getaddrinfo. No DNS/service IPC from render thread. */
static void dns_watch(void*arg){
 PlzNativeRelease*t=arg;
 while(!atomic_load_explicit(&t->watch_exit,memory_order_acquire)){
  unsigned h=atomic_load_explicit(&t->dns_handle,memory_order_acquire);
  uint64_t d=atomic_load_explicit(&t->dns_deadline,memory_order_relaxed);
  if(h&&(atomic_load_explicit(&t->stop,memory_order_relaxed)||now_ms()>=d))(void)resolverCancel(h);
  svcSleepThread(50000000);
 }
}
static bool resolve(PlzNativeRelease*t,struct sockaddr_in*out){
 struct addrinfo hints={0},*list=NULL;hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;
 resolverSetEnableServiceDiscovery(false);
 uint64_t until=now_ms()+DNS_MS;
 unsigned handle=resolverGetCancelHandle();
 if(!handle)return false;
 atomic_store_explicit(&t->dns_deadline,until,memory_order_relaxed);
 atomic_store_explicit(&t->dns_handle,handle,memory_order_release);
 int rc=EAI_FAIL;if(running(t,until))rc=getaddrinfo(HOST,"443",&hints,&list);
 atomic_store_explicit(&t->dns_handle,0,memory_order_release);
 bool ok=false;
 if(!rc&&running(t,until))for(struct addrinfo*p=list;p;p=p->ai_next)if(p->ai_family==AF_INET&&p->ai_addrlen>=sizeof*out&&public_v4((const struct sockaddr_in*)p->ai_addr)){memcpy(out,p->ai_addr,sizeof*out);out->sin_port=htons(443);ok=true;break;}
 if(list)freeaddrinfo(list);
 return ok;
}
static int tcp_connect(PlzNativeRelease*t,const struct sockaddr_in*addr,uint64_t end){
 int fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(fd<0)return -1;
 if(fcntl(fd,F_SETFL,O_NONBLOCK)<0)goto bad;
 if(connect(fd,(const struct sockaddr*)addr,sizeof*addr)==0)return fd;
 if(errno!=EINPROGRESS&&errno!=EWOULDBLOCK)goto bad;
 while(running(t,end)){
  struct pollfd p={fd,POLLOUT,0};int n=poll(&p,1,WAIT_MS);
  if(n<0){if(errno==EINTR)continue;goto bad;}
  if(n){int err=0;socklen_t sz=sizeof err;if(getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&sz)||err||!(p.revents&POLLOUT))goto bad;return fd;}
 }
 bad:close(fd);return -1;
}
static bool wait_ssl(PlzNativeRelease*t,SslConnection*c,uint64_t end){
 if(!running(t,end))return false;
 u32 events=0;
 Result r=sslConnectionPoll(c,SslPollEvent_Read|SslPollEvent_Write|SslPollEvent_Except,&events,WAIT_MS);
 if(R_FAILED(r)&&!retry(r))return false;
 if(events&SslPollEvent_Except)return false;
 /* Socket write-ready can stay asserted during a read wait; avoid spinning. */
 svcSleepThread(5000000);
 return running(t,end);
}
static bool request(PlzNativeRelease*t,const struct sockaddr_in*addr,PlzUpdateComponent i){
 const char*path=path_for(i);if(!path)return false;
 PlzNativeReleaseStage stage=PLZ_NR_CONNECT;phase(t,stage,i);
 uint64_t until=now_ms()+OP_MS;bool ok=false,have_context=false,have_connection=false;
 int fd=tcp_connect(t,addr,until),returned=-1;
 SslContext ctx={0};SslConnection conn={0};
 unsigned char*raw=NULL,*body=NULL;
 if(fd<0)goto finish;
 stage=PLZ_NR_TLS_CONTEXT;phase(t,stage,i);
 if(R_FAILED(sslCreateContext(&ctx,SslVersion_TlsV12|SslVersion_TlsV13)))goto finish;
 have_context=true;
 if(R_FAILED(sslContextCreateConnection(&ctx,&conn)))goto finish;
 have_connection=true;
 stage=PLZ_NR_TLS_CONFIG;phase(t,stage,i);
 if(R_FAILED(sslConnectionSetOption(&conn,SslOptionType_DoNotCloseSocket,true)))goto finish;
 errno=0;returned=socketSslConnectionSetSocketDescriptor(&conn,fd);if(returned<0&&errno!=ENOENT)goto finish;
 if(R_FAILED(sslConnectionSetHostName(&conn,HOST,sizeof HOST-1)))goto finish;
 const u32 verify=SslVerifyOption_PeerCa|SslVerifyOption_HostName|SslVerifyOption_DateCheck;
 if(R_FAILED(sslConnectionSetVerifyOption(&conn,verify)))goto finish;
 u32 configured=0;if(R_FAILED(sslConnectionGetVerifyOption(&conn,&configured))||(configured&verify)!=verify)goto finish;
 if(R_FAILED(sslConnectionSetIoMode(&conn,SslIoMode_NonBlocking)))goto finish;
 stage=PLZ_NR_TLS_HANDSHAKE;phase(t,stage,i);
 while(running(t,until)){Result r=sslConnectionDoHandshake(&conn,NULL,NULL,NULL,0);if(R_SUCCEEDED(r))break;if(!retry(r)||!wait_ssl(t,&conn,until))goto finish;}
 if(!running(t,until))goto finish;
 /* Authentication completed successfully. Only now send the fixed request. */
 stage=PLZ_NR_SEND;phase(t,stage,i);
 char req[384];int count=snprintf(req,sizeof req,"GET %s HTTP/1.1\r\nHost: " HOST "\r\nUser-Agent: Plaza-NX2-ReleaseCheck\r\nAccept: application/vnd.github+json\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n",path);
 if(count<=0||(size_t)count>=sizeof req)goto finish;
 size_t sent=0;
 while(sent<(size_t)count&&running(t,until)){u32 n=0;Result r=sslConnectionWrite(&conn,req+sent,(u32)((size_t)count-sent),&n);if(R_SUCCEEDED(r)){if(!n||n>(size_t)count-sent)goto finish;sent+=n;}else if(!retry(r)||!wait_ssl(t,&conn,until))goto finish;}
 if(sent!=(size_t)count)goto finish;
 stage=PLZ_NR_READ;phase(t,stage,i);
 raw=malloc(PLZ_HTTP_RAW_MAX+1u);body=malloc(PLZ_HTTP_BODY_MAX);if(!raw||!body)goto finish;
 size_t used=0;bool eof=false;
 while(running(t,until)&&used<=PLZ_HTTP_RAW_MAX){u32 n=0;size_t room=PLZ_HTTP_RAW_MAX+1u-used;u32 chunk=(u32)(room>8192?8192:room);Result r=sslConnectionRead(&conn,raw+used,chunk,&n);if(R_SUCCEEDED(r)){if(n>chunk)goto finish;if(!n){eof=true;break;}used+=n;}else if(!retry(r)||!wait_ssl(t,&conn,until))goto finish;}
 if(eof&&running(t,until)&&used<=PLZ_HTTP_RAW_MAX){
  size_t len=0;PlzUpdateCenter c;plz_update_init(&c);
  stage=PLZ_NR_HTTP;phase(t,stage,i);
  if(plz_http_release_body(raw,used,body,PLZ_HTTP_BODY_MAX,&len)){
   stage=PLZ_NR_METADATA;phase(t,stage,i);
   if(plz_release_parse(&c,i,(const char*)body,len)){memcpy(t->reply[i].tag,c.row[i].latest,sizeof t->reply[i].tag);ok=true;}
  }
 }
 finish:
 t->reply[i].result=(PlzNativeReleaseResult){atomic_load_explicit(&t->stop,memory_order_relaxed)?PLZ_NR_CANCELLED:ok?PLZ_NR_OK:PLZ_NR_FAILED,stage};
 free(raw);free(body);
 if(returned>=0&&returned!=fd)close(returned);
 if(have_connection)sslConnectionClose(&conn);
 if(have_context)sslContextClose(&ctx);
 if(fd>=0)close(fd);
 return ok;
}
static void work(void*arg){
 PlzNativeRelease*t=arg;Thread watcher;bool watch_created=false,watch_started=false,sockets=false,ssl=false;
 phase(t,PLZ_NR_SOCKET_INIT,PLZ_UPDATE_COUNT);t->start_failure=PLZ_NR_SOCKET_INIT;
 if(!atomic_load_explicit(&t->stop,memory_order_relaxed)&&R_SUCCEEDED(socketInitializeDefault())){
  sockets=true;phase(t,PLZ_NR_SSL_INIT,PLZ_UPDATE_COUNT);t->start_failure=PLZ_NR_SSL_INIT;
  if(R_SUCCEEDED(sslInitialize(1))){
   ssl=true;phase(t,PLZ_NR_DNS_SETUP,PLZ_UPDATE_COUNT);t->start_failure=PLZ_NR_DNS_SETUP;
   if(R_SUCCEEDED(threadCreate(&watcher,dns_watch,t,NULL,0x8000,0x2d,-2))){
    watch_created=true;if(R_SUCCEEDED(threadStart(&watcher))){
     watch_started=true;struct sockaddr_in addr={0};
     phase(t,PLZ_NR_DNS,PLZ_UPDATE_COUNT);t->start_failure=PLZ_NR_DNS;
     if(resolve(t,&addr)){
      t->start_failure=PLZ_NR_IDLE;
      for(unsigned i=0;i<PLZ_UPDATE_COUNT&&!atomic_load_explicit(&t->stop,memory_order_relaxed);i++){
       t->reply[i].ok=request(t,&addr,(PlzUpdateComponent)i);
       atomic_store_explicit(&t->completed,i+1,memory_order_release);
      }
     }
    }
   }
  }
 }
 /* Publish only after watcher joined and owned services released. */
 phase(t,PLZ_NR_CLEANUP,PLZ_UPDATE_COUNT);
 atomic_store_explicit(&t->watch_exit,true,memory_order_release);
 if(watch_started)(void)threadWaitForExit(&watcher);
 if(watch_created)(void)threadClose(&watcher);
 if(ssl)sslExit();
 if(sockets)socketExit();
 phase(t,PLZ_NR_DONE,PLZ_UPDATE_COUNT);
 atomic_store_explicit(&t->done,true,memory_order_release);
}
PlzNativeRelease*plz_native_release_start(bool approved,bool exclusive){
 if(!approved||!exclusive)return NULL;
 PlzNativeRelease*t=calloc(1,sizeof*t);if(!t)return NULL;
 atomic_init(&t->stop,false);atomic_init(&t->done,false);atomic_init(&t->watch_exit,false);atomic_init(&t->dns_handle,0);atomic_init(&t->dns_deadline,0);atomic_init(&t->progress,PLZ_UPDATE_COUNT);atomic_init(&t->completed,0);
 if(R_FAILED(threadCreate(&t->worker,work,t,NULL,0x20000,0x2d,-2))){free(t);return NULL;}
 if(R_FAILED(threadStart(&t->worker))){threadClose(&t->worker);free(t);return NULL;}return t;
}
void plz_native_release_cancel(PlzNativeRelease*t){if(t)atomic_store_explicit(&t->stop,true,memory_order_relaxed);}
bool plz_native_release_tick(PlzNativeRelease*t,PlzUpdateCenter*c){
 if(!t||!c)return true;
 if(!atomic_load_explicit(&t->done,memory_order_acquire))return false;
 for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(atomic_load_explicit(&t->stop,memory_order_relaxed)||!t->reply[i].ok||!plz_update_release(c,(PlzUpdateComponent)i,t->reply[i].tag))plz_update_error(c,(PlzUpdateComponent)i);
 return true;
}
void plz_native_release_free(PlzNativeRelease*t){if(!t)return;plz_native_release_cancel(t);(void)threadWaitForExit(&t->worker);(void)threadClose(&t->worker);free(t);}

void plz_native_release_report(const PlzNativeRelease*t,PlzNativeReleaseReport*out){
 if(!out)return;
 memset(out,0,sizeof*out);if(!t)return;
 out->cancel_requested=atomic_load_explicit(&t->stop,memory_order_relaxed);
 out->done=atomic_load_explicit(&t->done,memory_order_acquire);
 unsigned p=atomic_load_explicit(&t->progress,memory_order_acquire);
 out->stage=(PlzNativeReleaseStage)(p>>8);out->component=p&255u;out->completed=atomic_load_explicit(&t->completed,memory_order_acquire);
 if(out->done){out->start_failure=t->start_failure;for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)out->result[i]=t->reply[i].result;}
}
const char*plz_native_release_stage_name(PlzNativeReleaseStage s){
 switch(s){case PLZ_NR_IDLE:return "Starting worker";case PLZ_NR_SOCKET_INIT:return "Socket initialization";case PLZ_NR_SSL_INIT:return "SSL initialization";case PLZ_NR_DNS_SETUP:return "DNS cancellation setup";case PLZ_NR_DNS:return "DNS resolution";case PLZ_NR_CONNECT:return "TCP connection";case PLZ_NR_TLS_CONTEXT:return "TLS context";case PLZ_NR_TLS_CONFIG:return "TLS verification setup";case PLZ_NR_TLS_HANDSHAKE:return "TLS handshake";case PLZ_NR_SEND:return "HTTP request write";case PLZ_NR_READ:return "TLS response read";case PLZ_NR_HTTP:return "HTTP response validation";case PLZ_NR_METADATA:return "Release metadata validation";case PLZ_NR_CLEANUP:return "Releasing services";case PLZ_NR_DONE:return "Finished";}return "Unknown stage";
}
