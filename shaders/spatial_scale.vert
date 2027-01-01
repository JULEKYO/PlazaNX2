// SPDX-License-Identifier: ISC
// Fullscreen source texture; no access to another process or game frame.
attribute vec2 a_position;
varying vec2 v_uv;
void main() {
    gl_Position=vec4(a_position,0.0,1.0);
    v_uv=a_position*0.5+0.5;
}
