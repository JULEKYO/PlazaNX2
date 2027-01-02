#include "museum_articles.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 static const char *ids[]={"smilebasic-origins","switch2hacks-founded","prelaunch-discussion","switch2-reveal","civilization-vii-release","seedsow-release","console-launch","first-graphics-demo","community-growth","early-record-gap","ns2jb-milestone","smilebasic-services","civswitch-milestone","firmware-update","community-demo","seedsow-compatibility","shared-tooling"};
 assert(!plz_museum_article(NULL)&&!plz_museum_article("")&&!plz_museum_article("unknown"));
 for(size_t i=0;i<sizeof ids/sizeof *ids;i++){
  const char *s=plz_museum_article(ids[i]); assert(s&&strlen(s)>200&&strlen(s)<=1024);
  assert(strstr(s,"\n\n"));
  for(const char *p=s;*p;p++) assert(*p=='\n'||((unsigned char)*p>=32&&(unsigned char)*p<=126));
  assert(!strstr(s,"http://")&&!strstr(s,"https://"));
 }
 puts("17 original ASCII articles: length, paragraph, fallback and non-link checks passed");
 return 0;
}
