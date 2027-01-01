/* SPDX-License-Identifier: ISC */
/* Host developer diagnostic. The device UI must request explicit confirmation. */
#include "addon_package.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void usage(void){
 fprintf(stderr,"usage:\n addonctl inspect ARCHIVE\n addonctl list ROOT\n addonctl install ROOT ARCHIVE --confirm-sha HASH\n addonctl {enable|disable|remove|rollback} ROOT ID --confirm\n");
}
int main(int argc,char **argv){
 PlzAddonResult r=PLZ_ADDON_INVALID;
 if(argc==3&&!strcmp(argv[1],"inspect")){
  PlzAddonInfo *o=malloc(sizeof(*o));if(!o)return 1;
  r=plz_addon_inspect(argv[2],o);
  if(r==PLZ_ADDON_OK){
   printf("%s %s — %s\nSHA256 %s\n",o->id,o->version,o->name,o->sha256);
   for(size_t i=0;i<o->files;i++)printf("%s (%llu bytes)\n",o->file[i].path,(unsigned long long)o->file[i].size);
  }
  free(o);
 }else if(argc==3&&!strcmp(argv[1],"list")){
  PlzAddonListing *list=calloc(256,sizeof(*list));if(!list)return 1;
  size_t n;r=plz_addon_list(argv[2],list,256,&n);
  for(size_t i=0;i<n;i++)printf("%s %s : %s (%s)\n",list[i].id,list[i].version,
   list[i].state.enabled?"enabled":list[i].state.current[0]?"disabled":"not installed",plz_addon_result_name(list[i].status));
  free(list);
 }else if(argc==6&&!strcmp(argv[1],"install")&&!strcmp(argv[4],"--confirm-sha")){
  r=plz_addon_install(argv[2],argv[3],argv[5],true);
 }else if(argc==5&&!strcmp(argv[4],"--confirm")){
  if(!strcmp(argv[1],"enable"))r=plz_addon_set_enabled(argv[2],argv[3],true,true);
  else if(!strcmp(argv[1],"disable"))r=plz_addon_set_enabled(argv[2],argv[3],false,true);
  else if(!strcmp(argv[1],"remove"))r=plz_addon_remove(argv[2],argv[3],true);
  else if(!strcmp(argv[1],"rollback"))r=plz_addon_rollback(argv[2],argv[3],true);
 }else {usage();return 2;}
 puts(plz_addon_result_name(r));return r==PLZ_ADDON_OK?0:1;
}
