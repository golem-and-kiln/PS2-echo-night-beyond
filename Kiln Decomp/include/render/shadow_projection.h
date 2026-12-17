#ifndef RENDER_SHADOW_PROJECTION_H
#define RENDER_SHADOW_PROJECTION_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

void EnbDrawTargetPool_CopyFrustumView(EnbDrawTargetPool *pool, const EnbSpanFrustumState *src);
EnbVec4f *EnbVec4_CopyQuad(EnbVec4f *dst, const EnbVec4f *src);
EnbVec4f *EnbVec4_CopyVec3UnitW(EnbVec4f *dst, const EnbVec3f *src);
f32 EnbShadow_EvalDualBandAttenuation(f32 value, f32 near_start, f32 near_end, f32 far_start, f32 far_end);
void *EnbShadow_ProjectPassVolume(void *render_target, const void *pos_vec, const void *mat, f32 radius);

#endif /* RENDER_SHADOW_PROJECTION_H */
