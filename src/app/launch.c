/* SPDX-License-Identifier: ISC */
#include "launch.h"
#include <stdio.h>
PlzLaunchResult plz_launch_homebrew(PlzSession*s,const char*item,const PlzLoader*l){
 /* Public Homebrew ABI has 512-byte next path and 2048-byte argv buffers. */
 char path[512],argv[2048];
 if(!plz_session_homebrew_path(s,item,path,sizeof path))return PLZ_LAUNCH_NOT_HOME_BREW;
 if(!l||!l->available||!l->set_next||!l->available(l->context))return PLZ_LAUNCH_UNAVAILABLE;
 /* argv is the ordinary selected NRO path only. No shell, game-specific
    arguments, launch data injection or backend-specific API. */
 int n=snprintf(argv,sizeof argv,"\"%s\"",path);
 if(n<0||(size_t)n>=sizeof argv)return PLZ_LAUNCH_REJECTED;
 if(!l->set_next(l->context,path,argv))return PLZ_LAUNCH_REJECTED;
 plz_session_stop_scan(s);
 return PLZ_LAUNCH_READY;
}
