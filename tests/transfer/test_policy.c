/* SPDX-License-Identifier: ISC */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <switch.h>
#include "plaza_ftp.h"
#include "native_lan_switch2.h"
static unsigned ni,ne,si,se,ci,ce,random_calls;static bool net_fail,public_ip,socket_fail,random_fail;
Result nifmInitialize(NifmServiceType t){assert(t==NifmServiceType_User);ni++;return 0;}
Result nifmGetCurrentIpConfigInfo(u32*a,u32*m,u32*g,u32*d1,u32*d2){*a=inet_addr(public_ip?"8.8.8.8":"192.168.1.23");*m=inet_addr("255.255.255.0");*g=*d1=*d2=0;return net_fail?1:0;}
void nifmExit(void){ne++;}
Result socketInitializeDefault(void){si++;return socket_fail?1:0;}
void socketExit(void){se++;}
Result csrngInitialize(void){ci++;return 0;}
Result csrngGetRandomBytes(void*p,size_t n){random_calls++;memset(p,0xab,n);return random_fail?1:0;}
void csrngExit(void){ce++;}
int main(void){
 assert(!plz_ftp_lan_policy("0.0.0.0","255.255.255.0")&&!plz_ftp_lan_policy("8.8.8.8","255.255.255.0")&&!plz_ftp_lan_policy("192.168.1.255","255.255.255.0")&&!plz_ftp_lan_policy("192.168.1.0","255.255.255.0")&&!plz_ftp_lan_policy("192.168.1.20","0.0.0.0")&&!plz_ftp_lan_policy("192.168.1.20","255.0.255.0")&&!plz_ftp_lan_policy("127.0.0.1","255.0.0.0"));assert(plz_ftp_lan_policy("192.168.1.20","255.255.255.0")&&plz_ftp_lan_policy("10.0.0.1","255.0.0.0")&&plz_ftp_lan_policy("172.16.0.2","255.255.0.0"));char path[PLZ_FTP_PATH_CAP];assert(plz_ftp_path("Shared Ω","Tool 日本.bin",path)&&!strcmp(path,"Shared Ω/Tool 日本.bin"));assert(plz_ftp_path("Shared Ω","/incoming/file.bin",path)&&!strcmp(path,"incoming/file.bin"));assert(!plz_ftp_path("","../outside",path)&&!plz_ftp_path("","//etc/passwd",path)&&!plz_ftp_path("","Shared/saves/secret",path)&&!plz_ftp_path("","C:\\bad",path)&&!plz_ftp_path("","line\nbreak",path)&&!plz_ftp_path("",".hidden",path));
 PlzNativeLan l={0};assert(!plz_native_lan_open(&l,false,true)&&!plz_native_lan_open(&l,true,false)&&ni==0);net_fail=true;assert(!plz_native_lan_open(&l,true,true)&&ni==1&&ne==1&&si==0);net_fail=false;public_ip=true;assert(!plz_native_lan_open(&l,true,true)&&ni==2&&ne==2&&si==0);public_ip=false;socket_fail=true;assert(!plz_native_lan_open(&l,true,true)&&si==1&&se==0);plz_native_lan_close(&l);assert(se==0);socket_fail=false;assert(plz_native_lan_open(&l,true,true)&&si==2&&l.socket_owned&&!strcmp(l.ipv4,"192.168.1.23"));assert(!plz_native_lan_open(&l,true,true)&&si==2);uint8_t secret[16];assert(plz_native_lan_entropy(&l,secret,sizeof secret)&&ci==1&&ce==1&&random_calls==1);random_fail=true;assert(!plz_native_lan_entropy(&l,secret,sizeof secret)&&ci==2&&ce==2);for(size_t i=0;i<sizeof secret;i++)assert(!secret[i]);plz_native_lan_close(&l);plz_native_lan_close(&l);assert(se==1&&!l.socket_owned);assert(!plz_native_lan_entropy(&l,secret,sizeof secret));puts("PASS strict private IPv4/pure path policy and native recording ownership/NIFM/CSRNG cleanup (no device)");}
