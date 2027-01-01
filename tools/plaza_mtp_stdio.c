/* SPDX-License-Identifier: ISC */
#include "mtp_posix_store.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bool send(void*x,const void*b,size_t n){(void)x;return fwrite(b,1,n,stdout)==n&&!fflush(stdout);}
int main(int argc,char**argv){
 if(argc!=3||strcmp(argv[2],"--confirm-read-only-share")){fprintf(stderr,"usage: %s ABSOLUTE_SD_ROOT --confirm-read-only-share\n",argv[0]);return 2;}
 PlzMtpPosix*store=plz_mtp_posix_open(argv[1],true);if(!store){fprintf(stderr,"Dedicated transfer directory unavailable\n");return 2;}
 PlzMtp*m=malloc(sizeof*m);if(!m){plz_mtp_posix_close(store);return 2;}plz_mtp_init(m,plz_mtp_posix_provider(store));int result=0;
 for(;;){unsigned char p[PLZ_MTP_MAX_COMMAND];size_t got=fread(p,1,12,stdin);if(!got&&!ferror(stdin))break;if(got!=12){result=3;break;}
  uint32_t n=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
  if(n<12||n>sizeof p||fread(p+12,1,n-12,stdin)!=n-12||!plz_mtp_dispatch(m,p,n,send,NULL)){result=3;break;}
 }
 plz_mtp_disconnect(m);free(m);plz_mtp_posix_close(store);return result;
}
