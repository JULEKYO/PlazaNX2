#ifndef PLZ_PLUGIN_STUB_SWITCH
#define PLZ_PLUGIN_STUB_SWITCH
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <pthread.h>
typedef uint32_t Result;typedef uint32_t u32;typedef uint64_t u64;
typedef struct {int session;} Service;
typedef pthread_mutex_t Mutex;
typedef struct {pthread_t id;void(*fn)(void*);void*ctx;} Thread;
#define Module_Libnx 345u
#define LibnxError_NotFound 1u
#define MAKERESULT(m,d) ((Result)((m)|((d)<<9)))
#define R_VALUE(x) ((x)&0x3fffffu)
#define R_FAILED(x) ((x)!=0)
#define R_SUCCEEDED(x) ((x)==0)
bool serviceIsActive(Service*);
void serviceClose(Service*);
void mutexInit(Mutex*);
void mutexLock(Mutex*);
void mutexUnlock(Mutex*);
u64 armGetSystemTick(void);
u64 armTicksToNs(u64);
void svcSleepThread(int64_t);
Result threadCreate(Thread*,void(*)(void*),void*,void*,size_t,int,int);
Result threadStart(Thread*);
Result threadWaitForExit(Thread*);
Result threadClose(Thread*);
#endif
