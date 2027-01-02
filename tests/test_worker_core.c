/* SPDX-License-Identifier: ISC */
#include "worker_core.h"
#include <assert.h>
#include <stdio.h>
static u64 mask=7;static unsigned current=0;static bool mask_error,reject_alt;static int selected[4];static unsigned creates;
Result svcGetInfo(u64*out,u32 type,u32 handle,u64 id){assert(type==InfoType_CoreMask&&handle==CUR_PROCESS_HANDLE&&id==0);*out=mask;return mask_error?1:0;}
u32 svcGetCurrentProcessorNumber(void){return current;}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*stack,size_t bytes,int priority,int core){(void)t;(void)fn;(void)arg;assert(!stack&&bytes==0x10000&&priority==0x2d&&creates<4);selected[creates++]=core;return reject_alt&&core!=-2?1:0;}
static void job(void*p){(void)p;}
int main(void){
 assert(plz_worker_preferred_core(15,0,PLZ_WORKER_ICON,false)==2);
 assert(plz_worker_preferred_core(15,0,PLZ_WORKER_WALLPAPER,false)==3);
 assert(plz_worker_preferred_core(15,0,PLZ_WORKER_ICON,true)==1);
 assert(plz_worker_preferred_core(15,0,PLZ_WORKER_WALLPAPER,true)==2);
 assert(plz_worker_preferred_core(3,0,PLZ_WORKER_ICON,false)==1);
 assert(plz_worker_preferred_core(1,0,PLZ_WORKER_ICON,true)==-2);
 assert(plz_worker_preferred_core(1ull<<20,0,PLZ_WORKER_ICON,true)==-2);
 assert(plz_worker_preferred_core(15,4,PLZ_WORKER_ICON,true)==-2);
 #ifdef PLZ_GPU_RENDERER
 const int icon_expected=1;
#else
 const int icon_expected=2;
#endif
 Thread t={0};assert(R_SUCCEEDED(plz_worker_create(&t,job,NULL,0x10000,0x2d,PLZ_WORKER_ICON))&&creates==1&&selected[0]==icon_expected);
 reject_alt=true;creates=0;assert(R_SUCCEEDED(plz_worker_create(&t,job,NULL,0x10000,0x2d,PLZ_WORKER_WALLPAPER))&&creates==2&&selected[0]==2&&selected[1]==-2);
 reject_alt=false;creates=0;mask=1;assert(R_SUCCEEDED(plz_worker_create(&t,job,NULL,0x10000,0x2d,PLZ_WORKER_ICON))&&creates==1&&selected[0]==-2);
 creates=0;mask=15;mask_error=true;assert(R_SUCCEEDED(plz_worker_create(&t,job,NULL,0x10000,0x2d,PLZ_WORKER_WALLPAPER))&&creates==1&&selected[0]==-2);
 puts("PASS app worker core mask, CPU/GPU distribution, default fallback and rejected creation");
}
