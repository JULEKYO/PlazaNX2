/* SPDX-License-Identifier: ISC
 * Loopback-only test harness. Credential travels only over an inherited
 * private pipe; never stdout/stderr, argv or a file. No production CLI. */
#define _POSIX_C_SOURCE 200809L
#include "plaza_ftp.h"
#ifdef PLZ_FTP_NATIVE_RECORDING
#include "native_lan_switch2.h"
#include "native_sd_read_switch2.h"
#include "native_fs_recording.h"
#endif
#include <assert.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void* worker(void*p){plz_ftp_run(p);return NULL;}
int main(int argc,char**argv){assert(argc==7);int secret=atoi(argv[2]),stop=atoi(argv[3]);PlzFtpOptions opt={.root=argv[1],.ipv4="127.0.0.1",.netmask="255.0.0.0",.allow_plaintext=true,.allow_upload=atoi(argv[4])!=0,.bytes_per_second=strtoull(argv[5],NULL,10),.max_file_bytes=strtoull(argv[6],NULL,10),.lifetime_seconds=60};
#ifdef PLZ_FTP_NATIVE_RECORDING
 plz_test_native_fs_root(argv[1]);PlzNativeLan lan={0};assert(plz_native_lan_open(&lan,true,true));opt.root=PLZ_NATIVE_TRANSFER_ROOT;opt.ipv4=lan.ipv4;opt.netmask=lan.netmask;assert(!plz_ftp_open(&opt));opt.allow_upload=true;assert(!plz_ftp_open_native(&opt,&lan));opt.allow_upload=false;PlzFtp*s=plz_ftp_open_native(&opt,&lan);assert(s);
#else
 PlzFtp*s=plz_ftp_open(&opt);assert(s);
#endif
 PlzFtpProgress p=plz_ftp_progress(s);char pass[PLZ_FTP_PASSWORD_CAP];assert(plz_ftp_password(s,pass));uint8_t info[2+32];info[0]=(uint8_t)(p.port>>8);info[1]=(uint8_t)p.port;memcpy(info+2,pass,32);assert(write(secret,info,sizeof info)==sizeof info);close(secret);volatile uint8_t*clear=info;for(size_t i=0;i<sizeof info;i++)clear[i]=0;volatile char*cp=pass;for(size_t i=0;i<sizeof pass;i++)cp[i]=0;pthread_t t;assert(!pthread_create(&t,NULL,worker,s));char msg;assert(read(stop,&msg,1)>=0);close(stop);plz_ftp_cancel(s);assert(!pthread_join(t,NULL));p=plz_ftp_progress(s);printf("state=%d bytes=%" PRIu64 " total=%" PRIu64 " failures=%u running=%d\n",(int)p.state,p.bytes,p.total,p.authentication_failures,p.running);plz_ftp_close(s);
#ifdef PLZ_FTP_NATIVE_RECORDING
 plz_native_lan_close(&lan);plz_test_native_fs_summary();
#endif
 return 0;}
