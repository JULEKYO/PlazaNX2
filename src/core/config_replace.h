/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CONFIG_REPLACE_H
#define PLZ_CONFIG_REPLACE_H
/* Single-writer config transaction. FAT rename requires a vacant destination.
 * Never remove an active valid generation or an unrecognized reserved file.
 * The previous primary moves to .bak, so an interruption before the final
 * rename leaves a recoverable generation. A validated abandoned .tmp may
 * be discarded on retry when another valid generation survives.
 */
#include <stdbool.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
typedef enum { PLZ_REPLACE_VALID, PLZ_REPLACE_MISSING, PLZ_REPLACE_INVALID, PLZ_REPLACE_IO } PlzReplaceState;
typedef PlzReplaceState (*PlzReplaceValidate)(const char*);
static inline int plz_config_stat(const char*p,struct stat*st){
#ifdef __SWITCH__
 return stat(p,st); /* SD FAT has no symbolic links. */
#else
 return lstat(p,st);
#endif
}
static inline PlzReplaceState plz_config_file_state(const char*p){
 struct stat st;if(plz_config_stat(p,&st))return errno==ENOENT?PLZ_REPLACE_MISSING:PLZ_REPLACE_IO;
 return S_ISREG(st.st_mode)?PLZ_REPLACE_VALID:PLZ_REPLACE_INVALID;
}
static inline bool plz_config_sync_dir(const char*d){
#ifdef __SWITCH__
 (void)d;return true; /* fsdev rename/close boundaries; no POSIX directory fsync. */
#else
 int fd=open(d,O_RDONLY);if(fd<0)return false;bool ok=fsync(fd)==0;if(close(fd))ok=false;return ok;
#endif
}
static inline bool plz_config_move(const char*from,const char*to,const char*d){
 return plz_config_file_state(from)==PLZ_REPLACE_VALID&&plz_config_file_state(to)==PLZ_REPLACE_MISSING&&
        rename(from,to)==0&&plz_config_sync_dir(d);
}
static inline PlzReplaceState plz_config_prepare(const char*d,const char*p,const char*b,const char*t,
                                                const char*quarantine,PlzReplaceValidate validate){
 PlzReplaceState ps=plz_config_file_state(p),bs=plz_config_file_state(b),ts=plz_config_file_state(t);
 if(ps==PLZ_REPLACE_INVALID||bs==PLZ_REPLACE_INVALID)return PLZ_REPLACE_INVALID;
 if(ps==PLZ_REPLACE_IO||bs==PLZ_REPLACE_IO||ts==PLZ_REPLACE_IO||ts==PLZ_REPLACE_INVALID)return PLZ_REPLACE_IO;
 PlzReplaceState pv=validate(p),bv=validate(b);
 if(pv==PLZ_REPLACE_IO||bv==PLZ_REPLACE_IO)return PLZ_REPLACE_IO;
 /* Existing but unrecognized backup must not be overwritten. */
 if(bv==PLZ_REPLACE_INVALID)return PLZ_REPLACE_INVALID;
 if(pv==PLZ_REPLACE_INVALID&&(bv!=PLZ_REPLACE_VALID||plz_config_file_state(quarantine)!=PLZ_REPLACE_MISSING))
  return PLZ_REPLACE_INVALID;
 if(ts==PLZ_REPLACE_VALID){
  if(validate(t)!=PLZ_REPLACE_VALID)return PLZ_REPLACE_IO;
  if(pv==PLZ_REPLACE_VALID||bv==PLZ_REPLACE_VALID){
   if(remove(t)||!plz_config_sync_dir(d))return PLZ_REPLACE_IO;
  }else if(pv==PLZ_REPLACE_MISSING&&bv==PLZ_REPLACE_MISSING){
   /* First save interrupted after finishing the temporary generation. */
   if(!plz_config_move(t,p,d))return PLZ_REPLACE_IO;
  }else return PLZ_REPLACE_IO;
 }
 return PLZ_REPLACE_VALID;
}
/* Caller has exclusively created, fully flushed and validated t. Leave
 * t/backup in place on error so the next load/save can recover safely. */
static inline bool plz_config_commit(const char*d,const char*p,const char*b,const char*t,
                                     const char*quarantine,PlzReplaceValidate validate){
 if(validate(t)!=PLZ_REPLACE_VALID)return false;
 PlzReplaceState pv=validate(p),bv=validate(b);
 if(pv==PLZ_REPLACE_VALID){
  if(bv==PLZ_REPLACE_VALID){
   if(remove(b)||!plz_config_sync_dir(d))return false;
  }else if(bv!=PLZ_REPLACE_MISSING)return false;
  if(!plz_config_move(p,b,d))return false;
 }else if(pv==PLZ_REPLACE_INVALID){
  /* Preserve corrupt bytes without replacing an unknown quarantine file. */
  if(bv!=PLZ_REPLACE_VALID||!plz_config_move(p,quarantine,d))return false;
 }else if(pv!=PLZ_REPLACE_MISSING)return false;
 if(plz_config_move(t,p,d))return true;
 /* Roll back only if primary is still vacant. If this also fails, .bak
  * remains authoritative for load and .tmp remains a complete candidate. */
 if(pv==PLZ_REPLACE_VALID&&plz_config_file_state(p)==PLZ_REPLACE_MISSING)
  (void)plz_config_move(b,p,d);
 return false;
}
#endif
