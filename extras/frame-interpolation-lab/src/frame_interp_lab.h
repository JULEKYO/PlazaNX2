/* SPDX-License-Identifier: ISC */
#ifndef PLZ_FRAME_INTERP_LAB_H
#define PLZ_FRAME_INTERP_LAB_H
#include <stdbool.h>
#include <stdint.h>
#include <GLES3/gl3.h>
/* Standalone synthetic proof. Every GL object belongs to caller's current
 * GLES3 context/thread; no external screen/frame capture. */
typedef struct {GLuint fbo,color,mask;} PlzFrameTarget;
typedef struct {int w,h,dx,dy;bool scene_ready;GLuint vao,scene,interp;PlzFrameTarget a,b,reference,blend,compensated;} PlzFrameLab;
/* All sizes bounded; 5 pairs of RGBA8 textures, no multisampling. */
bool plz_frame_lab_init(PlzFrameLab*,int w,int h);
void plz_frame_lab_close(PlzFrameLab*);
/* Synthetic moving rectangle over textured static background. Optional opaque
 * stationary slab exercises mask inconsistency/occlusion. Offset even/known. */
bool plz_frame_lab_scene(PlzFrameLab*,int dx,int dy,bool occluder);
/* Blend ignores motion, compensation requires explicitly valid integer-even
 * synthetic vector. Invalid input falls back to original A, flagged mask. */
bool plz_frame_lab_blend(PlzFrameLab*);
bool plz_frame_lab_compensate(PlzFrameLab*,int dx,int dy,bool known);
/* Blit own color or diagnostic fallback mask attachment to default framebuffer. */
bool plz_frame_lab_present(const PlzFrameLab*,const PlzFrameTarget*,bool mask,int out_w,int out_h);
/* Six-panel actual rendered comparison, same ordering as documentation. */
bool plz_frame_lab_present_grid(const PlzFrameLab*,int out_w,int out_h);
#endif
