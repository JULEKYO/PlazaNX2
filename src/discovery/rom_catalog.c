/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "rom_catalog.h"
#include "sha256.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROM_HOST_CAP 4096
#define ROM_ENTRY_MAX 32768
#define BIT(s) (UINT64_C(1) << (s))

static unsigned char fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+32):c;}
static bool eq_n(const char*a,size_t n,const char*b){size_t m=strlen(b);if(n!=m)return false;for(size_t i=0;i<n;i++)if(fold((unsigned char)a[i])!=fold((unsigned char)b[i]))return false;return true;}
static bool eq(const char*a,const char*b){return eq_n(a,strlen(a),b);}
static const char* extension(const char*p){const char*s=strrchr(p,'/');const char*d=strrchr(s?s+1:p,'.');return d?d+1:"";}
static bool protected_part(const char*p,size_t n,bool first){
    static const char*private_parts[]={"save","saves","savedata","save_data","savestates","states","profiles","profile","config","cache","logs","backup","backups","contents","romfs","exefs","system","bin","lib","preload","plugins","patches","staging","tmp","temp","bios","firmware","assets","cores","database","screenshots","thumbnails","settings","playlists","savestates"};
    static const char*system_roots[]={"nintendo","emuMMC","atmosphere","bootloader","kaihen","exosphere","sept","nx2-brerun","nx2-relink","iz2s","nx2"};
    for(size_t i=0;i<sizeof private_parts/sizeof *private_parts;i++)if(eq_n(p,n,private_parts[i]))return true;
    if(first)for(size_t i=0;i<sizeof system_roots/sizeof *system_roots;i++)if(eq_n(p,n,system_roots[i]))return true;
    return n>=9&&eq_n(p+n-9,9,".nxbrerun");
}
static bool path_allowed(const char *p,bool root_allowed,bool backend){
    if(!p||strnlen(p,PLZ_ROM_PATH_CAP)>=PLZ_ROM_PATH_CAP||strncmp(p,"sdmc:/",6))return false;
    p+=6;if(!*p)return root_allowed;
    /* Known standalone emulator data trees contain emulated NAND, memory cards,
       states and settings. Traverse only explicitly named ROM libraries; allow a
       provider's NRO at its own root for exact backend verification, not ROM scan. */
    static const char*emulator_dirs[]={"switch/dolphin/","switch/ppsspp-nx/","switch/toronja/","switch/dekopon/","switch/sw2ps2/"};
    size_t plen=strlen(p);
    for(size_t i=0;i<sizeof emulator_dirs/sizeof *emulator_dirs;i++){
        size_t prefix=strlen(emulator_dirs[i]);if(plen<=prefix||!eq_n(p,prefix,emulator_dirs[i]))continue;
        const char*child=p+prefix;const char*slash=strchr(child,'/');size_t len=slash?(size_t)(slash-child):strlen(child);
        if(!eq_n(child,len,"roms")&&!eq_n(child,len,"games")&&!(backend&&!slash))return false;
        break;
    }
    /* Toronja's documented Checkpoint-compatible backup tree is not a library. */
    const char*cp="3ds/Checkpoint";size_t cp_len=strlen(cp);
    if(plen>=cp_len&&eq_n(p,cp_len,cp)&&(!p[cp_len]||p[cp_len]=='/'))return false;
    bool first=true;while(*p){const char*s=strchr(p,'/');size_t n=s?(size_t)(s-p):strlen(p);
        if(!n||p[0]=='.'||p[n-1]==' '||p[n-1]=='.')return false;
        for(size_t i=0;i<n;i++){unsigned char c=(unsigned char)p[i];if(c<32||c==127||c=='\\'||c==':'||c=='"'||c=='<'||c=='>'||c=='|'||c=='?'||c=='*')return false;}
        if(protected_part(p,n,first)&&!(backend&&eq_n(p,n,"cores")))return false;
        first=false;if(!s)return true;p=s+1;if(!*p)return false;
    }
    return false;
}
static bool host_path(const char*root,const char*canonical,char out[ROM_HOST_CAP],bool backend){
    if(!root||!path_allowed(canonical,true,backend))return false;
    size_t r=strnlen(root,ROM_HOST_CAP);if(!r||r>=ROM_HOST_CAP)return false;
    int n=snprintf(out,ROM_HOST_CAP,"%s%s%s",root,root[r-1]=='/'?"":"/",canonical+6);
    return n>=0&&(size_t)n<ROM_HOST_CAP;
}
/* Do not follow symlink components, including scanner roots. Trusted mount
 * root itself may be sdmc:/ on console, where ordinary FAT paths have none. */
static bool safe_stat(const char*root,const char*canonical,struct stat*out,bool backend){
    char path[ROM_HOST_CAP];
    if(!host_path(root,canonical,path,backend))return false;
    size_t r=strlen(root);while(r>1&&root[r-1]=='/')r--;
    struct stat s;
    char base[ROM_HOST_CAP];if(r>=sizeof base)return false;
    memcpy(base,root,r);base[r]=0;
    /* Preserve mount syntax sdmc:/, not sdmc:. */
    if(r>0&&base[r-1]==':'&&root[r]=='/') {base[r++]='/';base[r]=0;}
    if(lstat(base,&s)!=0||!S_ISDIR(s.st_mode)||S_ISLNK(s.st_mode))return false;
    if(!canonical[6]){*out=s;return true;}
    size_t n=strlen(path);
    for(size_t i=r;i<n;i++)if(path[i]=='/'&&i>r){path[i]=0;int q=lstat(path,&s);path[i]='/';
        if(q||!S_ISDIR(s.st_mode)||S_ISLNK(s.st_mode))return false;}
    if(lstat(path,&s)||S_ISLNK(s.st_mode))return false;
    *out=s;return true;
}
static FILE* safe_open(const char*root,const char*canonical,struct stat*out,bool backend){
    char path[ROM_HOST_CAP];struct stat before,after;
    if(!host_path(root,canonical,path,backend)||!safe_stat(root,canonical,&before,backend)||!S_ISREG(before.st_mode)||before.st_size<0)return NULL;
    int flags=O_RDONLY;
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
#ifdef O_NONBLOCK
    flags|=O_NONBLOCK;
#endif
    int fd=open(path,flags);if(fd<0)return NULL;
    if(fstat(fd,&after)||!S_ISREG(after.st_mode)||before.st_dev!=after.st_dev||before.st_ino!=after.st_ino||before.st_size!=after.st_size||before.st_mtime!=after.st_mtime){close(fd);return NULL;}
    FILE*f=fdopen(fd,"rb");if(!f){close(fd);return NULL;}*out=after;return f;
}
static bool read_at(FILE*f,uint64_t size,uint64_t off,unsigned char*b,size_t n){
    if(off>size||n>size-off||off>(uint64_t)INT64_MAX||(uint64_t)(off_t)off!=off)return false;
    return fseeko(f,(off_t)off,SEEK_SET)==0&&fread(b,1,n,f)==n;
}
static uint16_t le16(const unsigned char*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t le32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint32_t be32(const unsigned char*p){return (uint32_t)p[3]|((uint32_t)p[2]<<8)|((uint32_t)p[1]<<16)|((uint32_t)p[0]<<24);}
static bool code(const unsigned char*p,size_t n){for(size_t i=0;i<n;i++)if(!((p[i]>='A'&&p[i]<='Z')||(p[i]>='0'&&p[i]<='9')))return false;return true;}
static bool title_plausible(const unsigned char*p,size_t n){size_t printable=0;for(size_t i=0;i<n;i++)if(p[i]>=32&&p[i]<127)printable++;return printable>=n/2;}
static uint16_t crc16(const unsigned char*p,size_t n){uint16_t c=0xffff;for(size_t i=0;i<n;i++){c^=p[i];for(unsigned j=0;j<8;j++)c=(uint16_t)((c>>1)^((c&1)?0xa001:0));}return c;}
static bool candidate(const char*ext){
    static const char*x[]={"nes","sfc","smc","fig","swc","z64","n64","v64","gb","gbc","gba","nds","dsi","3ds","cci","cia","md","gen","smd","sms","gg","a26","bin","iso","img","cue","chd","pbp","cso","rvz","wbfs","gcm","zip","7z","m3u"};
    for(size_t i=0;i<sizeof x/sizeof *x;i++)if(eq(ext,x[i]))return true;
    return false;
}
static bool snes_header(FILE*f,uint64_t size,uint64_t base){
    unsigned char b[64];if(!read_at(f,size,base,b,sizeof b))return false;
    uint16_t complement=le16(b+0x1c),sum=le16(b+0x1e),reset=le16(b+0x3c);
    unsigned map=b[0x15]&0x0f;
    return (uint16_t)(sum^complement)==0xffff&&sum&&sum!=0xffff&&
           (map==0||map==1||map==2||map==3||map==5||map==10)&&
           (b[0x15]&0x20)&&reset>=0x8000&&title_plausible(b,21);
}
/* ISO 9660 bounded directory walk: both endian copies and file bounds
 * must agree. Read only the primary volume, root and specific metadata. */
typedef struct {uint32_t block,bytes;bool directory;} IsoFile;
static bool iso_record(const unsigned char*r,size_t len,uint64_t image,IsoFile*out){
    if(len<34||r[0]<34||r[0]>len||r[1]||r[32]>r[0]-33)return false;
    uint32_t block=le32(r+2),bytes=le32(r+10);
    if(block!=be32(r+6)||bytes!=be32(r+14)||r[26]||r[27]||(r[25]&0x80)||
       (uint64_t)block*2048>image||bytes>image-(uint64_t)block*2048)return false;
    *out=(IsoFile){block,bytes,(r[25]&2)!=0};return true;
}
static bool iso_find(FILE*f,uint64_t image,const IsoFile*dir,const char*name,IsoFile*out){
    if(!dir->directory||!dir->bytes||dir->bytes>65536)return false;
    unsigned char sector[2048];
    for(uint32_t pos=0;pos<dir->bytes;pos+=2048){
        size_t n=dir->bytes-pos;if(n>2048)n=2048;
        if(!read_at(f,image,(uint64_t)dir->block*2048+pos,sector,n))return false;
        size_t i=0;while(i<n&&sector[i]){
            unsigned len=sector[i];IsoFile candidate;
            if(len>n-i||!iso_record(sector+i,len,image,&candidate))return false;
            const unsigned char*p=sector+i+33;size_t k=sector[i+32];
            if(k>=2&&p[k-2]==';'&&p[k-1]=='1')k-=2;
            if(eq_n((const char*)p,k,name)){*out=candidate;return true;}
            i+=len;
        }
    }
    return false;
}
static PlzRomSystem iso_system(FILE*f,uint64_t size){
    unsigned char pvd[2048],buf[1024];
    if(!read_at(f,size,16*UINT64_C(2048),pvd,sizeof pvd)||pvd[0]!=1||memcmp(pvd+1,"CD001",5)||pvd[6]!=1||
       le16(pvd+128)!=2048||pvd[130]!=8||pvd[131]!=0)return PLZ_ROM_UNKNOWN;
    uint32_t blocks=le32(pvd+80);
    if(blocks!=be32(pvd+84)||blocks<17||(uint64_t)blocks*2048>size)return PLZ_ROM_UNKNOWN;
    uint64_t image=(uint64_t)blocks*2048;
    IsoFile root,dir,metadata,cnf;
    if(!iso_record(pvd+156,sizeof pvd-156,image,&root)||!root.directory)return PLZ_ROM_UNKNOWN;
    if(iso_find(f,image,&root,"PSP_GAME",&dir)&&dir.directory&&
       iso_find(f,image,&dir,"PARAM.SFO",&metadata)&&!metadata.directory&&metadata.bytes>=20&&
       read_at(f,image,(uint64_t)metadata.block*2048,buf,20)&&!memcmp(buf,"\0PSF",4)){
        uint32_t keys=le32(buf+8),values=le32(buf+12),count=le32(buf+16);
        if(count>0&&count<=128&&keys>=20+count*16&&values>=keys&&values<metadata.bytes)return PLZ_ROM_PSP;
    }
    if(iso_find(f,image,&root,"SYSTEM.CNF",&cnf)&&!cnf.directory&&cnf.bytes>0&&cnf.bytes<sizeof buf&&
       read_at(f,image,(uint64_t)cnf.block*2048,buf,cnf.bytes)){
        size_t pos=0;bool ps1=false,ps2=false;
        while(pos<cnf.bytes){
            size_t end=pos;while(end<cnf.bytes&&buf[end]!='\r'&&buf[end]!='\n')end++;
            size_t start=pos;while(start<end&&(buf[start]==' '||buf[start]=='\t'))start++;
            size_t key=start;while(key<end&&buf[key]!='='&&buf[key]!=' '&&buf[key]!='\t')key++;
            size_t val=key;while(val<end&&(buf[val]==' '||buf[val]=='\t'))val++;
            if(val<end&&buf[val]=='='){val++;while(val<end&&(buf[val]==' '||buf[val]=='\t'))val++;
                if(eq_n((const char*)buf+start,key-start,"BOOT")&&end-val>7&&eq_n((const char*)buf+val,7,"cdrom:\\"))ps1=true;
                if(eq_n((const char*)buf+start,key-start,"BOOT2")&&end-val>8&&eq_n((const char*)buf+val,8,"cdrom0:\\"))ps2=true;}
            pos=end+1;
        }
        if(ps1!=ps2)return ps2?PLZ_ROM_PS2:PLZ_ROM_PS1;
    }
    return PLZ_ROM_UNKNOWN;
}
static PlzRomStatus identify(FILE*f,uint64_t size,const char*ext,PlzRomSystem*out){
    unsigned char b[512]={0};size_t n=size<sizeof b?(size_t)size:sizeof b;
    *out=PLZ_ROM_UNKNOWN;if(!n||!read_at(f,size,0,b,n))return size?PLZ_ROM_UNREADABLE:PLZ_ROM_MALFORMED;
    if(n>=16&&!memcmp(b,"NES\x1a",4)){
        uint64_t prg=b[4],chr=b[5];
        if((b[7]&0x0c)==8){unsigned h=b[9]&15,j=b[9]>>4;if(h==15||j==15)return PLZ_ROM_AMBIGUOUS;prg|=(uint64_t)h<<8;chr|=(uint64_t)j<<8;}
        if(!prg||size<16+((b[6]&4)?512:0)+prg*16384+chr*8192)return PLZ_ROM_MALFORMED;
        *out=PLZ_ROM_NES;return PLZ_ROM_RECOGNIZED;
    }
    if(n>=64&&(be32(b)==0x80371240u||be32(b)==0x37804012u||be32(b)==0x40123780u)){
        if(size<4096||size%4)return PLZ_ROM_MALFORMED;
        *out=PLZ_ROM_N64;return PLZ_ROM_RECOGNIZED;
    }
    if(eq(ext,"gb")||eq(ext,"gbc")){
        if(n<0x150)return PLZ_ROM_MALFORMED;
        unsigned char checksum=0;for(size_t i=0x134;i<=0x14c;i++)checksum=(unsigned char)(checksum-b[i]-1);
        uint64_t expected=b[0x148]<=8?UINT64_C(32768)<<b[0x148]:b[0x148]==0x52?72*UINT64_C(16384):b[0x148]==0x53?80*UINT64_C(16384):b[0x148]==0x54?96*UINT64_C(16384):0;
        if(!expected||expected!=size||checksum!=b[0x14d]||!title_plausible(b+0x134,11))return PLZ_ROM_MALFORMED;
        *out=(b[0x143]&0x80)?PLZ_ROM_GBC:PLZ_ROM_GB;return PLZ_ROM_RECOGNIZED;
    }
    if(eq(ext,"gba")){
        if(n<0xc0||b[0xb2]!=0x96||!code(b+0xac,4)||!title_plausible(b+0xa0,12)||size>32*UINT64_C(1024)*1024)return PLZ_ROM_MALFORMED;
        unsigned char check=0;for(size_t i=0xa0;i<=0xbc;i++)check=(unsigned char)(check-b[i]);check=(unsigned char)(check-0x19);
        if(check!=b[0xbd])return PLZ_ROM_MALFORMED;
        *out=PLZ_ROM_GBA;return PLZ_ROM_RECOGNIZED;
    }
    if(eq(ext,"nds")||eq(ext,"dsi")){
        if(n<0x160||!code(b+12,4)||!title_plausible(b,12)||crc16(b,0x15e)!=le16(b+0x15e))return PLZ_ROM_MALFORMED;
        uint64_t a=le32(b+0x20),as=le32(b+0x2c),z=le32(b+0x30),zs=le32(b+0x3c);
        if(a<0x200||z<0x200||!as||!zs||a>size||as>size-a||z>size||zs>size-z)return PLZ_ROM_MALFORMED;
        if(b[0x12]!=0)return PLZ_ROM_AMBIGUOUS; /* DSi variant not assumed */
        *out=PLZ_ROM_NDS;return PLZ_ROM_RECOGNIZED;
    }
    if(eq(ext,"3ds")||eq(ext,"cci")){
        if(n<0x120||memcmp(b+0x100,"NCSD",4)||size<512)return PLZ_ROM_MALFORMED;
        uint32_t units=le32(b+0x104);uint32_t part=le32(b+0x120),part_size=le32(b+0x124);
        if(n<0x128||!units||!part||!part_size||(uint64_t)part+part_size>units||((uint64_t)part+part_size)*512>size)return PLZ_ROM_MALFORMED;
        *out=PLZ_ROM_3DS;return PLZ_ROM_RECOGNIZED;
    }
    if(eq(ext,"sfc")||eq(ext,"smc")||eq(ext,"fig")||eq(ext,"swc")){
        if(size>=32768){static const uint64_t offsets[]={0x7fc0,0xffc0,0x40ffc0};
            for(size_t i=0;i<sizeof offsets/sizeof *offsets;i++)if(snes_header(f,size,offsets[i])||snes_header(f,size,offsets[i]+512)){*out=PLZ_ROM_SNES;return PLZ_ROM_RECOGNIZED;}}
        return PLZ_ROM_AMBIGUOUS;
    }
    if(n>=0x1a8&&!memcmp(b+0x100,"SEGA",4)&&(eq(ext,"bin")||eq(ext,"md")||eq(ext,"gen")||eq(ext,"smd"))){
        uint32_t start=be32(b+0x1a0),end=be32(b+0x1a4);
        if(end<start||((uint64_t)end-start+1)>size||size<512)return PLZ_ROM_MALFORMED;
        *out=PLZ_ROM_GENESIS;return PLZ_ROM_RECOGNIZED;
    }
    if(eq(ext,"sms")||eq(ext,"gg")||eq(ext,"bin")){
        const uint64_t offsets[]={0x1ff0,0x3ff0,0x7ff0};unsigned headers=0;PlzRomSystem found=PLZ_ROM_UNKNOWN;
        for(size_t i=0;i<3;i++){unsigned char h[16];if(read_at(f,size,offsets[i],h,16)&&!memcmp(h,"TMR SEGA",8)){
            unsigned region=h[15]>>4;PlzRomSystem sys=region==3||region==4?PLZ_ROM_SMS:region>=5&&region<=7?PLZ_ROM_GG:PLZ_ROM_UNKNOWN;
            if(sys!=PLZ_ROM_UNKNOWN){if(headers&&found!=sys)return PLZ_ROM_AMBIGUOUS;found=sys;headers++;}}}
        if(headers){*out=found;return PLZ_ROM_RECOGNIZED;}
    }
    if(n>=0x20&&code(b,6)&&(eq(ext,"iso")||eq(ext,"gcm"))){
        if(be32(b+0x18)==0x5d1c9ea3u){if(size<0x50000)return PLZ_ROM_MALFORMED;*out=PLZ_ROM_WII;return PLZ_ROM_RECOGNIZED;}
        if(be32(b+0x1c)==0xc2339f3du){if(size<0x440)return PLZ_ROM_MALFORMED;*out=PLZ_ROM_GAMECUBE;return PLZ_ROM_RECOGNIZED;}
    }
    if(eq(ext,"iso")||eq(ext,"bin")||eq(ext,"img")){
        PlzRomSystem sys=iso_system(f,size);
        if(sys!=PLZ_ROM_UNKNOWN){*out=sys;return PLZ_ROM_RECOGNIZED;}
    }
    /* No generic ISO/BIN/ZIP or headerless Atari classification. Archive,
     * disc cue and compressed formats require format-specific validated readers. */
    if(eq(ext,"nes")||eq(ext,"z64")||eq(ext,"n64")||eq(ext,"v64"))return PLZ_ROM_MALFORMED;
    return PLZ_ROM_AMBIGUOUS;
}
static void hex_digest(const unsigned char b[32],char out[65]){static const char a[]="0123456789abcdef";for(size_t i=0;i<32;i++){out[2*i]=a[b[i]>>4];out[2*i+1]=a[b[i]&15];}out[64]=0;}
static void identity(const char*p,char out[65]){PlzSha256 h;unsigned char d[32];plz_sha256_init(&h);for(;*p;p++){unsigned char c=fold((unsigned char)*p);plz_sha256_update(&h,&c,1);}plz_sha256_final(&h,d);hex_digest(d,out);}
static void display_name(const char*p,char*out,size_t cap){
    const char*s=strrchr(p,'/');s=s?s+1:p;
    const char*d=strrchr(s,'.');size_t n=d?(size_t)(d-s):strlen(s);
    if(n>=cap){n=cap-1;while(n&&((unsigned char)s[n]&0xc0)==0x80)n--;}
    if(!n){snprintf(out,cap,"Unnamed ROM");return;}memcpy(out,s,n);out[n]=0;
}
/* Validate ZIP directory metadata without extracting or trusting extensions.
 * ZIP64, encryption, oversized archives, nonregular members and inconsistent
 * local headers are not supported. Contents remain unidentified. */
static bool zip_member_path(const unsigned char*p,size_t n){
    if(!n||n>768||p[0]=='/'||p[0]=='\\')return false;
    size_t start=0;
    for(size_t i=0;i<=n;i++){
        unsigned char c=i<n?p[i]:'/';
        if(i<n&&(c==0||c<32||c==127||c=='\\'||c==':'||c=='"'||c=='?'||c=='*'||c=='|'||c=='<'||c=='>'))return false;
        if(c=='/'){
            size_t len=i-start;if(!len){if(i==n&&i>0&&p[i-1]=='/')break;return false;}
            if((len==1&&p[start]=='.')||(len==2&&p[start]=='.'&&p[start+1]=='.')||p[i-1]==' '||p[i-1]=='.')return false;
            start=i+1;
        }
    }
    return true;
}
static bool zip_directory(FILE*f,uint64_t size,unsigned*members){
    *members=0;if(size<22)return false;
    size_t tail=size<65557?(size_t)size:65557;
    unsigned char *b=malloc(tail);if(!b)return false;
    bool ok=read_at(f,size,size-tail,b,tail);size_t pos=0;bool found=false;
    if(ok)for(size_t i=tail-22;;i--){if(le32(b+i)==0x06054b50u&&i+22+le16(b+i+20)==tail){pos=i;found=true;break;}if(!i)break;}
    if(!ok||!found){free(b);return false;}
    unsigned count=le16(b+pos+10);
    uint64_t cd=le32(b+pos+16),cd_len=le32(b+pos+12);
    if(le16(b+pos+4)||le16(b+pos+6)||le16(b+pos+8)!=count||count>256||cd_len>1024*1024||cd+cd_len!=size-tail+pos){free(b);return false;}
    free(b);
    char (*names)[769]=calloc(count?count:1,sizeof *names);if(!names)return false;
    unsigned char h[46],local[30],name[768],local_name[768];uint64_t cursor=cd,total_uncompressed=0,starts[256],ends[256];ok=true;
    for(unsigned i=0;ok&&i<count;i++){
        if(cursor>cd+cd_len||46>cd+cd_len-cursor||!read_at(f,size,cursor,h,46)||le32(h)!=0x02014b50u){ok=false;break;}
        unsigned flags=le16(h+8),method=le16(h+10),len=le16(h+28),extra=le16(h+30),comment=le16(h+32);
        uint64_t packed=le32(h+20),unpacked=le32(h+24),off=le32(h+42);
        if(!len||len>sizeof name||(flags&~0x0808u)||(method!=0&&method!=8)||le16(h+34)||
           packed==UINT32_MAX||unpacked==UINT32_MAX||off==UINT32_MAX||unpacked>512*UINT64_C(1024)*1024||
           (method==0&&packed!=unpacked)||46u+len+extra+comment>cd+cd_len-cursor||
           !read_at(f,size,cursor+46,name,len)||!zip_member_path(name,len)){ok=false;break;}
        unsigned mode=le32(h+38)>>16;unsigned filetype=mode&0170000u;
        bool directory=name[len-1]=='/';
        if((filetype&&filetype!=0100000u&&filetype!=0040000u)||(directory&&(packed||unpacked))||
           (filetype==0040000u&&!directory)||(filetype==0100000u&&directory)){ok=false;break;}
        for(unsigned j=0;j<i;j++)if(eq_n((const char*)name,len,names[j])){ok=false;break;}
        if(!ok)break;
        memcpy(names[i],name,len);names[i][len]=0;
        if(off>=cd||30>cd-off||!read_at(f,size,off,local,30)||le32(local)!=0x04034b50u||
           le16(local+6)!=flags||le16(local+8)!=method||le16(local+26)!=len||
           !read_at(f,size,off+30,local_name,len)||memcmp(local_name,name,len)){ok=false;break;}
        uint64_t data=off+30+len+le16(local+28);
        if(data>cd||packed>cd-data||(!(flags&8)&&(le32(local+14)!=le32(h+16)||le32(local+18)!=packed||le32(local+22)!=unpacked))){ok=false;break;}
        uint64_t end=data+packed;
        if(flags&8){
            unsigned char descriptor[16];if(end>cd||12>cd-end||!read_at(f,size,end,descriptor,12)){ok=false;break;}
            unsigned skip=le32(descriptor)==0x08074b50u?4:0;
            if(skip&&(16>cd-end||!read_at(f,size,end,descriptor,16))){ok=false;break;}
            if(le32(descriptor+skip)!=le32(h+16)||le32(descriptor+skip+4)!=packed||le32(descriptor+skip+8)!=unpacked){ok=false;break;}end+=12+skip;
        }
        for(unsigned j=0;j<i;j++)if(off<ends[j]&&end>starts[j]){ok=false;break;}
        if(!ok)break;
        starts[i]=off;ends[i]=end;
        total_uncompressed+=unpacked;if(total_uncompressed>UINT64_C(2)*1024*1024*1024){ok=false;break;}
        if(!directory)(*members)++;
        cursor+=46+len+extra+comment;
    }
    free(names);return ok&&cursor==cd+cd_len;
}
static bool playlist_path(const char*base,const char*member,char out[PLZ_ROM_PATH_CAP]){
    if(!*member||member[0]=='/'||member[0]=='\\'||strchr(member,':'))return false;
    const char*slash=strrchr(base,'/');size_t plen=slash?(size_t)(slash-base+1):0;
    if(!plen||plen+strlen(member)>=PLZ_ROM_PATH_CAP)return false;
    memcpy(out,base,plen);strcpy(out+plen,member);return path_allowed(out,false,false);
}
static PlzRomStatus playlist_probe(const char*root,const char*canonical,FILE*f,uint64_t size,PlzRomSystem*system,unsigned*members){
    *members=0;*system=PLZ_ROM_UNKNOWN;
    if(!size||size>65536)return PLZ_ROM_MALFORMED;
    char *data=malloc((size_t)size+1);if(!data)return PLZ_ROM_UNREADABLE;
    if(!read_at(f,size,0,(unsigned char*)data,(size_t)size)||memchr(data,0,(size_t)size)){free(data);return PLZ_ROM_MALFORMED;}data[size]=0;
    char *p=data;if(size>=3&&(unsigned char)p[0]==0xef&&(unsigned char)p[1]==0xbb&&(unsigned char)p[2]==0xbf)p+=3;
    PlzRomStatus result=PLZ_ROM_RECOGNIZED;char ids[32][65];
    while(*p){char*end=p;while(*end&&*end!='\n'&&*end!='\r')end++;
        char*next=end;if(*next){next++;if(*end=='\r'&&*next=='\n')next++;}*end=0;
        while(*p==' '||*p=='\t')p++;
        while(end>p&&(end[-1]==' '||end[-1]=='\t'))*--end=0;
        if(*p&&*p!='#'){
            if(*members==32){result=PLZ_ROM_MALFORMED;break;}
            char path[PLZ_ROM_PATH_CAP];if(!playlist_path(canonical,p,path)||eq(extension(path),"m3u")){result=PLZ_ROM_MALFORMED;break;}
            PlzRomEntry member;
            if(!plz_rom_probe(root,path,&member)||member.status==PLZ_ROM_UNREADABLE){result=PLZ_ROM_MALFORMED;break;}
            for(unsigned i=0;i<*members;i++)if(!strcmp(ids[i],member.id)){result=PLZ_ROM_MALFORMED;break;}
            if(result==PLZ_ROM_MALFORMED)break;
            memcpy(ids[*members],member.id,sizeof member.id);(*members)++;
            if(member.status!=PLZ_ROM_RECOGNIZED||member.container!=PLZ_ROM_CONTAINER_NONE||
               (member.system!=PLZ_ROM_PS1&&member.system!=PLZ_ROM_PS2&&member.system!=PLZ_ROM_GAMECUBE&&member.system!=PLZ_ROM_WII))result=PLZ_ROM_AMBIGUOUS;
            if(*system==PLZ_ROM_UNKNOWN)*system=member.system;else if(*system!=member.system)result=PLZ_ROM_AMBIGUOUS;
        }
        p=next;
    }
    free(data);if(!*members)result=PLZ_ROM_MALFORMED;if(result!=PLZ_ROM_RECOGNIZED)*system=PLZ_ROM_UNKNOWN;return result;
}
bool plz_rom_probe(const char*root,const char*canonical,PlzRomEntry*e){
    if(!e||!path_allowed(canonical,false,false)||!candidate(extension(canonical)))return false;
    memset(e,0,sizeof *e);snprintf(e->path,sizeof e->path,"%s",canonical);display_name(canonical,e->title,sizeof e->title);identity(canonical,e->id);
    struct stat s;FILE*f=safe_open(root,canonical,&s,false);
    if(!f){e->status=PLZ_ROM_UNREADABLE;return true;}
    e->bytes=(uint64_t)s.st_size;e->mtime=(int64_t)s.st_mtime;
    const char*ext=extension(canonical);
    if(eq(ext,"zip")){e->container=PLZ_ROM_CONTAINER_ZIP;e->status=zip_directory(f,e->bytes,&e->member_count)?PLZ_ROM_AMBIGUOUS:PLZ_ROM_MALFORMED;}
    else if(eq(ext,"m3u")){e->container=PLZ_ROM_CONTAINER_PLAYLIST;e->status=playlist_probe(root,canonical,f,e->bytes,&e->system,&e->member_count);}
    else if(eq(ext,"cue")){e->container=PLZ_ROM_CONTAINER_CUE;e->status=PLZ_ROM_AMBIGUOUS;}
    else e->status=identify(f,e->bytes,ext,&e->system);
    fclose(f);return true;
}
const char*plz_rom_system_name(PlzRomSystem s){
    static const char*names[]={"Unknown","NES","SNES","Nintendo 64","Game Boy","Game Boy Color","Game Boy Advance","Nintendo DS","Nintendo 3DS","Mega Drive / Genesis","Master System","Game Gear","Atari 2600","PlayStation","PlayStation 2","PSP","GameCube","Wii"};
    return s>=0&&s<PLZ_ROM_SYSTEM_COUNT?names[s]:names[0];
}
typedef struct {DIR*d;char canonical[PLZ_ROM_PATH_CAP];} Frame;
struct PlzRomCatalog{
    char root[ROM_HOST_CAP],roots[PLZ_ROM_MAX_ROOTS][PLZ_ROM_PATH_CAP];
    size_t root_count,root_next,depth,count,cap,hash_cap;
    Frame stack[PLZ_ROM_MAX_DEPTH];PlzRomEntry*entries;size_t*hash;
    PlzRomStats stats;PlzRomScanState state;
};
static size_t hash_id(const char*s){size_t v=0;for(size_t i=0;i<sizeof(size_t)*2;i++){char x=s[i];v=v*16+(size_t)(x<='9'?x-'0':x-'a'+10);}return v;}
static size_t slot_for(const PlzRomCatalog*c,const char*id){size_t p=hash_id(id)&(c->hash_cap-1);while(c->hash[p]&&strcmp(c->entries[c->hash[p]-1].id,id))p=(p+1)&(c->hash_cap-1);return p;}
PlzRomCatalog*plz_rom_catalog_new(const char*root,const char*const*roots,size_t n,size_t cap){
    if(!root||!cap||cap>ROM_ENTRY_MAX||n>PLZ_ROM_MAX_ROOTS||(!roots&&n)||strnlen(root,ROM_HOST_CAP)>=ROM_HOST_CAP)return NULL;
    PlzRomCatalog*c=calloc(1,sizeof *c);if(!c)return NULL;
    snprintf(c->root,sizeof c->root,"%s",root);c->cap=cap;c->hash_cap=1;while(c->hash_cap<cap*2)c->hash_cap*=2;
    c->entries=calloc(cap,sizeof *c->entries);c->hash=calloc(c->hash_cap,sizeof *c->hash);
    if(!c->entries||!c->hash){plz_rom_catalog_free(c);return NULL;}
    if(n){for(size_t i=0;i<n;i++){if(!path_allowed(roots[i],true,false)){plz_rom_catalog_free(c);return NULL;}snprintf(c->roots[i],sizeof c->roots[i],"%s",roots[i]);}c->root_count=n;}
    else{snprintf(c->roots[0],sizeof c->roots[0],"sdmc:/roms");c->root_count=1;}
    c->state=PLZ_ROMSCAN_ACTIVE;return c;
}
static bool push(PlzRomCatalog*c,const char*p,bool configured_root){
    if(c->depth>=PLZ_ROM_MAX_DEPTH){c->stats.depth_skipped++;return false;}
    char host[ROM_HOST_CAP];struct stat s;
    if(!host_path(c->root,p,host,false)||!safe_stat(c->root,p,&s,false)||!S_ISDIR(s.st_mode)){
        /* Optional configured roots absent on a freshly formatted card are not
         * fatal, but selected malformed roots remain visible as errors. */
        if(!configured_root||strcmp(p,"sdmc:/roms")||errno!=ENOENT)c->stats.errors++;
        return false;
    }
    DIR*d=opendir(host);if(!d){c->stats.errors++;return false;}
    Frame*f=&c->stack[c->depth++];f->d=d;snprintf(f->canonical,sizeof f->canonical,"%s",p);return true;
}
static void pop(PlzRomCatalog*c){if(c->depth)closedir(c->stack[--c->depth].d);}
static void append(PlzRomCatalog*c,const char*p){
    char id[65];identity(p,id);size_t pos=slot_for(c,id);
    if(c->hash[pos]){c->stats.duplicates++;return;}
    c->stats.candidates++;if(c->count==c->cap){c->stats.capacity_skipped++;return;}
    PlzRomEntry*e=&c->entries[c->count];if(!plz_rom_probe(c->root,p,e)){c->stats.excluded++;return;}
    switch(e->status){case PLZ_ROM_RECOGNIZED:c->stats.recognized++;break;case PLZ_ROM_AMBIGUOUS:c->stats.ambiguous++;break;case PLZ_ROM_MALFORMED:c->stats.malformed++;break;case PLZ_ROM_UNREADABLE:c->stats.unreadable++;break;}
    c->hash[pos]=++c->count;
}
PlzRomScanState plz_rom_catalog_step(PlzRomCatalog*c,unsigned budget){
    if(!c)return PLZ_ROMSCAN_PARTIAL;
    if(c->state!=PLZ_ROMSCAN_ACTIVE)return c->state;
    while(budget){
        if(!c->depth){if(c->root_next==c->root_count){c->state=(c->stats.errors||c->stats.depth_skipped||c->stats.capacity_skipped||c->stats.unreadable)?PLZ_ROMSCAN_PARTIAL:PLZ_ROMSCAN_DONE;break;}push(c,c->roots[c->root_next++],true);budget--;continue;}
        Frame*f=&c->stack[c->depth-1];errno=0;struct dirent*d=readdir(f->d);budget--;
        if(!d){if(errno)c->stats.errors++;pop(c);continue;}
        if(!strcmp(d->d_name,".")||!strcmp(d->d_name,".."))continue;
        c->stats.visited++;
        char canonical[PLZ_ROM_PATH_CAP];size_t len=strlen(f->canonical);
        int n=snprintf(canonical,sizeof canonical,"%s%s%s",f->canonical,f->canonical[len-1]=='/'?"":"/",d->d_name);
        if(n<0||(size_t)n>=sizeof canonical||!path_allowed(canonical,false,false)){c->stats.excluded++;continue;}
        struct stat s;if(!safe_stat(c->root,canonical,&s,false)){c->stats.excluded++;continue;}
        if(S_ISDIR(s.st_mode))push(c,canonical,false);
        else if(S_ISREG(s.st_mode)&&candidate(extension(canonical)))append(c,canonical);
    }
    return c->state;
}
void plz_rom_catalog_cancel(PlzRomCatalog*c){if(c&&c->state==PLZ_ROMSCAN_ACTIVE){while(c->depth)pop(c);c->state=PLZ_ROMSCAN_CANCELLED;}}
void plz_rom_catalog_free(PlzRomCatalog*c){if(c){while(c->depth)pop(c);free(c->entries);free(c->hash);free(c);}}
size_t plz_rom_catalog_count(const PlzRomCatalog*c){return c?c->count:0;}
const PlzRomEntry*plz_rom_catalog_at(const PlzRomCatalog*c,size_t i){return c&&i<c->count?&c->entries[i]:NULL;}
const PlzRomEntry*plz_rom_catalog_find(const PlzRomCatalog*c,const char*id){
    if(!c||!id||strnlen(id,65)!=64)return NULL;
    for(size_t i=0;i<64;i++)if(!((id[i]>='0'&&id[i]<='9')||(id[i]>='a'&&id[i]<='f')))return NULL;
    size_t p=slot_for(c,id);return c->hash[p]?&c->entries[c->hash[p]-1]:NULL;
}
PlzRomStats plz_rom_catalog_stats(const PlzRomCatalog*c){PlzRomStats zero={0};return c?c->stats:zero;}

#define RA_URL "https://github.com/NerdsMcGee/retroarch-s2/releases/tag/switch2-v0.5.4"
#define CORE(id,label,filename,sha,mask,evidence) {id,label,RA_URL,filename "_libretro_libnx.nro",sha,"sdmc:/retroarch/cores","sdmc:/switch/retroarch/cores",mask,evidence,PLZ_ROM_ROUTE_POSITIONAL,false}
static const PlzRomBackend backends[]={
    CORE("ra-fceumm","RetroArch FCEUmm","fceumm","8c0e46da2aabcf6cdf39d7f24d329543394b3c5cfb66f48c44757ac64dbb969e",BIT(PLZ_ROM_NES),PLZ_BACKEND_RELEASE_TESTED),
    CORE("ra-nestopia","RetroArch Nestopia","nestopia","519cb41010984d9dfc340e054ceb0b97554978c6dced10aeb5e2f396f192742e",BIT(PLZ_ROM_NES),PLZ_BACKEND_RELEASE_BUILT),
    CORE("ra-snes9x2010","RetroArch Snes9x 2010","snes9x2010","39781737a3349eadce39322bf63e5714f45c1f09abef618b2b8fe05ce396dcbd",BIT(PLZ_ROM_SNES),PLZ_BACKEND_RELEASE_TESTED),
    CORE("ra-mupen64plus","RetroArch Mupen64Plus-Next","mupen64plus_next","a92b937478ebf3dc103e7192a5c806317a37d0c416b08bf4766d22fbae3d99cc",BIT(PLZ_ROM_N64),PLZ_BACKEND_RELEASE_TESTED),
    CORE("ra-gambatte","RetroArch Gambatte","gambatte","8aa637e3eab842194ffab6468c59c61a18fe1c00eb1ad8e4470984a223b80d76",BIT(PLZ_ROM_GB)|BIT(PLZ_ROM_GBC),PLZ_BACKEND_RELEASE_BUILT),
    CORE("ra-mgba","RetroArch mGBA","mgba","fb60068b5af5f4e54f2c5304a3bf1a1d65f0df886ca6966fa92211e066081a2a",BIT(PLZ_ROM_GBA),PLZ_BACKEND_RELEASE_TESTED),
    CORE("ra-melonds","RetroArch melonDS","melonds","6f34374d99433c14f1db69096ed27628ca04706c827da1fcdbef750f0cc855e7",BIT(PLZ_ROM_NDS),PLZ_BACKEND_EXPERIMENTAL),
    CORE("ra-genesis","RetroArch Genesis Plus GX","genesis_plus_gx","965c5f1c8e61fd609aa0630bdcde75ff1a9f2061b8ca33bdead347ccd0a700ad",BIT(PLZ_ROM_GENESIS)|BIT(PLZ_ROM_SMS)|BIT(PLZ_ROM_GG),PLZ_BACKEND_RELEASE_TESTED),
    CORE("ra-pcsx","RetroArch PCSX ReARMed","pcsx_rearmed","75a31e6a401df22eaad53fe4fa7bb83001ddb5ace6437a592f781e7152c12bd9",BIT(PLZ_ROM_PS1),PLZ_BACKEND_RELEASE_TESTED),
    CORE("ra-stella","RetroArch Stella","stella","e8c1f2b7a2c27a687a18a5c2f2d57748318125303e5ac20f2de6192bc8e68a98",BIT(PLZ_ROM_ATARI2600),PLZ_BACKEND_RELEASE_BUILT),
    /* Pinned stand-alone Switch 2 artifact, distinct from upstream Switch1.
       Tagged DolphinSwitch/Main.cpp accepts --game and requires application mode.
       Release artifact SHA-256 published by GitHub expanded assets. */
    {"dolphin-nx2-1.2.6","Dolphin NX2 1.2.6","https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6","dolphin-nx2.nro","fb6636ee3f65ae2d5f933a701f904579e021d7c0fdaeeb276eea3c1b20401671","sdmc:/switch/dolphin","sdmc:/switch",BIT(PLZ_ROM_GAMECUBE)|BIT(PLZ_ROM_WII),PLZ_BACKEND_EXPERIMENTAL,PLZ_ROM_ROUTE_GAME_FLAG,true},
    {"ppsspp-nx2-1.2.3","PPSSPP NX2 1.2.3","https://github.com/NaGaa95/ppsspp-nx/releases/tag/1.2.3","PPSSPP-NX2.nro","ea9d4a913e3cb0191241ae3921b42863a3b3a4f05a68993ecb02e935e8995f81","sdmc:/switch/ppsspp-nx","sdmc:/switch",BIT(PLZ_ROM_PSP),PLZ_BACKEND_EXPERIMENTAL,PLZ_ROM_ROUTE_POSITIONAL,true}
#if defined(PLZ_HOST_RECORDING) && !defined(__SWITCH__)
    /* Synthetic fixture only: never compiled by native SDK build. */
    ,{"host-fixture","Host recording fixture","host-only","plz_test_rom_core.nro","bf19b5951daedbf3948620a3b603526888c331cdc97a019386230baf8c29488a","sdmc:/retroarch/cores","sdmc:/switch/retroarch/cores",BIT(PLZ_ROM_NES),PLZ_BACKEND_EXPERIMENTAL,PLZ_ROM_ROUTE_POSITIONAL,false}
    ,{"host-dolphin-fixture","Host standalone fixture","host-only","plz_test_dolphin.nro","bf19b5951daedbf3948620a3b603526888c331cdc97a019386230baf8c29488a","sdmc:/switch/dolphin","sdmc:/switch",BIT(PLZ_ROM_GAMECUBE)|BIT(PLZ_ROM_WII),PLZ_BACKEND_EXPERIMENTAL,PLZ_ROM_ROUTE_GAME_FLAG,true}
    ,{"host-ppsspp-fixture","Host PSP fixture","host-only","plz_test_psp.nro","bf19b5951daedbf3948620a3b603526888c331cdc97a019386230baf8c29488a","sdmc:/switch/ppsspp-nx","sdmc:/switch",BIT(PLZ_ROM_PSP),PLZ_BACKEND_EXPERIMENTAL,PLZ_ROM_ROUTE_POSITIONAL,true}
#endif
};
size_t plz_rom_backend_count(void){return sizeof backends/sizeof *backends;}
const PlzRomBackend*plz_rom_backend_at(size_t i){return i<plz_rom_backend_count()?&backends[i]:NULL;}
const PlzRomBackend*plz_rom_backend_find(const char*id){if(id)for(size_t i=0;i<plz_rom_backend_count();i++)if(!strcmp(id,backends[i].id))return &backends[i];return NULL;}
static bool backend_digest(FILE*f,const struct stat*s,char out[65],PlzRomPlanCancel cancel,void*context){
    /* Bound reading to real-size NROs <= 256 MiB, performed off main thread. */
    if(s->st_size<0x80||(uint64_t)s->st_size>256*UINT64_C(1024)*1024)return false;
    unsigned char b[8192],d[32];PlzSha256 h;plz_sha256_init(&h);
    uint64_t rem=(uint64_t)s->st_size;
    while(rem){if(cancel&&cancel(context))return false;size_t n=rem>sizeof b?sizeof b:(size_t)rem;if(fread(b,1,n,f)!=n)return false;plz_sha256_update(&h,b,n);rem-=n;}
    if(fgetc(f)!=EOF||ferror(f))return false;
    struct stat after;if(fstat(fileno(f),&after)||after.st_size!=s->st_size||after.st_mtime!=s->st_mtime||after.st_ino!=s->st_ino)return false;
    plz_sha256_final(&h,d);hex_digest(d,out);return true;
}
static bool ext_compatible(PlzRomSystem s,const char*ext){
    switch(s){
    case PLZ_ROM_NES:return eq(ext,"nes");
    case PLZ_ROM_SNES:return eq(ext,"sfc")||eq(ext,"smc")||eq(ext,"fig")||eq(ext,"swc");
    case PLZ_ROM_N64:return eq(ext,"z64")||eq(ext,"n64")||eq(ext,"v64");
    case PLZ_ROM_GB:return eq(ext,"gb");
    case PLZ_ROM_GBC:return eq(ext,"gbc")||eq(ext,"gb");
    case PLZ_ROM_GBA:return eq(ext,"gba");
    case PLZ_ROM_NDS:return eq(ext,"nds");
    case PLZ_ROM_GENESIS:return eq(ext,"md")||eq(ext,"gen")||eq(ext,"bin");
    case PLZ_ROM_SMS:return eq(ext,"sms");
    case PLZ_ROM_GG:return eq(ext,"gg");
    case PLZ_ROM_GAMECUBE:return eq(ext,"iso")||eq(ext,"gcm");
    case PLZ_ROM_WII:case PLZ_ROM_PSP:return eq(ext,"iso");
    /* A PS1 ISO label is not sufficient to choose the required tracks.
     * Keep it inventoried, but no direct launch until CUE/track validation. */
    default:return false;
    }
}
bool plz_rom_backend_default_path(const PlzRomBackend*b,bool alternate,char*out,size_t cap){
    if(!b||!out||!cap)return false;
    const char*dir=alternate?b->alternate_dir:b->primary_dir;
    int n=snprintf(out,cap,"%s/%s",dir,b->filename);if(n<0||(size_t)n>=cap){out[0]=0;return false;}return true;
}
bool plz_rom_backend_compatible(const PlzRomBackend*b,const PlzRomEntry*e){
    if(!b||!e||e->status!=PLZ_ROM_RECOGNIZED||e->system<=PLZ_ROM_UNKNOWN||e->system>=PLZ_ROM_SYSTEM_COUNT||
       !memchr(e->path,0,sizeof e->path)||e->container!=PLZ_ROM_CONTAINER_NONE||!(b->system_mask&BIT(e->system)))return false;
    const char*ext=extension(e->path);
    return ext_compatible(e->system,ext);
}
const char*plz_rom_unavailable_reason(const PlzRomEntry*e){
    if(e&&e->status==PLZ_ROM_RECOGNIZED){
        if(e->system==PLZ_ROM_3DS)return "Direct 3DS launch blocked: emulator may migrate saves";
        if(e->system==PLZ_ROM_PS2)return "Direct PS2 launch unavailable: no verified game argument";
    }
    return "No direct backend for this format";
}
const char*plz_rom_plan_result_text(PlzRomPlanResult r){
    static const char*names[]={"Experimental handoff ready","Invalid selection","ROM changed or missing","Direct handoff unsupported","Backend not installed","Backend hash mismatch","Loader arguments too long","Verification cancelled"};
    return (unsigned)r<sizeof names/sizeof *names?names[r]:"Unknown launch state";
}
static PlzRomPlanResult make_args(const PlzRomBackend*b,const char*backend,const char*rom,PlzRomLaunchPlan*out){
    if(!path_allowed(backend,false,true)||!path_allowed(rom,false,false))return PLZ_ROM_PLAN_INVALID;
    if(strlen(backend)>=sizeof out->nro)return PLZ_ROM_PLAN_ARG_TOO_LONG;
    int n=snprintf(out->argv,sizeof out->argv,b->route==PLZ_ROM_ROUTE_GAME_FLAG?"\"%s\" --game \"%s\"":"\"%s\" \"%s\"",backend,rom);
    if(n<0||(size_t)n>=sizeof out->argv){memset(out,0,sizeof *out);return PLZ_ROM_PLAN_ARG_TOO_LONG;}
    snprintf(out->nro,sizeof out->nro,"%s",backend);out->requires_full_application=b->requires_full_application;
    return PLZ_ROM_PLAN_OK_EXPERIMENTAL;
}
PlzRomPlanResult plz_rom_launch_plan_cancelable(const char*root,const PlzRomEntry*e,const char*id,const char*path,PlzRomLaunchPlan*out,PlzRomPlanCancel cancel,void*context){
    if(!out)return PLZ_ROM_PLAN_INVALID;
    memset(out,0,sizeof *out);
    if(cancel&&cancel(context))return PLZ_ROM_PLAN_CANCELLED;
    const PlzRomBackend*b=plz_rom_backend_find(id);
    if(!e||!b||!path_allowed(path,false,true)||!memchr(e->path,0,sizeof e->path)||!memchr(e->id,0,sizeof e->id))return PLZ_ROM_PLAN_INVALID;
    if(!plz_rom_backend_compatible(b,e))return PLZ_ROM_PLAN_UNSUPPORTED;
    PlzRomEntry fresh;if(!plz_rom_probe(root,e->path,&fresh)||fresh.status!=PLZ_ROM_RECOGNIZED||fresh.system!=e->system||fresh.bytes!=e->bytes||fresh.mtime!=e->mtime||strcmp(fresh.id,e->id))return PLZ_ROM_PLAN_CONTENT_CHANGED;
    const char*name=strrchr(path,'/');name=name?name+1:path;if(!eq(name,b->filename))return PLZ_ROM_PLAN_INVALID;
    if(strlen(path)>=sizeof out->nro)return PLZ_ROM_PLAN_ARG_TOO_LONG;
    struct stat s;FILE*f=safe_open(root,path,&s,true);if(!f)return PLZ_ROM_PLAN_BACKEND_MISSING;
    char digest[65];bool matches=backend_digest(f,&s,digest,cancel,context)&&!strcmp(digest,b->sha256);fclose(f);
    if(cancel&&cancel(context))return PLZ_ROM_PLAN_CANCELLED;
    if(!matches)return PLZ_ROM_PLAN_BACKEND_CHANGED;
    /* Backend hashing can take a while on SD: recheck the selected ROM
       after it, too, rather than dispatch a stale metadata snapshot. */
    if(!plz_rom_probe(root,e->path,&fresh)||fresh.status!=PLZ_ROM_RECOGNIZED||fresh.system!=e->system||fresh.bytes!=e->bytes||fresh.mtime!=e->mtime||strcmp(fresh.id,e->id))return PLZ_ROM_PLAN_CONTENT_CHANGED;
    if(cancel&&cancel(context))return PLZ_ROM_PLAN_CANCELLED;
    return make_args(b,path,e->path,out);
}
PlzRomPlanResult plz_rom_launch_plan(const char*root,const PlzRomEntry*e,const char*id,const char*path,PlzRomLaunchPlan*out){
    return plz_rom_launch_plan_cancelable(root,e,id,path,out,NULL,NULL);
}

#include "config_replace.h"
#define PREF_HASH_CAP 8192u
struct PlzRomPreferences{PlzRomPreference*items;uint16_t*slots;size_t n,cap;PlzRomSystem remembered_console;uint32_t pinned_consoles;};
static void pref_clear(PlzRomPreferences*p){free(p->items);free(p->slots);memset(p,0,sizeof *p);}
PlzRomPreferences*plz_rom_preferences_new(void){return calloc(1,sizeof(PlzRomPreferences));}
void plz_rom_preferences_free(PlzRomPreferences*p){if(p){pref_clear(p);free(p);}}
static bool valid_id(const char*s){if(!s||strnlen(s,65)!=64)return false;for(size_t i=0;i<64;i++)if(!strchr("0123456789abcdef",s[i]))return false;return true;}
static size_t pref_slot(const PlzRomPreferences*p,const char*id){size_t i=hash_id(id)&(PREF_HASH_CAP-1);while(p->slots[i]&&strcmp(p->items[p->slots[i]-1].id,id))i=(i+1)&(PREF_HASH_CAP-1);return i;}
static size_t pref_index(const PlzRomPreferences*p,const char*id){if(!p||!p->slots||!valid_id(id))return SIZE_MAX;size_t i=pref_slot(p,id);return p->slots[i]?(size_t)p->slots[i]-1:SIZE_MAX;}
const PlzRomPreference*plz_rom_preference(const PlzRomPreferences*p,const char*id){size_t i=pref_index(p,id);return i==SIZE_MAX?NULL:&p->items[i];}
static PlzRomPrefResult pref_get(PlzRomPreferences*p,const char*id,bool create,PlzRomPreference**out){
    if(!p||!valid_id(id))return PLZ_ROM_PREF_INVALID;
    size_t i=pref_index(p,id);if(i!=SIZE_MAX){*out=&p->items[i];return PLZ_ROM_PREF_OK;}
    if(!create){*out=NULL;return PLZ_ROM_PREF_OK;}
    if(p->n>=PLZ_ROM_PREFS_MAX)return PLZ_ROM_PREF_LIMIT;
    if(p->n==p->cap){size_t cap=p->cap?p->cap*2:16;if(cap>PLZ_ROM_PREFS_MAX)cap=PLZ_ROM_PREFS_MAX;PlzRomPreference*v=realloc(p->items,cap*sizeof *v);if(!v)return PLZ_ROM_PREF_MEMORY;p->items=v;p->cap=cap;}
    if(!p->slots){p->slots=calloc(PREF_HASH_CAP,sizeof *p->slots);if(!p->slots)return PLZ_ROM_PREF_MEMORY;}
    size_t slot=pref_slot(p,id);*out=&p->items[p->n++];memset(*out,0,sizeof **out);memcpy((*out)->id,id,65);p->slots[slot]=(uint16_t)p->n;return PLZ_ROM_PREF_OK;
}
PlzRomPreferences*plz_rom_preferences_clone(const PlzRomPreferences*p){
    if(!p)return NULL;
    PlzRomPreferences*copy=plz_rom_preferences_new();if(!copy)return NULL;
    copy->remembered_console=p->remembered_console;copy->pinned_consoles=p->pinned_consoles;
    for(size_t i=0;i<p->n;i++){PlzRomPreference*a;if(pref_get(copy,p->items[i].id,true,&a)!=PLZ_ROM_PREF_OK){plz_rom_preferences_free(copy);return NULL;}*a=p->items[i];}
    return copy;
}
static void pref_prune(PlzRomPreferences*p,PlzRomPreference*a){if(a&&!a->favourite&&!a->pinned&&!a->backend_id[0]){*a=p->items[--p->n];memset(p->slots,0,PREF_HASH_CAP*sizeof *p->slots);for(size_t i=0;i<p->n;i++)p->slots[pref_slot(p,p->items[i].id)]=(uint16_t)(i+1);}}
PlzRomPrefResult plz_rom_preference_favourite(PlzRomPreferences*p,const char*id,bool value){
    PlzRomPreference*a=NULL;PlzRomPrefResult r=pref_get(p,id,value,&a);if(r==PLZ_ROM_PREF_OK&&a){a->favourite=value;pref_prune(p,a);}return r;
}
PlzRomPrefResult plz_rom_preference_pin(PlzRomPreferences*p,const char*id,bool value){
    PlzRomPreference*a=NULL;PlzRomPrefResult r=pref_get(p,id,value,&a);if(r==PLZ_ROM_PREF_OK&&a){a->pinned=value;pref_prune(p,a);}return r;
}
static bool valid_link(const char*backend,const char*path){
    const PlzRomBackend*b=plz_rom_backend_find(backend);if(!b||!path_allowed(path,false,true)||strlen(path)>=PLZ_ROM_NEXT_CAP)return false;
    const char*name=strrchr(path,'/');return name&&eq(name+1,b->filename);
}
PlzRomPrefResult plz_rom_preference_associate(PlzRomPreferences*p,const PlzRomEntry*e,const char*backend,const char*path,bool confirmed){
    if(!confirmed)return PLZ_ROM_PREF_CANCELLED;
    if(!e||!valid_id(e->id)||!memchr(e->path,0,sizeof e->path)||e->status!=PLZ_ROM_RECOGNIZED||e->system<=PLZ_ROM_UNKNOWN||e->system>=PLZ_ROM_SYSTEM_COUNT||!valid_link(backend,path))return PLZ_ROM_PREF_INVALID;
    const PlzRomBackend*b=plz_rom_backend_find(backend);
    if(!plz_rom_backend_compatible(b,e))return PLZ_ROM_PREF_INVALID;
    PlzRomPreference*a=NULL;PlzRomPrefResult r=pref_get(p,e->id,true,&a);if(r==PLZ_ROM_PREF_OK){snprintf(a->backend_id,sizeof a->backend_id,"%s",backend);snprintf(a->backend_path,sizeof a->backend_path,"%s",path);}return r;
}
PlzRomPrefResult plz_rom_preference_unlink(PlzRomPreferences*p,const char*id,bool confirmed){
    if(!confirmed)return PLZ_ROM_PREF_CANCELLED;
    PlzRomPreference*a=NULL;PlzRomPrefResult r=pref_get(p,id,false,&a);if(r==PLZ_ROM_PREF_OK&&a){a->backend_id[0]=0;a->backend_path[0]=0;pref_prune(p,a);}return r;
}
PlzRomSystem plz_rom_preference_console(const PlzRomPreferences*p){return p?p->remembered_console:PLZ_ROM_UNKNOWN;}
PlzRomPrefResult plz_rom_preference_remember_console(PlzRomPreferences*p,PlzRomSystem system){
    if(!p||system<PLZ_ROM_UNKNOWN||system>=PLZ_ROM_SYSTEM_COUNT)return PLZ_ROM_PREF_INVALID;
    p->remembered_console=system;return PLZ_ROM_PREF_OK;
}
/* Enum values are the versioned console namespace; zero is never a pin. */
_Static_assert(PLZ_ROM_SYSTEM_COUNT<32,"console pin width");
#define CONSOLE_MASK ((UINT32_C(1)<<PLZ_ROM_SYSTEM_COUNT)-2u)
static uint32_t console_bit(PlzRomSystem system){return system>PLZ_ROM_UNKNOWN&&system<PLZ_ROM_SYSTEM_COUNT?UINT32_C(1)<<(unsigned)system:0;}
bool plz_rom_preference_console_pinned(const PlzRomPreferences*p,PlzRomSystem system){return p&&(p->pinned_consoles&console_bit(system));}
PlzRomPrefResult plz_rom_preference_pin_console(PlzRomPreferences*p,PlzRomSystem system,bool value){
    uint32_t bit=console_bit(system);if(!p||!bit)return PLZ_ROM_PREF_INVALID;
    if(value)p->pinned_consoles|=bit;else p->pinned_consoles&=~bit;return PLZ_ROM_PREF_OK;
}
#define PREF_MAGIC_V1 "PLZROM01"
#define PREF_MAGIC_V2 "PLZROM02"
#define PREF_MAGIC "PLZROM03"
#define PREF_NAME "rom-preferences.bin"
#define PREF_RECORD (64u+1u+48u+PLZ_ROM_PATH_CAP)
static bool pref_paths(const char*dir,char paths[4][ROM_HOST_CAP]){
    if(!dir||!*dir||strnlen(dir,ROM_HOST_CAP)>=ROM_HOST_CAP)return false;
    struct stat s;if(plz_config_stat(dir,&s)||!S_ISDIR(s.st_mode))return false;
    static const char*suffix[]={"",".bak",".tmp",".corrupt"};
    for(size_t i=0;i<4;i++){int n=snprintf(paths[i],ROM_HOST_CAP,"%s/%s%s",dir,PREF_NAME,suffix[i]);if(n<0||(size_t)n>=ROM_HOST_CAP)return false;}
    return true;
}
static bool read_hash(FILE*f,PlzSha256*h,void*out,size_t n){if(fread(out,1,n,f)!=n)return false;plz_sha256_update(h,out,n);return true;}
static bool write_hash(FILE*f,PlzSha256*h,const void*out,size_t n){if(fwrite(out,1,n,f)!=n)return false;plz_sha256_update(h,out,n);return true;}
static PlzRomPrefResult pref_read(const char*path,PlzRomPreferences*out){
    PlzReplaceState state=plz_config_file_state(path);if(state!=PLZ_REPLACE_VALID)return state==PLZ_REPLACE_MISSING?PLZ_ROM_PREF_MISSING:state==PLZ_REPLACE_IO?PLZ_ROM_PREF_IO:PLZ_ROM_PREF_INVALID;
    FILE*f=fopen(path,"rb");if(!f)return PLZ_ROM_PREF_IO;
    PlzSha256 h;plz_sha256_init(&h);unsigned char head[12],record[PREF_RECORD],digest[32],expected[32];PlzRomPrefResult result=PLZ_ROM_PREF_INVALID;
    if(!read_hash(f,&h,head,sizeof head))goto close;
    bool legacy=!memcmp(head,PREF_MAGIC_V1,8),pinned=!memcmp(head,PREF_MAGIC,8);if(!legacy&&!pinned&&memcmp(head,PREF_MAGIC_V2,8))goto close;
    uint32_t count=le32(head+8);if(count>PLZ_ROM_PREFS_MAX)goto close;
    if(!legacy){unsigned char console;if(!read_hash(f,&h,&console,1)||console>=PLZ_ROM_SYSTEM_COUNT)goto close;out->remembered_console=(PlzRomSystem)console;}
    if(pinned){unsigned char mask[4];if(!read_hash(f,&h,mask,sizeof mask))goto close;uint32_t bits=le32(mask);if(bits&~CONSOLE_MASK)goto close;out->pinned_consoles=bits;}
    for(uint32_t i=0;i<count;i++){
        if(!read_hash(f,&h,record,sizeof record))goto close;
        char id[65];memcpy(id,record,64);id[64]=0;
        char*backend=(char*)record+65,*backend_path=(char*)record+65+48;
        if(!valid_id(id)||record[64]>3||!memchr(backend,0,48)||!memchr(backend_path,0,PLZ_ROM_PATH_CAP)||(!backend[0]&&backend_path[0])||
           (backend[0]&&!valid_link(backend,backend_path))||(!record[64]&&!backend[0])||pref_index(out,id)!=SIZE_MAX)goto close;
        PlzRomPreference*a;result=pref_get(out,id,true,&a);if(result!=PLZ_ROM_PREF_OK)goto close;
        a->favourite=(record[64]&1)!=0;a->pinned=(record[64]&2)!=0;memcpy(a->backend_id,backend,sizeof a->backend_id);memcpy(a->backend_path,backend_path,sizeof a->backend_path);result=PLZ_ROM_PREF_INVALID;
    }
    if(fread(digest,1,sizeof digest,f)!=sizeof digest||fgetc(f)!=EOF||ferror(f))goto close;
    plz_sha256_final(&h,expected);if(!memcmp(digest,expected,32))result=PLZ_ROM_PREF_OK;
close:
    if(fclose(f)&&result==PLZ_ROM_PREF_OK)result=PLZ_ROM_PREF_IO;
    return result;
}
static PlzReplaceState pref_validate(const char*path){
    PlzRomPreferences tmp={0};PlzRomPrefResult q=pref_read(path,&tmp);pref_clear(&tmp);
    switch(q){case PLZ_ROM_PREF_OK:return PLZ_REPLACE_VALID;case PLZ_ROM_PREF_MISSING:return PLZ_REPLACE_MISSING;case PLZ_ROM_PREF_IO:case PLZ_ROM_PREF_MEMORY:return PLZ_REPLACE_IO;default:return PLZ_REPLACE_INVALID;}
}
PlzRomPrefResult plz_rom_preferences_load(PlzRomPreferences*p,const char*dir){
    char paths[4][ROM_HOST_CAP];if(!p||!pref_paths(dir,paths))return PLZ_ROM_PREF_INVALID;
    PlzRomPreferences fresh={0};PlzRomPrefResult q=pref_read(paths[0],&fresh);
    if(q!=PLZ_ROM_PREF_OK){
        pref_clear(&fresh);PlzRomPrefResult backup=pref_read(paths[1],&fresh);
        if(backup==PLZ_ROM_PREF_OK)q=PLZ_ROM_PREF_BACKUP;else{pref_clear(&fresh);return q==PLZ_ROM_PREF_MISSING?backup:q;}
    }
    pref_clear(p);*p=fresh;return q;
}
PlzRomPrefResult plz_rom_preferences_save(const PlzRomPreferences*p,const char*dir){
    char paths[4][ROM_HOST_CAP];if(!p||!pref_paths(dir,paths))return PLZ_ROM_PREF_INVALID;
    PlzReplaceState state=plz_config_prepare(dir,paths[0],paths[1],paths[2],paths[3],pref_validate);
    if(state!=PLZ_REPLACE_VALID)return state==PLZ_REPLACE_INVALID?PLZ_ROM_PREF_INVALID:PLZ_ROM_PREF_IO;
    int fd=open(paths[2],O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return PLZ_ROM_PREF_IO;
    FILE*f=fdopen(fd,"wb");if(!f){close(fd);return PLZ_ROM_PREF_IO;}
    PlzSha256 h;plz_sha256_init(&h);unsigned char head[12],record[PREF_RECORD],digest[32];memcpy(head,p->pinned_consoles?PREF_MAGIC:p->remembered_console==PLZ_ROM_UNKNOWN?PREF_MAGIC_V1:PREF_MAGIC_V2,8);
    uint32_t count=(uint32_t)p->n;for(unsigned i=0;i<4;i++)head[8+i]=(unsigned char)(count>>(8*i));
    unsigned char console=(unsigned char)p->remembered_console;
    unsigned char bits[4];for(unsigned i=0;i<4;i++)bits[i]=(unsigned char)(p->pinned_consoles>>(8*i));
    bool ok=write_hash(f,&h,head,sizeof head)&&((console==PLZ_ROM_UNKNOWN&&!p->pinned_consoles)||write_hash(f,&h,&console,1))&&(!p->pinned_consoles||write_hash(f,&h,bits,sizeof bits));
    for(size_t i=0;ok&&i<p->n;i++){
        const PlzRomPreference*a=&p->items[i];memset(record,0,sizeof record);memcpy(record,a->id,64);record[64]=(unsigned char)((a->favourite?1:0)|(a->pinned?2:0));memcpy(record+65,a->backend_id,strlen(a->backend_id));memcpy(record+65+48,a->backend_path,strlen(a->backend_path));ok=write_hash(f,&h,record,sizeof record);
    }
    plz_sha256_final(&h,digest);if(ok)ok=fwrite(digest,1,sizeof digest,f)==sizeof digest&&fflush(f)==0;
#ifndef __SWITCH__
    if(ok)ok=fsync(fd)==0;
#endif
    if(fclose(f))ok=false;
    if(!ok)return PLZ_ROM_PREF_IO;
    return plz_config_commit(dir,paths[0],paths[1],paths[2],paths[3],pref_validate)?PLZ_ROM_PREF_OK:PLZ_ROM_PREF_IO;
}
