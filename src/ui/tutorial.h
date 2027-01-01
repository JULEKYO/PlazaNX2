/* SPDX-License-Identifier: ISC */
#ifndef PLZ_TUTORIAL_H
#define PLZ_TUTORIAL_H
#include "controls.h"
#define PLZ_TUTORIAL_PAGES 11u
typedef struct {bool dismissed;} PlzTutorialPreferences;
typedef enum {PLZ_TUTORIAL_OK,PLZ_TUTORIAL_MISSING,PLZ_TUTORIAL_INVALID,PLZ_TUTORIAL_IO} PlzTutorialResult;
typedef struct {bool active,prompt;unsigned page;} PlzTutorialScreen;
typedef enum {PLZ_TUTORIAL_STAY,PLZ_TUTORIAL_DONE} PlzTutorialOutcome;
typedef enum {PLZ_TUTORIAL_ACCEPT,PLZ_TUTORIAL_BACK,PLZ_TUTORIAL_SKIP,PLZ_TUTORIAL_PREVIOUS,PLZ_TUTORIAL_NEXT} PlzTutorialCommand;
PlzTutorialResult plz_tutorial_load(const char*directory,PlzTutorialPreferences*out);
PlzTutorialResult plz_tutorial_save(const char*directory,const PlzTutorialPreferences*p);
bool plz_tutorial_should_offer(const PlzTutorialPreferences*p);
void plz_tutorial_open(PlzTutorialScreen*s,bool first_launch_offer);
PlzTutorialOutcome plz_tutorial_command(PlzTutorialScreen*s,PlzTutorialPreferences*p,PlzTutorialCommand command);
void plz_tutorial_paint(const PlzTutorialScreen*s,const PlzControls*c,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal);
#endif
