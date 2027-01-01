#!/usr/bin/env python3
# SPDX-License-Identifier: ISC
"""Compile and execute the original GLES2 scaler on a host EGL context.
Synthetic pixels only. Host renderer is reported; no Switch 2 FPS claim."""
import ctypes as C, os, math, time
from pathlib import Path
os.environ.setdefault('EGL_PLATFORM','surfaceless')
E=C.CDLL('libEGL.so.1'); G=C.CDLL('libGLESv2.so.2')
I=C.c_int; U=C.c_uint; P=C.c_void_p; F=C.c_float; S=C.c_char_p

def bind(lib,name,ret,args):
    f=getattr(lib,name); f.restype=ret; f.argtypes=args; return f
getdisplay=bind(E,'eglGetDisplay',P,[P]); init=bind(E,'eglInitialize',U,[P,C.POINTER(I),C.POINTER(I)])
choose=bind(E,'eglChooseConfig',U,[P,C.POINTER(I),C.POINTER(P),I,C.POINTER(I)])
bindapi=bind(E,'eglBindAPI',U,[U]); surface=bind(E,'eglCreatePbufferSurface',P,[P,P,C.POINTER(I)])
context=bind(E,'eglCreateContext',P,[P,P,P,C.POINTER(I)]); current=bind(E,'eglMakeCurrent',U,[P,P,P,P])
terminate=bind(E,'eglTerminate',U,[P]); destroycontext=bind(E,'eglDestroyContext',U,[P,P]); destroysurface=bind(E,'eglDestroySurface',U,[P,P])
D=getdisplay(None); major=I(); minor=I(); assert D and init(D,C.byref(major),C.byref(minor)); assert bindapi(0x30a0)
attrs=(I*13)(0x3033,1,0x3040,4,0x3024,8,0x3023,8,0x3022,8,0x3021,8,0x3038)
config=P(); number=I(); assert choose(D,attrs,C.byref(config),1,C.byref(number)) and number.value==1
surf=surface(D,config,(I*5)(0x3057,1280,0x3056,720,0x3038)); ctx=context(D,config,None,(I*3)(0x3098,2,0x3038)); assert surf and ctx and current(D,surf,surf,ctx)
shader=bind(G,'glCreateShader',U,[U]); shader_source=bind(G,'glShaderSource',None,[U,I,C.POINTER(S),C.POINTER(I)])
compile_shader=bind(G,'glCompileShader',None,[U]); shader_param=bind(G,'glGetShaderiv',None,[U,U,C.POINTER(I)]); shader_log=bind(G,'glGetShaderInfoLog',None,[U,I,C.POINTER(I),P])
program=bind(G,'glCreateProgram',U,[]); attach=bind(G,'glAttachShader',None,[U,U]); link=bind(G,'glLinkProgram',None,[U]); program_param=bind(G,'glGetProgramiv',None,[U,U,C.POINTER(I)]); program_log=bind(G,'glGetProgramInfoLog',None,[U,I,C.POINTER(I),P]); use=bind(G,'glUseProgram',None,[U])
attr=bind(G,'glGetAttribLocation',I,[U,S]); uniform=bind(G,'glGetUniformLocation',I,[U,S]); un1i=bind(G,'glUniform1i',None,[I,I]);un1f=bind(G,'glUniform1f',None,[I,F]);un2f=bind(G,'glUniform2f',None,[I,F,F]);
texgen=bind(G,'glGenTextures',None,[I,C.POINTER(U)]); texbind=bind(G,'glBindTexture',None,[U,U]); texparam=bind(G,'glTexParameteri',None,[U,U,I]); teximage=bind(G,'glTexImage2D',None,[U,I,I,I,I,I,U,U,P]);
viewport=bind(G,'glViewport',None,[I,I,I,I]); attrib_enable=bind(G,'glEnableVertexAttribArray',None,[U]); attrib_pointer=bind(G,'glVertexAttribPointer',None,[U,I,U,C.c_ubyte,I,P]); draw=bind(G,'glDrawArrays',None,[U,I,I]); read=bind(G,'glReadPixels',None,[I,I,I,I,U,U,P]); finish=bind(G,'glFinish',None,[]); err=bind(G,'glGetError',U,[]); info=bind(G,'glGetString',S,[U]);
delete_program=bind(G,'glDeleteProgram',None,[U]);delete_shader=bind(G,'glDeleteShader',None,[U]);delete_texture=bind(G,'glDeleteTextures',None,[I,C.POINTER(U)])
root=Path(__file__).resolve().parents[1]
def make(kind,file):
    source=(root/'shaders'/file).read_bytes(); s=shader(kind); ss=S(source); size=I(len(source)); shader_source(s,1,C.byref(ss),C.byref(size));compile_shader(s);ok=I();shader_param(s,0x8B81,C.byref(ok));log=C.create_string_buffer(4096);shader_log(s,len(log),None,log);assert ok.value,log.value;return s
vs=make(0x8B31,'spatial_scale.vert');fs=make(0x8B30,'spatial_scale.frag');pr=program();attach(pr,vs);attach(pr,fs);link(pr);ok=I();program_param(pr,0x8B82,C.byref(ok));log=C.create_string_buffer(4096);program_log(pr,len(log),None,log);assert ok.value,log.value;use(pr)
a=attr(pr,b'a_position'); u=uniform(pr,b'u_source');t=uniform(pr,b'u_source_texel');k=uniform(pr,b'u_sharpness');assert min(a,u,t,k)>=0
verts=(F*8)(-1,-1,1,-1,-1,1,1,1);attrib_enable(a);attrib_pointer(a,2,0x1406,0,0,verts)
texture=U();texgen(1,C.byref(texture));texbind(0x0DE1,texture);un1i(u,0)
for target,value in [(0x2801,0x2601),(0x2800,0x2601),(0x2802,0x812F),(0x2803,0x812F)]:texparam(0x0DE1,target,value)
def gpu(src,sw,sh,dw,dh,sharp):
    data=(C.c_ubyte*len(src)).from_buffer_copy(src); teximage(0x0DE1,0,0x1908,sw,sh,0,0x1908,0x1401,data); un2f(t,1/sw,1/sh);un1f(k,sharp);viewport(0,0,dw,dh);draw(0x0005,0,4);out=(C.c_ubyte*(dw*dh*4))();read(0,0,dw,dh,0x1908,0x1401,out);finish();assert err()==0;return bytes(out)
def sample(src,sw,sh,u,v):
    x=max(0,min(sw-1,u*sw-.5));y=max(0,min(sh-1,v*sh-.5));ix=int(x);iy=int(y);xx=min(sw-1,ix+1);yy=min(sh-1,iy+1);a=x-ix;b=y-iy
    return [(1-b)*((1-a)*src[(iy*sw+ix)*4+c]+a*src[(iy*sw+xx)*4+c])+b*((1-a)*src[(yy*sw+ix)*4+c]+a*src[(yy*sw+xx)*4+c]) for c in range(4)]
def ref(src,sw,sh,dw,dh,sharp):
    out=[]
    for y in range(dh):
        for x in range(dw):
            u=(x+.5)/dw;v=(y+.5)/dh;c=sample(src,sw,sh,u,v)
            if sharp:
                nn=[sample(src,sw,sh,u+du,v+dv) for du,dv in [(0,1/sh),(0,-1/sh),(1/sw,0),(-1/sw,0)]]
                for z in range(3):
                    values=[p[z] for p in nn]; c[z]=min(max(c[z]+sharp*(c[z]-sum(values)/4),min([c[z]]+values)),max([c[z]]+values))
            out.extend(round(v) for v in c)
    return bytes(out)
try:
    print('Host renderer:',info(0x1F01).decode(),'|',info(0x1F02).decode())
    # Native resolution and unequal scaling in both axes; alpha varies independently.
    src=bytes((17*x+12*y,21*x+13*y,40+11*x+7*y,60+20*x+10*y)[c] for y in range(5) for x in range(7) for c in range(4))
    assert gpu(src,7,5,7,5,0)==src
    for dw,dh in [(14,10),(19,13),(3,2)]:
        for sharp in [0,.5,1]:
            got=gpu(src,7,5,dw,dh,sharp);want=ref(src,7,5,dw,dh,sharp);maxerr=max(abs(a-b) for a,b in zip(got,want));assert maxerr<=2,(dw,dh,sharp,maxerr)
    constant=bytes([40,90,160,130])*4;assert gpu(constant,2,2,17,11,1)==bytes([40,90,160,130])*(17*11)
    bars=bytes((0 if x<4 else 200,50,100,255)[c] for y in range(3) for x in range(8) for c in range(4));a=gpu(bars,8,3,23,9,0);b=gpu(bars,8,3,23,9,1);assert a!=b and a[3::4]==b[3::4] and min(b[::4])==0 and max(b[::4])==200
    # Host timing is a software-renderer measurement including synchronous readback;
    # not a console GPU FPS benchmark. Input synthetic framebuffer only.
    frame=bytes([51,102,153,255])*(640*360);start=time.perf_counter();gpu(frame,640,360,1280,720,.4);elapsed=(time.perf_counter()-start)*1000
    print(f'PASS native identity, bilinear reference ±2, irregular up/down sampling, bounded sharpening, constant field, alpha preservation; one synthetic host 640x360→1280x720 draw/readback {elapsed:.2f} ms')
finally:
    delete_texture(1,C.byref(texture));delete_program(pr);delete_shader(vs);delete_shader(fs);current(D,None,None,None);destroycontext(D,ctx);destroysurface(D,surf);terminate(D)
