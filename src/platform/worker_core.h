/* SPDX-License-Identifier: ISC
 * Ordinary app-scoped worker placement. No affinity override or system query
 * outside this process's reported allowed mask. No alternate on query or creation denial => original
 * default-process-core behavior. */
#ifndef PLZ_WORKER_CORE_H
#define PLZ_WORKER_CORE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <switch.h>
typedef enum {PLZ_WORKER_ICON,PLZ_WORKER_WALLPAPER} PlzWorkerRole;
static inline int plz_worker_preferred_core(uint64_t mask,unsigned current,PlzWorkerRole role,bool gpu_renderer){
 /* The existing pinned SDK interface is documented for IDs 0..3. Do not
  * infer additional legal IDs from a broader mask or unknown current core. */
 if(current>=4||!(mask&(UINT64_C(1)<<current)))return -2;
 int available[4];unsigned n=0;
 for(unsigned i=0;i<4;i++)if(i!=current&&(mask&(UINT64_C(1)<<i)))available[n++]=(int)i;
 if(!n)return -2;
 /* CPU renderer reserves the first alternate for its synchronous raster
  * worker if another permitted core is available. GPU renderer has no CPU
  * raster worker. Distribute independent jobs among remaining cores. */
 if(!gpu_renderer&&n>1)return available[1+(role==PLZ_WORKER_WALLPAPER&&n>2)];
 return available[role==PLZ_WORKER_WALLPAPER&&n>1?1:0];
}
static inline Result plz_worker_create(Thread*t,void(*fn)(void*),void*arg,size_t bytes,int priority,PlzWorkerRole role){
#if ((defined(__SWITCH__) || defined(__SWITCH2__)) && !defined(PLZ_HOST_RECORDING)) || defined(PLZ_WORKER_CORE_TEST)
 u64 mask=0;if(R_SUCCEEDED(svcGetInfo(&mask,InfoType_CoreMask,CUR_PROCESS_HANDLE,0))){
  unsigned current=svcGetCurrentProcessorNumber();
 #ifdef PLZ_GPU_RENDERER
  bool gpu=true;
 #else
  bool gpu=false;
 #endif
  int core=plz_worker_preferred_core(mask,current,role,gpu);
  if(core>=0){Result rc=threadCreate(t,fn,arg,NULL,bytes,priority,core);if(R_SUCCEEDED(rc))return rc;}
 }
#else
 (void)role;
#endif
 return threadCreate(t,fn,arg,NULL,bytes,priority,-2);
}
#endif
