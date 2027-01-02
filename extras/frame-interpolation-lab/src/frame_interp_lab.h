/* SPDX-License-Identifier: ISC */
#ifndef PLZ_FRAME_INTERP_LAB_H
#define PLZ_FRAME_INTERP_LAB_H
#include <stdbool.h>
#include <stdint.h>
#include <GLES3/gl3.h>
/* Standalone synthetic proof. Every GL object belongs to caller's current
 * GLES3 context/thread; no external screen/frame capture. */
typedef struct {GLuint fbo,color,mask;} PlzFrameTarget;
typedef struct {int w,h,dx,dy,base_x,base_y;bool scene_ready,slab;GLuint vao,scene,interp;PlzFrameTarget a,b,reference,blend,compensated;} PlzFrameLab;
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
/* Own synthetic endpoints only: exact integer 1/2, 1/3 and 2/3 displacement. */
bool plz_frame_lab_fraction_reference(PlzFrameLab*,unsigned numerator,unsigned denominator);
bool plz_frame_lab_fraction_compensate(PlzFrameLab*,int dx,int dy,bool known,unsigned numerator,unsigned denominator);
bool plz_frame_lab_fraction_blend(PlzFrameLab*,unsigned numerator,unsigned denominator);
/* Own synthetic display sequence: initialize one A, render each new B once,
 * reuse B as next A; generation uses future endpoint and known exact motion.
 * These are draw/attempt counts, not a physical refresh guarantee. */
typedef struct {unsigned factor,phase;int x,direction;bool initialized,known,slab;uint64_t rendered,attempted;} PlzFrameCadence;
typedef struct {const PlzFrameTarget*target;bool generated;unsigned numerator,denominator;} PlzFrameCadenceFrame;
bool plz_frame_cadence_reset(PlzFrameCadence*,unsigned factor,bool known,bool slab);
bool plz_frame_cadence_step(PlzFrameLab*,PlzFrameCadence*,PlzFrameCadenceFrame*);
/* Blit own color or diagnostic fallback mask attachment to default framebuffer. */
bool plz_frame_lab_present(const PlzFrameLab*,const PlzFrameTarget*,bool mask,int out_w,int out_h);
/* Six-panel actual rendered comparison, same ordering as documentation. */
bool plz_frame_lab_present_grid(const PlzFrameLab*,int out_w,int out_h);
#endif
