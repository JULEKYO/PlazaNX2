/* SPDX-License-Identifier: ISC
 * Optional actual EXT_disjoint_timer_query. No glFinish or synchronous read.
 */
#include "gpu_timer.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdlib.h>
#include <string.h>
#define ELAPSED_EXT 0x88bf
#define DISJOINT_EXT 0x8fbb
#define QUERY_AVAILABLE_EXT 0x8867
#define QUERY_RESULT_EXT 0x8866
#define SLOTS 4u
typedef void (GL_APIENTRYP Gen)(GLsizei,GLuint*);
typedef void (GL_APIENTRYP Delete)(GLsizei,const GLuint*);
typedef void (GL_APIENTRYP Begin)(GLenum,GLuint);
typedef void (GL_APIENTRYP End)(GLenum);
typedef void (GL_APIENTRYP Available)(GLuint,GLenum,GLuint*);
typedef void (GL_APIENTRYP Value)(GLuint,GLenum,GLuint64*);
typedef struct {GLuint id;bool pending;unsigned frame,generation;} Slot;
struct PlzGpuTimer {Gen gen;Delete del;Begin begin;End end;Available available;Value value;Slot slots[SLOTS];bool enabled;int active;unsigned frame,generation,last_frame;PlzGpuTiming last;};
static bool extension(void){GLint n=0;glGetIntegerv(GL_NUM_EXTENSIONS,&n);if(n<0||n>16384)return false;for(GLint i=0;i<n;i++){const char*s=(const char*)glGetStringi(GL_EXTENSIONS,(GLuint)i);if(s&&!strcmp(s,"GL_EXT_disjoint_timer_query"))return true;}return false;}
PlzGpuTimer*plz_gpu_timer_open(void){
 if(!extension())return NULL;
 PlzGpuTimer*t=calloc(1,sizeof*t);if(!t)return NULL;t->active=-1;
 t->gen=(Gen)eglGetProcAddress("glGenQueriesEXT");t->del=(Delete)eglGetProcAddress("glDeleteQueriesEXT");t->begin=(Begin)eglGetProcAddress("glBeginQueryEXT");t->end=(End)eglGetProcAddress("glEndQueryEXT");t->available=(Available)eglGetProcAddress("glGetQueryObjectuivEXT");t->value=(Value)eglGetProcAddress("glGetQueryObjectui64vEXT");
 if(!t->gen||!t->del||!t->begin||!t->end||!t->available||!t->value){free(t);return NULL;}
 GLuint ids[SLOTS]={0};t->gen(SLOTS,ids);bool ok=glGetError()==GL_NO_ERROR;for(unsigned i=0;i<SLOTS;i++){t->slots[i].id=ids[i];if(!ids[i])ok=false;}
 if(!ok){t->del(SLOTS,ids);free(t);return NULL;}t->last.supported=true;return t;
}
void plz_gpu_timer_begin(PlzGpuTimer*t,bool enabled){
 if(!t||!t->last.supported||t->active>=0)return;
 t->frame++;if(t->enabled!=enabled){t->enabled=enabled;t->generation++;t->last.valid=false;}
 bool pending=false;for(unsigned i=0;i<SLOTS;i++)pending|=t->slots[i].pending;if(!enabled&&!pending)return;
 GLint disjoint=0;glGetIntegerv(DISJOINT_EXT,&disjoint);if(glGetError()!=GL_NO_ERROR){t->last.supported=t->last.valid=false;return;}if(disjoint){t->last.valid=false;t->generation++;}
 for(unsigned i=0;i<SLOTS;i++){Slot*s=&t->slots[i];if(!s->pending)continue;GLuint ready=0;t->available(s->id,QUERY_AVAILABLE_EXT,&ready);if(!ready)continue;GLuint64 ns=0;t->value(s->id,QUERY_RESULT_EXT,&ns);s->pending=false;
  if(enabled&&!disjoint&&s->generation==t->generation&&ns&&ns<=UINT64_C(10000000000)){
   if(!t->last.valid||(int32_t)(s->frame-t->last_frame)>0){t->last.valid=true;t->last.elapsed_ns=ns;t->last_frame=s->frame;}
  }
 }
 if(glGetError()!=GL_NO_ERROR){t->last.supported=t->last.valid=false;return;}
 if(!enabled)return;
 for(unsigned i=0;i<SLOTS;i++)if(!t->slots[i].pending){t->active=(int)i;t->slots[i].frame=t->frame;t->slots[i].generation=t->generation;t->begin(ELAPSED_EXT,t->slots[i].id);if(glGetError()!=GL_NO_ERROR){t->active=-1;t->last.supported=t->last.valid=false;}break;}
}
void plz_gpu_timer_end(PlzGpuTimer*t){if(t&&t->active>=0){t->end(ELAPSED_EXT);if(glGetError()==GL_NO_ERROR)t->slots[t->active].pending=true;else t->last.supported=t->last.valid=false;t->active=-1;}}
PlzGpuTiming plz_gpu_timer_read(const PlzGpuTimer*t){if(!t)return(PlzGpuTiming){0};PlzGpuTiming r=t->last;r.frames_ago=t->frame-t->last_frame;if(r.frames_ago>120)r.valid=false;return r;}
void plz_gpu_timer_close(PlzGpuTimer*t){if(!t)return;plz_gpu_timer_end(t);GLuint ids[SLOTS];for(unsigned i=0;i<SLOTS;i++)ids[i]=t->slots[i].id;t->del(SLOTS,ids);free(t);}
