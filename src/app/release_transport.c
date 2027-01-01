/* SPDX-License-Identifier: ISC */
#include "release_transport.h"
#include "release_check.h"
#include <stdlib.h>
#include <string.h>
#ifdef PLZ_RELEASE_CURL
#include <curl/curl.h>
#define BODY_MAX (256u*1024u)
typedef struct {CURL*easy;char *data;size_t used;bool done;} Job;
struct PlzReleaseTransport {CURLM*multi;Job job[PLZ_UPDATE_COUNT];};
static size_t receive(char*ptr,size_t size,size_t nmemb,void*context){
 Job*j=context;if(size&&nmemb>BODY_MAX/size)return 0;size_t n=size*nmemb;
 if(n>BODY_MAX-j->used)return 0;
 memcpy(j->data+j->used,ptr,n);j->used+=n;return n;
}
void plz_release_transport_free(PlzReleaseTransport*t){
 if(!t)return;
 for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++){
  Job*j=&t->job[i];if(j->easy){if(t->multi)curl_multi_remove_handle(t->multi,j->easy);curl_easy_cleanup(j->easy);}free(j->data);
 }
 if(t->multi)curl_multi_cleanup(t->multi);
 free(t);curl_global_cleanup();
}
PlzReleaseTransport*plz_release_transport_start(void){
 if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return NULL;
 const curl_version_info_data*v=curl_version_info(CURLVERSION_NOW);
 /* A blocking DNS resolver violates the menu frame budget. */
 if(!v||!(v->features&CURL_VERSION_SSL)||!(v->features&CURL_VERSION_ASYNCHDNS)){curl_global_cleanup();return NULL;}
 PlzReleaseTransport*t=calloc(1,sizeof*t);if(!t){curl_global_cleanup();return NULL;}
 t->multi=curl_multi_init();if(!t->multi)goto fail;
 for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++){
  Job*j=&t->job[i];j->data=malloc(BODY_MAX);j->easy=curl_easy_init();if(!j->data||!j->easy)goto fail;
#define SET(k,val) if(curl_easy_setopt(j->easy,k,val)!=CURLE_OK)goto fail
  SET(CURLOPT_URL,plz_update_api((PlzUpdateComponent)i));
#if LIBCURL_VERSION_NUM >= 0x075500
  SET(CURLOPT_PROTOCOLS_STR,"https");
#else
  SET(CURLOPT_PROTOCOLS,(long)CURLPROTO_HTTPS);
#endif
  SET(CURLOPT_FOLLOWLOCATION,0L);
  SET(CURLOPT_SSL_VERIFYPEER,1L);
  SET(CURLOPT_SSL_VERIFYHOST,2L);
  SET(CURLOPT_CONNECTTIMEOUT_MS,6000L);
  SET(CURLOPT_TIMEOUT_MS,15000L);
  SET(CURLOPT_NOSIGNAL,1L);
  SET(CURLOPT_MAXFILESIZE_LARGE,(curl_off_t)BODY_MAX);
  SET(CURLOPT_USERAGENT,"Plaza-NX2-ReleaseCheck");
  SET(CURLOPT_WRITEFUNCTION,receive);
  SET(CURLOPT_WRITEDATA,j);
  SET(CURLOPT_PRIVATE,j);
#undef SET
  if(curl_multi_add_handle(t->multi,j->easy)!=CURLM_OK)goto fail;
 }
 return t;
 fail:plz_release_transport_free(t);return NULL;
}
bool plz_release_transport_tick(PlzReleaseTransport*t,PlzUpdateCenter*c){
 if(!t||!c)return true;
 int running;CURLMcode m=curl_multi_perform(t->multi,&running);
 if(m!=CURLM_OK){for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(!t->job[i].done)plz_update_error(c,(PlzUpdateComponent)i);return true;}
 int remaining;CURLMsg*msg;
 while((msg=curl_multi_info_read(t->multi,&remaining))){
  if(msg->msg!=CURLMSG_DONE)continue;
  for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++){
   Job*j=&t->job[i];if(j->easy!=msg->easy_handle||j->done)continue;
   long status=0;curl_easy_getinfo(j->easy,CURLINFO_RESPONSE_CODE,&status);
   if(msg->data.result!=CURLE_OK||status!=200||!plz_release_parse(c,(PlzUpdateComponent)i,j->data,j->used))plz_update_error(c,(PlzUpdateComponent)i);
   j->done=true;
  }
 }
 for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(!t->job[i].done)return false;
 return true;
}
#else
struct PlzReleaseTransport {int unused;};
PlzReleaseTransport*plz_release_transport_start(void){return NULL;}
bool plz_release_transport_tick(PlzReleaseTransport*t,PlzUpdateCenter*c){(void)t;(void)c;return true;}
void plz_release_transport_free(PlzReleaseTransport*t){(void)t;}
#endif
