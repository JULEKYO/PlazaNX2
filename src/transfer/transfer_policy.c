/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "plaza_ftp.h"
#include <sys/socket.h> /* SDK socket families + API, not transitive via inet.h */
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
static unsigned char fold(unsigned char x){return x>='A'&&x<='Z'?(unsigned char)(x+32):x;}
static bool equal_fold(const char*a,const char*b){while(*a&&*b)if(fold((unsigned char)*a++)!=fold((unsigned char)*b++))return false;return !*a&&!*b;}
bool plz_ftp_component_allowed(const char*s,size_t n){if(!n||n>255||s[0]=='.'||s[n-1]=='.'||s[n-1]==' ')return false;char part[256];memcpy(part,s,n);part[n]=0;const char*blocked[]={"Nintendo","kaihen","atmosphere","BreRun","nx2-brerun","nx2-relink","iz2s","Plaza-NX2","save","saves","savedata","save_data","profile","profiles","config","system","bin","contents","romfs","exefs","cache","logs","backups"};for(size_t i=0;i<sizeof blocked/sizeof*blocked;i++)if(equal_fold(part,blocked[i]))return false;for(size_t i=0;i<n;i++){unsigned char c=(unsigned char)s[i];if(c<32||c==127||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return false;}return true;}
bool plz_ftp_relative_allowed(const char*p){size_t n=strnlen(p,PLZ_FTP_PATH_CAP);if(n>=PLZ_FTP_PATH_CAP)return false;if(!n)return true;while(*p){const char*q=strchr(p,'/');size_t k=q?(size_t)(q-p):strlen(p);if(!plz_ftp_component_allowed(p,k))return false;if(!q)return true;p=q+1;if(!*p)return false;}return false;}
bool plz_ftp_path(const char*cwd,const char*requested,char out[PLZ_FTP_PATH_CAP]){if(!cwd||!requested||!out||!plz_ftp_relative_allowed(cwd)||strnlen(requested,PLZ_FTP_PATH_CAP)>=PLZ_FTP_PATH_CAP)return false;char path[PLZ_FTP_PATH_CAP];const char*p=requested;int n;if(*p=='/'){p++;n=snprintf(path,sizeof path,"%s",p);}else if(!*p)n=snprintf(path,sizeof path,"%s",cwd);else n=snprintf(path,sizeof path,"%s%s%s",cwd,*cwd?"/":"",p);if(n<0||(size_t)n>=sizeof path||!plz_ftp_relative_allowed(path))return false;memcpy(out,path,(size_t)n+1);return true;}
bool plz_ftp_ipv4_allowed(uint32_t network_order){uint32_t x=ntohl(network_order);if((x>>24)==10||(x>>20)==0xac1||(x>>16)==0xc0a8)return true;
#ifdef PLZ_FTP_LOOPBACK_TEST
 if((x>>24)==127)return true;
#endif
 return false;}
bool plz_ftp_lan_policy(const char*ipv4,const char*netmask){struct in_addr addr,mask;if(!ipv4||!netmask||inet_pton(AF_INET,ipv4,&addr)!=1||inet_pton(AF_INET,netmask,&mask)!=1||!plz_ftp_ipv4_allowed(addr.s_addr))return false;uint32_t m=ntohl(mask.s_addr),inv=~m,host=ntohl(addr.s_addr)&inv;return m&&inv&&!(inv&(inv+1u))&&inv<=0xffffffu&&host!=0&&host!=inv;}
