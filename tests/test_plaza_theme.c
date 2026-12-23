#define _POSIX_C_SOURCE 200809L
#include "plaza_theme.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
int main(void){
 char d[]="/tmp/plaza-theme-XXXXXX",p[512],out[512];assert(mkdtemp(d));
 assert(plazaThemeInit(d));assert(!strcmp(plazaThemeName(),"Built-in"));
 assert(!plazaThemeCreate("../unsafe"));assert(!plazaThemeCreate("images"));
 assert(plazaThemeCreate("A Theme"));assert(!plazaThemeCreate("A Theme"));
 snprintf(p,sizeof p,"%s/themes/images/photo.png",d);FILE*f=fopen(p,"wb");assert(f);fputs("PNG",f);fclose(f);
 assert(plazaThemeRefresh());assert(plazaThemeSlotCycle(PLAZA_THEME_BG,1));assert(plazaThemePath(PLAZA_THEME_BG,out,sizeof out));assert(!strcmp(p,out));
 assert(plazaThemeInit(d));assert(!strcmp(plazaThemeName(),"A Theme"));assert(plazaThemePath(PLAZA_THEME_BG,out,sizeof out));assert(!strcmp(p,out));
 assert(plazaThemeCycle(1));assert(!plazaThemePath(PLAZA_THEME_BG,out,sizeof out));assert(plazaThemeCycle(-1));
 assert(plazaThemeSlotCycle(PLAZA_THEME_BG,-1));assert(!plazaThemePath(PLAZA_THEME_BG,out,sizeof out));
 snprintf(p,sizeof p,"%s/themes/A Theme/background.jpg",d);f=fopen(p,"wb");assert(f);fputs("JPG",f);fclose(f);
 assert(plazaThemePath(PLAZA_THEME_BG,out,sizeof out));assert(!strcmp(p,out));
 puts("Theme create, edit, cycle, persist and package fallback passed");return 0;
}
