/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "library.h"
#include "appearance.h"
#include "layout_config.h"
#include "preferences.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Model audited fsdev_rename semantics: destination exists => EEXIST.
 * A simulated interruption blocks the final promotion and rollback move,
 * leaving disk exactly as it would be between the two native FAT renames. */
int __real_rename(const char*,const char*);
static int interrupt_after_rotate;
static unsigned calls,overwrites;
int __wrap_rename(const char*from,const char*to){
 struct stat st;calls++;
 if(!lstat(to,&st)){overwrites++;errno=EEXIST;return -1;}
 if(errno!=ENOENT)return -1;
 if(interrupt_after_rotate==2){errno=EIO;return -1;}
 int r=__real_rename(from,to);
 size_t n=strlen(to);
 if(!r&&interrupt_after_rotate==1&&n>=4&&!strcmp(to+n-4,".bak"))interrupt_after_rotate=2;
 return r;
}
static void path(char*out,const char*d,const char*n){assert(snprintf(out,512,"%s/%s",d,n)<512);}
static void reset_test(const char*d,const char*name){
 char p[512];const char*suffix[]={"",".bak",".tmp",".corrupt"};
 for(unsigned i=0;i<4;i++){char n[100];snprintf(n,sizeof n,"%s%s",name,suffix[i]);path(p,d,n);if(unlink(p))assert(errno==ENOENT);}
}
static void force_missing_primary(const char*d,const char*n){char p[512];path(p,d,n);assert(!unlink(p));}
int main(void){
 char d[]="/tmp/plz-fat-replace-XXXXXX";assert(mkdtemp(d));
 PlzAppearance a,b;plz_appearance_defaults(&a);
 for(unsigned i=0;i<5;i++){assert(plz_appearance_style(&a,i));assert(plz_appearance_save(&a,d)==PLZ_APPEAR_OK);assert(plz_appearance_load(&b,d)==PLZ_APPEAR_OK&&b.style==i);}
 force_missing_primary(d,"plz-appearance.v1");assert(plz_appearance_load(&b,d)==PLZ_APPEAR_BACKUP&&b.style==3);
 assert(plz_appearance_save(&a,d)==PLZ_APPEAR_OK);
 assert(plz_appearance_style(&a,PLZ_WII));interrupt_after_rotate=1;
 assert(plz_appearance_save(&a,d)==PLZ_APPEAR_IO);interrupt_after_rotate=0;
 assert(plz_appearance_load(&b,d)==PLZ_APPEAR_BACKUP&&b.style==4);
 assert(plz_appearance_save(&a,d)==PLZ_APPEAR_OK&&plz_appearance_load(&b,d)==PLZ_APPEAR_OK&&b.style==PLZ_WII);

 PlzAudioPreferences audio=plz_audio_pref_defaults(),audio2;
 for(unsigned i=0;i<5;i++){audio.music=50+i;assert(plz_audio_pref_save(d,audio)==PLZ_AUDIO_PREF_OK);assert(plz_audio_pref_load(d,&audio2)==PLZ_AUDIO_PREF_OK&&audio2.music==50+i);}
 audio.music=99;interrupt_after_rotate=1;assert(plz_audio_pref_save(d,audio)==PLZ_AUDIO_PREF_IO);interrupt_after_rotate=0;
 assert(plz_audio_pref_load(d,&audio2)==PLZ_AUDIO_PREF_OK&&audio2.music==54);
 assert(plz_audio_pref_save(d,audio)==PLZ_AUDIO_PREF_OK&&plz_audio_pref_load(d,&audio2)==PLZ_AUDIO_PREF_OK&&audio2.music==99);
 /* First-save verified temporary generation can be recovered without overwriting. */
 reset_test(d,"audio.v1");audio.music=73;assert(plz_audio_pref_save(d,audio)==PLZ_AUDIO_PREF_OK);
 char p[512],tmp[512],bak[512];path(p,d,"audio.v1");path(tmp,d,"audio.v1.tmp");assert(!rename(p,tmp));
 assert(plz_audio_pref_load(d,&audio2)==PLZ_AUDIO_PREF_OK&&audio2.music==73);
 audio.music=74;assert(plz_audio_pref_save(d,audio)==PLZ_AUDIO_PREF_OK&&plz_audio_pref_load(d,&audio2)==PLZ_AUDIO_PREF_OK&&audio2.music==74);

 PlzLayoutSpec l,q;plz_layout_defaults(&l);
 for(unsigned i=0;i<5;i++){l.ds3_cols=4+i;assert(plz_layout_save(d,&l)==PLZ_LAYOUT_OK);assert(plz_layout_load(d,&q)==PLZ_LAYOUT_OK&&q.ds3_cols==4+i);}
 l.ds3_cols=5;interrupt_after_rotate=1;assert(plz_layout_save(d,&l)==PLZ_LAYOUT_IO);interrupt_after_rotate=0;
 assert(plz_layout_load(d,&q)==PLZ_LAYOUT_OK&&q.ds3_cols==8);
 assert(plz_layout_save(d,&l)==PLZ_LAYOUT_OK&&plz_layout_load(d,&q)==PLZ_LAYOUT_OK&&q.ds3_cols==5);

 PlzLibrary*x=plz_library_new(8),*y=plz_library_new(8);assert(x&&y);
 assert(plz_entry_discover(x,"sdmc:/switch/A.nro","A",PLZ_HOME_BREW)==PLZ_OK);
 for(unsigned i=0;i<5;i++){assert(plz_entry_favourite(x,"sdmc:/switch/A.nro",(i%2)!=0)==PLZ_OK);assert(plz_library_save(x,d)==PLZ_CONFIG_OK);assert(plz_library_load(y,d)==PLZ_CONFIG_OK&&plz_entry_at(y,0)->favourite==((i%2)!=0));}
 assert(plz_entry_favourite(x,"sdmc:/switch/A.nro",true)==PLZ_OK);interrupt_after_rotate=1;
 assert(plz_library_save(x,d)==PLZ_CONFIG_IO);interrupt_after_rotate=0;
 assert(plz_library_load(y,d)==PLZ_CONFIG_BACKUP&&!plz_entry_at(y,0)->favourite);
 assert(plz_library_save(x,d)==PLZ_CONFIG_OK&&plz_library_load(y,d)==PLZ_CONFIG_OK&&plz_entry_at(y,0)->favourite);
 plz_library_free(x);plz_library_free(y);
 /* Unknown temp and symlink stay untouched even when a valid primary exists. */
 path(tmp,d,"audio.v1.tmp");path(bak,d,"audio.v1.bak");
 FILE*f=fopen(tmp,"wb");assert(f&&fputs("unknown",f)>=0&&!fclose(f));
 assert(plz_audio_pref_save(d,audio)==PLZ_AUDIO_PREF_IO);f=fopen(tmp,"rb");char marker[8]={0};assert(f&&fread(marker,1,7,f)==7&&!fclose(f)&&!strcmp(marker,"unknown"));
 assert(!unlink(tmp)&&!symlink(bak,tmp));assert(plz_audio_pref_save(d,audio)==PLZ_AUDIO_PREF_IO);struct stat st;assert(!lstat(tmp,&st)&&S_ISLNK(st.st_mode));
 reset_test(d,"plz-appearance.v1");reset_test(d,"audio.v1");reset_test(d,"layout.v1");reset_test(d,"plz-library.v1");
 assert(!rmdir(d)&&calls>40&&overwrites==0);
 printf("PASS FAT exclusive rename: %u genuine rename calls, zero overwrite attempts; every config repeated saves, interruption recovery and unknown-file guard\n",calls);
}
