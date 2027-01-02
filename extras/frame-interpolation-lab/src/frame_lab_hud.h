/* SPDX-License-Identifier: ISC — original lab-only opaque text strip. */
#ifndef PLZ_FRAME_LAB_HUD_H
#define PLZ_FRAME_LAB_HUD_H
#include <stdbool.h>
#include <GLES3/gl3.h>
typedef struct {GLuint fbo,texture;} PlzFrameLabHud;
bool plz_frame_hud_open(PlzFrameLabHud*);
bool plz_frame_hud_update(PlzFrameLabHud*,const char*,const char*,const char*,const char*);
bool plz_frame_hud_present(const PlzFrameLabHud*,int w,int h);
void plz_frame_hud_close(PlzFrameLabHud*);
#endif
