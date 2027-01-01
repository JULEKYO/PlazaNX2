/* SPDX-License-Identifier: ISC */
#include "native_ftp_worker_switch2.h"
#include "native_lan_switch2.h"
#include "native_sd_read_switch2.h"
#include <switch.h>
#include <stdlib.h>
#include <string.h>
struct PlzNativeFtpWorker{Thread thread;Mutex lock;bool stop,finished;PlzNativeTransferState state;PlzFtp*server;PlzFtpProgress final;char ipv4[16];};
static void publish_finished(PlzNativeFtpWorker*w,PlzNativeTransferState state){mutexLock(&w->lock);w->state=w->stop?PLZ_TRANSFER_STOPPED:state;w->finished=true;mutexUnlock(&w->lock);}
static bool stopping(PlzNativeFtpWorker*w){mutexLock(&w->lock);bool yes=w->stop;mutexUnlock(&w->lock);return yes;}
static void work(void*arg){PlzNativeFtpWorker*w=arg;PlzNativeSd sd={0};PlzNativeLan lan={0};if(stopping(w)){publish_finished(w,PLZ_TRANSFER_STOPPED);return;}if(!plz_native_sd_open(&sd,PLZ_NATIVE_TRANSFER_ROOT)){publish_finished(w,PLZ_TRANSFER_ROOT_UNAVAILABLE);return;}plz_native_sd_close(&sd);if(stopping(w)){publish_finished(w,PLZ_TRANSFER_STOPPED);return;}if(!plz_native_lan_open(&lan,true,true)){publish_finished(w,PLZ_TRANSFER_NETWORK_UNAVAILABLE);return;}if(stopping(w)){plz_native_lan_close(&lan);publish_finished(w,PLZ_TRANSFER_STOPPED);return;}
 PlzFtpOptions opt={.root=PLZ_NATIVE_TRANSFER_ROOT,.ipv4=lan.ipv4,.netmask=lan.netmask,.port=0,.allow_plaintext=true,.allow_upload=false};PlzFtp*s=plz_ftp_open_native(&opt,&lan);if(!s){plz_native_lan_close(&lan);publish_finished(w,PLZ_TRANSFER_LISTENER_UNAVAILABLE);return;}
 mutexLock(&w->lock);w->server=s;memcpy(w->ipv4,lan.ipv4,sizeof w->ipv4);w->state=w->stop?PLZ_TRANSFER_STOPPING:PLZ_TRANSFER_ACTIVE;if(w->stop)plz_ftp_cancel(s);mutexUnlock(&w->lock);
 plz_ftp_run(s);mutexLock(&w->lock);w->final=plz_ftp_progress(s);w->server=NULL;w->state=PLZ_TRANSFER_STOPPING;memset(w->ipv4,0,sizeof w->ipv4);mutexUnlock(&w->lock);plz_ftp_close(s);plz_native_lan_close(&lan);publish_finished(w,PLZ_TRANSFER_STOPPED);
}
PlzNativeFtpWorker*plz_native_ftp_start(bool approved,bool exclusive){if(!approved||!exclusive)return NULL;PlzNativeFtpWorker*w=calloc(1,sizeof*w);if(!w)return NULL;w->state=PLZ_TRANSFER_STARTING;mutexInit(&w->lock);if(R_FAILED(threadCreate(&w->thread,work,w,NULL,0x10000,0x2d,-2))){free(w);return NULL;}if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}return w;}
PlzNativeTransferSnapshot plz_native_ftp_snapshot(PlzNativeFtpWorker*w,bool reveal){PlzNativeTransferSnapshot s={.state=PLZ_TRANSFER_STOPPED,.finished=true};if(!w)return s;mutexLock(&w->lock);s.state=w->state;s.finished=w->finished;s.progress=w->server?plz_ftp_progress(w->server):w->final;if(w->server&&!w->stop){memcpy(s.ipv4,w->ipv4,sizeof s.ipv4);if(reveal)(void)plz_ftp_password(w->server,s.password);}mutexUnlock(&w->lock);return s;}
void plz_native_ftp_stop(PlzNativeFtpWorker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;if(!w->finished)w->state=PLZ_TRANSFER_STOPPING;if(w->server)plz_ftp_cancel(w->server);mutexUnlock(&w->lock);}
void plz_native_ftp_free(PlzNativeFtpWorker*w){if(!w)return;plz_native_ftp_stop(w);(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);free(w);}
