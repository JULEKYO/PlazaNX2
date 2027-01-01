/* SPDX-License-Identifier: ISC
 * Real worker thread and native recording sockets; no device calls. */
#define _POSIX_C_SOURCE 200809L
#include "native_ftp_worker_switch2.h"
#include "native_fs_recording.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static void pause_ms(void){struct timespec t={0,1000000};nanosleep(&t,NULL);}
int main(void){char tmp[]="/tmp/plz-ftp-worker-XXXXXX";assert(mkdtemp(tmp));char root[2048];assert(snprintf(root,sizeof root,"%s/transfer",tmp)>0);plz_test_native_fs_root(root);assert(!plz_native_ftp_start(false,true)&&!plz_native_ftp_start(true,false));PlzNativeFtpWorker*w=plz_native_ftp_start(true,true);assert(w);PlzNativeTransferSnapshot snap;for(unsigned i=0;i<2000;i++){snap=plz_native_ftp_snapshot(w,false);if(snap.finished)break;pause_ms();}assert(snap.finished&&snap.state==PLZ_TRANSFER_ROOT_UNAVAILABLE);plz_native_ftp_free(w);assert(!mkdir(root,0700));w=plz_native_ftp_start(true,true);assert(w);for(unsigned i=0;i<2000;i++){snap=plz_native_ftp_snapshot(w,false);if(snap.state==PLZ_TRANSFER_ACTIVE)break;pause_ms();}assert(snap.state==PLZ_TRANSFER_ACTIVE&&!snap.password[0]&&snap.progress.port&&!strcmp(snap.ipv4,"127.0.0.1"));snap=plz_native_ftp_snapshot(w,true);assert(strlen(snap.password)==32);memset(snap.password,0,sizeof snap.password);plz_native_ftp_stop(w);snap=plz_native_ftp_snapshot(w,true);assert(!snap.password[0]&&!snap.ipv4[0]);for(unsigned i=0;i<2000;i++){snap=plz_native_ftp_snapshot(w,false);if(snap.finished)break;pause_ms();}assert(snap.finished&&snap.state==PLZ_TRANSFER_STOPPED);plz_native_ftp_free(w);plz_test_native_fs_summary();assert(!rmdir(root)&&!rmdir(tmp));puts("PASS explicit native worker activation, missing transfer root/no creation, hidden credentials by default, reveal, cancel, paired join and socket release");}
