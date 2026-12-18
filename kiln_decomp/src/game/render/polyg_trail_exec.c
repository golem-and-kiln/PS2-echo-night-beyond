#include "render/polyg_trail_exec.h"
#include "render/polyg_noise_math.h"
#include "menu/vmd_debug_orient.h"
#include "game_protos.h"
#include "globals.h"
#include <math.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static f32 enb_polyg_wrap_pi(f32 angle) {
    const f32 k_pi = 3.1415927f;
    const f32 k_two_pi = 6.2831855f;
    f32 shifted = angle + k_pi;
    s32 k;

    if (shifted < 0.0f) {
        k = (s32)(shifted / k_two_pi) - 1;
    } else {
        k = (s32)(shifted / k_two_pi);
    }
    return (shifted - (k_two_pi * (f32)k)) - k_pi;
}

static s32 enb_polyg_eval_trs_key(void *exec_raw, u8 *out_trs_raw, const u8 *key_list_raw, s32 key_count) {
    const u8 *exec_bytes = exec_raw;
    const f32 *cur_time = (const void *)(exec_bytes + 0x11AC);
    f32 alpha = 0.0f;
    const u8 *key0;
    const u8 *key1;

    if (key_list_raw == NULL || *cur_time < 0.0f) {
        return 1;
    }
    key0 = EnbPolygTrail_FindKeyframePair(exec_raw, &alpha, key_list_raw, key_count);
    if (key0 == NULL) {
        return 1;
    }
    key1 = key0 + 0x80;
    EnbPolygMath_EvalBezierVec4(out_trs_raw + 0x00, key0 + 0x10, key0 + 0x30, key1 + 0x10, key1 + 0x20, alpha);
    EnbPolygMath_EvalBezierVec4(out_trs_raw + 0x10, key0 + 0x40, key0 + 0x60, key1 + 0x40, key1 + 0x50, alpha);
    EnbPolygMath_LerpVec4(out_trs_raw + 0x20, key0 + 0x70, key1 + 0x70, alpha);
    return 0;
}

static const u8 *enb_polyg_find_node_list(const u8 *exec_bytes, s32 target_id) {
    const s32 *active = (const void *)(exec_bytes + 0x1180);
    const u8 *const *head_slot = (const void *)(exec_bytes + 0x11DC);
    const u8 *node;

    if (*active == 0) {
        return NULL;
    }
    node = *head_slot;
    while (node != NULL) {
        const s32 *node_id = (const void *)node;
        const u8 *const *next_slot = (const void *)(node + 0x18);
        if (*node_id == target_id) {
            return node;
        }
        node = *next_slot;
    }
    return NULL;
}

/* 0x00222C60 */
s32 EnbPolygTrail_FindKeyframeSpan(void *exec_raw, void *out_mat_raw, const void *angles_raw) {
    const f32 *angles = angles_raw;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 cx;
    f32 cy;
    f32 cz;
    EnbMat44 mx;
    EnbMat44 my;
    EnbMat44 mz;

    (void)exec_raw;
    if (angles == NULL || out_mat_raw == NULL) {
        return 1;
    }

    rx = enb_polyg_wrap_pi(angles[0]);
    ry = enb_polyg_wrap_pi(angles[1]);
    rz = enb_polyg_wrap_pi(angles[2]);

    EnbPolygMath_SetIdentityMat44(&mx);
    CRT__memcpy(&mz, &mx, sizeof(EnbMat44));
    CRT__memcpy(&my, &mz, sizeof(EnbMat44));
    CRT__memcpy(&mx, &my, sizeof(EnbMat44));

    sx = CRT__sinf(rx);
    sy = CRT__sinf(ry);
    sz = CRT__sinf(rz);
    cx = CRT__cosf(rx);
    cy = CRT__cosf(ry);
    cz = CRT__cosf(rz);

    mx.m[1][1] = cx;
    mx.m[1][2] = sx;
    mx.m[2][1] = -sx;
    mx.m[2][2] = cx;

    my.m[0][0] = cy;
    my.m[0][2] = -sy;
    my.m[2][0] = sy;
    my.m[2][2] = cy;

    mz.m[0][0] = cz;
    mz.m[0][1] = sz;
    mz.m[1][0] = -sz;
    mz.m[1][1] = cz;

    EnbPolygMath_MulMat44(out_mat_raw, &mz, &mx);
    EnbPolygMath_MulMat44(out_mat_raw, out_mat_raw, &my);
    return 0;
}

/* 0x00222F40 */
s32 EnbPolygTrail_SampleTransform(void *exec_raw, const void *parent_mat_raw, const void *node_desc_raw, void *out_array_raw) {
    u8 *exec_bytes = exec_raw;
    const u8 *desc = node_desc_raw;
    u8 *out_base = out_array_raw;
    const f32 *cur_time = (const void *)(exec_bytes + 0x11AC);
    s32 node_idx;
    u8 *out_mat;
    u8 trs_buf[0x50];
    const u32 *base_off_ptr;
    const s32 *key_off_ptr;
    const s32 *noise_off_ptr;
    const s32 *key_count_ptr;
    const u8 *key_list;
    const u8 *noise_desc;
    f32 *trs_f;
    f32 rx;
    f32 ry;
    f32 rz;
    EnbMat44 rx_mat;
    EnbMat44 rz_mat;
    EnbMat44 rot_mat;
    EnbMat44 scale_mat;
    const s32 *child_off;
    const s32 *sibling_off;

    if (desc == NULL || out_base == NULL || *cur_time < 0.0f) {
        return 1;
    }

    node_idx = *((const s32 *)(desc + 0x8));
    out_mat = out_base + (node_idx << 6);
    CRT__memset(trs_buf, 0, sizeof(trs_buf));

    base_off_ptr = (const void *)(exec_bytes + 0x40);
    key_off_ptr = (const void *)(desc + 0xC);
    noise_off_ptr = (const void *)(desc + 0x10);
    key_count_ptr = (const void *)desc;

    key_list = (const u8 *)(sptr)(*base_off_ptr + (u32)(*key_off_ptr));
    noise_desc = (*noise_off_ptr != 0) ? (const u8 *)(sptr)(*base_off_ptr + (u32)(*noise_off_ptr)) : NULL;

    if (*key_off_ptr != 0 && *key_count_ptr != 0) {
        if (enb_polyg_eval_trs_key(exec_raw, trs_buf, key_list, *key_count_ptr) == 0) {
            trs_f = (void *)trs_buf;
            trs_f[3] = 1.0f;
            trs_f[7] = 1.0f;
            EnbPolygTrail_EvalNoiseVec(exec_raw, trs_buf, noise_desc);
        }
    }

    trs_f = (void *)trs_buf;
    if (trs_f[0x13] == 1.0f) {
        trs_f[4] += trs_f[0x10];
        trs_f[5] += trs_f[0x11];
        trs_f[6] += trs_f[0x12];
        trs_f[7] = 1.0f;
    }
    if (trs_f[0x0F] == 1.0f) {
        trs_f[0] += trs_f[0x0C];
        trs_f[1] += trs_f[0x0D];
        trs_f[2] += trs_f[0x0E];
        trs_f[3] = 1.0f;
    }

    rx = enb_polyg_wrap_pi(trs_f[4]);
    ry = enb_polyg_wrap_pi(trs_f[5]);
    rz = enb_polyg_wrap_pi(trs_f[6]);

    sceVu0RotMatrixX(&rx_mat, kEnbRoData_Table_950, rx);
    sceVu0RotMatrixZ(&rz_mat, &rx_mat, rz);
    sceVu0RotMatrixY(&rot_mat, &rz_mat, ry);
    sceVu0TransMatrix(out_mat, &rot_mat, trs_f);

    EnbPolygMath_SetIdentityMat44(&scale_mat);
    EnbPolygMath_SetScaleMat44(&scale_mat, trs_f[8], trs_f[9], trs_f[10]);
    EnbPolygMath_MulMat44(out_mat, &scale_mat, out_mat);

    if (parent_mat_raw != NULL) {
        sceVu0MulMatrix(out_mat, parent_mat_raw, out_mat);
    }

    child_off = (const void *)(desc + 0x14);
    if (*child_off != 0) {
        EnbPolygTrail_SampleTransform(exec_raw, out_mat, (const u8 *)(sptr)(*base_off_ptr + (u32)(*child_off)), out_array_raw);
    }
    sibling_off = (const void *)(desc + 0x18);
    if (*sibling_off != 0) {
        EnbPolygTrail_SampleTransform(exec_raw, parent_mat_raw, (const u8 *)(sptr)(*base_off_ptr + (u32)(*sibling_off)), out_array_raw);
    }
    return 0;
}

/* 0x00223420 */
s32 EnbPolygTrail_EvalColorKey(void *exec_raw, void *out_slot_raw, const void *key_list_raw, s32 key_count) {
    const u8 *exec_bytes = exec_raw;
    u8 *out_slot = out_slot_raw;
    const u8 *keys = key_list_raw;
    const f32 *cur_time = (const void *)(exec_bytes + 0x11AC);
    const f32 *tick_sec = (const void *)(exec_bytes + 0x64);
    u32 max_seg = (u32)(key_count - 1);
    f32 start_t;
    f32 seg_dur = 0.0f;
    f32 prev_t = 0.0f;
    f32 ratio;
    u32 idx = 0U;
    const u8 *next_key;
    const f32 *f0;
    const f32 *f1;
    f32 *out_f;
    s32 k;

    if (out_slot == NULL || keys == NULL || *cur_time < 0.0f) {
        return 1;
    }

    start_t = (f32)(*((const u16 *)keys)) * (*tick_sec);
    for (idx = 0U; idx < max_seg; idx++) {
        prev_t = start_t;
        seg_dur = (f32)(*((const u16 *)(keys + 2))) * (*tick_sec);
        start_t += seg_dur;
        if (*cur_time < start_t) {
            break;
        }
        keys += 0x50;
    }
    if (idx >= max_seg) {
        return 1;
    }

    next_key = keys + 0x50;
    ratio = (*cur_time - prev_t) / seg_dur;
    EnbPolygMath_LerpVec4(out_slot + 0x20, keys + 0x10, next_key + 0x10, ratio);
    EnbPolygMath_LerpVec4(out_slot + 0x30, keys + 0x20, next_key + 0x20, ratio);
    EnbPolygMath_LerpVec4(out_slot + 0x40, keys + 0x30, next_key + 0x30, ratio);

    f0 = (const void *)(keys + 0x40);
    f1 = (const void *)(next_key + 0x40);
    out_f = (void *)(out_slot + 0x50);
    for (k = 0; k < 4; k++) {
        out_f[k] = f0[k] + (ratio * (f1[k] - f0[k]));
    }
    return 0;
}

/* 0x00223600 */
f32 EnbPolygTrail_LerpScalarKeyframe(void *exec_raw, const void *key_table_raw, s32 key_count) {
    const u8 *exec_bytes = exec_raw;
    const u8 *keys = key_table_raw;
    const f32 *cur_time = (const void *)(exec_bytes + 0x11AC);
    const f32 *tick_sec = (const void *)(exec_bytes + 0x64);
    u32 max_seg = (u32)(key_count - 1);
    f32 start_t;
    f32 prev_t = 0.0f;
    f32 seg_dur = 0.0f;
    u32 idx = 0U;

    if (keys == NULL || *cur_time < 0.0f) {
        return 0.0f;
    }

    start_t = (f32)(*((const u32 *)keys)) * (*tick_sec);
    for (idx = 0U; idx < max_seg; idx++) {
        prev_t = start_t;
        seg_dur = (f32)(*((const u32 *)(keys + 4))) * (*tick_sec);
        start_t += seg_dur;
        if (*cur_time < start_t) {
            break;
        }
        keys += 0x10;
    }
    if (idx >= max_seg) {
        return *((const f32 *)(keys + 8));
    }

    {
        f32 t = (*cur_time - prev_t) / seg_dur;
        f32 v0 = *((const f32 *)(keys + 8));
        f32 v1 = *((const f32 *)(keys + 0x18));
        return v0 + (t * (v1 - v0));
    }
}

/* 0x00223710 */
void *EnbPolygTrail_FindActiveEmitterKey(void *exec_raw, void *key_table_raw) {
    const u8 *exec_bytes = exec_raw;
    u8 *entry = key_table_raw;
    const f32 *cur_time = (const void *)(exec_bytes + 0x11AC);
    const f32 *tick_sec = (const void *)(exec_bytes + 0x64);
    u32 count = *((const u32 *)(exec_bytes + 0x1184));
    u32 idx;

    if (entry == NULL || *cur_time < 0.0f) {
        return NULL;
    }
    for (idx = 0U; idx < count; idx++) {
        f32 end_t = (f32)(*((const s32 *)(entry + 0x10)) + 1) * (*tick_sec);
        f32 beg_t = (f32)(*((const s32 *)(entry + 0x0C))) * (*tick_sec);
        if (beg_t <= *cur_time && *cur_time < end_t) {
            return entry;
        }
        entry += 0x50;
    }
    return NULL;
}

/* 0x00223810 */
s32 EnbPolygTrail_EvalNoiseVec(void *exec_raw, void *out_trs_raw, const void *noise_desc_raw) {
    u8 *exec_bytes = exec_raw;
    u8 *trs_bytes = out_trs_raw;
    const u8 *desc = noise_desc_raw;
    const f32 *cur_time = (const void *)(exec_bytes + 0x11AC);
    const f32 *frame_dur = (const void *)(exec_bytes + 0x11A8);
    const f32 *tick_sec = (const void *)(exec_bytes + 0x64);
    const u32 *base_off = (const void *)(exec_bytes + 0x40);
    s32 target_sel;
    f32 *target_vec;
    f32 cfg_buf[0x8];
    const u32 *desc_u = (const void *)desc;
    f32 *cfg_f = (void *)cfg_buf;
    const s32 *key_off;
    s32 next_off;

    if (trs_bytes == NULL || desc == NULL || *cur_time < 0.0f) {
        return 1;
    }

    target_sel = *((const s32 *)(desc + 0x38));
    if (target_sel == 0) {
        target_vec = (void *)(trs_bytes + 0x30);
    } else if (target_sel == 1) {
        target_vec = (void *)(trs_bytes + 0x40);
    } else {
        target_vec = (void *)&cfg_buf[4];
    }

    CRT__memcpy(cfg_buf, desc, 0x20U);
    CRT__memcpy(target_vec, desc + 0x20, 0x10U);
    target_vec[3] = 1.0f;

    key_off = (const void *)(desc + 0x34);
    if (*key_off != 0) {
        const u8 *keys = (const u8 *)(sptr)(*base_off + (u32)(*key_off));
        u32 max_seg = (u32)(*((const s32 *)(desc + 0x30)) - 1);
        f32 start_t = (f32)(*((const u16 *)keys)) * (*tick_sec);
        f32 prev_t = 0.0f;
        f32 seg_dur = 0.0f;
        u32 idx;

        for (idx = 0U; idx < max_seg; idx++) {
            prev_t = start_t;
            seg_dur = (f32)(*((const u16 *)(keys + 2))) * (*tick_sec);
            start_t += seg_dur;
            if (*cur_time < start_t) {
                break;
            }
            keys += 0x40;
        }
        if (idx < max_seg) {
            f32 alpha = (*cur_time - prev_t) / seg_dur;
            const u8 *k1 = keys + 0x40;
            EnbPolygMath_EvalBezierVec4(target_vec, keys + 0x10, keys + 0x30, k1 + 0x10, k1 + 0x20, alpha);
        } else {
            CRT__memcpy(target_vec, keys + 0x10, 0x10U);
        }
    }

    (void)cfg_f;
    (void)desc_u;
    EnbPolygNoise_SampleDisplacement(exec_bytes + 0x74, target_vec, cfg_buf, *cur_time, *frame_dur);

    next_off = *((const s32 *)(desc + 0x3C));
    if (next_off != 0) {
        EnbPolygTrail_EvalNoiseVec(exec_raw, out_trs_raw, (const u8 *)(sptr)(*base_off + (u32)next_off));
    }
    return 0;
}

/* 0x00223A70 */
const void *EnbPolygTrail_FindKeyframePair(void *exec_raw, f32 *out_alpha, const void *key_list_raw, s32 key_count) {
    const u8 *exec_bytes = exec_raw;
    const u8 *keys = key_list_raw;
    const f32 *cur_time = (const void *)(exec_bytes + 0x11AC);
    const f32 *tick_sec = (const void *)(exec_bytes + 0x64);
    u32 max_seg = (u32)(key_count - 1);
    f32 start_t;
    f32 prev_t = 0.0f;
    f32 seg_dur = 0.0f;
    u32 idx = 0U;

    if (keys == NULL || *cur_time < 0.0f) {
        return NULL;
    }

    start_t = (f32)(*((const u16 *)keys)) * (*tick_sec);
    for (idx = 0U; idx < max_seg; idx++) {
        prev_t = start_t;
        seg_dur = (f32)(*((const u16 *)(keys + 2))) * (*tick_sec);
        start_t += seg_dur;
        if (*cur_time < start_t) {
            break;
        }
        keys += 0x80;
    }
    if (out_alpha != NULL) {
        *out_alpha = (*cur_time - prev_t) / seg_dur;
    }
    return keys;
}

static void enb_polyg_emit_cam_trs(void *exec_raw, u8 *cam_out, const u8 *cam_src, const u8 *cam_desc) {
    const u8 *exec_bytes = exec_raw;
    const u32 *base_off = (const void *)(exec_bytes + 0x40);
    s32 key_off = *((const s32 *)cam_src);
    s32 noise_off = *((const s32 *)(cam_src + 4));
    s32 key_cnt = *((const s32 *)cam_desc);

    if (key_off != 0 && key_cnt != 0) {
        if (enb_polyg_eval_trs_key(exec_raw, cam_out, (const u8 *)(sptr)(*base_off + (u32)key_off), key_cnt) == 0) {
            ((f32 *)cam_out)[3] = 1.0f;
            ((f32 *)cam_out)[7] = 1.0f;
            if (noise_off != 0) {
                EnbPolygTrail_EvalNoiseVec(exec_raw, cam_out, (const u8 *)(sptr)(*base_off + (u32)noise_off));
            }
        }
    } else {
        CRT__memcpy(cam_out, cam_src + 0x20, 0x20U);
    }
}

/* 0x00223B70 */
f32 EnbPolygTrail_StepPlayback(void *exec_raw, s32 *out_looped, f32 dt) {
    u8 *bytes = exec_raw;
    u32 *loop_flags = (void *)(bytes + 0x6C);
    u32 *mode_flags = (void *)(bytes + 0x68);
    f32 *total_dur = (void *)(bytes + 0x11A0);
    f32 *total_elapsed = (void *)(bytes + 0x11A4);
    f32 *frame_dur = (void *)(bytes + 0x11A8);
    f32 *cur_time = (void *)(bytes + 0x11AC);
    s32 *pending_flag = (void *)(bytes + 0x11D0);
    void **batch_head = (void *)(bytes + 0x11B0);
    void **cur_batch = (void *)(bytes + 0x11EC);
    const u32 *base_off = (const void *)(bytes + 0x40);

    if (dt < 0.0f) {
        return -9999.0f;
    }

    if ((*loop_flags & 2U) != 0U) {
        *total_elapsed += dt;
        *cur_time += dt;
    } else {
        *loop_flags |= 2U;
    }

    if (out_looped != NULL) {
        *out_looped = 0;
    }
    *pending_flag = 0;
    *cur_batch = *batch_head;

    if (*cur_time >= *frame_dur) {
        *cur_time -= *frame_dur;
        if (out_looped != NULL) {
            *out_looped = 1;
        }
        if (((EnbPolygTrail_RebuildWorkspace(exec_raw, 1)) & 0xFF) != 0) {
            return -9999.0f;
        }
        if (*((const s32 *)(bytes + 0x11C8)) == 0) {
            *cur_batch = *batch_head;
        }
    }

    if ((*mode_flags & 1U) != 0U && *((const s32 *)(bytes + 0x1180)) != 0) {
        u8 *node = *((u8 **)(bytes + 0x116C));
        u8 *entry = *((u8 **)(bytes + 0x11DC));
        while (entry != NULL) {
            s32 key_off = *((const s32 *)(node + 0x8));
            if (key_off != 0) {
                const u8 *key_desc = (const u8 *)(sptr)(*base_off + (u32)key_off);
                if (*((const s32 *)(key_desc + 0xC)) != 0) {
                    EnbPolygTrail_SampleTransform(exec_raw, NULL, key_desc, *((void **)(entry + 0x10)));
                }
            }
            entry = *((u8 **)(entry + 0x18));
            node += 0x30;
        }
    }

    if ((*mode_flags & 2U) != 0U) {
        u8 *cam_key = EnbPolygTrail_FindActiveEmitterKey(exec_raw, *((void **)(bytes + 0x1170)));
        if (cam_key != NULL) {
            u8 *cam_work = *((u8 **)(bytes + 0x11E0));
            s32 cam_type = *((const s32 *)(cam_key + 0x8));
            *((u32 *)(bytes + 0x11E4)) = 0U;

            if (cam_type == 0) {
                u8 trs_buf[0x50];
                CRT__memset(trs_buf, 0, sizeof(trs_buf));
                enb_polyg_emit_cam_trs(exec_raw, trs_buf, cam_key + 0x40, cam_key + 0x14);
                EnbVmdDebugOrient_SolveEulerAngles(exec_raw, cam_work, trs_buf);
            } else if (cam_type == 1) {
                s32 look_off = *((const s32 *)(cam_key + 0x4C));
                if (look_off != 0) {
                    u8 eye_buf[0x50];
                    u8 tgt_buf[0x50];
                    const u8 *look_desc = (const u8 *)(sptr)(*base_off + (u32)look_off);
                    CRT__memset(eye_buf, 0, sizeof(eye_buf));
                    CRT__memset(tgt_buf, 0, sizeof(tgt_buf));
                    enb_polyg_emit_cam_trs(exec_raw, eye_buf, cam_key + 0x40, cam_key + 0x14);
                    {
                        s32 tgt_key = *((const s32 *)(look_desc + 4));
                        s32 tgt_noise = *((const s32 *)(look_desc + 8));
                        if (tgt_key != 0) {
                            enb_polyg_eval_trs_key(exec_raw, tgt_buf, look_desc + 0x30, tgt_key);
                            ((f32 *)tgt_buf)[3] = 1.0f;
                            ((f32 *)tgt_buf)[7] = 1.0f;
                            if (tgt_noise != 0) {
                                EnbPolygTrail_EvalNoiseVec(exec_raw, tgt_buf, (const u8 *)(sptr)(*base_off + (u32)tgt_noise));
                            }
                        } else {
                            CRT__memcpy(tgt_buf, look_desc + 0x10, 0x10U);
                        }
                    }
                    EnbVmdDebugOrient_BuildLookAtMatrix(exec_raw, cam_work, eye_buf, tgt_buf);
                }
            }

            {
                s32 fov_off = *((const s32 *)(cam_key + 0x48));
                if (fov_off != 0) {
                    *((f32 *)(cam_work + 0x40)) = EnbPolygTrail_LerpScalarKeyframe(
                        exec_raw,
                        (const u8 *)(sptr)(*base_off + (u32)fov_off),
                        *((const s32 *)(cam_key + 0x18)));
                } else {
                    *((f32 *)(cam_work + 0x40)) = *((const f32 *)(cam_key + 0x1C));
                }
                *((void **)(bytes + 0x11E4)) = cam_work;
            }
        }
    }

    if ((*mode_flags & 4U) != 0U) {
        u32 light_cnt = *((const u32 *)(bytes + 0x1188));
        u8 *light_out = *((u8 **)(bytes + 0x11E8));
        u8 *light_src = *((u8 **)(bytes + 0x1174));
        u32 lidx;

        for (lidx = 0U; lidx < light_cnt; lidx++) {
            s32 key_off = *((const s32 *)(light_src + 0x74));
            if (key_off != 0) {
                u8 trs_buf[0x50];
                s32 noise_off = *((const s32 *)(light_src + 0x78));
                s32 cnt = *((const s32 *)(light_src + 0x4));
                if (cnt != 0 && enb_polyg_eval_trs_key(exec_raw, trs_buf, (const u8 *)(sptr)(*base_off + (u32)key_off), cnt) == 0) {
                    ((f32 *)trs_buf)[3] = 1.0f;
                    ((f32 *)trs_buf)[7] = 1.0f;
                    if (noise_off != 0) {
                        EnbPolygTrail_EvalNoiseVec(exec_raw, trs_buf, (const u8 *)(sptr)(*base_off + (u32)noise_off));
                    }
                }
                CRT__memcpy(light_out, trs_buf, 0x20U);
            }
            {
                s32 col_off = *((const s32 *)(light_src + 0x7C));
                if (col_off != 0) {
                    EnbPolygTrail_EvalColorKey(exec_raw, light_out, (const u8 *)(sptr)(*base_off + (u32)col_off), *((const s32 *)(light_src + 0x8)));
                }
            }
            light_src += 0x80;
            light_out += 0x70;
        }
    }

    if ((*mode_flags & 8U) != 0U) {
        u8 *batch = *batch_head;
        while (batch != NULL) {
            u8 *batch_desc = *((u8 **)(batch + 0x7C));
            s32 kind = *((const s32 *)batch_desc);
            u8 *mesh = *((u8 **)(batch + 0x80));
            u8 *prev_active = NULL;
            s32 vis_cnt = 0;
            s32 hide_cnt = 0;

            *((u32 *)(batch + 0x78)) = 0U;
            if (kind == -1 || kind == -2) {
                const u8 *node_match = enb_polyg_find_node_list(bytes, *((const s32 *)(batch_desc + 0x18)));
                const void *mat_src = NULL;
                if (node_match != NULL) {
                    const u8 *mat_base = *((const u8 *const *)(node_match + 0x10));
                    mat_src = (kind == -1) ? (mat_base + ((*((const s32 *)(batch_desc + 0x1C))) << 6)) : mat_base;
                } else {
                    EnbMat44 ident;
                    EnbPolygMath_SetIdentityMat44(&ident);
                    sceVu0CopyMatrix(batch + 0x20, &ident);
                    mat_src = NULL;
                }
                if (mat_src != NULL) {
                    sceVu0CopyMatrix(batch + 0x20, mat_src);
                }
                *((s32 *)(batch + 0x6C)) = (kind == -2) ? 1 : 0;
                *((s32 *)(batch + 0x70)) = (kind == -2) ? *((const s32 *)(batch_desc + 0x18)) : 0;
            } else {
                s32 key_off = *((const s32 *)(batch_desc + 0x10));
                if (key_off != 0) {
                    u8 trs_buf[0x50];
                    EnbMat44 pos_mat;
                    EnbMat44 rot_mat;
                    s32 noise_off = *((const s32 *)(batch_desc + 0x14));
                    s32 cnt = *((const s32 *)(batch_desc + 0x8));
                    if (cnt != 0 && enb_polyg_eval_trs_key(exec_raw, trs_buf, (const u8 *)(sptr)(*base_off + (u32)key_off), cnt) == 0) {
                        ((f32 *)trs_buf)[3] = 1.0f;
                        ((f32 *)trs_buf)[7] = 1.0f;
                        if (noise_off != 0) {
                            EnbPolygTrail_EvalNoiseVec(exec_raw, trs_buf, (const u8 *)(sptr)(*base_off + (u32)noise_off));
                        }
                    }
                    CRT__memcpy(batch, trs_buf, 0x20U);
                    EnbPolygMath_SetIdentityMat44(&rot_mat);
                    EnbPolygTrail_FindKeyframeSpan(exec_raw, &rot_mat, batch + 0x10);
                    EnbPolygMath_SetTranslateMat44(&pos_mat, ((const f32 *)batch)[0], ((const f32 *)batch)[1], ((const f32 *)batch)[2]);
                    EnbPolygMath_MulMat44(batch + 0x20, &rot_mat, &pos_mat);
                }
                *((s32 *)(batch + 0x6C)) = 0;
                *((s32 *)(batch + 0x70)) = 0;
            }

            while (mesh != NULL) {
                s32 m_state = *((const s32 *)(mesh + 0x4));
                if (m_state == 0 || m_state == 1) {
                    f32 start_t = *((const f32 *)(mesh + 0x30));
                    f32 end_t = *((const f32 *)(mesh + 0x34));
                    if (m_state == 0) {
                        m_state = (start_t <= *cur_time) ? 1 : 0;
                    }
                    if (m_state == 1) {
                        f32 check_t = (start_t == end_t) ? (end_t + dt) : end_t;
                        if (start_t <= check_t && check_t <= *cur_time) {
                            m_state = 2;
                        }
                    }
                }
                if (m_state != 1) {
                    hide_cnt += 1;
                }
                if (m_state == 1) {
                    if (*((void **)(batch + 0x78)) == NULL) {
                        *((void **)(batch + 0x78)) = mesh;
                    } else {
                        *((void **)(prev_active + 0x20)) = mesh;
                    }
                    prev_active = mesh;
                    vis_cnt += 1;
                }
                *((s32 *)(mesh + 0x4)) = m_state;
                mesh = *((u8 **)(mesh + 0x24));
            }
            *((s32 *)(batch + 0x60)) = vis_cnt;
            *((s32 *)(batch + 0x64)) = hide_cnt;
            *pending_flag += vis_cnt;
            batch = *((u8 **)(batch + 0x74));
        }
    }

    return *total_dur - *total_elapsed;
}

/* 0x00224730 */
s32 EnbPolygTrail_RebuildWorkspace(void *exec_raw, s32 mode) {
    u8 *bytes = exec_raw;
    const f32 *tick_sec = (const void *)(bytes + 0x64);
    u8 *data_base = *((u8 **)(bytes + 0x40));
    u32 base_addr = (u32)(sptr)data_base;
    u8 *cur_track;

    if (*tick_sec == 0.0f || data_base == NULL) {
        return 1;
    }

    if (mode == 0) {
        u8 *hdr = data_base;
        u32 node_cnt;
        u32 alloc_bytes;
        u8 *work_ptr;
        u8 *tbl_a;
        u8 *tbl_b;
        u8 *walk;
        u32 acc_ticks;

        *((u8 **)(bytes + 0x1160)) = hdr;
        cur_track = data_base + 0x10;
        *((u8 **)(bytes + 0x1164)) = cur_track;
        node_cnt = *((const u32 *)(hdr + 0x8));
        *((u32 *)(bytes + 0x1190)) = node_cnt;
        *((u32 *)(bytes + 0x119C)) = 0U;
        *((u32 *)(bytes + 0x1198)) = 0U;
        *((u32 *)(bytes + 0x1194)) = 0U;

        work_ptr = *((u8 **)(bytes + 0x48));
        *((u8 **)(bytes + 0x11D8)) = work_ptr;
        if (work_ptr != NULL) {
            u32 aligned = ((node_cnt + 3U) >> 2U) << 4U;
            *((u32 *)(bytes + 0x5C)) = aligned;
            *((u8 **)(bytes + 0x11D4)) = work_ptr + aligned;
            *((u32 *)(bytes + 0x5C)) = aligned * 2U;
            *((u32 *)(bytes + 0x58)) -= aligned * 2U;
            *((u8 **)(bytes + 0x48)) = work_ptr + (aligned * 2U);
        }

        tbl_a = *((u8 **)(bytes + 0x11D8));
        tbl_b = *((u8 **)(bytes + 0x11D4));
        if (tbl_a == NULL || tbl_b == NULL) {
            return 1;
        }
        walk = cur_track;
        {
            u32 *ptrs_a = (void *)tbl_a;
            u32 *ptrs_b = (void *)tbl_b;
            while (walk != NULL) {
                s32 next_off = *((const s32 *)(walk + 0x30));
                *((u32 *)(bytes + 0x1198)) += *((const u32 *)(walk + 0xC));
                *ptrs_a++ = (u32)(sptr)walk;
                *ptrs_b++ = (u32)(sptr)(walk + 0x40);
                walk = (next_off != 0) ? (data_base + next_off) : NULL;
            }
        }

        acc_ticks = *((const u32 *)(bytes + 0x1198));
        *((f32 *)(bytes + 0x11A0)) = (f32)acc_ticks * (*tick_sec);
        *((u32 *)(bytes + 0x11A4)) = 0U;
        *((f32 *)(bytes + 0x11AC)) = 0.01f;
        *((u32 *)(bytes + 0x6C)) &= ~2U;
        (void)alloc_bytes;
    } else {
        u32 batch_cnt = *((const u32 *)(bytes + 0x11B8));
        u8 *batch = *((u8 **)(bytes + 0x11B0));
        u32 rem = batch_cnt;

        while (batch != NULL && rem > 0U) {
            u8 *mesh = *((u8 **)(batch + 0x80));
            u8 *prev_vis = NULL;
            s32 vis = 0;

            *((u32 *)(batch + 0x78)) = 0U;
            *((u32 *)(batch + 0x60)) = 0U;
            *((u32 *)(batch + 0x64)) = 0U;
            while (mesh != NULL) {
                s32 *st = (void *)(mesh + 0x4);
                if (*st == 1) {
                    if (*((void **)(batch + 0x78)) == NULL) {
                        *((void **)(batch + 0x78)) = mesh;
                    } else {
                        *((void **)(prev_vis + 0x20)) = mesh;
                    }
                    *st = 0;
                    prev_vis = mesh;
                    if (*((const s32 *)(batch + 0x6C)) != 1) {
                        vis += 1;
                    }
                }
                mesh = *((u8 **)(mesh + 0x24));
            }
            *((s32 *)(batch + 0x60)) = vis;
            *((s32 *)(bytes + 0x11D0)) += vis;
            batch = *((u8 **)(batch + 0x74));
            rem -= 1U;
        }

        {
            u32 steps = (u32)mode;
            cur_track = *((u8 **)(bytes + 0x1164));
            while (steps > 0U && cur_track != NULL) {
                s32 next_off = *((const s32 *)(cur_track + 0x30));
                if (next_off == 0) {
                    return 1;
                }
                cur_track = data_base + next_off;
                *((u8 **)(bytes + 0x1164)) = cur_track;
                *((s32 *)(bytes + 0x1194)) += 1;
                steps -= 1U;
            }
        }
    }

    cur_track = *((u8 **)(bytes + 0x1164));
    *((u32 *)(bytes + 0x117C)) = *((const u32 *)(cur_track + 0x34));
    *((u8 **)(bytes + 0x1168)) = cur_track + 0x40;
    *((u32 *)(bytes + 0x1180)) = *((const u32 *)(cur_track + 0x10));
    *((u32 *)(bytes + 0x116C)) = base_addr + *((const u32 *)(cur_track + 0x14));
    *((u32 *)(bytes + 0x1184)) = *((const u32 *)(cur_track + 0x18));
    *((u32 *)(bytes + 0x1170)) = base_addr + *((const u32 *)(cur_track + 0x1C));
    *((u32 *)(bytes + 0x1188)) = *((const u32 *)(cur_track + 0x20));
    *((u32 *)(bytes + 0x1174)) = base_addr + *((const u32 *)(cur_track + 0x24));
    *((u32 *)(bytes + 0x118C)) = *((const u32 *)(cur_track + 0x28));
    *((u32 *)(bytes + 0x1178)) = base_addr + *((const u32 *)(cur_track + 0x2C));
    *((u32 *)(bytes + 0x119C)) = *((const u32 *)(cur_track + 0x8));
    *((f32 *)(bytes + 0x11A8)) = (f32)(*((const u32 *)(bytes + 0x119C))) * (*tick_sec);
    *((f32 *)(bytes + 0x11AC)) += (f32)(*((const u32 *)(cur_track + 0x4))) * (*tick_sec);

    if (*((void **)(bytes + 0x48)) != NULL) {
        u8 *work_base = *((u8 **)(bytes + 0x48));
        u32 avail = *((const u32 *)(bytes + 0x58));
        u32 cam_cnt = *((const u32 *)(bytes + 0x1188));
        u32 cam_off = cam_cnt * 0x70U;
        u32 node_off;

        *((u8 **)(bytes + 0x11E8)) = work_base;
        if (avail < cam_off) {
            return 0;
        }
        *((u8 **)(bytes + 0x11E0)) = work_base + cam_off;
        node_off = cam_off + 0x50U;
        if (avail < node_off) {
            return 0;
        }
        *((u8 **)(bytes + 0x11DC)) = work_base + node_off;
        *((u32 *)(bytes + 0x60)) = node_off + *((const u32 *)(bytes + 0x54)) + *((const u32 *)(bytes + 0x5C));
    }

    if ((*((const u32 *)(bytes + 0x68)) & 1U) != 0U) {
        u32 node_cnt = *((const u32 *)(bytes + 0x1180));
        u8 *entry = *((u8 **)(bytes + 0x11DC));
        u8 *node_src = *((u8 **)(bytes + 0x116C));
        u8 *mat_cursor = entry + (node_cnt << 5U);
        u8 *prev_entry = NULL;
        u32 nidx;

        *((u32 *)(bytes + 0x60)) += node_cnt << 5U;
        for (nidx = 0U; nidx < node_cnt && node_src != NULL; nidx++) {
            s32 sub_cnt;
            if (prev_entry != NULL) {
                *((void **)(prev_entry + 0x18)) = entry;
            }
            *((void **)(entry + 0x14)) = prev_entry;
            *((void **)(entry + 0x18)) = NULL;
            *((u32 *)(entry + 0x0)) = *((const u32 *)(node_src + 0x0));
            *((u32 *)(entry + 0x4)) = *((const u32 *)(node_src + 0x4));
            *((u32 *)(entry + 0x8)) = *((const u32 *)(node_src + 0xC));
            *((void **)(entry + 0xC)) = node_src + 0x10;
            *((void **)(entry + 0x10)) = mat_cursor;
            sub_cnt = *((const s32 *)(entry + 0x4));
            if (*((const s32 *)(node_src + 0x8)) != 0) {
                mat_cursor += sub_cnt << 6;
                *((void **)(entry + 0x1C)) = mat_cursor;
                *((s32 *)(bytes + 0x60)) += sub_cnt << 6;
            }
            prev_entry = entry;
            entry += 0x20;
            node_src += 0x30;
        }
    }

    if ((*((const u32 *)(bytes + 0x68)) & 2U) != 0U) {
        u8 *cam_key = EnbPolygTrail_FindActiveEmitterKey(exec_raw, *((void **)(bytes + 0x1170)));
        u8 *cam_work = *((u8 **)(bytes + 0x11E0));
        *((u32 *)(bytes + 0x11E4)) = 0U;
        if (cam_key != NULL) {
            if (*((const s32 *)(cam_key + 0x40)) == 0 && *((const s32 *)(cam_key + 0x4C)) == 0) {
                u8 trs_buf[0x50];
                CRT__memset(trs_buf, 0, sizeof(trs_buf));
                CRT__memcpy(trs_buf, cam_key + 0x20, 0x20U);
                EnbVmdDebugOrient_SolveEulerAngles(exec_raw, cam_work, trs_buf);
            }
            if (*((const s32 *)(cam_key + 0x48)) == 0) {
                *((f32 *)(cam_work + 0x40)) = *((const f32 *)(cam_key + 0x1C));
            }
            *((void **)(bytes + 0x11E4)) = cam_work;
        }
    }

    if ((*((const u32 *)(bytes + 0x68)) & 4U) != 0U) {
        u32 lcnt = *((const u32 *)(bytes + 0x1188));
        u8 *light_out = *((u8 **)(bytes + 0x11E8));
        u8 *light_src = *((u8 **)(bytes + 0x1174));
        u32 lidx;
        for (lidx = 0U; lidx < lcnt; lidx++) {
            if (*((const s32 *)(light_src + 0x74)) == 0) {
                CRT__memcpy(light_out, light_src + 0x10, 0x20U);
            }
            if (*((const s32 *)(light_src + 0x7C)) == 0) {
                CRT__memcpy(light_out + 0x20, light_src + 0x30, 0x34U);
                *((u32 *)(light_out + 0x60)) = *((const u32 *)(light_src + 0xC));
                *((u32 *)(light_out + 0x64)) = *((const u32 *)(light_src + 0x70));
            }
            light_src += 0x80;
            light_out += 0x70;
        }
    }

    if ((*((const u32 *)(bytes + 0x68)) & 8U) != 0U) {
        void *tmp_q[4];
        u32 b_idx = 0U;
        u32 batch_total = *((const u32 *)(bytes + 0x118C));
        u8 *batch_src = *((u8 **)(bytes + 0x1178));
        u8 *batch_dst;
        u8 *prev_batch = NULL;
        u8 *first_batch;
        u8 *mesh_dst;
        u32 active_batches = 0U;

        CRT__memcpy(tmp_q, bytes + 0x11B0, 0x10U);
        CRT__memcpy(bytes + 0x11B0, bytes + 0x11C0, 0x10U);
        CRT__memcpy(bytes + 0x11C0, tmp_q, 0x10U);

        first_batch = *((u8 **)(bytes + 0x11B0));
        CRT__memset(first_batch, 0, (*((const u32 *)(bytes + 0x54))) >> 1U);
        batch_dst = first_batch;

        for (b_idx = 0U; b_idx < batch_total; b_idx++) {
            if (*((const s32 *)(batch_src + 0xC)) != 0) {
                *((u32 *)(batch_dst + 0x68)) = *((const u32 *)(batch_src + 0x4));
                *((void **)(batch_dst + 0x7C)) = batch_src;
                if (prev_batch != NULL) {
                    *((void **)(prev_batch + 0x74)) = batch_dst;
                }
                if (*((const s32 *)(batch_src + 0x0)) != -1 && *((const s32 *)(batch_src + 0x10)) == 0) {
                    EnbMat44 rot_m;
                    EnbMat44 pos_m;
                    CRT__memcpy(batch_dst, batch_src + 0x20, 0x20U);
                    EnbPolygMath_SetIdentityMat44(&rot_m);
                    EnbPolygTrail_FindKeyframeSpan(exec_raw, &rot_m, batch_dst + 0x10);
                    EnbPolygMath_SetTranslateMat44(&pos_m, ((const f32 *)batch_dst)[0], ((const f32 *)batch_dst)[1], ((const f32 *)batch_dst)[2]);
                    EnbPolygMath_MulMat44(batch_dst + 0x20, &rot_m, &pos_m);
                }
                prev_batch = batch_dst;
                batch_dst += 0x90;
                active_batches += 1U;
            }
            batch_src += 0x40;
        }
        *((u32 *)(bytes + 0x11B8)) = active_batches;
        *((void **)(bytes + 0x11B4)) = batch_dst;

        mesh_dst = batch_dst;
        {
            u8 *bwalk = first_batch;
            while (bwalk != NULL && active_batches > 0U) {
                u8 *bdesc = *((u8 **)(bwalk + 0x7C));
                u32 mcnt = *((const u32 *)(bwalk + 0x68));
                u8 *msrc = data_base + *((const u32 *)(bdesc + 0xC));
                u8 *prev_mesh = NULL;
                u32 midx;

                *((void **)(bwalk + 0x80)) = mesh_dst;
                for (midx = 0U; midx < mcnt; midx++) {
                    *((u32 *)(mesh_dst + 0x8)) = *((const u32 *)(msrc + 0x4));
                    *((u32 *)(mesh_dst + 0xC)) = *((const u32 *)(msrc + 0x10));
                    *((u32 *)(mesh_dst + 0x10)) = *((const u32 *)(msrc + 0x14));
                    *((u32 *)(mesh_dst + 0x14)) = *((const u32 *)(msrc + 0x1C));
                    *((u32 *)(mesh_dst + 0x18)) = base_addr + *((const u32 *)(msrc + 0x18));
                    *((u32 *)(mesh_dst + 0x1C)) = base_addr + *((const u32 *)(msrc + 0x20));
                    *((void **)(mesh_dst + 0x2C)) = bwalk;
                    *((f32 *)(mesh_dst + 0x30)) = (f32)(*((const u32 *)(msrc + 0x8))) * (*tick_sec);
                    *((f32 *)(mesh_dst + 0x34)) = (f32)(*((const u32 *)(msrc + 0xC))) * (*tick_sec);
                    if (prev_mesh != NULL) {
                        *((void **)(mesh_dst + 0x28)) = prev_mesh;
                        *((void **)(prev_mesh + 0x24)) = mesh_dst;
                    }
                    prev_mesh = mesh_dst;
                    msrc = data_base + *((const u32 *)(msrc + 0x24));
                    mesh_dst += 0x40;
                }
                *((void **)(bwalk + 0x84)) = prev_mesh;
                bwalk = *((u8 **)(bwalk + 0x74));
            }
        }
        if (*((const s32 *)(bytes + 0x11B8)) != 0 && *((void **)(bytes + 0x11EC)) != NULL) {
            u8 *cb = *((u8 **)(bytes + 0x11EC));
            *((void **)(cb + 0x74)) = first_batch;
            *((u32 *)(bytes + 0x11C8)) += *((const u32 *)(bytes + 0x11B8));
        }
    }
    return 0;
}

/* 0x002250F0 */
s32 EnbPolygTrail_ResetSliceAndBuild(void *exec_raw, s32 track_ptr, s32 work_buf) {
    u8 *bytes = exec_raw;
    u32 *cur_base = (void *)(bytes + 0x44);

    if (*cur_base != 0U) {
        u32 scratch_sz = *((const u32 *)(bytes + 0x50)) >> 4U;
        *((u32 *)(bytes + 0x11B0)) = *cur_base;
        *((u32 *)(bytes + 0x11C0)) = *cur_base + scratch_sz;
        *((u32 *)(bytes + 0x54)) = scratch_sz * 2U;
        *((u32 *)(bytes + 0x58)) = *((const u32 *)(bytes + 0x50)) - (scratch_sz * 2U);
        *((u32 *)(bytes + 0x48)) = *cur_base + (scratch_sz * 2U);
        *((u32 *)(bytes + 0x11C8)) = 0U;
        *((u32 *)(bytes + 0x11B8)) = 0U;
    }
    *((s32 *)(bytes + 0x40)) = track_ptr;
    *((s32 *)(bytes + 0x4C)) = work_buf;
    return EnbPolygTrail_RebuildWorkspace(exec_raw, 0);
}

/* 0x00225150 */
void EnbPolygTrail_SetBlendWeight(void *exec_raw, f32 weight) {
    u8 *bytes = exec_raw;
    f32 *dst = (void *)(bytes + 0x64);

    *dst = weight;
}

/* 0x00225160 */
s32 EnbPolygTrail_ConfigureSliceRange(void *exec_raw, s32 work_buf, s32 work_size) {
    u8 *bytes = exec_raw;
    s32 *buf_ptr = (void *)(bytes + 0x44);
    s32 *sz_ptr = (void *)(bytes + 0x50);

    if (*buf_ptr != 0 || work_size == 0) {
        return 1;
    }
    if (work_buf == 0 && work_size != 0) {
        work_size = 0;
    }
    *buf_ptr = work_buf;
    *sz_ptr = work_size;
    return 0;
}

/* 0x002251B0 */
s32 EnbPolygTrail_ClearTrackKeys(void *exec_raw) {
    u8 *bytes = exec_raw;
    u32 *ptr_40 = (void *)(bytes + 0x40);
    u32 *ptr_4c = (void *)(bytes + 0x4C);

    *ptr_4c = 0U;
    *ptr_40 = 0U;
    return 0;
}

/* 0x002251C0 */
s32 EnbPolygTrail_InitState(void *exec_raw) {
    u8 *bytes = exec_raw;
    u32 *tick_bits = (void *)(bytes + 0x64);
    u32 *mask_bits = (void *)(bytes + 0x70);

    bytes[0x00] = 0U;
    *((u32 *)(bytes + 0x48)) = 0U;
    *((u32 *)(bytes + 0x44)) = 0U;
    *((u32 *)(bytes + 0x40)) = 0U;
    *((u32 *)(bytes + 0x60)) = 0U;
    *((u32 *)(bytes + 0x6C)) = 0U;
    *((u32 *)(bytes + 0x50)) = 0U;
    *((u32 *)(bytes + 0x4C)) = 0U;
    *((u32 *)(bytes + 0x68)) = 0xFFU;
    *tick_bits = 0x41857777U;
    *mask_bits = (1U << 31);
    CRT__memset(bytes + 0x1158, 0, 0x78U);
    EnbPolygNoise_InitTable(bytes + 0x74);
    return 0;
}
