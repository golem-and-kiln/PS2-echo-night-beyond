/* Scene environment frustum initialization and GhostExtra4CE0 light-box reset helpers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "field/scene_extra_debug.h"

EnbSpanFrustumState *EnbVisionFrustum_Construct(EnbSpanFrustumState *frustum, f32 contrast_val) {
    frustum->vtable = kEnbVisionFrustum_Vtable;
    frustum->axis_w = 1.0f;
    frustum->world_corner_a.w = 1.0f;
    frustum->world_corner_b.w = 1.0f;
    frustum->world_corner_c.w = 1.0f;

    frustum->color_ramp_rows[0].x = 1.0f;
    frustum->color_ramp_rows[0].y = 1.0f;
    frustum->color_ramp_rows[0].z = 1.0f;
    frustum->color_ramp_rows[0].w = 1.0f;
    frustum->color_ramp_rows[1].x = 0.5f;
    frustum->color_ramp_rows[1].y = 0.5f;
    frustum->color_ramp_rows[1].z = 0.5f;
    frustum->color_ramp_rows[1].w = 1.0f;

    frustum->anchor_140.x = 0.0f;
    frustum->anchor_140.y = -0.4f;
    frustum->anchor_140.z = -1.0f;
    frustum->anchor_140_w = 1.0f;

    frustum->origin_150.x = -0.233f;
    frustum->origin_150.y = -0.534f;
    frustum->origin_150.z = 0.015f;
    frustum->origin_150_w = 1.0f;

    frustum->extent_160.x = -0.3f;
    frustum->extent_160.y = -0.6f;
    frustum->extent_160.z = 0.0f;
    frustum->extent_160_w = 1.0f;

    frustum->gain_174 = 1.0f;
    frustum->mode_178 = 1;
    frustum->active_scalar = contrast_val;

    frustum->band_180.x = 2.0f;
    frustum->band_180.y = 0.0f;
    frustum->band_180.z = 0.1f;
    frustum->band_180.w = 0.0f;

    frustum->band_190.x = 100.0f;
    frustum->band_190.y = 0.0f;
    frustum->band_190.z = 0.1f;
    frustum->band_190.w = 0.0f;

    frustum->first_start = 4.0f;
    frustum->first_end = 15.0f;
    frustum->second_start = 10.0f;
    frustum->second_end = 15.0f;
    frustum->span_secondary_a = 0.9f;
    frustum->span_secondary_b = 1.0f;
    frustum->unknown_1a0 = 20.0f;

    frustum->is_active = 1U;
    frustum->state_1c4 = 0U;
    frustum->flags_1c8 = 3U;
    gEnbClut_CachedContrast = -1.0f;
    return frustum;
}

void EnbSceneExtra4CE0_SetNegNormCol(EnbMat44 *mat, s32 col_idx, const void *vec_raw) {
    const EnbVec3f *vec = vec_raw;
    f32 nx = -vec->x;
    f32 ny = -vec->y;
    f32 nz = -vec->z;
    f32 len = CRT____ieee754_sqrtf((nx * nx) + (ny * ny) + (nz * nz));

    if (len > 0.0f) {
        nx /= len;
        ny /= len;
        nz /= len;
    }
    mat->m[0][col_idx] = nx;
    mat->m[1][col_idx] = ny;
    mat->m[2][col_idx] = nz;
}

void EnbSceneExtra4CE0_Reset(void *extra_obj) {
    EnbGhostExtra4CE0Box *box = extra_obj;
    EnbVec4f v;
    s32 i;

    v.x = 0.0f;
    v.y = 1.5f;
    v.z = 0.5f;
    v.w = 1.0f;
    EnbSceneExtra4CE0_SetNegNormCol(&box->dir_mat, 0, &v);

    v.x = 1.5f;
    v.y = -0.5f;
    v.z = 0.5f;
    v.w = 1.0f;
    EnbSceneExtra4CE0_SetNegNormCol(&box->dir_mat, 1, &v);

    v.x = -1.5f;
    v.y = -0.5f;
    v.z = 0.5f;
    v.w = 1.0f;
    EnbSceneExtra4CE0_SetNegNormCol(&box->dir_mat, 2, &v);

    for (i = 0; i < 3; i++) {
        box->color_vecs[i].x = 0.5f;
        box->color_vecs[i].y = 0.5f;
        box->color_vecs[i].z = 0.5f;
        box->color_vecs[i].w = 1.0f;
    }
}
