#ifndef TEST_SWITCH_H
#define TEST_SWITCH_H
#include <stdbool.h>
#include <stdint.h>
typedef uint64_t u64;typedef int32_t s32;typedef uint32_t Result;
#define R_FAILED(x) ((x)!=0)
enum {NcmContentMetaType_Application=0x80,NcmContentMetaType_Patch=0x81,NcmStorageId_GameCard=2,NcmStorageId_BuiltInUser=4,NcmStorageId_SdCard=5};
typedef struct {uint8_t meta_type,storageID,rights_check,reserved;uint32_t version;u64 application_id;} NsApplicationContentMetaStatus;
Result nsIsGameCardInserted(bool*);
Result nsListApplicationIdOnGameCard(u64*,s32,s32*);
Result nsCountApplicationContentMeta(u64,s32*);
Result nsListApplicationContentMetaStatus(u64,s32,NsApplicationContentMetaStatus*,s32,s32*);
#endif
