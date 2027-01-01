/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LAUNCH_H
#define PLZ_LAUNCH_H
#include "session.h"
typedef struct { bool (*available)(void *context); bool (*set_next)(void *context,const char *path,const char *argv); void *context; } PlzLoader;
typedef enum { PLZ_LAUNCH_READY, PLZ_LAUNCH_NOT_HOME_BREW, PLZ_LAUNCH_UNAVAILABLE, PLZ_LAUNCH_REJECTED } PlzLaunchResult;
/* Explicit user action only. READY means loader accepted next path, not game success.
   Caller must then free session, audio, graphics and return normally. */
PlzLaunchResult plz_launch_homebrew(PlzSession *session,const char *item,const PlzLoader *loader);
#endif
