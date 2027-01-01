/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NATIVE_SD_READ_H
#define PLZ_NATIVE_SD_READ_H
#include "plaza_ftp.h"
#include <switch.h>
#define PLZ_NATIVE_TRANSFER_ROOT "sdmc:/switch/Plaza-NX2/transfer"
typedef struct {FsFileSystem*borrowed;} PlzNativeSd;
typedef struct {FsFile handle;PlzNativeSd*owner;char path[FS_MAX_PATH];uint64_t size,modified;bool open,mtime_known;} PlzNativeReadFile;
typedef struct {FsDir handle;bool open;} PlzNativeReadDir;
typedef struct {char name[256];bool directory;uint64_t size;} PlzNativeReadEntry;
typedef enum {PLZ_NATIVE_DIR_ENTRY,PLZ_NATIVE_DIR_SKIP,PLZ_NATIVE_DIR_END,PLZ_NATIVE_DIR_ERROR} PlzNativeDirResult;
/* Exact pre-existing transfer root; borrowed mounted SD, no init/mount/close.
 * This interface exposes no filesystem write function or raw storage. */
bool plz_native_sd_open(PlzNativeSd*,const char*root);
void plz_native_sd_close(PlzNativeSd*);
bool plz_native_sd_directory(PlzNativeSd*,const char*relative,PlzNativeReadDir*);
PlzNativeDirResult plz_native_sd_next(PlzNativeReadDir*,PlzNativeReadEntry*);
void plz_native_sd_dir_close(PlzNativeReadDir*);
bool plz_native_sd_file(PlzNativeSd*,const char*relative,uint64_t limit,PlzNativeReadFile*);
bool plz_native_sd_read(PlzNativeReadFile*,uint64_t offset,void*buf,size_t cap,size_t*actual);
bool plz_native_sd_unchanged(PlzNativeReadFile*);
void plz_native_sd_file_close(PlzNativeReadFile*);
#endif
