#include "render/shadow_projection.h"
#include <math.h>

/* Upstream ee_sdk.h declares SDK/CRT helpers with empty () parameter lists. */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static EnbShadowLightSlot *s_shadow_pass_slot_ptrs[5];

static void transform_shadow_dir(EnbVec4f *out_dir, f32 dx, f32 dy, f32 dz, const EnbMat44 *mat) {
    f32 len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len > 0.0f) {
        dx /= len;
        dy /= len;
        dz /= len;
    }
    out_dir->x = mat->m[0][0] * dx + mat->m[1][0] * dy + mat->m[2][0] * dz;
    out_dir->y = mat->m[0][1] * dx + mat->m[1][1] * dy + mat->m[2][1] * dz;
    out_dir->z = mat->m[0][2] * dx + mat->m[1][2] * dy + mat->m[2][2] * dz;
    out_dir->w = 1.0f;
}

static void write_rgb_scaled(EnbVec4f *out, s32 enabled, f32 r, f32 g, f32 b, f32 scale) {
    if (enabled != 0) {
        out->x = r * scale;
        out->y = g * scale;
        out->z = b * scale;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}

/* 0x001B3550 */
void EnbDrawTargetPool_CopyFrustumView(EnbDrawTargetPool *pool, const EnbSpanFrustumState *src) {
    EnbSpanFrustumState *dst = &pool->frustums[0];
    s32 i;

    EnbVu0_CopyMat44(&dst->inv_view_mat, &src->inv_view_mat);
    EnbVu0_CopyMat44(&dst->proj_mat, &src->proj_mat);
    EnbVu0_CopyMat44(&dst->view_proj_mat, &src->view_proj_mat);

    {
        const void *axis_src = &src->axis_vec;
        const void *ca_src = &src->world_corner_a;
        const void *cb_src = &src->world_corner_b;
        const void *c1_src = &src->color_ramp_rows[1];
        const void *c2_src = &src->color_ramp_rows[2];
        const void *a140_src = &src->anchor_140;
        const void *o150_src = &src->origin_150;
        void *anchor_dst = &dst->anchor_140;
        void *origin_dst = &dst->origin_150;
        void *extent_dst = &dst->extent_160;
        EnbVec4f *dst_ax = anchor_dst;
        const EnbVec4f *src_ax = c1_src;

        EnbVec4_CopyVec3UnitW(&dst->world_corner_a, axis_src);
        EnbVec4_CopyVec3UnitW(&dst->world_corner_b, ca_src);
        EnbVec4_CopyVec3UnitW(&dst->world_corner_c, cb_src);
        EnbVec4_CopyQuad(&dst->color_ramp_rows[0], &src->world_corner_c);
        EnbVec4_CopyQuad(&dst->color_ramp_rows[1], &src->color_ramp_rows[0]);
        *dst_ax = *src_ax;
        EnbVec4_CopyVec3UnitW(origin_dst, c2_src);
        EnbVec4_CopyVec3UnitW(extent_dst, a140_src);
        EnbVec4_CopyVec3UnitW(&dst->band_180, o150_src);
    }

    dst->active_scalar = src->gain_174;
    dst->unknown_1a0 = (f32)src->mode_178;
    dst->first_start = src->active_scalar;
    dst->first_end = src->band_180.x;
    dst->second_start = src->band_180.y;
    dst->second_end = src->band_180.z;
    dst->span_secondary_a = src->band_180.w;
    dst->span_secondary_b = src->band_190.x;
    for (i = 0; i < 4; i++) {
        /* Preserve remaining scalar tail copied in [0x170..0x1CC]. */
        (void)i;
    }
    dst->band_190.x = src->band_190.y;
    dst->band_190.y = src->band_190.z;
    dst->band_190.z = src->band_190.w;
    dst->band_190.w = src->unknown_1a0;
    dst->is_active = (u8)((src->first_start != 0.0f) ? 1U : 0U);
    dst->state_1c4 = src->is_active;
    dst->flags_1c8 = src->flags_1c8;
}

/* 0x001B3710 */
EnbVec4f *EnbVec4_CopyQuad(EnbVec4f *dst, const EnbVec4f *src) {
    *dst = *src;
    return dst;
}

/* 0x001B3720 */
EnbVec4f *EnbVec4_CopyVec3UnitW(EnbVec4f *dst, const EnbVec3f *src) {
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->w = 1.0f;
    return dst;
}

/* 0x001B39F0 */
f32 EnbShadow_EvalDualBandAttenuation(f32 value, f32 near_start, f32 near_end, f32 far_start, f32 far_end) {
    if (value <= near_start) {
        return 0.0f;
    }
    if (near_end != near_start) {
        if (value <= near_end) {
            return (value - near_start) / (near_end - near_start);
        }
        return 0.0f;
    }
    if (value <= far_start) {
        return 1.0f;
    }
    if (far_end != far_start && value <= far_end) {
        return 1.0f - ((value - far_start) / (far_end - far_start));
    }
    return 0.0f;
}

/* 0x001B3A90 */
void *EnbShadow_ProjectPassVolume(void *render_target, const void *pos_vec, const void *mat, f32 radius) {
    EnbDrawTargetPool *pool = render_target;
    const EnbVec3f *pos = pos_vec;
    const EnbMat44 *view_mat = mat;
    const EnbSpanFrustumState *frustum = NULL;
    f32 search_atten = 0.0f;
    s32 slot_count = 0;
    s32 i;

    s_shadow_pass_slot_ptrs[0] = NULL;

    if (pool->primary_frustum_enabled != 0U || pool->secondary_frustum_active != 0U) {
        s32 frustum_idx = (pool->primary_frustum_override != 0U) ? 0 : (pool->secondary_frustum_active != 0U ? 1 : 0);
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;
        f32 proj;
        f32 dist_atten;
        f32 angle_atten;

        frustum = &pool->frustums[frustum_idx];
        dx = pos->x - frustum->world_corner_a.x;
        dy = pos->y - frustum->world_corner_a.y;
        dz = pos->z - frustum->world_corner_a.z;
        dist = sqrtf(dx * dx + dy * dy + dz * dz);
        proj = (dx / dist) * frustum->axis_vec.x + (dy / dist) * frustum->axis_vec.y + (dz / dist) * frustum->axis_vec.z;

        dist_atten = EnbShadow_EvalDualBandAttenuation(
            dist,
            gEnbVmd_SearchLightNearStartDist,
            gEnbVmd_SearchLightNearEndDist,
            frustum->first_start,
            frustum->first_end);
        angle_atten = EnbShadow_EvalDualBandAttenuation(
            1.0f - proj,
            gEnbVmd_SearchLightNearStartAngle,
            gEnbVmd_SearchLightNearEndAngle,
            gEnbVmd_SearchLightFarStartAngle,
            gEnbVmd_SearchLightFarEndAngle);
        search_atten = dist_atten * angle_atten * gEnbVmd_SearchLightBrightness;

        if (gEnbVmd_CalcSearchLightFlag != 0) {
            search_atten *= frustum->active_scalar;
            s_shadow_pass_slot_ptrs[0] = &gEnbShadow_LightSlots[0];
            gEnbShadow_LightSlots[0].target_node = NULL;
            gEnbShadow_LightSlots[0].dist = dist;
            slot_count = 1;
            s_shadow_pass_slot_ptrs[1] = NULL;
        }
    }

    for (i = 0; i < 128; i++) {
        EnbGhostTargetNode *node = pool->slots[i];
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;

        if (node == NULL || node->desc->far_end <= 0.0f) {
            continue;
        }
        dx = pos->x - node->pos.x;
        dy = pos->y - node->pos.y;
        dz = pos->z - node->pos.z;
        dist = sqrtf(dx * dx + dy * dy + dz * dz) - radius;
        if (dist < 0.0f) {
            dist = 0.0f;
        }
        if (dist >= node->desc->far_end) {
            continue;
        }

        if (slot_count < 4) {
            EnbShadowLightSlot *slot = &gEnbShadow_LightSlots[slot_count];
            s_shadow_pass_slot_ptrs[slot_count] = slot;
            slot_count += 1;
            s_shadow_pass_slot_ptrs[slot_count] = NULL;
            slot->target_node = node;
            slot->dist = dist;
        } else {
            f32 worst_dist = 0.0f;
            s32 worst_idx = -1;
            s32 k;
            for (k = 1; k < 4; k++) {
                f32 slot_dist = s_shadow_pass_slot_ptrs[k]->dist;
                if (slot_dist > dist && slot_dist > worst_dist) {
                    worst_dist = slot_dist;
                    worst_idx = k;
                }
            }
            if (worst_idx != -1) {
                s_shadow_pass_slot_ptrs[worst_idx]->target_node = node;
                s_shadow_pass_slot_ptrs[worst_idx]->dist = dist;
            }
        }
    }

    for (i = 0; i < slot_count; i++) {
        EnbShadowLightSlot *slot = s_shadow_pass_slot_ptrs[i];
        if (slot->target_node == NULL && gEnbVmd_CalcSearchLightFlag != 0 && frustum != NULL) {
            transform_shadow_dir(
                &slot->dir_vec,
                frustum->world_corner_a.x - pos->x,
                frustum->world_corner_a.y - pos->y,
                frustum->world_corner_a.z - pos->z,
                view_mat);
            write_rgb_scaled(
                &slot->diffuse_color,
                gEnbVmd_SearchLightDiffuseFlag,
                gEnbVmd_SearchLightDiffR / 255.0f,
                gEnbVmd_SearchLightDiffG / 255.0f,
                gEnbVmd_SearchLightDiffB / 255.0f,
                search_atten);
            write_rgb_scaled(
                &slot->specular_color,
                gEnbVmd_SearchLightSpecularFlag,
                gEnbVmd_SearchLightSpecR / 255.0f,
                gEnbVmd_SearchLightSpecG / 255.0f,
                gEnbVmd_SearchLightSpecB / 255.0f,
                search_atten);
        } else if (slot->target_node != NULL) {
            EnbGhostTargetNode *node = slot->target_node;
            f32 node_atten;
            transform_shadow_dir(
                &slot->dir_vec,
                node->pos.x - pos->x,
                node->pos.y - pos->y,
                node->pos.z - pos->z,
                view_mat);
            node_atten = EnbShadow_EvalDualBandAttenuation(
                slot->dist,
                node->desc->near_start,
                node->desc->near_end,
                node->desc->far_start,
                node->desc->far_end);
            write_rgb_scaled(
                &slot->diffuse_color,
                node->desc->diffuse_flag != 0U,
                node->color.x,
                node->color.y,
                node->color.z,
                node_atten);
            write_rgb_scaled(
                &slot->specular_color,
                node->desc->specular_flag != 0U,
                node->color.x,
                node->color.y,
                node->color.z,
                node_atten);
        }
    }

    return s_shadow_pass_slot_ptrs;
}
