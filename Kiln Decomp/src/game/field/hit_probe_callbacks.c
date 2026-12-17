#include "field/hit_probe_callbacks.h"
#include "globals.h"

/* 0x001E6A40 */
EnbVec3f *EnbFloorHitCb_ComputeDelta(EnbVec3f *out_delta, const void *cb_buf) {
    const EnbFloorHitCbState *cb = cb_buf;

    if (cb->min_delta == 0.0f) {
        const void *ro_x = kEnbRoData_Table_1874;
        const void *ro_y = kEnbRoData_Table_1875;
        const void *ro_z = kEnbRoData_Table_1876;
        const f32 *fx = ro_x;
        const f32 *fy = ro_y;
        const f32 *fz = ro_z;

        out_delta->x = *fx;
        out_delta->y = *fy;
        out_delta->z = *fz;
    } else {
        out_delta->x = cb->pos_x;
        out_delta->y = cb->min_delta;
        out_delta->z = cb->pos_z;
    }
    /* Caller layout places w_one at +0x0C following EnbVec3f. */
    {
        f32 *out_w = &out_delta->z + 1;
        *out_w = 1.0f;
    }
    return out_delta;
}

/* 0x001E6AC0 */
s32 EnbFloorHitCb_OnTriangleHit(
    void *cb_buf,
    void *unused_ctx,
    const void *face_flags_raw,
    const void *hit_info_raw,
    f32 dist_val) {
    EnbFloorHitCbState *cb = cb_buf;
    const s8 *face_flags = face_flags_raw;
    const EnbHitTriInfoRef *hit_info = hit_info_raw;
    f32 plane_h;
    (void)unused_ctx;

    if (face_flags[0x13] != 0) {
        gEnbBss_Buffer_375 += 1;
    }

    plane_h = hit_info->plane_height;
    if (dist_val < plane_h) {
        f32 diff;

        if (dist_val < (plane_h - 1.0f)) {
            return 1;
        }
        diff = dist_val - plane_h;
        if (diff < cb->min_delta) {
            const EnbHitTriTable *tri_table = *hit_info->table_ptr;
            u32 face_idx = (u32)(s32)face_flags[0x13];

            cb->min_delta = diff;
            if (face_idx < tri_table->entry_count) {
                cb->hit_attr_a = tri_table->entries[face_idx * 2U];
                cb->hit_attr_b = (s32)tri_table->entries[(face_idx * 2U) + 1U];
            }
        }
    } else {
        f32 diff = dist_val - plane_h;

        if (cb->max_delta == 0.0f || diff < cb->max_delta) {
            const EnbHitTriTable *tri_table = *hit_info->table_ptr;
            u32 face_idx = (u32)(s32)face_flags[0x13];

            cb->max_delta = diff;
            if (face_idx < tri_table->entry_count) {
                cb->hit_attr_a = tri_table->entries[face_idx * 2U];
                cb->hit_attr_b = (s32)tri_table->entries[(face_idx * 2U) + 1U];
            }
        }
    }
    return 1;
}

/* 0x001E6BE0 */
void EnbFloorHitCb_Reset(void *cb_buf) {
    EnbFloorHitCbState *cb = cb_buf;

    cb->pos_x = 0.0f;
    cb->min_delta = 0.0f;
    cb->pos_z = 0.0f;
    cb->max_x = 0.0f;
    cb->max_delta = 0.0f;
    cb->max_z = 0.0f;
    cb->hit_attr_a = 0U;
    cb->hit_attr_b = -1;
}

/* 0x001E6C10 */
s32 EnbWallHitCb_OnTriangleHit(
    void *cb_buf,
    const EnbVec3f *tri_pos,
    const EnbVec3f *tri_normal,
    s32 unused_arg,
    const void *face_flags_raw,
    s32 negate_normal,
    s32 copy_inputs,
    const void *probe_params_raw,
    f32 push_dist) {
    EnbWallHitCbState *cb = cb_buf;
    const s8 *face_flags = face_flags_raw;
    const EnbWallProbeParams *probe_params = probe_params_raw;
    EnbVec3f local_pos;
    EnbVec3f local_normal;
    f32 total_dist;
    f32 scaled_vec[3];
    f32 *min_arr;
    f32 *max_arr;
    s32 idx;
    (void)unused_arg;
    (void)face_flags;
    (void)probe_params;

    local_pos.x = 0.0f;
    local_pos.y = 0.0f;
    local_pos.z = 0.0f;
    local_normal.x = 0.0f;
    local_normal.y = 0.0f;
    local_normal.z = 0.0f;

    if (copy_inputs != 0) {
        local_pos = *tri_pos;
        local_normal = *tri_normal;
    }

    total_dist = push_dist;
    if (negate_normal != 0) {
        total_dist += probe_params->height_bias;
        local_normal.x = -local_normal.x;
        local_normal.y = -local_normal.y;
        local_normal.z = -local_normal.z;
    }

    (void)local_pos;
    scaled_vec[0] = local_normal.x * total_dist;
    scaled_vec[1] = local_normal.y * total_dist;
    scaled_vec[2] = local_normal.z * total_dist;

    min_arr = &cb->min_push.x;
    max_arr = &cb->max_push.x;
    for (idx = 0; idx < 3; idx += 2) {
        f32 component = scaled_vec[idx];

        if (component < min_arr[idx]) {
            min_arr[idx] = component;
        } else if (component > max_arr[idx]) {
            max_arr[idx] = component;
        }
    }
    return 1;
}

/* 0x001E6D40 */
void EnbWallHitCb_Reset(void *cb_buf) {
    EnbWallHitCbState *cb = cb_buf;

    cb->min_push.x = 0.0f;
    cb->min_push.y = 0.0f;
    cb->min_push.z = 0.0f;
    cb->max_push.x = 0.0f;
    cb->max_push.y = 0.0f;
    cb->max_push.z = 0.0f;
}

/* 0x001E6D60 */
s32 EnbSphereHitCb_OnTriangleHit(
    void *cb_buf,
    const void *tri_table_slot_raw,
    void *ray_seg_raw,
    const EnbVec3f *hit_pos,
    const void *face_flags_raw) {
    EnbSphereHitCbState *cb = cb_buf;
    const EnbHitTriTable *const *tri_table_slot = tri_table_slot_raw;
    const EnbHitTriTable *tri_table = *tri_table_slot;
    EnbSphereHitRaySeg *ray_seg = ray_seg_raw;
    const s8 *face_flags = face_flags_raw;
    u32 face_idx;

    ray_seg->delta.x = hit_pos->x - ray_seg->start.x;
    ray_seg->delta.y = hit_pos->y - ray_seg->start.y;
    ray_seg->delta.z = hit_pos->z - ray_seg->start.z;
    ray_seg->delta_w = 1.0f;

    cb->has_hit = 1U;
    cb->hit_pos = *hit_pos;
    cb->hit_w = 1.0f;

    face_idx = (u32)(s32)face_flags[0x13];
    if (face_idx < tri_table->entry_count) {
        cb->hit_attr = tri_table->entries[face_idx * 2U];
    } else {
        cb->hit_attr = 0U;
    }
    return 0;
}
