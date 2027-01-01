/* SPDX-License-Identifier: ISC */
#include "http_release.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const char*s,bool want,const char*body){unsigned char out[1024];size_t used=44;bool ok=plz_http_release_body((const unsigned char*)s,strlen(s),out,sizeof out,&used);assert(ok==want);if(ok){assert(used==strlen(body));assert(!memcmp(out,body,used));}else assert(!used);}
int main(void){
 const char*cl="HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 2\r\n\r\n{}";
 check(cl,true,"{}");
 check("HTTP/1.1 200 OK\r\ncontent-TYPE: application/vnd.github+json; charset=utf-8\r\nTransfer-Encoding: chunked\r\n\r\n1\r\n{\r\n1\r\n}\r\n0\r\n\r\n",true,"{}");
 check("HTTP/1.1 302 Found\r\nContent-Type: application/json\r\nContent-Length: 2\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 2\r\nContent-Length: 2\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 2\r\nTransfer-Encoding: chunked\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Encoding: gzip\r\nContent-Length: 2\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 2\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 1\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 3\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nTransfer-Encoding: chunked\r\n\r\n2\r\n{}\r\n0\r\nX: y\r\n\r\n",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nTransfer-Encoding: chunked\r\n\r\n2\r\n{}\r\n0\r\n",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nTransfer-Encoding: chunked\r\n\r\n2;x=y\r\n{}\r\n0\r\n\r\n",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 2\r\nLocation: https://bad.test/\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 2\r\n Fold: x\r\n\r\n{}",false,NULL);
 check("HTTP/1.1 200 OK\nContent-Type: application/json\nContent-Length: 2\n\n{}",false,NULL);
 for(size_t n=0;n<strlen(cl);n++){unsigned char out[100];size_t used=7;assert(!plz_http_release_body((const unsigned char*)cl,n,out,sizeof out,&used)&&!used);}
 unsigned char *raw=malloc(PLZ_HTTP_RAW_MAX+1),*out=malloc(PLZ_HTTP_BODY_MAX);assert(raw&&out);size_t n=(size_t)sprintf((char*)raw,"HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %u\r\n\r\n",PLZ_HTTP_BODY_MAX);memset(raw+n,'X',PLZ_HTTP_BODY_MAX);size_t used=0;assert(plz_http_release_body(raw,n+PLZ_HTTP_BODY_MAX,out,PLZ_HTTP_BODY_MAX,&used)&&used==PLZ_HTTP_BODY_MAX);assert(!plz_http_release_body(raw,PLZ_HTTP_RAW_MAX+1,out,PLZ_HTTP_BODY_MAX,&used)&&!used);free(raw);free(out);
 puts("PASS strict HTTP response 200 framing, length/chunked, hostile ambiguity, all truncations, exact 256KiB boundary");
}
