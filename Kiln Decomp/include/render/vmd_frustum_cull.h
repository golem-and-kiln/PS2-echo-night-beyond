#ifndef ENB_RENDER_VMD_FRUSTUM_CULL_H
#define ENB_RENDER_VMD_FRUSTUM_CULL_H

#include "common.h"
#include "types/all_types.h"

#define ENB_VMD_GUARD_MIN_COORD (-2047.0f)
#define ENB_VMD_GUARD_MAX_COORD 2047.0f
#define ENB_VMD_SPHERE_Z_INIT   1.0e9f

f32 EnbVmdPrim_ProjectDepth(const void *prim_header);
s32 EnbVmdPrim_TestClipBox(const void *bounds_raw, u8 *out_clip_flag, u8 *out_guard_flag);
u8 EnbVmdPrim_TestClipSphere(const void *bounds, const void *clip_bounds);
u8 EnbVmdPrim_TestGuardClip(const void *bounds_raw);
u8 EnbVmdPrim_TestBoxFrustumFlags(const void *bounds_raw, u8 *out_clip_flag);
s32 EnbVmdPrim_TestSphereCull(const void *bounds, const void *cull_ctx, u8 *out_vis);
u8 EnbVmdPrim_TestShadowVolCull(const void *bounds);
u8 EnbVmdPrim_TestSplitCull(const void *prim_header);
void EnbRender_LoadClipMatrix(void *render_ctx, const EnbMat44 *mat);
s32 EnbRender_TestBoundingBoxVis(EnbRenderContext *render_ctx, const void *bounds);

#endif
