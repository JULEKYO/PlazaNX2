/* SPDX-License-Identifier: ISC */
/* Recording SDK API declarations + pthread, synthetic network handles only.
 * No DNS, sockets, TLS or native service are actually opened by these tests. */
#define _POSIX_C_SOURCE 200809L
#include "native_release.h"
#include <switch.h>
#include <sys/socket.h> /* SDK socket families + API, not transitive via inet.h */
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static int scenario,net_open,net_close,ssl_open,ssl_close,contexts,context_close,conns,conn_close,sock_open,sock_close,writes;
static atomic_bool dns_wait,dns_cancelled;static atomic_uint cancels;
u64 armGetSystemTick(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (u64)t.tv_sec*1000000000+t.tv_nsec;}
u64 armTicksToNs(u64 t){return t;}void svcSleepThread(int64_t n){struct timespec x={n/1000000000,n%1000000000};nanosleep(&x,NULL);}
static void *entry(void*x){Thread*t=x;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*stack,size_t size,int p,int cpu){(void)stack;(void)size;(void)p;(void)cpu;t->entry=fn;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,entry,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
Result socketInitializeDefault(void){if(scenario==3)return 1;net_open++;return 0;}void socketExit(void){net_close++;}
void resolverSetEnableServiceDiscovery(bool b){assert(!b);}u32 resolverGetCancelHandle(void){return 1234;}
Result resolverCancel(u32 h){assert(h==1234);atomic_fetch_add(&cancels,1);atomic_store(&dns_cancelled,true);return 0;}
int __wrap_getaddrinfo(const char*node,const char*service,const struct addrinfo*h,struct addrinfo**res){
 assert(!strcmp(node,"api.github.com")&&!strcmp(service,"443")&&h->ai_family==AF_INET);
 if(scenario==2){atomic_store(&dns_wait,true);while(!atomic_load(&dns_cancelled))svcSleepThread(5000000);return EAI_FAIL;}
 struct addrinfo*p=calloc(1,sizeof*p);struct sockaddr_in*a=calloc(1,sizeof*a);assert(p&&a);a->sin_family=AF_INET;a->sin_port=htons(443);assert(inet_pton(AF_INET,"192.0.2.1",&a->sin_addr)==1);p->ai_family=AF_INET;p->ai_addr=(struct sockaddr*)a;p->ai_addrlen=sizeof*a;*res=p;return 0;
}
void __wrap_freeaddrinfo(struct addrinfo*p){free(p->ai_addr);free(p);}
int __wrap_socket(int d,int type,int protocol){assert(d==AF_INET&&type==SOCK_STREAM&&protocol==IPPROTO_TCP);sock_open++;return 42;}
int __wrap_fcntl(int fd,int cmd,...){assert(fd==42&&cmd==F_SETFL);return 0;}
int __wrap_connect(int fd,const struct sockaddr*addr,socklen_t n){assert(fd==42&&addr->sa_family==AF_INET&&n==sizeof(struct sockaddr_in));return 0;}
int __wrap_close(int fd){assert(fd==42);sock_close++;return 0;}
Result sslInitialize(u32 n){assert(n==1);ssl_open++;return 0;}void sslExit(void){ssl_close++;}
Result sslCreateContext(SslContext*c,u32 v){assert(v==(SslVersion_TlsV12|SslVersion_TlsV13));c->v=1;contexts++;return 0;}void sslContextClose(SslContext*c){assert(c->v);context_close++;}
Result sslContextCreateConnection(SslContext*c,SslConnection*s){assert(c->v);s->v=1;conns++;return 0;}void sslConnectionClose(SslConnection*s){assert(s->v);conn_close++;}
Result sslConnectionSetOption(SslConnection*s,int what,bool on){assert(s->v&&what==SslOptionType_DoNotCloseSocket&&on);return 0;}
int socketSslConnectionSetSocketDescriptor(SslConnection*s,int fd){assert(s->v&&fd==42);s->bound=true;errno=ENOENT;return -1;}
Result sslConnectionSetHostName(SslConnection*s,const char*h,u32 n){assert(s->bound&&!strcmp(h,"api.github.com")&&n==strlen(h));return 0;}
Result sslConnectionSetVerifyOption(SslConnection*s,u32 v){assert(s->bound&&v==7);s->verify=v;return 0;}
Result sslConnectionGetVerifyOption(SslConnection*s,u32*v){*v=scenario==4?3:s->verify;return 0;}
Result sslConnectionSetIoMode(SslConnection*s,int mode){assert(s->verify==7&&mode==SslIoMode_NonBlocking);return 0;}
Result sslConnectionDoHandshake(SslConnection*s,u32*a,u32*b,void*c,u32 d){assert(s->verify==7&&!a&&!b&&!c&&!d);if(scenario==1)return MAKERESULT(123,207);s->verified=true;return 0;}
Result sslConnectionPoll(SslConnection*s,u32 in,u32*out,u32 timeout){assert(s->bound&&timeout<=100&&in==7);*out=1;return 0;}
Result sslConnectionWrite(SslConnection*s,const void*buf,u32 n,u32*out){assert(s->verified&&s->written+n<sizeof s->request);memcpy(s->request+s->written,buf,n);s->written+=n;s->request[s->written]=0;*out=n;writes++;return 0;}
Result sslConnectionRead(SslConnection*s,void*buf,u32 cap,u32*out){
 assert(s->verified&&s->written);
 if(!s->response[0]){
  assert(strstr(s->request,"Host: api.github.com\r\n")&&strstr(s->request,"Accept-Encoding: identity\r\n")&&strstr(s->request,"Connection: close\r\n"));assert(!strstr(s->request,"Authorization:"));
  int i=strstr(s->request,"/JULEKYO/")?0:strstr(s->request,"/byizmysh/")?1:2;
  char json[300];snprintf(json,sizeof json,"{\"tag_name\":\"v2.3\",\"html_url\":\"%s/tag/v2.3\",\"draft\":false,\"prerelease\":false}",(scenario==6||(scenario==7&&i==1))?"https://example.invalid/releases":plz_update_url((PlzUpdateComponent)i));
  snprintf(s->response,sizeof s->response,"HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\n\r\n%s",scenario==5?"text/html":"application/json",strlen(json),json);
 }
 size_t n=strlen(s->response)-s->offset;if(n>7)n=7;if(n>cap)n=cap;memcpy(buf,s->response+s->offset,n);s->offset+=n;*out=(u32)n;return 0;
}
int main(void){
 assert(!plz_native_release_start(false,true)&&!plz_native_release_start(true,false));
 for(scenario=0;scenario<8;scenario++){
  net_open=net_close=ssl_open=ssl_close=contexts=context_close=conns=conn_close=sock_open=sock_close=writes=0;
  atomic_store(&dns_wait,false);atomic_store(&dns_cancelled,false);atomic_store(&cancels,0);
  PlzNativeRelease*t=plz_native_release_start(true,true);assert(t);PlzUpdateCenter c;plz_update_init(&c);bool done=false;u64 begin=armGetSystemTick();
  while(!done&&armGetSystemTick()-begin<5000000000ull){if(scenario==2&&atomic_load(&dns_wait))plz_native_release_cancel(t);u64 ts=armGetSystemTick();done=plz_native_release_tick(t,&c);assert(armGetSystemTick()-ts<50000000);svcSleepThread(10000000);}
  assert(done);PlzNativeReleaseReport report;plz_native_release_report(t,&report);assert(report.done&&report.stage==PLZ_NR_DONE);
  if(scenario==0){assert(report.completed==3&&report.start_failure==PLZ_NR_IDLE);for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)assert(report.result[i].outcome==PLZ_NR_OK);}
  if(scenario==1||scenario==4){assert(report.completed==3);for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)assert(report.result[i].outcome==PLZ_NR_FAILED&&report.result[i].stage==(scenario==1?PLZ_NR_TLS_HANDSHAKE:PLZ_NR_TLS_CONFIG));}
  if(scenario==2)assert(report.cancel_requested&&report.start_failure==PLZ_NR_DNS&&!report.completed);
  if(scenario==3)assert(report.start_failure==PLZ_NR_SOCKET_INIT&&!report.completed);
  if(scenario==5||scenario==6){assert(report.completed==3);for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)assert(report.result[i].outcome==PLZ_NR_FAILED&&report.result[i].stage==(scenario==5?PLZ_NR_HTTP:PLZ_NR_METADATA));}
  if(scenario==7){assert(report.completed==3&&report.result[0].outcome==PLZ_NR_OK&&report.result[1].outcome==PLZ_NR_FAILED&&report.result[1].stage==PLZ_NR_METADATA&&report.result[2].outcome==PLZ_NR_OK);}
  plz_native_release_free(t);
  for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(!scenario||(scenario==7&&i!=1))assert(c.row[i].status==PLZ_UPDATE_UNKNOWN_INSTALLED&&!strcmp(c.row[i].latest,"v2.3"));else assert(c.row[i].status==PLZ_UPDATE_ERROR);
  assert(net_open==net_close&&ssl_open==ssl_close&&contexts==context_close&&conns==conn_close&&sock_open==sock_close);
  if(!scenario||scenario>=5)assert(writes==3&&sock_open==3);else assert(!writes);
  if(scenario==2)assert(atomic_load(&cancels)>0&&sock_open==0);
  if(scenario==3)assert(!net_close&&!ssl_open);
 }
 puts("PASS native SDK recording: public fixed requests after verified TLS only; certificate/verify failure prevents sends; cancellation of DNS; denied socket ownership not torn down; paired service/connection cleanup");
 return 0;
}
