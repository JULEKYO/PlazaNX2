/* SPDX-License-Identifier: ISC */
#ifndef PLZ_MTP_RESPONDER_H
#define PLZ_MTP_RESPONDER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_MTP_MAX_OBJECTS 128u
#define PLZ_MTP_MAX_BYTES (8u*1024u*1024u)
#define PLZ_MTP_MAX_COMMAND 32u
#define PLZ_MTP_STORAGE_ID 0x00010001u
#define PLZ_MTP_NAME_CAP 121u
typedef struct {uint32_t handle;uint32_t bytes;char name[PLZ_MTP_NAME_CAP];} PlzMtpObject;
/* begin takes a fresh immutable session mapping. read fills exactly the requested
 * slice from the same object, or fails without returning any output to initiator.
 * No writable provider methods exist. Caller must ensure explicit local consent. */
typedef struct {
 void*ctx;
 bool (*begin)(void*,PlzMtpObject*,size_t,size_t*);
 bool (*read)(void*,uint32_t,uint32_t,void*,size_t);
 void (*end)(void*);
} PlzMtpStore;
typedef bool(*PlzMtpSend)(void*,const void*,size_t);
/* callback gets one complete output container per call; never concatenates phases. */
typedef struct {
 PlzMtpStore store;PlzMtpObject objects[PLZ_MTP_MAX_OBJECTS];size_t count;
 uint32_t session,next_tx;bool fault;
} PlzMtp;
void plz_mtp_init(PlzMtp*,PlzMtpStore);
void plz_mtp_disconnect(PlzMtp*);
bool plz_mtp_dispatch(PlzMtp*,const void*command,size_t length,PlzMtpSend,void*);
#endif
