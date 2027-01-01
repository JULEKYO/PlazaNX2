#ifndef PLZ_NATIVE_STUB_SWITCH_H
#define PLZ_NATIVE_STUB_SWITCH_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <pthread.h>
typedef uint32_t Result;typedef uint32_t u32;typedef uint64_t u64;
typedef pthread_mutex_t Mutex;typedef pthread_cond_t CondVar;
typedef struct {pthread_t id;void(*entry)(void*);void*arg;} Thread;
#define CUR_PROCESS_HANDLE 0xffff8001u
#define InfoType_CoreMask 0
#define R_SUCCEEDED(rc) (!(rc))
#define R_FAILED(rc) ((rc)!=0)
#define R_VALUE(rc) (rc)
void mutexInit(Mutex*);
void mutexLock(Mutex*);
void mutexUnlock(Mutex*);
void condvarInit(CondVar*);
Result condvarWaitTimeout(CondVar*,Mutex*,u64);
Result condvarWakeOne(CondVar*);
Result svcGetInfo(u64*,u32,u32,u64);
u32 svcGetCurrentProcessorNumber(void);
void svcSleepThread(int64_t);
Result threadCreate(Thread*,void(*)(void*),void*,void*,size_t,int,int);
Result threadStart(Thread*);
Result threadWaitForExit(Thread*);
Result threadClose(Thread*);
#endif
