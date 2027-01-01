#ifndef PLZ_CPU_STUB
#define PLZ_CPU_STUB
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <pthread.h>
typedef uint32_t Result;typedef uint32_t u32;typedef uint64_t u64;
typedef pthread_mutex_t Mutex;
typedef struct {pthread_t id;void(*fn)(void*);void*arg;int core;} Thread;
#define CUR_PROCESS_HANDLE 0xffff8001u
#define INVALID_HANDLE 0u
#define InfoType_CoreMask 0
#define InfoType_IdleTickCount 10
#define TickCountInfo_Total UINT64_MAX
#define R_SUCCEEDED(rc) (!(rc))
#define R_FAILED(rc) ((rc)!=0)
void mutexInit(Mutex*);
void mutexLock(Mutex*);
void mutexUnlock(Mutex*);
Result svcGetInfo(u64*,u32,u32,u64);
u32 svcGetCurrentProcessorNumber(void);
u64 svcGetSystemTick(void);
void svcSleepThread(int64_t);
Result threadCreate(Thread*,void(*)(void*),void*,void*,size_t,int,int);
Result threadStart(Thread*);
Result threadWaitForExit(Thread*);
Result threadClose(Thread*);
#endif
