#ifndef RENDER_DRAW_CAMERA_UTILS_H
#define RENDER_DRAW_CAMERA_UTILS_H

#include "common.h"
#include "types/all_types.h"

f32 EnbRender_CalcFogProjScale(const void *proj_obj);
void EnbDrawCamera_BuildMatrix(void *cam_raw);
void *EnbDrawCamera_Construct(void *cam_raw);

#endif /* RENDER_DRAW_CAMERA_UTILS_H */
