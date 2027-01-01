// SPDX-License-Identifier: ISC
// Original spatial bilinear + bounded local unsharp filter. Not FSR/DLSS/XeSS.
precision highp float;
uniform sampler2D u_source;
uniform vec2 u_source_texel;
uniform float u_sharpness;
varying vec2 v_uv;
void main() {
    vec4 c=texture2D(u_source,v_uv);
    float k=clamp(u_sharpness,0.0,1.0);
    if(k<=0.0) { gl_FragColor=c; return; }
    vec3 n=texture2D(u_source,v_uv+vec2(0.0,u_source_texel.y)).rgb;
    vec3 s=texture2D(u_source,v_uv-vec2(0.0,u_source_texel.y)).rgb;
    vec3 e=texture2D(u_source,v_uv+vec2(u_source_texel.x,0.0)).rgb;
    vec3 w=texture2D(u_source,v_uv-vec2(u_source_texel.x,0.0)).rgb;
    vec3 lo=min(c.rgb,min(min(n,s),min(e,w)));
    vec3 hi=max(c.rgb,max(max(n,s),max(e,w)));
    vec3 average=(n+s+e+w)*0.25;
    vec3 rgb=clamp(c.rgb+k*(c.rgb-average),lo,hi);
    gl_FragColor=vec4(rgb,c.a);
}
