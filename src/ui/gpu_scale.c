/* SPDX-License-Identifier: ISC */
#include "gpu_scale.h"
#include <GLES3/gl3.h>
#include <stdlib.h>
#include <string.h>
struct PlzGpuScale {GLuint program,vao,fbo,texture;GLint input,texel,sharp;GLint draw,read;int width,height;uint32_t clear;PlzGpuScaleInfo info;bool in_frame;};
const char*plz_gpu_scale_name(PlzGpuScaleMode m){static const char*const names[]={"Native (default)","Quality spatial scaling","Travel spatial scaling"};return m==PLZ_GPU_SCALE_EXPLICIT?"Explicit cooperative pair":(unsigned)m<PLZ_GPU_SCALE_COUNT?names[m]:"Invalid mode";}
bool plz_gpu_scale_geometry(PlzGpuScaleMode mode,int w,int h,PlzGpuScaleInfo*out){if(!out)return false;memset(out,0,sizeof*out);if((unsigned)mode>=PLZ_GPU_SCALE_COUNT||w<1||h<1||w>4096||h>4096)return false;int vw=w,vh=h;if((int64_t)w*720>(int64_t)h*1280)vw=h*1280/720;else vh=w*720/1280;if(vw<1||vh<1)return false;out->requested=mode;out->active=PLZ_GPU_SCALE_NATIVE;out->output_w=out->render_w=w;out->output_h=out->render_h=h;out->output_viewport=(PlzRect){(w-vw)/2,(h-vh)/2,vw,vh};out->render_percent=100;if(mode==PLZ_GPU_SCALE_NATIVE)return true;int units=vw/16;if(vh/9<units)units=vh/9;int render=units*(mode==PLZ_GPU_SCALE_QUALITY?85:70)/100;/* 960x540 avoids excessively degrading small UI text. */if(render<60)render=60;if(render>=units){out->fallback=true;return true;}out->active=mode;out->render_w=render*16;out->render_h=render*9;out->render_percent=(unsigned)((render*1600+vw/2)/vw);out->offscreen_bytes=(size_t)out->render_w*(size_t)out->render_h*4u;return true;}
PlzGpuScale*plz_gpu_scale_new(void){return calloc(1,sizeof(PlzGpuScale));}
static void free_target(PlzGpuScale*s){if(s->fbo)glDeleteFramebuffers(1,&s->fbo);if(s->texture)glDeleteTextures(1,&s->texture);s->fbo=s->texture=0;s->width=s->height=0;}
static void restore(PlzGpuScale*s){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,(GLuint)s->draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,(GLuint)s->read);}
void plz_gpu_scale_free(PlzGpuScale*s){if(!s)return;if(s->in_frame&&s->info.active!=PLZ_GPU_SCALE_NATIVE)restore(s);free_target(s);if(s->vao)glDeleteVertexArrays(1,&s->vao);if(s->program)glDeleteProgram(s->program);free(s);}
static const char*const vert="#version 300 es\nprecision highp float;out vec2 uv;void main(){vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));uv=p;gl_Position=vec4(p*2.0-1.0,0.0,1.0);}";
static const char*const frag="#version 300 es\nprecision highp float;in vec2 uv;out vec4 out_color;uniform sampler2D source;uniform vec2 texel;uniform float sharpness;void main(){vec4 c=texture(source,uv);float k=clamp(sharpness,0.0,1.0);if(k<=0.0){out_color=c;return;}vec3 n=texture(source,uv+vec2(0,texel.y)).rgb,s=texture(source,uv-vec2(0,texel.y)).rgb,e=texture(source,uv+vec2(texel.x,0)).rgb,w=texture(source,uv-vec2(texel.x,0)).rgb;vec3 lo=min(c.rgb,min(min(n,s),min(e,w))),hi=max(c.rgb,max(max(n,s),max(e,w)));out_color=vec4(clamp(c.rgb+k*(c.rgb-(n+s+e+w)*0.25),lo,hi),c.a);}";
static GLuint shader(GLenum kind,const char*source){GLuint shader=glCreateShader(kind);if(!shader)return 0;glShaderSource(shader,1,&source,NULL);glCompileShader(shader);GLint ok=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);if(!ok){glDeleteShader(shader);return 0;}return shader;}
static bool program(PlzGpuScale*s){if(s->program)return true;GLuint v=shader(GL_VERTEX_SHADER,vert),f=shader(GL_FRAGMENT_SHADER,frag),p=0,vao=0;if(!v||!f)goto fail;p=glCreateProgram();if(!p)goto fail;glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok)goto fail;GLint input=glGetUniformLocation(p,"source"),texel=glGetUniformLocation(p,"texel"),sharp=glGetUniformLocation(p,"sharpness");if(input<0||texel<0||sharp<0)goto fail;glGenVertexArrays(1,&vao);if(!vao||glGetError()!=GL_NO_ERROR)goto fail;s->program=p;s->vao=vao;s->input=input;s->texel=texel;s->sharp=sharp;glDeleteShader(v);glDeleteShader(f);return true;
fail:if(vao)glDeleteVertexArrays(1,&vao);if(p)glDeleteProgram(p);if(v)glDeleteShader(v);if(f)glDeleteShader(f);return false;}
static bool target(PlzGpuScale*s,int w,int h){if(s->fbo&&s->width==w&&s->height==h){glBindFramebuffer(GL_FRAMEBUFFER,s->fbo);return true;}free_target(s);GLint max=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&max);if(w>max||h>max)return false;glGenTextures(1,&s->texture);if(!s->texture)return false;glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,s->texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);glGenFramebuffers(1,&s->fbo);if(!s->fbo)goto fail;glBindFramebuffer(GL_FRAMEBUFFER,s->fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,s->texture,0);if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE||glGetError()!=GL_NO_ERROR)goto fail;s->width=w;s->height=h;return true;
fail:free_target(s);return false;}
bool plz_gpu_scale_begin(PlzGpuScale*s,PlzGpuScaleMode mode,int w,int h,uint32_t clear,PlzGpuScaleInfo*out){if(!s||s->in_frame||!out||!plz_gpu_scale_geometry(mode,w,h,&s->info))return false;s->clear=clear;s->in_frame=true;if(s->info.active==PLZ_GPU_SCALE_NATIVE){free_target(s);*out=s->info;return true;}glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&s->draw);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&s->read);if(s->info.active!=PLZ_GPU_SCALE_NATIVE&&(!program(s)||!target(s,s->info.render_w,s->info.render_h))){restore(s);free_target(s);(void)plz_gpu_scale_geometry(PLZ_GPU_SCALE_NATIVE,w,h,&s->info);s->info.requested=mode;s->info.fallback=true;/* Discard GL allocation error once; current frame now uses existing native target. */(void)glGetError();}*out=s->info;return true;}
bool plz_gpu_scale_begin_pair(PlzGpuScale*s,int iw,int ih,int ow,int oh,uint32_t clear,PlzGpuScaleInfo*out){
 if(!s||s->in_frame||!out||!plz_gpu_scale_geometry(PLZ_GPU_SCALE_NATIVE,ow,oh,&s->info))return false;
 GLint max=0,viewport[2]={0};glGetIntegerv(GL_MAX_TEXTURE_SIZE,&max);glGetIntegerv(GL_MAX_VIEWPORT_DIMS,viewport);if(ow>viewport[0]||oh>viewport[1])return false;
 s->clear=clear;s->in_frame=true;s->info.requested=PLZ_GPU_SCALE_EXPLICIT;
 /* Only the lab's own exact 16:9 integer dimensions. Nonmatching aspect,
    downscaling, or unsupported texture stays native without substitution. */
 bool allowed=iw>=960&&ih>=540&&iw<=max&&ih<=max&&iw<ow&&ih<oh&&(int64_t)iw*9==(int64_t)ih*16&&(int64_t)ow*9==(int64_t)oh*16;
 if(allowed){glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&s->draw);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&s->read);if(program(s)&&target(s,iw,ih)){s->info.active=PLZ_GPU_SCALE_EXPLICIT;s->info.render_w=iw;s->info.render_h=ih;s->info.render_percent=(unsigned)((iw*100+ow/2)/ow);s->info.offscreen_bytes=(size_t)iw*ih*4u;*out=s->info;return true;}restore(s);(void)glGetError();}
 free_target(s);s->info.fallback=true;*out=s->info;return true;
}
const char*plz_gpu_scale_profile_name(PlzGpuScaleProfile profile){
 static const char*const names[]={"Native","Quality","Travel","720p -> 1080p","1080p -> 1440p","1080p -> 2160p"};
 return (unsigned)profile<PLZ_SCALE_PROFILE_COUNT?names[profile]:"Invalid profile";
}
bool plz_gpu_scale_begin_profile(PlzGpuScale*s,PlzGpuScaleProfile profile,int aw,int ah,uint32_t clear,PlzGpuScaleInfo*out,bool*mismatch){
 if(!out||!mismatch||(unsigned)profile>=PLZ_SCALE_PROFILE_COUNT)return false;
 *mismatch=false;
 if(profile<=PLZ_SCALE_PROFILE_TRAVEL)return plz_gpu_scale_begin(s,(PlzGpuScaleMode)profile,aw,ah,clear,out);
 GLint viewport[2]={0};glGetIntegerv(GL_MAX_VIEWPORT_DIMS,viewport);if(aw<1||ah<1||aw>viewport[0]||ah>viewport[1])return false;
 static const int pairs[][4]={{1280,720,1920,1080},{1920,1080,2560,1440},{1920,1080,3840,2160}};
 const int*p=pairs[profile-PLZ_SCALE_PROFILE_720_1080];
 if(aw!=p[2]||ah!=p[3]){
  *mismatch=true;
  if(!plz_gpu_scale_begin(s,PLZ_GPU_SCALE_NATIVE,aw,ah,clear,out))return false;
  out->requested=PLZ_GPU_SCALE_EXPLICIT;out->fallback=true;return true;
 }
 return plz_gpu_scale_begin_pair(s,p[0],p[1],aw,ah,clear,out);
}
bool plz_gpu_scale_finish(PlzGpuScale*s,float sharpness){if(!s||!s->in_frame)return false;s->in_frame=false;if(s->info.active==PLZ_GPU_SCALE_NATIVE)return true;restore(s);if(!(sharpness>=0.0f))sharpness=0;else if(sharpness>1.0f)sharpness=1.0f;glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glDisable(GL_SCISSOR_TEST);glDisable(GL_CULL_FACE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glClearColor(((s->clear>>16)&255u)/255.0f,((s->clear>>8)&255u)/255.0f,(s->clear&255u)/255.0f,1);glClear(GL_COLOR_BUFFER_BIT);PlzRect q=s->info.output_viewport;glViewport(q.x,q.y,q.w,q.h);glUseProgram(s->program);glBindVertexArray(s->vao);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,s->texture);glUniform1i(s->input,0);glUniform2f(s->texel,1.0f/s->width,1.0f/s->height);glUniform1f(s->sharp,sharpness);glDrawArrays(GL_TRIANGLES,0,3);return glGetError()==GL_NO_ERROR;}
