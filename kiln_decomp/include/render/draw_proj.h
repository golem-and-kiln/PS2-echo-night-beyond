#ifndef RENDER_DRAW_PROJ_H
#define RENDER_DRAW_PROJ_H

#include "common.h"
#include "types/all_types.h"

s32 EnbDrawViewport_SubmitDebugSlot(EnbDrawViewport *viewport, s32 slot_index,
                                    const void *render_opts, const u8 *rgba_bytes);
s32 EnbDrawViewport_DrawCylinder(EnbDrawViewport *viewport, const EnbMat44 *local_mat,
                                 const f32 *start_angle_ptr, const f32 *end_angle_ptr,
                                 const u32 *rgba_ptr, f32 radius, f32 half_height);
void EnbDrawViewport_DrawCylinderScaled(EnbDrawViewport *viewport, const EnbVec3f *pos,
                                        const u32 *rgba_ptr, f32 scale_xz, f32 scale_y);
void EnbDrawViewport_SetTex0Packet(EnbDrawViewport *viewport, const EnbScreenTexDesc *tex_desc);
void EnbDrawViewport_UploadAndBindTex(EnbDrawViewport *viewport,
                                      const EnbDrawTexBinding *tex_binding);
void EnbDrawViewport_SetLightRig(EnbDrawViewport *viewport, const EnbDrawLightRig *light_rig);
void EnbDrawMat_Copy3x3ZeroRow3(const EnbMat44 *src, EnbMat44 *dst);
void EnbDrawViewport_UpdateProjection(EnbDrawViewport *viewport, f32 fog_x, f32 fog_y, f32 fog_z);
void EnbDrawProjection_BuildMatrices(EnbMat44 *view_out, EnbMat44 *proj_out, EnbMat44 *screen_out,
                                     f32 scale, f32 cx, f32 cy, f32 center_x, f32 center_y,
                                     f32 clip_w, f32 clip_h, f32 fog_min,
                                     f32 z_max, f32 near_z, f32 far_z);
void EnbDrawViewport_ApplyCamera(EnbDrawViewport *viewport, const EnbDrawCamera *cam);

#endif /* RENDER_DRAW_PROJ_H */
