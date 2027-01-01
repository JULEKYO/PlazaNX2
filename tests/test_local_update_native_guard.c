#include "local_update.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 assert(plz_lu_apply(NULL,NULL,true)==PLZ_LU_OFFLINE_REQUIRED);
 assert(plz_lu_rollback(NULL,NULL,true)==PLZ_LU_OFFLINE_REQUIRED);
 assert(plz_lu_recover(NULL,NULL,true)==PLZ_LU_OFFLINE_REQUIRED);
 puts("PASS native compile guard: no offline executable rename route");
}
