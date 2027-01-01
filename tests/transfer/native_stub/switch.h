/* Host recording declarations, not SDK ABI. */
#ifndef SWITCH_H
#define SWITCH_H
#include <stdint.h>
#include <stddef.h>
typedef uint32_t u32;typedef uint64_t u64;typedef int64_t s64;typedef uint32_t Result;
#define R_FAILED(x) ((x)!=0)
#define R_SUCCEEDED(x) ((x)==0)
typedef enum {NifmServiceType_User=0} NifmServiceType;
Result nifmInitialize(NifmServiceType);
Result nifmGetCurrentIpConfigInfo(u32*,u32*,u32*,u32*,u32*);
void nifmExit(void);
Result socketInitializeDefault(void);
void socketExit(void);
Result csrngInitialize(void);
Result csrngGetRandomBytes(void*,size_t);
void csrngExit(void);
#define FS_MAX_PATH 0x301
#include <stdbool.h>
#include <pthread.h>
#include <dirent.h>
typedef struct {int dummy;} FsFileSystem;
typedef struct {int fd;} FsFile;
typedef struct {DIR*d;} FsDir;
typedef enum {FsDirEntryType_Dir=0,FsDirEntryType_File=1} FsDirEntryType;
typedef enum {FsOpenMode_Read=1,FsOpenMode_Write=2,FsOpenMode_Append=4} FsOpenMode;
typedef enum {FsDirOpenMode_ReadDirs=1,FsDirOpenMode_ReadFiles=2} FsDirOpenMode;
typedef enum {FsReadOption_None=0} FsReadOption;
typedef struct {char name[FS_MAX_PATH];int8_t type;s64 file_size;} FsDirectoryEntry;
typedef struct {u64 created,modified,accessed;uint8_t is_valid;} FsTimeStampRaw;
FsFileSystem*fsdevGetDeviceFileSystem(const char*);
Result fsFsGetEntryType(FsFileSystem*,const char*,FsDirEntryType*);
Result fsFsOpenFile(FsFileSystem*,const char*,u32,FsFile*);
Result fsFsOpenDirectory(FsFileSystem*,const char*,u32,FsDir*);
Result fsFileGetSize(FsFile*,s64*);
Result fsFileRead(FsFile*,s64,void*,u64,u32,u64*);
Result fsFsGetFileTimeStampRaw(FsFileSystem*,const char*,FsTimeStampRaw*);
void fsFileClose(FsFile*);
Result fsDirRead(FsDir*,s64*,size_t,FsDirectoryEntry*);
void fsDirClose(FsDir*);
typedef struct {pthread_t id;void(*entry)(void*);void*arg;} Thread;
typedef pthread_mutex_t Mutex;
Result threadCreate(Thread*,void(*)(void*),void*,void*,size_t,int,int);
Result threadStart(Thread*);
Result threadWaitForExit(Thread*);
Result threadClose(Thread*);
void mutexInit(Mutex*);void mutexLock(Mutex*);void mutexUnlock(Mutex*);
#endif
