#ifndef SWITCH_H
#define SWITCH_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>
typedef uint32_t Result;typedef uint32_t u32;typedef uint64_t u64;
#define R_FAILED(x) ((x)!=0)
#define R_SUCCEEDED(x) ((x)==0)
#define R_VALUE(x) ((x)&0x3fffff)
#define MAKERESULT(m,d) (((m)&511)|(((d)&8191)<<9))
typedef struct {pthread_t id;void(*entry)(void*);void*arg;} Thread;typedef struct {int v;} SslContext;typedef struct {int v;unsigned verify;bool bound,verified;char request[384];size_t written,offset;char response[512];} SslConnection;
enum {SslVersion_TlsV12=32,SslVersion_TlsV13=64,SslOptionType_DoNotCloseSocket=0,SslVerifyOption_PeerCa=1,SslVerifyOption_HostName=2,SslVerifyOption_DateCheck=4,SslIoMode_NonBlocking=2,SslPollEvent_Read=1,SslPollEvent_Write=2,SslPollEvent_Except=4};
u64 armGetSystemTick(void);u64 armTicksToNs(u64);void svcSleepThread(int64_t);
Result threadCreate(Thread*,void(*)(void*),void*,void*,size_t,int,int);Result threadStart(Thread*);Result threadWaitForExit(Thread*);Result threadClose(Thread*);
Result socketInitializeDefault(void);void socketExit(void);
void resolverSetEnableServiceDiscovery(bool);u32 resolverGetCancelHandle(void);Result resolverCancel(u32);
Result sslInitialize(u32);void sslExit(void);Result sslCreateContext(SslContext*,u32);void sslContextClose(SslContext*);
Result sslContextCreateConnection(SslContext*,SslConnection*);void sslConnectionClose(SslConnection*);Result sslConnectionSetOption(SslConnection*,int,bool);int socketSslConnectionSetSocketDescriptor(SslConnection*,int);
Result sslConnectionSetHostName(SslConnection*,const char*,u32);Result sslConnectionSetVerifyOption(SslConnection*,u32);Result sslConnectionGetVerifyOption(SslConnection*,u32*);Result sslConnectionSetIoMode(SslConnection*,int);
Result sslConnectionDoHandshake(SslConnection*,u32*,u32*,void*,u32);Result sslConnectionPoll(SslConnection*,u32,u32*,u32);Result sslConnectionWrite(SslConnection*,const void*,u32,u32*);Result sslConnectionRead(SslConnection*,void*,u32,u32*);
#endif
