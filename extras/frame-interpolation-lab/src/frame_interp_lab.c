/* SPDX-License-Identifier: ISC */
#include "frame_interp_lab.h"
#include <string.h>
#include <stdio.h>

static const char*vertex=
 "#version 300 es\n"
 "void main(){ vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); gl_Position=vec4(p*2.0-1.0,0.0,1.0); }\n";
static const char*scene_fragment=
 "#version 300 es\nprecision highp float; precision highp int;\n"
 "uniform ivec2 size; uniform ivec2 pos; uniform bool slab;\n"
 "layout(location=0) out vec4 color; layout(location=1) out vec4 mask;\n"
 "void main(){ivec2 p=ivec2(gl_FragCoord.xy); ivec2 q=p-pos; ivec2 extent=size/5;\n"
 "bool object=all(greaterThanEqual(q,ivec2(0)))&&all(lessThan(q,extent));\n"
 "bool occluder=slab&&p.x>=size.x/2&&p.x<size.x/2+size.x/12&&p.y>=size.y/9&&p.y<size.y*8/9;\n"
 "int grid=((p.x/24)+(p.y/24))&1; vec3 bg=vec3(0.10,0.15,0.23)+float(grid)*vec3(0.035,0.050,0.055);\n"
 "if(p.x%64==0||p.y%64==0) bg+=vec3(.08,.10,.10);\n"
 "vec3 fg=vec3(.92,.56,.11); if(((q.x/10)+(q.y/10))%2==0)fg=vec3(.12,.75,.91);\n"
 "if(q.x<4||q.y<4||q.x>=extent.x-4||q.y>=extent.y-4)fg=vec3(.96,.96,.96);\n"
 "if(occluder){color=vec4(.37,.24,.63,1.0);mask=vec4(0.0,1.0,0.0,1.0);}\n"
 "else if(object){color=vec4(fg,1.0);mask=vec4(1.0,0.0,0.0,1.0);}\n"
 "else{color=vec4(bg,1.0);mask=vec4(0.0,0.0,0.0,1.0);}}\n";
/* Class masks are exact opaque synthetic ownership, not estimated flow. A
 * projected pixel has foreground correspondence only if both endpoint masks
 * support it. Else static BG/occluder is copied only from a visible endpoint. */
static const char*interp_fragment=
 "#version 300 es\nprecision highp float; precision highp int;\n"
 "uniform sampler2D a,b,ma,mb; uniform ivec2 size,move_a,move_b; uniform float fraction; uniform int mode;\n"
 "layout(location=0) out vec4 color; layout(location=1) out vec4 flags;\n"
 "bool inside(ivec2 p){return all(greaterThanEqual(p,ivec2(0)))&&all(lessThan(p,size));}\n"
 "int cls(sampler2D t,ivec2 p){vec4 m=texelFetch(t,p,0);return m.r>.5?1:m.g>.5?2:0;}\n"
 "void main(){ivec2 p=ivec2(gl_FragCoord.xy);vec4 ca=texelFetch(a,p,0),cb=texelFetch(b,p,0);\n"
 "flags=vec4(0.0,0.0,0.0,1.0);\n"
 "if(mode==0){color=mix(ca,cb,fraction);return;}\n"
 "if(mode==2){color=ca;flags=vec4(1.0,0.0,0.0,1.0);return;}\n"
 "int c0=cls(ma,p),c1=cls(mb,p);\n"
 "if(c0==2&&c1==2){color=ca;return;}\n"
 "ivec2 pa=p-move_a,pb=p+move_b; bool va=inside(pa),vb=inside(pb);\n"
 "int aa=va?cls(ma,pa):-1,bb=vb?cls(mb,pb):-1;\n"
 "if(aa==1&&bb==1){color=mix(texelFetch(a,pa,0),texelFetch(b,pb,0),fraction);return;}\n"
 "if(aa==1||bb==1){color=ca;flags=vec4(1.0,0.0,0.0,1.0);return;}\n"
 "if(c0==0&&c1==0){color=ca;return;}\n"
 "if(c0==0){color=ca;return;} if(c1==0){color=cb;return;}\n"
 "if(c0==2||c1==2){color=ca;flags=vec4(1.0,0.0,0.0,1.0);return;}\n"
 "color=ca;flags=vec4(1.0,0.0,0.0,1.0);}\n";

static GLuint shader(GLenum type,const char*s){GLuint h=glCreateShader(type);if(!h)return 0;glShaderSource(h,1,&s,NULL);glCompileShader(h);GLint ok=0;glGetShaderiv(h,GL_COMPILE_STATUS,&ok);if(!ok){char log[512];glGetShaderInfoLog(h,sizeof log,NULL,log);fprintf(stderr,"GLES shader: %.500s\n",log);glDeleteShader(h);return 0;}return h;}
static GLuint program(const char*s){GLuint v=shader(GL_VERTEX_SHADER,vertex),f=shader(GL_FRAGMENT_SHADER,s),p=0;if(v&&f){p=glCreateProgram();if(p){glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[512];glGetProgramInfoLog(p,sizeof log,NULL,log);fprintf(stderr,"GLES link: %.500s\n",log);glDeleteProgram(p);p=0;}}}if(v)glDeleteShader(v);if(f)glDeleteShader(f);return p;}
static void free_target(PlzFrameTarget*t){if(t->fbo)glDeleteFramebuffers(1,&t->fbo);if(t->color)glDeleteTextures(1,&t->color);if(t->mask)glDeleteTextures(1,&t->mask);memset(t,0,sizeof*t);}
static bool target(PlzFrameTarget*t,int w,int h){glGenFramebuffers(1,&t->fbo);glBindFramebuffer(GL_FRAMEBUFFER,t->fbo);GLuint tex[2]={0};glGenTextures(2,tex);t->color=tex[0];t->mask=tex[1];if(!t->fbo||!t->color||!t->mask)return false;for(unsigned i=0;i<2;i++){glBindTexture(GL_TEXTURE_2D,tex[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+i,GL_TEXTURE_2D,tex[i],0);}GLenum buf[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,buf);return glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE&&glGetError()==GL_NO_ERROR;}
void plz_frame_lab_close(PlzFrameLab*l){if(!l)return;glBindFramebuffer(GL_FRAMEBUFFER,0);free_target(&l->a);free_target(&l->b);free_target(&l->reference);free_target(&l->blend);free_target(&l->compensated);if(l->scene)glDeleteProgram(l->scene);if(l->interp)glDeleteProgram(l->interp);if(l->vao)glDeleteVertexArrays(1,&l->vao);memset(l,0,sizeof*l);}
bool plz_frame_lab_init(PlzFrameLab*l,int w,int h){if(!l||w<160||h<90||w>1920||h>1080)return false;memset(l,0,sizeof*l);l->w=w;l->h=h;GLint max=0;glGetIntegerv(GL_MAX_DRAW_BUFFERS,&max);if(max<2)return false;l->scene=program(scene_fragment);l->interp=program(interp_fragment);glGenVertexArrays(1,&l->vao);if(!l->scene||!l->interp||!l->vao||!target(&l->a,w,h)||!target(&l->b,w,h)||!target(&l->reference,w,h)||!target(&l->blend,w,h)||!target(&l->compensated,w,h)){plz_frame_lab_close(l);return false;}glBindFramebuffer(GL_FRAMEBUFFER,0);return true;}
static void draw_begin(const PlzFrameLab*l,const PlzFrameTarget*t,GLuint p){glBindFramebuffer(GL_FRAMEBUFFER,t->fbo);glViewport(0,0,l->w,l->h);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glDisable(GL_DITHER);glUseProgram(p);glBindVertexArray(l->vao);glUniform2i(glGetUniformLocation(p,"size"),l->w,l->h);}
static void scene_one(const PlzFrameLab*l,const PlzFrameTarget*t,int x,int y,bool slab){draw_begin(l,t,l->scene);glUniform2i(glGetUniformLocation(l->scene,"pos"),x,y);glUniform1i(glGetUniformLocation(l->scene,"slab"),slab);glDrawArrays(GL_TRIANGLES,0,3);}
bool plz_frame_lab_scene(PlzFrameLab*l,int dx,int dy,bool slab){if(!l||!l->scene||dx>l->w||dx< -l->w||dy>l->h||dy< -l->h)return false;l->scene_ready=false;int x=l->w/4,y=l->h/3;scene_one(l,&l->a,x,y,slab);scene_one(l,&l->b,x+dx,y+dy,slab);scene_one(l,&l->reference,x+dx/2,y+dy/2,slab);l->dx=dx;l->dy=dy;l->base_x=x;l->base_y=y;l->slab=slab;l->scene_ready=glGetError()==GL_NO_ERROR;return l->scene_ready;}
static void bind_texture(GLuint p,const char*name,int unit,GLuint t){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,t);glUniform1i(glGetUniformLocation(p,name),unit);}
static bool fraction_ok(unsigned n,unsigned d){return (d==2||d==3)&&n&&n<d;}
static bool interp(const PlzFrameLab*l,const PlzFrameTarget*t,int mode,int dx,int dy,unsigned n,unsigned d){if(!l||!l->interp||!l->scene_ready||!fraction_ok(n,d))return false;draw_begin(l,t,l->interp);bind_texture(l->interp,"a",0,l->a.color);bind_texture(l->interp,"b",1,l->b.color);bind_texture(l->interp,"ma",2,l->a.mask);bind_texture(l->interp,"mb",3,l->b.mask);glUniform1i(glGetUniformLocation(l->interp,"mode"),mode);int ax=dx*(int)n/(int)d,ay=dy*(int)n/(int)d;glUniform2i(glGetUniformLocation(l->interp,"move_a"),ax,ay);glUniform2i(glGetUniformLocation(l->interp,"move_b"),dx-ax,dy-ay);glUniform1f(glGetUniformLocation(l->interp,"fraction"),(float)n/(float)d);glDrawArrays(GL_TRIANGLES,0,3);return glGetError()==GL_NO_ERROR;}
bool plz_frame_lab_fraction_reference(PlzFrameLab*l,unsigned n,unsigned d){if(!l||!l->scene_ready||!fraction_ok(n,d)||l->dx%(int)d||l->dy%(int)d)return false;scene_one(l,&l->reference,l->base_x+l->dx*(int)n/(int)d,l->base_y+l->dy*(int)n/(int)d,l->slab);return glGetError()==GL_NO_ERROR;}
bool plz_frame_lab_fraction_blend(PlzFrameLab*l,unsigned n,unsigned d){return l&&interp(l,&l->blend,0,0,0,n,d);}
bool plz_frame_lab_fraction_compensate(PlzFrameLab*l,int dx,int dy,bool known,unsigned n,unsigned d){if(!l||!fraction_ok(n,d))return false;bool supported=known&&dx==l->dx&&dy==l->dy&&dx%(int)d==0&&dy%(int)d==0&&dx<=l->w&&dx>=-l->w&&dy<=l->h&&dy>=-l->h;return interp(l,&l->compensated,supported?1:2,supported?dx:0,supported?dy:0,n,d);}
bool plz_frame_lab_blend(PlzFrameLab*l){return plz_frame_lab_fraction_blend(l,1,2);}
bool plz_frame_lab_compensate(PlzFrameLab*l,int dx,int dy,bool known){return plz_frame_lab_fraction_compensate(l,dx,dy,known,1,2);}
bool plz_frame_cadence_reset(PlzFrameCadence*c,unsigned factor,bool known,bool slab){if(!c||factor<1||factor>3)return false;*c=(PlzFrameCadence){.factor=factor,.direction=1,.known=known,.slab=slab};return true;}
bool plz_frame_cadence_step(PlzFrameLab*l,PlzFrameCadence*c,PlzFrameCadenceFrame*out){
 if(!l||!c||!out||l->w!=1280||l->h!=720||!l->scene||c->factor<1||c->factor>3||c->phase>c->factor)return false;
 *out=(PlzFrameCadenceFrame){0};
 if(!c->initialized){c->x=l->w/4;scene_one(l,&l->a,c->x,l->h/3,c->slab);if(glGetError()!=GL_NO_ERROR)return false;c->initialized=true;c->rendered++;out->target=&l->a;return true;}
 if(!c->phase){
  /* Multiples of 12 are exact for both 2 and 3 fractions. Reverse before
   * the bounded synthetic travel limit. Existing B is the next shared A. */
  int next=c->x+c->direction*12;
  if(next<l->w/4||next>l->w/2){c->direction=-c->direction;next=c->x+c->direction*12;}
  l->dx=next-c->x;l->dy=0;l->base_x=c->x;l->base_y=l->h/3;l->slab=c->slab;
  scene_one(l,&l->b,next,l->base_y,c->slab);l->scene_ready=glGetError()==GL_NO_ERROR;if(!l->scene_ready)return false;
  c->rendered++;c->phase=1;
 }
 if(c->phase<c->factor){
  unsigned n=c->phase;if(!plz_frame_lab_fraction_compensate(l,l->dx,l->dy,c->known,n,c->factor))return false;
  c->attempted++;c->phase++;*out=(PlzFrameCadenceFrame){&l->compensated,true,n,c->factor};return true;
 }
 c->x+=l->dx;PlzFrameTarget tmp=l->a;l->a=l->b;l->b=tmp;c->phase=0;out->target=&l->a;return true;
}
bool plz_frame_lab_present(const PlzFrameLab*l,const PlzFrameTarget*t,bool mask,int w,int h){if(!l||!t||!t->fbo||w<=0||h<=0||w>4096||h>4096)return false;glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glDisable(GL_SCISSOR_TEST);glClearColor(.02f,.03f,.05f,1);glClear(GL_COLOR_BUFFER_BIT);glBindFramebuffer(GL_READ_FRAMEBUFFER,t->fbo);glReadBuffer(mask?GL_COLOR_ATTACHMENT1:GL_COLOR_ATTACHMENT0);int vw=w,vh=(int)((int64_t)w*l->h/l->w);if(vh>h){vh=h;vw=(int)((int64_t)h*l->w/l->h);}int x=(w-vw)/2,y=(h-vh)/2;glBlitFramebuffer(0,0,l->w,l->h,x,y,x+vw,y+vh,GL_COLOR_BUFFER_BIT,GL_NEAREST);glBindFramebuffer(GL_FRAMEBUFFER,0);return glGetError()==GL_NO_ERROR;}

bool plz_frame_lab_present_grid(const PlzFrameLab*l,int w,int h){
 if(!l||!l->scene_ready||w<160||h<90||w>4096||h>4096)return false;
 const PlzFrameTarget*t[]={&l->a,&l->b,&l->reference,&l->blend,&l->compensated,&l->compensated};
 glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glDisable(GL_SCISSOR_TEST);glClearColor(.02f,.03f,.05f,1);glClear(GL_COLOR_BUFFER_BIT);
 int cw=w/3,ch=h/2,gap=8;
 int vw=cw-gap,vh=(int)((int64_t)vw*l->h/l->w);if(vh>ch-gap){vh=ch-gap;vw=(int)((int64_t)vh*l->w/l->h);}
 if(vw<=0||vh<=0)return false;
 for(unsigned i=0;i<6;i++){
  int x=(int)(i%3)*cw+(cw-vw)/2,y=(int)(1-i/3)*ch+(ch-vh)/2;
  glBindFramebuffer(GL_READ_FRAMEBUFFER,t[i]->fbo);glReadBuffer(i==5?GL_COLOR_ATTACHMENT1:GL_COLOR_ATTACHMENT0);
  glBlitFramebuffer(0,0,l->w,l->h,x,y,x+vw,y+vh,GL_COLOR_BUFFER_BIT,GL_NEAREST);
 }
 glBindFramebuffer(GL_FRAMEBUFFER,0);return glGetError()==GL_NO_ERROR;
}
