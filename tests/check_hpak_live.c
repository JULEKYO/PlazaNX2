/* SPDX-License-Identifier: ISC */
#include "hpak_catalog.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
 if(argc!=3)return 2;
 PlzHpakCatalog *c=calloc(1,sizeof(*c));char *b=malloc(PLZ_HPAK_JSON_MAX+1u);
 if(!c||!b){free(c);free(b);return 2;}
 for(int i=1;i<=2;i++){
  FILE *f=fopen(argv[i],"rb");if(!f){free(c);free(b);return 2;}
  size_t n=fread(b,1,PLZ_HPAK_JSON_MAX+1u,f);
  int err=ferror(f);fclose(f);
  if(err||!plz_hpak_parse(c,(PlzHpakRepo)(i-1),b,n)){free(c);free(b);return 1;}
  printf("%s: bytes=%zu merged=%zu rejected=%zu\n",i==1?"core":"community",n,c->count,c->rejected);
 }
 size_t nro=0,zip=0,other=0,conflict=0;
 for(size_t i=0;i<c->count;i++){const PlzHpakEntry *r=&c->row[i];if(r->kind==PLZ_HPAK_NRO)nro++;else if(r->kind==PLZ_HPAK_ZIP)zip++;else other++;if(r->conflict)conflict++;}
 printf("NRO %zu, ZIP %zu, other %zu, conflict %zu\n",nro,zip,other,conflict);
 free(c);free(b);return 0;
}
