/* SPDX-License-Identifier: ISC */
#include "mtp_responder.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {unsigned begin,end,read,send;bool duplicate,read_fail,send_fail;uint16_t response;} Fixture;
static bool begin(void*x,PlzMtpObject*o,size_t cap,size_t*n){Fixture*f=x;assert(cap>=2);f->begin++;*n=f->duplicate?2:1;o[0]=(PlzMtpObject){1,3,"sample.bin"};o[1]=o[0];return true;}
static bool read_bytes(void*x,uint32_t h,uint32_t off,void*b,size_t n){Fixture*f=x;assert(h==1&&off==0&&n==3);f->read++;memcpy(b,"ABC",3);return !f->read_fail;}
static void end(void*x){((Fixture*)x)->end++;}
static bool send(void*x,const void*b,size_t n){Fixture*f=x;const unsigned char*p=b;assert(n>=12);f->send++;if(p[4]==3){assert(n==12);f->response=(uint16_t)(p[6]|p[7]<<8);}return !f->send_fail;}
static bool command(PlzMtp*m,Fixture*f,unsigned op,unsigned tx,bool param,unsigned v){unsigned char b[16]={0};b[0]=param?16:12;b[4]=1;b[6]=(unsigned char)op;b[7]=(unsigned char)(op>>8);b[8]=(unsigned char)tx;b[12]=(unsigned char)v;return plz_mtp_dispatch(m,b,b[0],send,f);}
int main(void){Fixture f={0};PlzMtp m;PlzMtpStore store={&f,begin,read_bytes,end};plz_mtp_init(&m,store);f.duplicate=true;assert(command(&m,&f,0x1002,0,true,1)&&f.response==0x2002&&f.begin==1&&f.end==1&&!m.session);f.duplicate=false;assert(command(&m,&f,0x1002,0,true,1));assert(m.session==1&&f.begin==2);f.read_fail=true;unsigned prior=f.send;assert(command(&m,&f,0x1009,1,true,1)&&f.response==0x200f&&f.send==prior+1&&f.read==1);f.read_fail=false;prior=f.send;assert(command(&m,&f,0x1009,2,true,1)&&f.send==prior+2&&f.read==2);f.send_fail=true;assert(!command(&m,&f,0x1009,3,true,1)&&m.fault&&!m.session&&f.end==2&&f.read==3);assert(!command(&m,&f,0x1002,0,true,1));plz_mtp_init(&m,store);f.send_fail=false;assert(command(&m,&f,0x1002,0,true,2));unsigned char malformed[12]={12,0,0,0,2};assert(!plz_mtp_dispatch(&m,malformed,sizeof malformed,send,&f)&&m.fault&&!m.session&&f.end==3);puts("PASS MTP core: invalid mapping rejected; provider failure emits no data; send failure and malformed input close session");}
