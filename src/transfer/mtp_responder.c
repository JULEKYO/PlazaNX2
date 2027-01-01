/* SPDX-License-Identifier: ISC */
#include "mtp_responder.h"
#include <stdlib.h>
#include <string.h>
enum {OK=0x2001,GENERAL=0x2002,NO_SESSION=0x2003,BAD_TX=0x2004,UNSUPPORTED=0x2005,BAD_STORAGE=0x2008,BAD_HANDLE=0x2009,READ_ONLY=0x200e,DENIED=0x200f,BAD_FORMAT=0x2014,BAD_PARENT=0x201a,BAD_PARAM=0x201d,ALREADY_OPEN=0x201e,INVALID_PROP=0xa801};
enum {DEVICE_INFO=0x1001,OPEN=0x1002,CLOSE=0x1003,STORAGE_IDS=0x1004,STORAGE_INFO=0x1005,NUM_OBJECTS=0x1006,HANDLES=0x1007,OBJECT_INFO=0x1008,OBJECT=0x1009,PARTIAL=0x101b,PROPS=0x9801,PROP_DESC=0x9802,PROP_VAL=0x9803};
enum {FORMAT=0x3000};
static const uint16_t operations[]={DEVICE_INFO,OPEN,CLOSE,STORAGE_IDS,STORAGE_INFO,NUM_OBJECTS,HANDLES,OBJECT_INFO,OBJECT,PARTIAL,PROPS,PROP_DESC,PROP_VAL};
static const uint16_t props[]={0xdc01,0xdc02,0xdc03,0xdc04,0xdc07,0xdc0b,0xdc44};
typedef struct {unsigned char b[2048];size_t n;bool ok;} Data;
static uint16_t rd16(const unsigned char*p){return (uint16_t)((uint16_t)p[0]|(uint16_t)p[1]<<8);}
static uint32_t rd32(const unsigned char*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void wr16(unsigned char*p,uint16_t v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static void wr32(unsigned char*p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static void put(Data*d,const void*p,size_t n){if(n>sizeof d->b-d->n){d->ok=false;return;}memcpy(d->b+d->n,p,n);d->n+=n;}
static void u8(Data*d,unsigned char v){put(d,&v,1);}
static void u16(Data*d,uint16_t v){unsigned char b[2];wr16(b,v);put(d,b,2);}
static void u32(Data*d,uint32_t v){unsigned char b[4];wr32(b,v);put(d,b,4);}
static void u64(Data*d,uint64_t v){u32(d,(uint32_t)v);u32(d,(uint32_t)(v>>32));}
static void str(Data*d,const char*s){size_t n=strlen(s);if(!n){u8(d,0);return;}if(n>254){d->ok=false;return;}u8(d,(unsigned char)(n+1));for(size_t i=0;i<n;i++)u16(d,(unsigned char)s[i]);u16(d,0);}
static void arr16(Data*d,const uint16_t*a,size_t n){u32(d,(uint32_t)n);for(size_t i=0;i<n;i++)u16(d,a[i]);}
static bool send_packet(PlzMtp*m,PlzMtpSend send,void*c,unsigned char*p,size_t n,uint16_t type,uint16_t code,uint32_t tx){wr32(p,(uint32_t)n);wr16(p+4,type);wr16(p+6,code);wr32(p+8,tx);if(!send(c,p,n)){m->fault=true;plz_mtp_disconnect(m);return false;}return true;}
static bool response(PlzMtp*m,PlzMtpSend s,void*c,uint16_t rc,uint32_t tx,bool param,uint32_t value){unsigned char b[16];wr32(b+12,value);return send_packet(m,s,c,b,param?16:12,3,rc,tx);}
static bool data(PlzMtp*m,PlzMtpSend s,void*c,uint16_t code,uint32_t tx,Data*d){
 if(!d->ok)return response(m,s,c,GENERAL,tx,false,0);
 unsigned char buf[2060];memcpy(buf+12,d->b,d->n);return send_packet(m,s,c,buf,d->n+12,2,code,tx)&&response(m,s,c,OK,tx,false,0);
}
static bool name_ok(const char*n){size_t z=0;while(z<PLZ_MTP_NAME_CAP&&n[z]){unsigned char c=(unsigned char)n[z];if(c<32||c>126||strchr("/\\:*?\"<>|",c))return false;z++;}return z&&z<PLZ_MTP_NAME_CAP&&n[0]!='.'&&n[z-1]!='.'&&n[z-1]!=' ';}
static bool mapping_ok(PlzMtp*m){if(m->count>PLZ_MTP_MAX_OBJECTS)return false;for(size_t i=0;i<m->count;i++){const PlzMtpObject*o=&m->objects[i];if(!o->handle||o->handle==UINT32_MAX||o->bytes>PLZ_MTP_MAX_BYTES||!name_ok(o->name))return false;for(size_t j=0;j<i;j++)if(o->handle==m->objects[j].handle||!strcmp(o->name,m->objects[j].name))return false;}return true;}
void plz_mtp_init(PlzMtp*m,PlzMtpStore st){memset(m,0,sizeof*m);m->store=st;}
void plz_mtp_disconnect(PlzMtp*m){if(m->session&&m->store.end)m->store.end(m->store.ctx);m->session=0;m->next_tx=0;m->count=0;memset(m->objects,0,sizeof m->objects);}
static const PlzMtpObject*obj(PlzMtp*m,uint32_t handle){for(size_t i=0;i<m->count;i++)if(m->objects[i].handle==handle)return &m->objects[i];return NULL;}
static void device_info(Data*d){uint16_t fmt=FORMAT;u16(d,100);u32(d,UINT32_MAX);u16(d,110);str(d,"");u16(d,0);arr16(d,operations,sizeof operations/sizeof*operations);for(int i=0;i<3;i++)arr16(d,NULL,0);arr16(d,&fmt,1);str(d,"Plaza-NX2");str(d,"Read-only transfer lab");str(d,"0.1");str(d,"");}
static void object_info(Data*d,const PlzMtpObject*o){u32(d,PLZ_MTP_STORAGE_ID);u16(d,FORMAT);u16(d,1);u32(d,o->bytes);u16(d,0);for(int i=0;i<6;i++)u32(d,0);u32(d,0);u16(d,0);u32(d,0);u32(d,0);str(d,o->name);str(d,"");str(d,"");str(d,"");}
static uint16_t prop_type(uint16_t code){switch(code){case 0xdc01:case 0xdc0b:return 6;case 0xdc02:case 0xdc03:return 4;case 0xdc04:return 8;case 0xdc07:case 0xdc44:return 0xffff;default:return 0;}}
static void prop_value(Data*d,uint16_t code,const PlzMtpObject*o){switch(code){case 0xdc01:u32(d,o?PLZ_MTP_STORAGE_ID:0);break;case 0xdc02:u16(d,FORMAT);break;case 0xdc03:u16(d,1);break;case 0xdc04:u64(d,o?o->bytes:0);break;case 0xdc0b:u32(d,0);break;default:str(d,o?o->name:"");break;}}
static bool object_data(PlzMtp*m,const PlzMtpObject*o,uint32_t off,uint32_t max,bool partial,uint16_t op,uint32_t tx,PlzMtpSend s,void*c){
 if(!o)return response(m,s,c,BAD_HANDLE,tx,false,0);
 if(off>o->bytes)return response(m,s,c,BAD_PARAM,tx,false,0);
 uint32_t n=o->bytes-off;if(n>max)n=max;
 unsigned char*b=malloc((size_t)n+12);if(!b)return response(m,s,c,GENERAL,tx,false,0);
 if(!m->store.read||!m->store.read(m->store.ctx,o->handle,off,b+12,n)){free(b);return response(m,s,c,DENIED,tx,false,0);}
 bool ok=send_packet(m,s,c,b,(size_t)n+12,2,op,tx);free(b);return ok&&response(m,s,c,OK,tx,partial,n);
}
bool plz_mtp_dispatch(PlzMtp*m,const void*packet,size_t n,PlzMtpSend s,void*c){
 if(!m||m->fault||!s)return false;
 const unsigned char*p=packet;
 if(!p||n<12||n>PLZ_MTP_MAX_COMMAND||(n-12)%4||rd32(p)!=n||rd16(p+4)!=1){m->fault=true;plz_mtp_disconnect(m);return false;}
 uint16_t op=rd16(p+6);uint32_t tx=rd32(p+8),a[5]={0};size_t argc=(n-12)/4;for(size_t i=0;i<argc;i++)a[i]=rd32(p+12+4*i);
 #define RESP(rc) response(m,s,c,(rc),tx,false,0)
 if(op==OPEN){if(argc!=1||!a[0])return RESP(BAD_PARAM);if(tx!=0)return RESP(BAD_TX);if(m->session)return response(m,s,c,ALREADY_OPEN,tx,true,m->session);if(!m->store.begin||!m->store.begin(m->store.ctx,m->objects,PLZ_MTP_MAX_OBJECTS,&m->count)||!mapping_ok(m)){if(m->store.end)m->store.end(m->store.ctx);m->count=0;return RESP(GENERAL);}m->session=a[0];m->next_tx=1;return RESP(OK);}
 if(!m->session){if(op!=DEVICE_INFO)return RESP(NO_SESSION);if(tx!=0)return RESP(BAD_TX);}
 else {if(tx!=m->next_tx)return RESP(BAD_TX);if(++m->next_tx==UINT32_MAX)m->next_tx=1;}
 Data d={.ok=true};
 switch(op){
 case DEVICE_INFO:if(argc)return RESP(BAD_PARAM);device_info(&d);return data(m,s,c,op,tx,&d);
 case CLOSE:if(argc)return RESP(BAD_PARAM);plz_mtp_disconnect(m);return RESP(OK);
 case STORAGE_IDS:if(argc)return RESP(BAD_PARAM);u32(&d,1);u32(&d,PLZ_MTP_STORAGE_ID);return data(m,s,c,op,tx,&d);
 case STORAGE_INFO:if(argc!=1)return RESP(BAD_PARAM);if(a[0]!=PLZ_MTP_STORAGE_ID)return RESP(BAD_STORAGE);u16(&d,4);u16(&d,1);u16(&d,1);u64(&d,0);u64(&d,0);u32(&d,UINT32_MAX);str(&d,"Plaza transfer (read only)");str(&d,"");return data(m,s,c,op,tx,&d);
 case NUM_OBJECTS:case HANDLES:
  if(argc<1||argc>3)return RESP(BAD_PARAM);
  if(a[0]!=PLZ_MTP_STORAGE_ID&&a[0]!=UINT32_MAX)return RESP(BAD_STORAGE);
  if(a[1]&&a[1]!=FORMAT)return RESP(BAD_FORMAT);
  if(a[2]&&a[2]!=UINT32_MAX)return RESP(obj(m,a[2])?BAD_PARENT:BAD_HANDLE);
  if(op==NUM_OBJECTS)return response(m,s,c,OK,tx,true,(uint32_t)m->count);
  u32(&d,(uint32_t)m->count);for(size_t i=0;i<m->count;i++)u32(&d,m->objects[i].handle);return data(m,s,c,op,tx,&d);
 case OBJECT_INFO:{if(argc!=1)return RESP(BAD_PARAM);const PlzMtpObject*o=obj(m,a[0]);if(!o)return RESP(BAD_HANDLE);object_info(&d,o);return data(m,s,c,op,tx,&d);}
 case OBJECT:case PARTIAL:if(argc!=(op==OBJECT?1u:3u))return RESP(BAD_PARAM);return object_data(m,obj(m,a[0]),op==OBJECT?0:a[1],op==OBJECT?UINT32_MAX:a[2],op==PARTIAL,op,tx,s,c);
 case PROPS:if(argc!=1||a[0]!=FORMAT)return RESP(BAD_PARAM);arr16(&d,props,sizeof props/sizeof*props);return data(m,s,c,op,tx,&d);
 case PROP_DESC:{if(argc!=2||a[1]!=FORMAT||a[0]>UINT16_MAX)return RESP(BAD_PARAM);uint16_t code=(uint16_t)a[0],ty=prop_type(code);if(!ty)return RESP(INVALID_PROP);u16(&d,code);u16(&d,ty);u8(&d,0);prop_value(&d,code,NULL);u32(&d,0);u8(&d,0);return data(m,s,c,op,tx,&d);}
 case PROP_VAL:{if(argc!=2||a[1]>UINT16_MAX)return RESP(BAD_PARAM);const PlzMtpObject*o=obj(m,a[0]);if(!o)return RESP(BAD_HANDLE);if(!prop_type((uint16_t)a[1]))return RESP(INVALID_PROP);prop_value(&d,(uint16_t)a[1],o);return data(m,s,c,op,tx,&d);}
 case 0x100b:case 0x100c:case 0x100d:case 0x100f:case 0x1012:case 0x1019:case 0x101a:case 0x9804:case 0x9806:case 0x9808:return RESP(READ_ONLY);
 default:return RESP(UNSUPPORTED);
 }
 #undef RESP
}
