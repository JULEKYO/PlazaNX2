/* SPDX-License-Identifier: ISC
 * Original passive FTP subset; host POSIX or explicit native read-only adapter. */
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "plaza_ftp.h"
#include <arpa/inet.h>
#ifndef PLZ_FTP_NATIVE
#include <dirent.h>
#else
#include "native_lan_switch2.h"
#include "native_sd_read_switch2.h"
#endif
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <poll.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#define MAX_RATE (64u*1024u*1024u)
#define DEFAULT_FILE (UINT64_C(16)*1024*1024*1024)
#define MAX_FILE (UINT64_C(64)*1024*1024*1024)
#define MAX_SECONDS 900u
#define IDLE_MS 30000u
#define DATA_MS 15000u
#define MAX_COMMANDS 256u
#define MAX_CONNECTIONS 16u
#define MAX_LIST 4096u
#define CHUNK 65536u
struct PlzFtp {int listener;
#ifdef PLZ_FTP_NATIVE
 PlzNativeSd root;const PlzNativeLan*lan;
#else
 int root;
#endif
struct in_addr address,mask;uint16_t port;bool upload;uint64_t max_file,rate,expires;char password[PLZ_FTP_PASSWORD_CAP];atomic_bool stop,running,used;atomic_int state;atomic_uint failures;atomic_uint_fast64_t bytes,total,baseline,started,finished;};
typedef struct {PlzFtp*s;int control,passive;struct in_addr peer;bool user,auth,binary;char cwd[PLZ_FTP_PATH_CAP];uint64_t rest,upload_expected;bool upload_size_set;} Client;
static void wipe(void*p,size_t n){volatile unsigned char*v=p;while(n--)*v++=0;}
static uint64_t now_ms(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return 0;return(uint64_t)t.tv_sec*1000+(uint64_t)t.tv_nsec/1000000;}
static bool alive(PlzFtp*s){uint64_t now=now_ms();return now&&!atomic_load(&s->stop)&&now<s->expires;}
static void closefd(int*f){if(*f>=0){close(*f);*f=-1;}}
static bool entropy(PlzFtp*s,void*buf,size_t n){
#ifdef PLZ_FTP_NATIVE
 return plz_native_lan_entropy(s?s->lan:NULL,buf,n);
#else
 (void)s;int fd=open("/dev/urandom",O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(fd<0)return false;size_t pos=0;while(pos<n){ssize_t k=read(fd,(uint8_t*)buf+pos,n-pos);if(k<0&&errno==EINTR)continue;if(k<=0)break;pos+=(size_t)k;}close(fd);return pos==n;
#endif
}
static void hex(char*out,const uint8_t*in,size_t n){static const char digits[]="0123456789abcdef";for(size_t i=0;i<n;i++){out[i*2]=digits[in[i]>>4];out[i*2+1]=digits[in[i]&15];}out[n*2]=0;}
static bool password_equal(const char*a,const char*b){size_t n=strnlen(a,PLZ_FTP_PASSWORD_CAP);unsigned diff=(unsigned)(n^32u);for(size_t i=0;i<32;i++)diff|=(unsigned)((i<n?(uint8_t)a[i]:0)^(uint8_t)b[i]);return !diff;}
#ifndef PLZ_FTP_NATIVE
/* O_NOFOLLOW on every directory component, never expose arbitrary path root.
 * Caller passes an absolute, dedicated existing directory named transfer. */
static int trusted_root(const char*p){if(!p||p[0]!='/'||strnlen(p,4096)>=4096)return -1;size_t len=strlen(p);if(len<20||strcmp(p+len-19,"/Plaza-NX2/transfer"))return -1;int fd=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(fd<0)return -1;p++;while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);if(!n||n>255||(n==1&&p[0]=='.')||(n==2&&p[0]=='.'&&p[1]=='.')){close(fd);return -1;}char part[256];memcpy(part,p,n);part[n]=0;int next=openat(fd,part,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);close(fd);if(next<0)return -1;fd=next;if(!slash)break;p=slash+1;}return fd;}
static int open_dir(int root,const char*path){if(!plz_ftp_relative_allowed(path))return -1;int fd=dup(root);if(fd<0)return -1;const char*p=path;while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);char part[256];memcpy(part,p,n);part[n]=0;int next=openat(fd,part,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);close(fd);if(next<0)return -1;fd=next;if(!slash)break;p=slash+1;}return fd;}
static int parent_dir(int root,const char*path,char name[256]){if(!*path||!plz_ftp_relative_allowed(path))return -1;const char*slash=strrchr(path,'/');if(!slash){strcpy(name,path);return open_dir(root,"");}size_t n=(size_t)(slash-path);char rel[PLZ_FTP_PATH_CAP];memcpy(rel,path,n);rel[n]=0;strcpy(name,slash+1);return open_dir(root,rel);}
static int ordinary_file(PlzFtp*s,const char*path,struct stat*st){char name[256];int dir=parent_dir(s->root,path,name);if(dir<0)return -1;int fd=openat(dir,name,O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);close(dir);if(fd<0)return -1;if(fstat(fd,st)||!S_ISREG(st->st_mode)||st->st_nlink!=1||st->st_size<0||(uint64_t)st->st_size>s->max_file){close(fd);return -1;}return fd;}
#endif
/* Shared read-only FTP commands use backend-specific file and directory
 * handles. No native upload branch, no POSIX openat/linkat on Switch. */
typedef struct {char name[256];bool directory;uint64_t size;bool time_known;time_t modified;} ReadEntry;
#ifdef PLZ_FTP_NATIVE
typedef PlzNativeReadFile ReadFile;
typedef PlzNativeReadDir ReadDir;
static bool root_open(PlzFtp*s,const char*p){return plz_native_sd_open(&s->root,p);}
static void root_close(PlzFtp*s){plz_native_sd_close(&s->root);}
static bool read_open(PlzFtp*s,const char*p,ReadFile*f){return plz_native_sd_file(&s->root,p,s->max_file,f);}
static uint64_t read_size(const ReadFile*f){return f->size;}
static bool read_bytes(ReadFile*f,uint64_t off,void*b,size_t n,size_t*out){return plz_native_sd_read(f,off,b,n,out);}
static bool read_unchanged(ReadFile*f){return plz_native_sd_unchanged(f);}
static void read_close(ReadFile*f){plz_native_sd_file_close(f);}
static bool dir_open(PlzFtp*s,const char*p,ReadDir*d){return plz_native_sd_directory(&s->root,p,d);}
static void dir_close(ReadDir*d){plz_native_sd_dir_close(d);}
/* 1 actual entry, 2 skipped entry, 0 end, -1 error. Count every entry. */
static int dir_next(ReadDir*d,ReadEntry*out){PlzNativeReadEntry e;PlzNativeDirResult r=plz_native_sd_next(d,&e);if(r==PLZ_NATIVE_DIR_END)return 0;if(r==PLZ_NATIVE_DIR_ERROR)return -1;if(r==PLZ_NATIVE_DIR_SKIP)return 2;memset(out,0,sizeof*out);memcpy(out->name,e.name,sizeof out->name);out->directory=e.directory;out->size=e.size;return 1;}
#else
typedef struct {int fd;struct stat st;} ReadFile;
typedef struct {DIR*d;int fd;} ReadDir;
static bool root_open(PlzFtp*s,const char*p){s->root=trusted_root(p);return s->root>=0;}
static void root_close(PlzFtp*s){closefd(&s->root);}
static bool read_open(PlzFtp*s,const char*p,ReadFile*f){f->fd=ordinary_file(s,p,&f->st);return f->fd>=0;}
static uint64_t read_size(const ReadFile*f){return(uint64_t)f->st.st_size;}
static bool read_bytes(ReadFile*f,uint64_t off,void*b,size_t n,size_t*out){*out=0;ssize_t got;do{got=pread(f->fd,b,n,(off_t)off);}while(got<0&&errno==EINTR);if(got<0)return false;*out=(size_t)got;return true;}
static bool read_unchanged(ReadFile*f){struct stat after;return !fstat(f->fd,&after)&&after.st_size==f->st.st_size&&after.st_mtime==f->st.st_mtime;}
static void read_close(ReadFile*f){closefd(&f->fd);}
static bool dir_open(PlzFtp*s,const char*p,ReadDir*d){d->fd=open_dir(s->root,p);d->d=NULL;if(d->fd<0)return false;d->d=fdopendir(d->fd);if(!d->d){closefd(&d->fd);return false;}return true;}
static void dir_close(ReadDir*d){if(d->d)closedir(d->d);d->d=NULL;d->fd=-1;}
static int dir_next(ReadDir*d,ReadEntry*out){errno=0;struct dirent*e=readdir(d->d);if(!e)return errno?-1:0;if(!plz_ftp_component_allowed(e->d_name,strlen(e->d_name)))return 2;struct stat st;if(fstatat(d->fd,e->d_name,&st,AT_SYMLINK_NOFOLLOW)||(!S_ISDIR(st.st_mode)&&(!S_ISREG(st.st_mode)||st.st_nlink!=1||st.st_size<0)))return 2;memset(out,0,sizeof*out);strcpy(out->name,e->d_name);out->directory=S_ISDIR(st.st_mode);out->size=out->directory?0:(uint64_t)st.st_size;out->time_known=true;out->modified=st.st_mtime;return 1;}
#endif
static bool peer_allowed(PlzFtp*s,struct in_addr a){return plz_ftp_ipv4_allowed(a.s_addr)&&(a.s_addr&s->mask.s_addr)==(s->address.s_addr&s->mask.s_addr);}
static bool nonblock(int fd){
#ifdef PLZ_FTP_NATIVE
 /* libounce socket fcntl supports F_SETFL O_NONBLOCK only; no F_SETFD. */
 return fcntl(fd,F_SETFL,O_NONBLOCK)==0;
#else
 int n=fcntl(fd,F_GETFL);return n>=0&&!fcntl(fd,F_SETFL,n|O_NONBLOCK)&&!fcntl(fd,F_SETFD,FD_CLOEXEC);
#endif
}
static int listen_on(struct in_addr address,uint16_t requested,uint16_t*port){int fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return -1;struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_addr=address;a.sin_port=htons(requested);if(!nonblock(fd)||bind(fd,(struct sockaddr*)&a,sizeof a)||listen(fd,2)){close(fd);return -1;}socklen_t n=sizeof a;if(getsockname(fd,(struct sockaddr*)&a,&n)||n!=sizeof a){close(fd);return -1;}*port=ntohs(a.sin_port);return fd;}
static bool wait_fd(PlzFtp*s,int fd,short events,uint64_t deadline){while(alive(s)){uint64_t now=now_ms();if(now>=deadline)return false;int wait=(int)((deadline-now)>100?100:deadline-now);struct pollfd p={fd,events,0};int n=poll(&p,1,wait);if(n>0){if(p.revents&(events|POLLHUP))return true;if(p.revents&(POLLERR|POLLNVAL))return false;}else if(n<0&&errno!=EINTR)return false;}return false;}
static int accept_peer(PlzFtp*s,int fd,struct in_addr*peer,const struct in_addr*only,uint64_t deadline){while(wait_fd(s,fd,POLLIN,deadline)){struct sockaddr_in a={0};socklen_t n=sizeof a;int c=accept(fd,(struct sockaddr*)&a,&n);if(c<0){if(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR)continue;return -1;}if(n!=sizeof a||a.sin_family!=AF_INET||!peer_allowed(s,a.sin_addr)||(only&&a.sin_addr.s_addr!=only->s_addr)||!nonblock(c)){close(c);continue;}*peer=a.sin_addr;return c;}return -1;}
static bool send_all(PlzFtp*s,int fd,const void*buf,size_t n,uint64_t deadline){size_t pos=0;while(pos<n){if(!wait_fd(s,fd,POLLOUT,deadline))return false;
#if defined(PLZ_FTP_NATIVE) && !defined(PLZ_FTP_NATIVE_RECORDING)
 ssize_t k=send(fd,(const uint8_t*)buf+pos,n-pos,0); /* libounce BSD IPC errno, no POSIX SIGPIPE flag requirement */
#else
 ssize_t k=send(fd,(const uint8_t*)buf+pos,n-pos,MSG_NOSIGNAL);
#endif
 if(k<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))continue;
 if(k<=0)return false;
 pos+=(size_t)k;}return true;}
static bool reply(Client*c,const char*line){return send_all(c->s,c->control,line,strlen(line),now_ms()+DATA_MS);}
static bool read_line(Client*c,char*line,size_t cap){size_t n=0;uint64_t deadline=now_ms()+IDLE_MS;while(n+1<cap){if(!wait_fd(c->s,c->control,POLLIN,deadline))return false;unsigned char ch;ssize_t k=recv(c->control,&ch,1,0);if(k<0&&(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR))continue;if(k!=1)return false;if(ch=='\n'){if(!n||line[n-1]!='\r')return false;line[n-1]=0;return true;}if(ch!='\r'&&(ch<32||ch==127))return false;if(n&&line[n-1]=='\r')return false;line[n++]=(char)ch;}return false;}
static bool number(const char*p,uint64_t*out){if(!*p)return false;uint64_t n=0;while(*p){unsigned char c=(unsigned char)*p++;if(c<'0'||c>'9'||n>(UINT64_MAX-(c-'0'))/10)return false;n=n*10+c-'0';}*out=n;return true;}
static int data_open(Client*c){if(c->passive<0){reply(c,"425 Enter passive mode first.\r\n");return -1;}if(!reply(c,"150 Opening data connection.\r\n")){closefd(&c->passive);return -1;}struct in_addr peer;int fd=accept_peer(c->s,c->passive,&peer,&c->peer,now_ms()+DATA_MS);closefd(&c->passive);if(fd<0)reply(c,"425 Data connection unavailable.\r\n");return fd;}
static void begin_progress(PlzFtp*s,PlzFtpState state,uint64_t total,uint64_t start){atomic_store(&s->bytes,start);atomic_store(&s->baseline,start);atomic_store(&s->total,total);atomic_store(&s->started,now_ms());atomic_store(&s->finished,0);atomic_store(&s->state,state);}
static void finish_progress(PlzFtp*s,bool ok){atomic_store(&s->finished,now_ms());atomic_store(&s->state,atomic_load(&s->stop)?PLZ_FTP_CANCELLED:ok?PLZ_FTP_DONE:PLZ_FTP_FAILED);}
static bool throttle(PlzFtp*s,uint64_t transferred){if(!s->rate)return alive(s);uint64_t target=atomic_load(&s->started)+transferred*1000/s->rate;while(alive(s)&&now_ms()<target){struct timespec t={0,20000000};nanosleep(&t,NULL);}return alive(s);}
static bool transfer_reply(Client*c,bool ok){finish_progress(c->s,ok);return reply(c,ok?"226 Transfer complete.\r\n":"426 Transfer incomplete.\r\n");}
static bool retrieve(Client*c,const char*requested){char path[PLZ_FTP_PATH_CAP];uint64_t offset=c->rest;c->rest=0;if(!c->binary||!plz_ftp_path(c->cwd,requested,path))return reply(c,"550 Invalid binary file request.\r\n");ReadFile f;if(!read_open(c->s,path,&f))return reply(c,"550 File unavailable.\r\n");uint64_t total=read_size(&f);if(offset>total){read_close(&f);return reply(c,"550 File unavailable.\r\n");}int data=data_open(c);if(data<0){read_close(&f);return true;}PlzFtp*s=c->s;uint64_t remaining=total-offset;begin_progress(s,PLZ_FTP_DOWNLOAD,total,offset);uint8_t*buf=malloc(CHUNK);bool ok=buf!=NULL;uint64_t done=0;while(ok&&remaining){size_t want=remaining<CHUNK?(size_t)remaining:CHUNK,n=0;if(!alive(s)||!read_bytes(&f,offset+done,buf,want,&n)||!n||n>want||!send_all(s,data,buf,n,now_ms()+DATA_MS)){ok=false;break;}remaining-=n;done+=n;atomic_store(&s->bytes,offset+done);ok=throttle(s,done);}if(!read_unchanged(&f))ok=false;free(buf);read_close(&f);close(data);return transfer_reply(c,ok&&!remaining);}
#ifdef PLZ_FTP_NATIVE
static bool receive_upload(Client*c,const char*requested){(void)requested;c->rest=0;c->upload_expected=0;c->upload_size_set=false;return reply(c,"550 Native FTP is read-only.\r\n");}
#else
static bool receive_upload(Client*c,const char*requested){PlzFtp*s=c->s;char path[PLZ_FTP_PATH_CAP],name[256];uint64_t rest=c->rest,expected=c->upload_expected;bool size_set=c->upload_size_set;c->rest=0;c->upload_expected=0;c->upload_size_set=false;if(!s->upload||!c->binary||rest||!size_set||!plz_ftp_path(c->cwd,requested,path)||strncmp(path,"incoming/",9))return reply(c,"550 Upload disabled or outside incoming; binary ALLO size required, no resume.\r\n");int dir=parent_dir(s->root,path,name);if(dir<0)return reply(c,"550 Target unavailable.\r\n");struct stat exists;if(!fstatat(dir,name,&exists,AT_SYMLINK_NOFOLLOW)||errno!=ENOENT){close(dir);return reply(c,"550 Target already exists or unavailable.\r\n");}uint8_t random[16];char token[33],temp[64];if(!entropy(s,random,sizeof random)){close(dir);return reply(c,"451 Secure temporary creation failed.\r\n");}hex(token,random,sizeof random);wipe(random,sizeof random);snprintf(temp,sizeof temp,".plz-upload-%s.tmp",token);wipe(token,sizeof token);int f=openat(dir,temp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(f<0){close(dir);return reply(c,"451 Temporary file unavailable.\r\n");}int data=data_open(c);if(data<0){close(f);unlinkat(dir,temp,0);close(dir);return true;}begin_progress(s,PLZ_FTP_UPLOAD,expected,0);uint8_t*buf=malloc(CHUNK);bool ok=buf!=NULL;uint64_t done=0;while(ok){if(!wait_fd(s,data,POLLIN,now_ms()+DATA_MS)){ok=false;break;}ssize_t n=recv(data,buf,CHUNK,0);if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR))continue;if(n<0){ok=false;break;}if(!n)break;if((uint64_t)n>s->max_file-done||(uint64_t)n>expected-done){ok=false;break;}size_t pos=0;while(pos<(size_t)n){ssize_t k=write(f,buf+pos,(size_t)n-pos);if(k<0&&errno==EINTR)continue;if(k<=0){ok=false;break;}pos+=(size_t)k;}done+=(uint64_t)pos;atomic_store(&s->bytes,done);if(ok)ok=throttle(s,done);}free(buf);close(data);ok=ok&&done==expected;if(ok&&fsync(f))ok=false;if(close(f))ok=false;if(ok&&!alive(s))ok=false;/* POSIX link commits only a new name, never overwrites an existing file. */if(ok&&linkat(dir,temp,dir,name,0))ok=false;if(unlinkat(dir,temp,0))ok=false;if(ok&&fsync(dir))ok=false;close(dir);return transfer_reply(c,ok);}
#endif
static bool listing(Client*c,const char*requested,int kind){char path[PLZ_FTP_PATH_CAP];if(!plz_ftp_path(c->cwd,requested,path))return reply(c,"550 Directory unavailable.\r\n");ReadDir d;if(!dir_open(c->s,path,&d))return reply(c,"550 Directory unavailable.\r\n");int data=data_open(c);if(data<0){dir_close(&d);return true;}bool ok=true;unsigned seen=0;while(alive(c->s)){ReadEntry e;int result=dir_next(&d,&e);if(result<=0){if(result<0)ok=false;break;}if(++seen>MAX_LIST){ok=false;break;}if(result!=1)continue;char line[512];int n;if(kind==1)n=snprintf(line,sizeof line,"type=%s;size=%" PRIu64 "; %s\r\n",e.directory?"dir":"file",e.size,e.name);else if(kind==2)n=snprintf(line,sizeof line,"%s\r\n",e.name);else{struct tm t;char date[32]="??? ?? ??:??";if(e.time_known&&gmtime_r(&e.modified,&t))strftime(date,sizeof date,"%b %d %H:%M",&t);n=snprintf(line,sizeof line,"%crw-r--r-- 1 plaza plaza %" PRIu64 " %s %s\r\n",e.directory?'d':'-',e.size,date,e.name);}if(n<0||(size_t)n>=sizeof line||!send_all(c->s,data,line,(size_t)n,now_ms()+DATA_MS)){ok=false;break;}}dir_close(&d);close(data);return reply(c,ok&&alive(c->s)?"226 Directory listing complete.\r\n":"451 Listing incomplete.\r\n");}
static bool mlst(Client*c,const char*requested){char path[PLZ_FTP_PATH_CAP],line[PLZ_FTP_PATH_CAP+128];if(!plz_ftp_path(c->cwd,requested,path))return reply(c,"550 Path unavailable.\r\n");ReadDir d;if(dir_open(c->s,path,&d)){dir_close(&d);snprintf(line,sizeof line,"250-Listing\r\n type=dir; /%s\r\n250 End\r\n",path);return reply(c,line);}ReadFile f;if(!read_open(c->s,path,&f))return reply(c,"550 Path unavailable.\r\n");uint64_t size=read_size(&f);read_close(&f);snprintf(line,sizeof line,"250-Listing\r\n type=file;size=%" PRIu64 "; /%s\r\n250 End\r\n",size,path);return reply(c,line);}
static bool passive(Client*c,bool extended){closefd(&c->passive);uint16_t port=0;c->passive=listen_on(c->s->address,0,&port);if(c->passive<0)return reply(c,"425 Passive socket unavailable.\r\n");char response[128];if(extended)snprintf(response,sizeof response,"229 Entering Extended Passive Mode (|||%u|)\r\n",port);else{uint32_t a=ntohl(c->s->address.s_addr);snprintf(response,sizeof response,"227 Entering Passive Mode (%u,%u,%u,%u,%u,%u)\r\n",a>>24,(a>>16)&255,(a>>8)&255,a&255,port>>8,port&255);}return reply(c,response);}
static bool command(Client*c,char*line){char*arg=strchr(line,' ');if(arg){*arg++=0;}else arg=line+strlen(line);for(char*p=line;*p;p++)if(*p>='a'&&*p<='z')*p=(char)(*p-32);PlzFtp*s=c->s;
 if(!strcmp(line,"QUIT")){reply(c,"221 Goodbye.\r\n");return false;}
 if(!strcmp(line,"USER")){c->auth=false;c->user=!strcmp(arg,"plaza");closefd(&c->passive);c->rest=0;c->upload_size_set=false;c->upload_expected=0;c->cwd[0]=0;return reply(c,"331 Password required.\r\n");}
 if(!strcmp(line,"PASS")){if(c->user&&password_equal(arg,s->password)){c->auth=true;atomic_store(&s->state,PLZ_FTP_AUTHENTICATED);return reply(c,"230 Authenticated.\r\n");}c->auth=false;closefd(&c->passive);c->rest=0;c->upload_size_set=false;unsigned fails=atomic_fetch_add(&s->failures,1)+1;bool sent=reply(c,"530 Authentication failed.\r\n");if(fails>=3){atomic_store(&s->stop,true);return false;}return sent;}
 if(!strcmp(line,"AUTH"))return reply(c,"502 TLS unavailable; this service is plaintext only.\r\n");
 if(!strcmp(line,"FEAT"))return reply(c,"211-Features\r\n EPSV\r\n UTF8\r\n SIZE\r\n REST STREAM\r\n MLST type*;size*;\r\n211 End\r\n");
 if(!c->auth)return reply(c,"530 Authenticate first.\r\n");
 if(!strcmp(line,"SYST"))return reply(c,"215 UNIX Type: L8\r\n");
 if(!strcmp(line,"NOOP"))return reply(c,"200 OK.\r\n");
 if(!strcmp(line,"OPTS")&&!strcmp(arg,"UTF8 ON"))return reply(c,"200 UTF8 enabled.\r\n");
 if(!strcmp(line,"PWD")){char response[PLZ_FTP_PATH_CAP+32];snprintf(response,sizeof response,"257 \"/%s\"\r\n",c->cwd);return reply(c,response);}
 if(!strcmp(line,"CDUP")){char*p=strrchr(c->cwd,'/');if(p)*p=0;else c->cwd[0]=0;return reply(c,"250 Directory changed.\r\n");}
 if(!strcmp(line,"CWD")){char path[PLZ_FTP_PATH_CAP];if(!plz_ftp_path(c->cwd,arg,path))return reply(c,"550 Directory unavailable.\r\n");ReadDir d;if(!dir_open(s,path,&d))return reply(c,"550 Directory unavailable.\r\n");dir_close(&d);strcpy(c->cwd,path);return reply(c,"250 Directory changed.\r\n");}
 if(!strcmp(line,"TYPE")){if(!strcmp(arg,"I")){c->binary=true;return reply(c,"200 Binary type.\r\n");}if(!strcmp(arg,"A")){c->binary=false;return reply(c,"200 ASCII listings only.\r\n");}return reply(c,"504 Unsupported type.\r\n");}
 if(!strcmp(line,"MODE")&&!strcmp(arg,"S"))return reply(c,"200 Stream mode.\r\n");
 if(!strcmp(line,"STRU")&&!strcmp(arg,"F"))return reply(c,"200 File structure.\r\n");
 if(!strcmp(line,"PASV")||!strcmp(line,"EPSV"))return passive(c,!strcmp(line,"EPSV"));
 if(!strcmp(line,"PORT")||!strcmp(line,"EPRT"))return reply(c,"502 Active FTP disabled.\r\n");
 if(!strcmp(line,"MLST"))return mlst(c,arg);
 if(!strcmp(line,"LIST")||!strcmp(line,"MLSD")||!strcmp(line,"NLST"))return listing(c,arg,!strcmp(line,"MLSD")?1:!strcmp(line,"NLST")?2:0);
 if(!strcmp(line,"SIZE")){char path[PLZ_FTP_PATH_CAP],response[80];if(!c->binary||!plz_ftp_path(c->cwd,arg,path))return reply(c,"550 File unavailable.\r\n");ReadFile f;if(!read_open(s,path,&f))return reply(c,"550 File unavailable.\r\n");uint64_t size=read_size(&f);read_close(&f);snprintf(response,sizeof response,"213 %" PRIu64 "\r\n",size);return reply(c,response);}
 if(!strcmp(line,"REST")){uint64_t n;c->rest=0;if(!c->binary||!number(arg,&n)||n>s->max_file)return reply(c,"501 Invalid restart offset.\r\n");c->rest=n;return reply(c,"350 Restart accepted for next RETR only.\r\n");}
 if(!strcmp(line,"ALLO")){uint64_t n;c->upload_size_set=false;c->upload_expected=0;if(!s->upload||!c->binary||!number(arg,&n)||n>s->max_file)return reply(c,"501 Upload size unavailable.\r\n");c->upload_expected=n;c->upload_size_set=true;return reply(c,"200 Upload size declared.\r\n");}
 if(!strcmp(line,"RETR"))return retrieve(c,arg);
 if(!strcmp(line,"STOR"))return receive_upload(c,arg);
 if(!strcmp(line,"ABOR")){closefd(&c->passive);c->rest=0;return reply(c,"225 No active transfer.\r\n");}
 return reply(c,"502 Command unsupported.\r\n");}
static PlzFtp*open_session(const PlzFtpOptions*o,const struct PlzNativeLan*lan){
#ifdef PLZ_FTP_NATIVE
 if(!o||!lan||!lan->socket_owned||o->allow_upload||!o->ipv4||!o->netmask||strcmp(lan->ipv4,o->ipv4)||strcmp(lan->netmask,o->netmask))return NULL;
#else
 if(lan)return NULL;
#endif
 if(!o||!o->allow_plaintext||!o->ipv4||!o->netmask||o->max_file_bytes>MAX_FILE||o->bytes_per_second>MAX_RATE||o->lifetime_seconds>MAX_SECONDS)return NULL;
 struct in_addr addr,mask;if(!plz_ftp_lan_policy(o->ipv4,o->netmask)||inet_pton(AF_INET,o->ipv4,&addr)!=1||inet_pton(AF_INET,o->netmask,&mask)!=1)return NULL;PlzFtp*s=calloc(1,sizeof*s);if(!s)return NULL;s->listener=-1;
#ifdef PLZ_FTP_NATIVE
 s->lan=lan;
#else
 s->root=-1;
#endif
 if(!root_open(s,o->root))goto fail;
 uint8_t random[16];if(!entropy(s,random,sizeof random))goto fail;hex(s->password,random,sizeof random);wipe(random,sizeof random);s->address=addr;s->mask=mask;s->upload=o->allow_upload;s->max_file=o->max_file_bytes?o->max_file_bytes:DEFAULT_FILE;s->rate=o->bytes_per_second;uint64_t now=now_ms();if(!now)goto fail;s->expires=now+(uint64_t)(o->lifetime_seconds?o->lifetime_seconds:MAX_SECONDS)*1000;s->listener=listen_on(addr,o->port,&s->port);if(s->listener<0)goto fail;atomic_init(&s->stop,false);atomic_init(&s->running,false);atomic_init(&s->used,false);atomic_init(&s->state,PLZ_FTP_IDLE);atomic_init(&s->failures,0);atomic_init(&s->bytes,0);atomic_init(&s->total,0);atomic_init(&s->baseline,0);atomic_init(&s->started,0);atomic_init(&s->finished,0);return s;
fail:closefd(&s->listener);root_close(s);wipe(s->password,sizeof s->password);free(s);return NULL;}
PlzFtp*plz_ftp_open(const PlzFtpOptions*o){
#ifdef PLZ_FTP_NATIVE
 (void)o;return NULL;
#else
 return open_session(o,NULL);
#endif
}
PlzFtp*plz_ftp_open_native(const PlzFtpOptions*o,const struct PlzNativeLan*lan){
#ifdef PLZ_FTP_NATIVE
 return open_session(o,lan);
#else
 (void)o;(void)lan;return NULL;
#endif
}
bool plz_ftp_password(const PlzFtp*s,char out[PLZ_FTP_PASSWORD_CAP]){if(!s||!out||atomic_load(&s->stop)||now_ms()>=s->expires)return false;memcpy(out,s->password,PLZ_FTP_PASSWORD_CAP);return true;}
PlzFtpProgress plz_ftp_progress(const PlzFtp*s){if(!s)return(PlzFtpProgress){.state=PLZ_FTP_STOPPED};uint64_t bytes=atomic_load(&s->bytes),total=atomic_load(&s->total),baseline=atomic_load(&s->baseline),start=atomic_load(&s->started),end=atomic_load(&s->finished);if(!end)end=now_ms();uint64_t elapsed=start&&end>=start?end-start:0;return(PlzFtpProgress){(PlzFtpState)atomic_load(&s->state),bytes,total,elapsed,elapsed&&bytes>=baseline?(bytes-baseline)*1000/elapsed:0,atomic_load(&s->failures),atomic_load(&s->running),s->upload,s->port};}
void plz_ftp_run(PlzFtp*s){if(!s||atomic_exchange(&s->used,true))return;atomic_store(&s->running,true);for(unsigned n=0;n<MAX_CONNECTIONS&&alive(s);n++){Client c={.s=s,.control=-1,.passive=-1};c.control=accept_peer(s,s->listener,&c.peer,NULL,s->expires);if(c.control<0)break;char line[1024]={0};if(reply(&c,"220 Plaza Transfer - UNENCRYPTED FTP.\r\n"))for(unsigned k=0;k<MAX_COMMANDS&&alive(s);k++){if(!read_line(&c,line,sizeof line))break;bool next=command(&c,line);wipe(line,sizeof line);if(!next)break;}wipe(line,sizeof line);closefd(&c.passive);closefd(&c.control);}closefd(&s->listener);if(atomic_load(&s->stop)){if(atomic_load(&s->state)!=PLZ_FTP_FAILED)atomic_store(&s->state,PLZ_FTP_CANCELLED);}else atomic_store(&s->state,PLZ_FTP_STOPPED);atomic_store(&s->running,false);}
void plz_ftp_cancel(PlzFtp*s){if(s)atomic_store(&s->stop,true);}
void plz_ftp_close(PlzFtp*s){if(!s)return;if(atomic_load(&s->running)){plz_ftp_cancel(s);return;}closefd(&s->listener);root_close(s);wipe(s->password,sizeof s->password);free(s);}
