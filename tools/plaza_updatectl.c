/* SPDX-License-Identifier: ISC */
#include "local_update.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
static void print_probe(const PlzLuProbe*p){
 printf("target %s\ncurrent %s %" PRIu64 " bytes (%s)\ncandidate %s %" PRIu64 " bytes (%s)\nsource commit %s\n",PLZ_LU_RELATIVE,p->current.sha256,p->current.size,p->current.version,p->candidate.sha256,p->candidate.size,p->candidate.version,p->commit);
}
static void print_status(const PlzLuStatus*s){
 printf("%s\nprevious %s %" PRIu64 "\nnew %s %" PRIu64 "\ncommit %s\n",plz_lu_phase_name(s->phase),s->old_sha,s->old_bytes,s->new_sha,s->new_bytes,s->commit);
}
int main(int argc,char**argv){
 PlzLuResult r=PLZ_LU_INVALID;
 if(argc==4&&!strcmp(argv[1],"probe")){
  PlzLuProbe p;r=plz_lu_probe(argv[2],argv[3],&p);if(r==PLZ_LU_OK||r==PLZ_LU_SAME_VERSION)print_probe(&p);
 }else if(argc==7&&!strcmp(argv[1],"stage")){
  PlzLuProbe p;r=plz_lu_probe(argv[2],argv[3],&p);
  if(r==PLZ_LU_OK){
   if(strcmp(argv[4],p.current.sha256)||strcmp(argv[5],p.candidate.sha256)||strcmp(argv[6],p.commit))r=PLZ_LU_CHANGED;
   else r=plz_lu_stage(argv[2],argv[3],&p,true);
   if(r==PLZ_LU_OK)puts("Staged only. No executable replaced. Disconnect console before offline helper.");
  }
 }else if(argc==4&&!strcmp(argv[1],"status")){
  PlzLuStatus s;r=plz_lu_status(argv[2],argv[3],&s);if(r==PLZ_LU_OK)print_status(&s);
 }else if(argc==5&&!strcmp(argv[1],"apply")&&!strcmp(argv[4],"--offline-confirm")){
  r=plz_lu_apply(argv[2],argv[3],true);
 }else if(argc==6&&(!strcmp(argv[1],"rollback")||!strcmp(argv[1],"recover"))&&!strcmp(argv[5],"--offline-confirm")){
  PlzLuStatus s;r=plz_lu_status(argv[2],argv[3],&s);
  if(r==PLZ_LU_OK){
   if(strcmp(s.old_sha,argv[4]))r=PLZ_LU_CHANGED;
   else r=!strcmp(argv[1],"rollback")?plz_lu_rollback(argv[2],argv[3],true):plz_lu_recover(argv[2],argv[3],true);
  }
 }else{
  fprintf(stderr,"usage:\n plaza_updatectl probe SD_ROOT PACKAGE_DIR\n plaza_updatectl stage SD_ROOT PACKAGE_DIR OLD_SHA NEW_SHA COMMIT\n plaza_updatectl status SD_ROOT NEW_SHA\n plaza_updatectl apply SD_ROOT NEW_SHA --offline-confirm\n plaza_updatectl rollback/recover SD_ROOT NEW_SHA OLD_SHA --offline-confirm\n");return 2;
 }
 puts(plz_lu_result_name(r));return r==PLZ_LU_OK||r==PLZ_LU_SAME_VERSION?0:1;
}
