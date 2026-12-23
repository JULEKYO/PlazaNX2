#include "plaza_theme.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
  assert(argc==2 && plazaThemeInit(argv[1]));
  const char *names[]={"Catppuccin Latte","Catppuccin Mocha","Dracula","Nord","Rose Pine","Tokyo Night"};
  for(int i=0;i<6;i++){
    assert(plazaThemeCycle(1));assert(!strcmp(plazaThemeName(),names[i]));
    char path[512];
    const unsigned slots[]={PLAZA_THEME_BG,PLAZA_THEME_FOLDER,PLAZA_THEME_TILE,PLAZA_THEME_SELECTED};
    for(int j=0;j<4;j++){assert(plazaThemePath(slots[j],path,sizeof path));assert(strstr(path,names[i]));printf("%s\n",path);}
    assert(!plazaThemePath(PLAZA_THEME_SETTINGS,path,sizeof path));
  }
  assert(plazaThemeCycle(1));assert(!strcmp(plazaThemeName(),"Built-in"));
  assert(plazaThemeCycle(-1));assert(!strcmp(plazaThemeName(),"Tokyo Night"));
  assert(plazaThemeInit(argv[1]));assert(!strcmp(plazaThemeName(),"Tokyo Night"));
  puts("PASS: all six profiles, 24 slots, fallback, reload, wraparound and persistence");
}
