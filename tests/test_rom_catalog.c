/* SPDX-License-Identifier: ISC */
/* Include module only for isolated unit tests of static argv/hash helpers. */
#define _POSIX_C_SOURCE 200809L
#include "../src/discovery/rom_catalog.c"
#include <assert.h>

static unsigned checks;
#define CHECK(q) do{assert(q);checks++;}while(0)
static char root[ROM_HOST_CAP];
static void host(const char*rel,char p[ROM_HOST_CAP]){int n=snprintf(p,ROM_HOST_CAP,"%s/%s",root,rel);CHECK(n>0&&n<ROM_HOST_CAP);}
static void dir(const char*rel){char p[ROM_HOST_CAP];host(rel,p);CHECK(mkdir(p,0700)==0);}
static void write_fixture(const char*rel,const unsigned char*b,size_t n,size_t total){
    char p[ROM_HOST_CAP];host(rel,p);FILE*f=fopen(p,"wb");CHECK(f!=NULL);CHECK(fwrite(b,1,n,f)==n);
    if(total>n){CHECK(fseeko(f,(off_t)(total-1),SEEK_SET)==0);CHECK(fputc(0,f)!=EOF);}
    CHECK(fclose(f)==0);
}
static void putle(unsigned char*p,uint32_t a){p[0]=(unsigned char)a;p[1]=(unsigned char)(a>>8);p[2]=(unsigned char)(a>>16);p[3]=(unsigned char)(a>>24);}
static void putbe(unsigned char*p,uint32_t a){p[3]=(unsigned char)a;p[2]=(unsigned char)(a>>8);p[1]=(unsigned char)(a>>16);p[0]=(unsigned char)(a>>24);}
static void pair(unsigned char*p,uint32_t a){putle(p,a);putbe(p+4,a);}
static unsigned rec(unsigned char*p,const char*name,uint32_t block,uint32_t bytes,bool directory){
    size_t n=strlen(name);unsigned len=(unsigned)(33+n+(n%2==0));p[0]=(unsigned char)len;pair(p+2,block);pair(p+10,bytes);p[25]=directory?2:0;p[28]=1;p[31]=1;p[32]=(unsigned char)n;memcpy(p+33,name,n);return len;
}
static void iso(const char*rel,int sys,bool malformed){
    unsigned char *b=calloc(32,2048);CHECK(b!=NULL);
    unsigned char *p=b+16*2048;p[0]=1;memcpy(p+1,"CD001",5);p[6]=1;pair(p+80,32);p[129]=8;p[130]=8;
    rec(p+156,".",20,2048,true);
    if(sys==1||sys==2){
        const char*name=sys==1?"BOOT = cdrom:\\SYN_000.00;1\r\n":"BOOT2 = cdrom0:\\SYN_000.00;1\r\n";
        rec(b+20*2048,"SYSTEM.CNF;1",21,(uint32_t)strlen(name),false);
        memcpy(b+21*2048,name,strlen(name));
    }else if(sys==3){
        rec(b+20*2048,"PSP_GAME",21,2048,true);rec(b+21*2048,"PARAM.SFO;1",22,128,false);
        p=b+22*2048;memcpy(p,"\0PSF",4);putle(p+8,36);putle(p+12,64);putle(p+16,1);
    }
    if(malformed)b[16*2048+90]=0xff,b[16*2048+83]=0x80;
    write_fixture(rel,b,65536,65536);free(b);
}
static PlzRomEntry probe(const char*p,PlzRomSystem sys,PlzRomStatus status){
    PlzRomEntry e;CHECK(plz_rom_probe(root,p,&e));CHECK(e.system==sys);CHECK(e.status==status);CHECK(strlen(e.id)==64);return e;
}
static bool always_cancel(void*unused){(void)unused;return true;}
#if defined(PLZ_HOST_RECORDING) && !defined(__SWITCH__)
typedef struct {unsigned calls;const char*relative;} Mutation;
static bool mutate_during_hash(void*arg){Mutation*m=arg;if(++m->calls==2){unsigned char bad[]={1,2,3};write_fixture(m->relative,bad,sizeof bad,sizeof bad);}return false;}
#endif
int main(void){
    snprintf(root,sizeof root,"/tmp/plz-rom-fixture-XXXXXX");CHECK(mkdtemp(root)!=NULL);
    dir("roms");dir("roms/nes");dir("roms/nes/日本");dir("elsewhere");dir("roms/saves");dir("kaihen");
    unsigned char b[512]={0};memcpy(b,"NES\x1a",4);b[4]=1;
    write_fixture("roms/nes/日本/Game A.nes",b,16,16400);
    write_fixture("roms/nes/bad.nes",b,16,16);
    write_fixture("roms/saves/secret.nes",b,16,16400);write_fixture("kaihen/private.nes",b,16,16400);
    PlzRomEntry nes=probe("sdmc:/roms/nes/日本/Game A.nes",PLZ_ROM_NES,PLZ_ROM_RECOGNIZED);
    CHECK(!strcmp(nes.title,"Game A"));probe("sdmc:/roms/nes/bad.nes",PLZ_ROM_UNKNOWN,PLZ_ROM_MALFORMED);
    memset(b,0,sizeof b);putbe(b,0x80371240u);write_fixture("elsewhere/game.z64",b,64,4096);probe("sdmc:/elsewhere/game.z64",PLZ_ROM_N64,PLZ_ROM_RECOGNIZED);
    memset(b,0,sizeof b);memset(b+0x134,'A',11);b[0x143]=0x80;for(size_t i=0x134;i<=0x14c;i++)b[0x14d]=(unsigned char)(b[0x14d]-b[i]-1);
    write_fixture("roms/test.gbc",b,0x150,32768);probe("sdmc:/roms/test.gbc",PLZ_ROM_GBC,PLZ_ROM_RECOGNIZED);
    b[0x143]=0;b[0x14d]=0;for(size_t i=0x134;i<=0x14c;i++)b[0x14d]=(unsigned char)(b[0x14d]-b[i]-1);
    write_fixture("roms/test.gb",b,0x150,32768);probe("sdmc:/roms/test.gb",PLZ_ROM_GB,PLZ_ROM_RECOGNIZED);
    memset(b,0,sizeof b);memset(b+0xa0,'A',12);memcpy(b+0xac,"TEST",4);b[0xb2]=0x96;b[0xbd]=0;for(size_t i=0xa0;i<=0xbc;i++)b[0xbd]=(unsigned char)(b[0xbd]-b[i]);b[0xbd]-=0x19;
    write_fixture("roms/test.gba",b,512,1024);probe("sdmc:/roms/test.gba",PLZ_ROM_GBA,PLZ_ROM_RECOGNIZED);
    memset(b,0,sizeof b);memset(b,'A',12);memcpy(b+12,"TEST",4);putle(b+0x20,512);putle(b+0x2c,64);putle(b+0x30,576);putle(b+0x3c,64);
    uint16_t crc=crc16(b,0x15e);b[0x15e]=(unsigned char)crc;b[0x15f]=(unsigned char)(crc>>8);
    write_fixture("roms/test.nds",b,512,640);probe("sdmc:/roms/test.nds",PLZ_ROM_NDS,PLZ_ROM_RECOGNIZED);
    b[0x2c]=0xff;write_fixture("roms/bad.nds",b,512,640);probe("sdmc:/roms/bad.nds",PLZ_ROM_UNKNOWN,PLZ_ROM_MALFORMED);
    memset(b,0,sizeof b);memcpy(b+0x100,"NCSD",4);putle(b+0x104,8);putle(b+0x120,1);putle(b+0x124,2);
    write_fixture("roms/test.3ds",b,512,2048);PlzRomEntry three_ds=probe("sdmc:/roms/test.3ds",PLZ_ROM_3DS,PLZ_ROM_RECOGNIZED);
    memset(b,0,sizeof b);memcpy(b+0x100,"SEGA",4);putbe(b+0x1a4,1023);
    write_fixture("roms/test.bin",b,512,1024);probe("sdmc:/roms/test.bin",PLZ_ROM_GENESIS,PLZ_ROM_RECOGNIZED);
    memset(b,0,sizeof b);write_fixture("roms/random.bin",b,512,1024);probe("sdmc:/roms/random.bin",PLZ_ROM_UNKNOWN,PLZ_ROM_AMBIGUOUS);
    unsigned char *snes=calloc(1,32768);CHECK(snes!=NULL);
    unsigned char *h=snes+0x7fc0;memset(h,'A',21);h[0x15]=0x20;h[0x1c]=0x34;h[0x1d]=0x12;h[0x1e]=0xcb;h[0x1f]=0xed;h[0x3d]=0x80;
    write_fixture("roms/test.sfc",snes,32768,32768);free(snes);probe("sdmc:/roms/test.sfc",PLZ_ROM_SNES,PLZ_ROM_RECOGNIZED);
    unsigned char *sms=calloc(1,32768);CHECK(sms!=NULL);h=sms+0x7ff0;memcpy(h,"TMR SEGA",8);h[15]=0x4c;
    write_fixture("roms/test.sms",sms,32768,32768);probe("sdmc:/roms/test.sms",PLZ_ROM_SMS,PLZ_ROM_RECOGNIZED);
    h[15]=0x6c;write_fixture("roms/test.gg",sms,32768,32768);free(sms);probe("sdmc:/roms/test.gg",PLZ_ROM_GG,PLZ_ROM_RECOGNIZED);
    memset(b,0,sizeof b);memcpy(b,"TEST01",6);putbe(b+0x1c,0xc2339f3du);
    write_fixture("roms/test.gcm",b,512,0x440);PlzRomEntry gc=probe("sdmc:/roms/test.gcm",PLZ_ROM_GAMECUBE,PLZ_ROM_RECOGNIZED);
    putbe(b+0x18,0x5d1c9ea3u);write_fixture("roms/test-wii.iso",b,512,0x50000);PlzRomEntry wii=probe("sdmc:/roms/test-wii.iso",PLZ_ROM_WII,PLZ_ROM_RECOGNIZED);
    iso("roms/test-ps1.iso",1,false);probe("sdmc:/roms/test-ps1.iso",PLZ_ROM_PS1,PLZ_ROM_RECOGNIZED);
    iso("roms/test-ps2.iso",2,false);PlzRomEntry ps2=probe("sdmc:/roms/test-ps2.iso",PLZ_ROM_PS2,PLZ_ROM_RECOGNIZED);
    iso("roms/test-psp.iso",3,false);PlzRomEntry psp=probe("sdmc:/roms/test-psp.iso",PLZ_ROM_PSP,PLZ_ROM_RECOGNIZED);
    iso("roms/ordinary.iso",0,false);probe("sdmc:/roms/ordinary.iso",PLZ_ROM_UNKNOWN,PLZ_ROM_AMBIGUOUS);
    iso("roms/bad.iso",3,true);probe("sdmc:/roms/bad.iso",PLZ_ROM_UNKNOWN,PLZ_ROM_AMBIGUOUS);
    write_fixture("roms/archive.zip",b,16,16);probe("sdmc:/roms/archive.zip",PLZ_ROM_UNKNOWN,PLZ_ROM_MALFORMED);
    memset(b,0,sizeof b);const char*zname="test.nes";size_t zl=strlen(zname);putle(b,0x04034b50u);b[4]=20;b[26]=(unsigned char)zl;memcpy(b+30,zname,zl);size_t co=30+zl;putle(b+co,0x02014b50u);b[co+4]=20;b[co+6]=20;b[co+28]=(unsigned char)zl;memcpy(b+co+46,zname,zl);size_t eo=co+46+zl;putle(b+eo,0x06054b50u);b[eo+8]=1;b[eo+10]=1;putle(b+eo+12,(uint32_t)(46+zl));putle(b+eo+16,(uint32_t)co);
    write_fixture("roms/valid.zip",b,eo+22,eo+22);PlzRomEntry archive=probe("sdmc:/roms/valid.zip",PLZ_ROM_UNKNOWN,PLZ_ROM_AMBIGUOUS);CHECK(archive.container==PLZ_ROM_CONTAINER_ZIP&&archive.member_count==1);
    memcpy(b+30,"../x.nes",8);memcpy(b+co+46,"../x.nes",8);write_fixture("roms/unsafe.zip",b,eo+22,eo+22);probe("sdmc:/roms/unsafe.zip",PLZ_ROM_UNKNOWN,PLZ_ROM_MALFORMED);
    const char*playlist="#EXTM3U\ntest-ps1.iso\n";write_fixture("roms/discs.m3u",(const unsigned char*)playlist,strlen(playlist),strlen(playlist));
    PlzRomEntry group=probe("sdmc:/roms/discs.m3u",PLZ_ROM_PS1,PLZ_ROM_RECOGNIZED);CHECK(group.member_count==1&&group.container==PLZ_ROM_CONTAINER_PLAYLIST);
    playlist="../kaihen/private.nes\n";write_fixture("roms/unsafe.m3u",(const unsigned char*)playlist,strlen(playlist),strlen(playlist));probe("sdmc:/roms/unsafe.m3u",PLZ_ROM_UNKNOWN,PLZ_ROM_MALFORMED);
    playlist="test-ps1.iso\ntest-ps2.iso\n";write_fixture("roms/mixed.m3u",(const unsigned char*)playlist,strlen(playlist),strlen(playlist));probe("sdmc:/roms/mixed.m3u",PLZ_ROM_UNKNOWN,PLZ_ROM_AMBIGUOUS);
    write_fixture("roms/notes.txt",b,16,16);PlzRomEntry x;CHECK(!plz_rom_probe(root,"sdmc:/roms/notes.txt",&x));
    CHECK(!plz_rom_probe(root,"sdmc:/roms/../kaihen/private.nes",&x));CHECK(!plz_rom_probe(root,"sdmc:/roms/saves/secret.nes",&x));
    char p[ROM_HOST_CAP],dest[ROM_HOST_CAP];host("roms/symlink.nes",p);host("roms/nes/日本/Game A.nes",dest);CHECK(symlink(dest,p)==0);
    probe("sdmc:/roms/symlink.nes",PLZ_ROM_UNKNOWN,PLZ_ROM_UNREADABLE);
    host("roms/loop",p);CHECK(symlink(root,p)==0);CHECK(!path_allowed("sdmc:/roms/./x.nes",false,false));
    CHECK(!path_allowed("sdmc:/roms/a\\.nes",false,false));CHECK(!path_allowed("sdmc:/roms/a\".nes",false,false));
    const char*roots[]={"sdmc:/","sdmc:/roms","sdmc:/roms/nes"};
    PlzRomCatalog*c=plz_rom_catalog_new(root,roots,3,200);CHECK(c!=NULL);
    PlzRomScanState st;uint64_t prev=0;unsigned steps=0;
    while((st=plz_rom_catalog_step(c,1))==PLZ_ROMSCAN_ACTIVE){
        PlzRomStats stats=plz_rom_catalog_stats(c);CHECK(stats.visited<=prev+1);prev=stats.visited;CHECK(++steps<500);
    }
    CHECK(st==PLZ_ROMSCAN_DONE);PlzRomStats stats=plz_rom_catalog_stats(c);
    CHECK(stats.recognized==17);CHECK(stats.malformed==5);CHECK(stats.ambiguous==5);CHECK(stats.duplicates>20);CHECK(stats.excluded>=5);
    CHECK(plz_rom_catalog_count(c)==27);CHECK(plz_rom_catalog_find(c,nes.id)!=NULL);CHECK(plz_rom_catalog_find(c,"wrong")==NULL);plz_rom_catalog_free(c);
    c=plz_rom_catalog_new(root,NULL,0,1);CHECK(c!=NULL);while(plz_rom_catalog_step(c,3)==PLZ_ROMSCAN_ACTIVE){}
    CHECK(plz_rom_catalog_stats(c).capacity_skipped>0);CHECK(plz_rom_catalog_step(c,1)==PLZ_ROMSCAN_PARTIAL);plz_rom_catalog_free(c);
    c=plz_rom_catalog_new(root,NULL,0,100);CHECK(c);plz_rom_catalog_step(c,2);plz_rom_catalog_cancel(c);CHECK(plz_rom_catalog_step(c,10)==PLZ_ROMSCAN_CANCELLED);plz_rom_catalog_free(c);
    const char*badroot[]={"sdmc:/kaihen"};CHECK(!plz_rom_catalog_new(root,badroot,1,1));
#if defined(PLZ_HOST_RECORDING) && !defined(__SWITCH__)
    CHECK(plz_rom_backend_count()==15);
#else
    CHECK(plz_rom_backend_count()==12);
#endif
    CHECK(!plz_rom_backend_find("toronja-v0.9.37")&&!plz_rom_backend_find("sw2ps2-v1.8.2"));
    for(size_t i=0;i<plz_rom_backend_count();i++)CHECK(!plz_rom_backend_compatible(plz_rom_backend_at(i),&three_ds)&&!plz_rom_backend_compatible(plz_rom_backend_at(i),&ps2));
    CHECK(strstr(plz_rom_unavailable_reason(&three_ds),"migrate saves")&&strstr(plz_rom_unavailable_reason(&ps2),"no verified game argument"));
    CHECK(!strcmp(plz_rom_unavailable_reason(NULL),"No direct backend for this format"));
    const PlzRomBackend*backend=plz_rom_backend_find("ra-fceumm");CHECK(backend&&strlen(backend->sha256)==64);
    PlzRomLaunchPlan plan;CHECK(plz_rom_launch_plan_cancelable(root,&nes,"ra-fceumm","sdmc:/retroarch/cores/fceumm_libretro_libnx.nro",&plan,always_cancel,NULL)==PLZ_ROM_PLAN_CANCELLED);CHECK(!plan.nro[0]&&!plan.argv[0]);CHECK(plz_rom_launch_plan(root,&nes,"ra-mgba","sdmc:/retroarch/cores/mgba_libretro_libnx.nro",&plan)==PLZ_ROM_PLAN_UNSUPPORTED);
    CHECK(plz_rom_launch_plan(root,&nes,"ra-fceumm","sdmc:/retroarch/cores/fceumm_libretro_libnx.nro",&plan)==PLZ_ROM_PLAN_BACKEND_MISSING);
    dir("retroarch");dir("retroarch/cores");memset(b,0,sizeof b);memcpy(b+16,"NRO0",4);
    write_fixture("retroarch/cores/fceumm_libretro_libnx.nro",b,512,512);
    CHECK(plz_rom_launch_plan(root,&nes,"ra-fceumm","sdmc:/retroarch/cores/fceumm_libretro_libnx.nro",&plan)==PLZ_ROM_PLAN_BACKEND_CHANGED);CHECK(!plan.nro[0]&&!plan.argv[0]);
    CHECK(make_args(backend,"sdmc:/switch/Custom folder/cores/fceumm_libretro_libnx.nro",nes.path,&plan)==PLZ_ROM_PLAN_OK_EXPERIMENTAL);
    CHECK(!strcmp(plan.argv,"\"sdmc:/switch/Custom folder/cores/fceumm_libretro_libnx.nro\" \"sdmc:/roms/nes/日本/Game A.nes\""));
    CHECK(make_args(backend,"sdmc:/switch/x\".nro",nes.path,&plan)==PLZ_ROM_PLAN_INVALID);
    const PlzRomBackend*dolphin=plz_rom_backend_find("dolphin-nx2-1.2.6");
    CHECK(dolphin&&dolphin->route==PLZ_ROM_ROUTE_GAME_FLAG&&dolphin->requires_full_application&&!strcmp(dolphin->sha256,"fb6636ee3f65ae2d5f933a701f904579e021d7c0fdaeeb276eea3c1b20401671"));
    CHECK(plz_rom_backend_compatible(dolphin,&gc)&&plz_rom_backend_compatible(dolphin,&wii)&&!plz_rom_backend_compatible(dolphin,&nes)&&!plz_rom_backend_compatible(dolphin,&group));
    CHECK(!plz_rom_backend_compatible(backend,&gc));PlzRomEntry wrong=gc;strcpy(wrong.path,"sdmc:/roms/wii.gcm");wrong.system=PLZ_ROM_WII;CHECK(!plz_rom_backend_compatible(dolphin,&wrong));
    CHECK(plz_rom_backend_default_path(dolphin,false,p,sizeof p)&&!strcmp(p,"sdmc:/switch/dolphin/dolphin-nx2.nro"));
    CHECK(plz_rom_backend_default_path(dolphin,true,p,sizeof p)&&!strcmp(p,"sdmc:/switch/dolphin-nx2.nro"));
    CHECK(!path_allowed("sdmc:/switch/Dolphin/Wii/title/test.iso",false,false)&&!path_allowed("sdmc:/switch/dolphin/GC/test.gcm",false,false)&&path_allowed("sdmc:/switch/dolphin/Games/test.iso",false,false));
    CHECK(path_allowed("sdmc:/switch/dolphin/dolphin-nx2.nro",false,true)&&!path_allowed("sdmc:/switch/dolphin/Wii/dolphin-nx2.nro",false,true));
    CHECK(!path_allowed("sdmc:/switch/Toronja/nand/game.3ds",false,false)&&!path_allowed("sdmc:/switch/dekopon/sdmc/title/test.3ds",false,false));
    CHECK(!path_allowed("sdmc:/switch/sw2ps2/memcards/test.iso",false,false)&&!path_allowed("sdmc:/3DS/Checkpoint/saves/test.3ds",false,false));
    CHECK(!path_allowed("sdmc:/3ds/Checkpoint",true,false)&&path_allowed("sdmc:/3ds/CheckpointArchive/game.3ds",false,false));
    CHECK(path_allowed("sdmc:/switch/Toronja/Games/test.3ds",false,false)&&path_allowed("sdmc:/switch/dekopon/roms/test.3ds",false,false)&&path_allowed("sdmc:/switch/sw2ps2/games/test.iso",false,false));
    CHECK(plz_rom_launch_plan(root,&gc,dolphin->id,p,&plan)==PLZ_ROM_PLAN_BACKEND_MISSING&&!plan.nro[0]&&!plan.argv[0]);
    dir("switch");dir("switch/dolphin");memset(b,0,sizeof b);memcpy(b+16,"NRO0",4);write_fixture("switch/dolphin/dolphin-nx2.nro",b,512,512);
    dir("switch/sw2ps2");dir("switch/sw2ps2/memcards");dir("switch/sw2ps2/games");
    iso("switch/sw2ps2/memcards/private.iso",2,false);iso("switch/sw2ps2/games/visible.iso",2,false);
    PlzRomEntry hidden,visible=probe("sdmc:/switch/sw2ps2/games/visible.iso",PLZ_ROM_PS2,PLZ_ROM_RECOGNIZED);
    CHECK(!plz_rom_probe(root,"sdmc:/switch/sw2ps2/memcards/private.iso",&hidden));
    const char*provider_root[]={"sdmc:/switch/sw2ps2"};c=plz_rom_catalog_new(root,provider_root,1,16);CHECK(c);
    while(plz_rom_catalog_step(c,2)==PLZ_ROMSCAN_ACTIVE){}
    CHECK(plz_rom_catalog_count(c)==1&&plz_rom_catalog_find(c,visible.id)&&plz_rom_catalog_stats(c).excluded>=1);
    plz_rom_catalog_free(c);
    CHECK(plz_rom_launch_plan(root,&gc,dolphin->id,"sdmc:/switch/dolphin/dolphin-nx2.nro",&plan)==PLZ_ROM_PLAN_BACKEND_CHANGED&&!plan.nro[0]&&!plan.argv[0]);
    CHECK(plz_rom_launch_plan(root,&gc,dolphin->id,"sdmc:/switch/dolphin/dolphin.nro",&plan)==PLZ_ROM_PLAN_INVALID);
    CHECK(make_args(dolphin,"sdmc:/switch/dolphin/dolphin-nx2.nro","sdmc:/roms/Some Game.gcm",&plan)==PLZ_ROM_PLAN_OK_EXPERIMENTAL&&plan.requires_full_application);
    CHECK(!strcmp(plan.argv,"\"sdmc:/switch/dolphin/dolphin-nx2.nro\" --game \"sdmc:/roms/Some Game.gcm\""));
    const PlzRomBackend*ppsspp=plz_rom_backend_find("ppsspp-nx2-1.2.3");
    CHECK(ppsspp&&ppsspp->route==PLZ_ROM_ROUTE_POSITIONAL&&ppsspp->requires_full_application&&!strcmp(ppsspp->sha256,"ea9d4a913e3cb0191241ae3921b42863a3b3a4f05a68993ecb02e935e8995f81"));
    CHECK(plz_rom_backend_compatible(ppsspp,&psp)&&!plz_rom_backend_compatible(ppsspp,&gc)&&!plz_rom_backend_compatible(dolphin,&psp));
    wrong=psp;strcpy(wrong.path,"sdmc:/roms/game.cso");CHECK(!plz_rom_backend_compatible(ppsspp,&wrong));
    CHECK(plz_rom_backend_default_path(ppsspp,false,p,sizeof p)&&!strcmp(p,"sdmc:/switch/ppsspp-nx/PPSSPP-NX2.nro"));
    CHECK(plz_rom_backend_default_path(ppsspp,true,p,sizeof p)&&!strcmp(p,"sdmc:/switch/PPSSPP-NX2.nro"));
    CHECK(!path_allowed("sdmc:/switch/PPSSPP-NX/PSP/SAVEDATA/game.iso",false,false)&&!path_allowed("sdmc:/switch/ppsspp-nx/PSP/test.iso",false,false));
    CHECK(path_allowed("sdmc:/switch/ppsspp-nx/Games/test.iso",false,false)&&path_allowed("sdmc:/switch/ppsspp-nx/PPSSPP-NX2.nro",false,true)&&!path_allowed("sdmc:/switch/ppsspp-nx/PSP/PPSSPP-NX2.nro",false,true));
    CHECK(plz_rom_launch_plan(root,&psp,ppsspp->id,p,&plan)==PLZ_ROM_PLAN_BACKEND_MISSING&&!plan.nro[0]&&!plan.argv[0]);
    dir("switch/ppsspp-nx");write_fixture("switch/ppsspp-nx/PPSSPP-NX2.nro",b,512,512);
    CHECK(plz_rom_launch_plan(root,&psp,ppsspp->id,"sdmc:/switch/ppsspp-nx/PPSSPP-NX2.nro",&plan)==PLZ_ROM_PLAN_BACKEND_CHANGED&&!plan.nro[0]&&!plan.argv[0]);
    CHECK(plz_rom_launch_plan(root,&psp,ppsspp->id,"sdmc:/switch/ppsspp-nx/PPSSPP.nro",&plan)==PLZ_ROM_PLAN_INVALID);
    CHECK(make_args(ppsspp,"sdmc:/switch/ppsspp-nx/PPSSPP-NX2.nro","sdmc:/roms/Some PSP.iso",&plan)==PLZ_ROM_PLAN_OK_EXPERIMENTAL&&plan.requires_full_application);
    CHECK(!strcmp(plan.argv,"\"sdmc:/switch/ppsspp-nx/PPSSPP-NX2.nro\" \"sdmc:/roms/Some PSP.iso\""));
#if defined(PLZ_HOST_RECORDING) && !defined(__SWITCH__)
    memset(b,0,sizeof b);memcpy(b+16,"NRO0",4);putle(b+24,512);
    write_fixture("switch/dolphin/plz_test_dolphin.nro",b,512,512);
    const char*fixture="sdmc:/switch/dolphin/plz_test_dolphin.nro";
    CHECK(plz_rom_launch_plan(root,&gc,"host-dolphin-fixture",fixture,&plan)==PLZ_ROM_PLAN_OK_EXPERIMENTAL&&plan.requires_full_application);
    CHECK(!strcmp(plan.argv,"\"sdmc:/switch/dolphin/plz_test_dolphin.nro\" --game \"sdmc:/roms/test.gcm\""));
    write_fixture("switch/ppsspp-nx/plz_test_psp.nro",b,512,512);
    const char*psp_fixture="sdmc:/switch/ppsspp-nx/plz_test_psp.nro";
    CHECK(plz_rom_launch_plan(root,&psp,"host-ppsspp-fixture",psp_fixture,&plan)==PLZ_ROM_PLAN_OK_EXPERIMENTAL&&plan.requires_full_application);
    CHECK(!strcmp(plan.argv,"\"sdmc:/switch/ppsspp-nx/plz_test_psp.nro\" \"sdmc:/roms/test-psp.iso\""));
    Mutation psp_mutation={0,"roms/test-psp.iso"};
    CHECK(plz_rom_launch_plan_cancelable(root,&psp,"host-ppsspp-fixture",psp_fixture,&plan,mutate_during_hash,&psp_mutation)==PLZ_ROM_PLAN_CONTENT_CHANGED);
    CHECK(!plan.nro[0]&&!plan.argv[0]&&psp_mutation.calls>=3);
    Mutation mutation={0,"roms/test.gcm"};
    CHECK(plz_rom_launch_plan_cancelable(root,&gc,"host-dolphin-fixture",fixture,&plan,mutate_during_hash,&mutation)==PLZ_ROM_PLAN_CONTENT_CHANGED);
    CHECK(!plan.nro[0]&&!plan.argv[0]&&mutation.calls>=3);
#endif
    memset(b,0,sizeof b);write_fixture("roms/nes/日本/Game A.nes",b,16,16);
    CHECK(plz_rom_launch_plan(root,&nes,"ra-fceumm","sdmc:/retroarch/cores/fceumm_libretro_libnx.nro",&plan)==PLZ_ROM_PLAN_CONTENT_CHANGED);
    dir("plz-config");host("plz-config",p);
    PlzRomPreferences*prefs=plz_rom_preferences_new(),*loaded=plz_rom_preferences_new();CHECK(prefs&&loaded);
    CHECK(plz_rom_preferences_load(prefs,p)==PLZ_ROM_PREF_MISSING);
    CHECK(plz_rom_preference_favourite(prefs,nes.id,true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference_pin(prefs,nes.id,true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference_associate(prefs,&nes,"ra-fceumm","sdmc:/retroarch/cores/fceumm_libretro_libnx.nro",false)==PLZ_ROM_PREF_CANCELLED);
    CHECK(!plz_rom_preference(prefs,nes.id)->backend_id[0]);
    CHECK(plz_rom_preference_associate(prefs,&nes,"ra-fceumm","sdmc:/retroarch/cores/fceumm_libretro_libnx.nro",true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preferences_save(prefs,p)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preferences_load(loaded,p)==PLZ_ROM_PREF_OK);const PlzRomPreference*v=plz_rom_preference(loaded,nes.id);
    CHECK(v&&v->favourite&&v->pinned&&!strcmp(v->backend_id,"ra-fceumm"));
    CHECK(plz_rom_preference_console(loaded)==PLZ_ROM_UNKNOWN); /* v1 accepted */
    CHECK(plz_rom_preference_remember_console(prefs,PLZ_ROM_NES)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference_remember_console(prefs,PLZ_ROM_SYSTEM_COUNT)==PLZ_ROM_PREF_INVALID);
    PlzRomPreferences*clone=plz_rom_preferences_clone(prefs);CHECK(clone&&plz_rom_preference_console(clone)==PLZ_ROM_NES);CHECK(plz_rom_preferences_save(clone,p)==PLZ_ROM_PREF_OK);plz_rom_preferences_free(clone);
    CHECK(plz_rom_preferences_load(loaded,p)==PLZ_ROM_PREF_OK&&plz_rom_preference_console(loaded)==PLZ_ROM_NES);
    v=plz_rom_preference(loaded,nes.id);CHECK(v&&v->favourite&&v->pinned&&!strcmp(v->backend_id,"ra-fceumm"));
    CHECK(plz_rom_preference_remember_console(prefs,PLZ_ROM_UNKNOWN)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference_unlink(prefs,nes.id,true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference(prefs,nes.id)->favourite&&plz_rom_preference(prefs,nes.id)->pinned);
    CHECK(plz_rom_preferences_save(prefs,p)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preferences_load(loaded,p)==PLZ_ROM_PREF_OK);CHECK(!plz_rom_preference(loaded,nes.id)->backend_id[0]);
    host("plz-config/rom-preferences.bin",dest);FILE*corrupt=fopen(dest,"wb");CHECK(corrupt&&fwrite("BAD",1,3,corrupt)==3&&fclose(corrupt)==0);
    CHECK(plz_rom_preferences_load(loaded,p)==PLZ_ROM_PREF_BACKUP);CHECK(plz_rom_preference(loaded,nes.id)->backend_id[0]);CHECK(plz_rom_preference_console(loaded)==PLZ_ROM_NES);
    CHECK(plz_rom_preferences_save(loaded,p)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference_favourite(prefs,nes.id,false)==PLZ_ROM_PREF_OK);CHECK(plz_rom_preference_pin(prefs,nes.id,false)==PLZ_ROM_PREF_OK);CHECK(plz_rom_preference(prefs,nes.id)==NULL);
    CHECK(plz_rom_preference_pin_console(loaded,PLZ_ROM_UNKNOWN,true)==PLZ_ROM_PREF_INVALID);
    CHECK(plz_rom_preference_pin_console(loaded,PLZ_ROM_SYSTEM_COUNT,true)==PLZ_ROM_PREF_INVALID);
    CHECK(plz_rom_preference_pin_console(loaded,PLZ_ROM_SNES,true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preference_pin_console(loaded,PLZ_ROM_WII,true)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preferences_save(loaded,p)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preferences_load(prefs,p)==PLZ_ROM_PREF_OK&&plz_rom_preference_console(prefs)==PLZ_ROM_NES);
    CHECK(plz_rom_preference_console_pinned(prefs,PLZ_ROM_SNES)&&plz_rom_preference_console_pinned(prefs,PLZ_ROM_WII)&&!plz_rom_preference_console_pinned(prefs,PLZ_ROM_NES));
    v=plz_rom_preference(prefs,nes.id);CHECK(v&&v->favourite&&v->pinned&&!strcmp(v->backend_id,"ra-fceumm"));
    clone=plz_rom_preferences_clone(prefs);CHECK(clone&&plz_rom_preference_console_pinned(clone,PLZ_ROM_SNES)&&plz_rom_preference_console_pinned(clone,PLZ_ROM_WII));plz_rom_preferences_free(clone);
    /* Rewrite a valid digest over an invalid reserved bit; parser must
     * reject even a checksummed malformed pin set, independently of digest. */
    unsigned char malformed[12+1+4+PREF_RECORD+32];FILE*bad=fopen(dest,"rb");CHECK(bad&&fread(malformed,1,sizeof malformed,bad)==sizeof malformed&&fclose(bad)==0);
    CHECK(!memcmp(malformed,PREF_MAGIC,8));malformed[13]|=1;PlzSha256 invalid_hash;plz_sha256_init(&invalid_hash);plz_sha256_update(&invalid_hash,malformed,sizeof malformed-32);plz_sha256_final(&invalid_hash,malformed+sizeof malformed-32);
    char invalid[ROM_HOST_CAP];host("plz-config/invalid.tmp",invalid);bad=fopen(invalid,"wb");CHECK(bad&&fwrite(malformed,1,sizeof malformed,bad)==sizeof malformed&&fclose(bad)==0);CHECK(pref_validate(invalid)==PLZ_REPLACE_INVALID);
    CHECK(plz_rom_preference_pin_console(prefs,PLZ_ROM_SNES,false)==PLZ_ROM_PREF_OK);CHECK(plz_rom_preference_console_pinned(prefs,PLZ_ROM_WII));
    CHECK(plz_rom_preference_pin_console(prefs,PLZ_ROM_WII,false)==PLZ_ROM_PREF_OK);
    CHECK(plz_rom_preferences_save(prefs,p)==PLZ_ROM_PREF_OK);CHECK(plz_rom_preferences_load(loaded,p)==PLZ_ROM_PREF_OK&&plz_rom_preference_console(loaded)==PLZ_ROM_NES&&!plz_rom_preference_console_pinned(loaded,PLZ_ROM_WII));
    v=plz_rom_preference(loaded,nes.id);CHECK(v&&v->favourite&&v->pinned);
    plz_rom_preferences_free(prefs);plz_rom_preferences_free(loaded);
    printf("ROM catalog: %u checks, %llu recognized, %llu ambiguous, %llu malformed, %llu duplicate visits\n",checks,(unsigned long long)stats.recognized,(unsigned long long)stats.ambiguous,(unsigned long long)stats.malformed,(unsigned long long)stats.duplicates);
    return 0;
}
