/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "../common/plaza_org.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PLAZA_ORG_ROOT
#error Build test with a temporary PLAZA_ORG_ROOT
#endif
#define R PLAZA_ORG_ROOT
#define P R "/"
static void file(const char *p,const char *contents) {
    FILE *f=fopen(p,"wb");assert(f);assert(fputs(contents,f)>=0);assert(!fclose(f));
}
static bool present(const char *p){return access(p,F_OK)==0;}
static bool countFolder(const char *p,void *arg){
    assert(plazaOrgCanOrganize(p)); ++*(int*)arg;return true;
}
int main(void){
    assert(!mkdir(R,0700));
    assert(plazaOrgProtectedPath(P "nx2-brerun/contents/save"));
    assert(plazaOrgProtectedPath(P "NX2-BRERUN-TEST/game"));
    assert(plazaOrgProtectedPath(P "brerun-abcdef.nro"));
    assert(!plazaOrgProtectedPath(P "other.nro"));
    assert(!mkdir(P "nx2-brerun",0700));assert(!mkdir(P "nx2-brerun/saves",0700));file(P "nx2-brerun/saves/progress.dat","keep");
    assert(plazaOrgCreateFolder(P "nx2-brerun","New")==PLAZA_ORG_INVALID);
    assert(plazaOrgSetHidden(P "nx2-brerun",true)==PLAZA_ORG_INVALID);
    assert(plazaOrgMove(R,P "nx2-brerun",R)==PLAZA_ORG_INVALID);
    assert(present(P "nx2-brerun/saves/progress.dat"));
    unlink(P "nx2-brerun/saves/progress.dat");rmdir(P "nx2-brerun/saves");rmdir(P "nx2-brerun");
    assert(plazaOrgValidPath(R));
    assert(!plazaOrgCanOrganize(R "/../"));
    assert(!plazaOrgValidPath(R "-else/test"));
    assert(!plazaOrgValidPath(P "Games/../Apps"));
    assert(!plazaOrgValidPath(P "Games//Apps"));
    assert(!plazaOrgValidPath(P "Games\\Apps"));
    assert(plazaOrgCreateFolder(R,"..")==PLAZA_ORG_INVALID);
    assert(plazaOrgCreateFolder(R,"Games")==PLAZA_ORG_OK);
    assert(plazaOrgIsCategory(P "Games"));
    assert(plazaOrgCreateFolder(R,"Games")==PLAZA_ORG_EXISTS);
    assert(plazaOrgCreateFolder(R,"Tools")==PLAZA_ORG_OK);
    file(P "sample.nro","nro");
    file(P ".sample.nro.star","star");
    file(P "Games/sample.nro","existing");
    assert(plazaOrgMove(R,P "sample.nro",P "Games")==PLAZA_ORG_EXISTS);
    assert(present(P "sample.nro") && present(P ".sample.nro.star"));
    assert(plazaOrgMove(R,P "sample.nro",P "Tools")==PLAZA_ORG_OK);
    assert(!present(P "sample.nro") && present(P "Tools/sample.nro") &&
           present(P "Tools/.sample.nro.star"));
    assert(!present(P ".sample.nro.star"));
    assert(!mkdir(P "Package",0700));file(P "Package/Package.nro","nro");file(P "Package/asset.dat","asset");
    file(P ".Package.star","folder favorite");
    char out[PLAZA_ORG_PATH_MAX];
    assert(plazaOrgSelectedObject(R,P "Package/Package.nro",out,sizeof(out)));
    assert(!strcmp(out,P "Package"));
    assert(plazaOrgMove(R,P "Package/Package.nro",P "Package")==PLAZA_ORG_INVALID);
    assert(plazaOrgMove(R,P "Package/Package.nro",P "Tools")==PLAZA_ORG_OK);
    assert(present(P "Tools/Package/asset.dat")&&present(P "Tools/.Package.star"));
    assert(!present(P "Package"));
    assert(!mkdir(P "Existing",0700));
    assert(!mkdir(P "Hidden",0700));assert(plazaOrgSetHidden(P "Hidden",true)==PLAZA_ORG_OK);
    assert(plazaOrgIsHidden(P "Hidden"));
    int count=0;assert(plazaOrgWalkFolders(countFolder,&count,100)==4 && count==4);
    plazaOrgSetReveal(true);count=0;
    assert(plazaOrgWalkFolders(countFolder,&count,100)==5 && count==5);
    assert(plazaOrgSetHidden(P "Hidden",false)==PLAZA_ORG_OK);
    assert(!plazaOrgIsHidden(P "Hidden"));
    file(P "Hidden/.plaza-hidden","user file, do not delete");
    assert(!plazaOrgIsHidden(P "Hidden"));
    assert(plazaOrgSetHidden(P "Hidden",false)==PLAZA_ORG_EXISTS);
    assert(present(P "Hidden/.plaza-hidden"));
    assert(symlink("/tmp",P "escape")==0);
    assert(!plazaOrgCanOrganize(P "escape"));
    assert(plazaOrgCreateFolder(P "escape","test")==PLAZA_ORG_INVALID);
    assert(plazaOrgMove(P "Tools",P "Tools/sample.nro",P "escape")==PLAZA_ORG_INVALID);
    assert(plazaOrgMove(P "Tools",P "Tools/sample.nro",P "Existing")==PLAZA_ORG_OK);
    assert(plazaOrgIsCategory(P "Existing"));
    assert(plazaOrgSetHidden(R,true)==PLAZA_ORG_INVALID);
    plazaOrgSetSort(PLAZA_SORT_ZA);
    assert(plazaOrgSave(P "prefs.cfg"));
    plazaOrgSetSort(PLAZA_SORT_AZ);plazaOrgSetReveal(false);
    assert(plazaOrgLoad(P "prefs.cfg"));
    assert(plazaOrgGetSort()==PLAZA_SORT_ZA&&plazaOrgGetReveal());
    file(P "invalid.cfg","PlazaNX2 org v1\n99 1\n");
    assert(!plazaOrgLoad(P "invalid.cfg") && plazaOrgGetSort()==PLAZA_SORT_ZA);
    puts("Plaza organization: PASS");
}
