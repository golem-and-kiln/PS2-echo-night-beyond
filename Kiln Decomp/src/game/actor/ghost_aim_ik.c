/* Ghost skeletal aim IK solver, bone blend enable/disable, and world-matrix propagation. */

#include <stdarg.h>

#include "actor/ghost_aim_ik.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#if defined(__mips__)
STATIC_ASSERT(sizeof(EnbGhostAimIkBoneDesc) == 0x10, "EnbGhostAimIkBoneDesc size");
STATIC_ASSERT(sizeof(EnbGhostAimIkSlot) == 0x08, "EnbGhostAimIkSlot size");
STATIC_ASSERT(offsetof(EnbGhostAimIkState, slot_arr) == 0x08, "slot_arr offset");
STATIC_ASSERT(offsetof(EnbGhostAimIkState, active_mask) == 0x14, "active_mask offset");
STATIC_ASSERT(sizeof(EnbGhostAimIkState) == 0x18, "EnbGhostAimIkState size");
#endif

static f32 enb_aim_ik_wrap_pi(f32 angle) {
    f32 wrapped = angle - (f32)(s32)(angle / kEnbMath_TwoPiF32) * kEnbMath_TwoPiF32;

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static void enb_aim_ik_to_parent_local(
    const EnbMi3Obj *node,
    const EnbVec3f *target_pos,
    EnbVec3f *out_local) {
    const EnbMat44 *node_mat = node->bind_target;
    const EnbMi3Obj *parent = node->parent;
    const EnbMat44 *parent_mat = parent->bind_target;
    EnbMat44 transposed;
    EnbMat44 rot_copy;
    f32 diff_x = target_pos->x - node_mat->m[3][0];
    f32 diff_y = target_pos->y - node_mat->m[3][1];
    f32 diff_z = target_pos->z - node_mat->m[3][2];

    sceVu0TransposeMatrix(&transposed, parent_mat);
    sceVu0CopyMatrix(&rot_copy, &transposed);

    out_local->x = rot_copy.m[0][0] * diff_x + rot_copy.m[1][0] * diff_y + rot_copy.m[2][0] * diff_z;
    out_local->y = rot_copy.m[0][1] * diff_x + rot_copy.m[1][1] * diff_y + rot_copy.m[2][1] * diff_z;
    out_local->z = rot_copy.m[0][2] * diff_x + rot_copy.m[1][2] * diff_y + rot_copy.m[2][2] * diff_z;
}

static f32 enb_aim_ik_clamp_deg(f32 val, f32 min_deg, f32 max_deg) {
    f32 min_rad = min_deg * kEnbMath_DegToRadF32;
    f32 max_rad = max_deg * kEnbMath_DegToRadF32;
    f32 cur_val = val;

    return *EnbMath_ClampF32PtrAlt(&min_rad, &cur_val, &max_rad);
}

static const EnbGhostAimIkPreset *enb_aim_ik_get_preset(const EnbGhostAimIkState *ik, s32 bone_idx) {
    const EnbGhostAimIkPresetTable *table = ik->preset_table;

    if ((u32)bone_idx < table->count) {
        return table->presets[bone_idx];
    }
    return (const void *)gEnbGp_State_44;
}

static EnbMi3Obj *enb_aim_ik_get_node(const EnbGhostAimIkState *ik, s32 node_idx) {
    EnbMi3Player *player = ik->player;

    if (node_idx < 0 || node_idx >= player->obj_count) {
        return NULL;
    }
    return &player->objs[node_idx];
}

static void enb_aim_ik_format_tag(char *tag_buf, const char *fmt, va_list args) {
    char *nul_slot;

    CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
    nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
    *nul_slot = '\0';

    if (fmt != NULL) {
        SCE__vsnprintf(tag_buf, 0x20, fmt, args);
        nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(tag_buf, 0);
        *nul_slot = '\0';
    }
}

static void enb_aim_ik_propagate_child_and_sibling(
    void *ik_raw,
    EnbMi3Obj *child,
    const EnbMat44 *parent_mtx) {
    if ((EnbMi3Obj_GetFlags(child) & 0x400U) != 0U) {
        return;
    }

    EnbGhostPoseNode_UpdateWorldMatrix(child, parent_mtx);
    if (EnbMi3Obj_GetFirstChild(child) != NULL) {
        EnbGhostAimIk_PropagateWorldMatrices(ik_raw, EnbMi3Obj_GetFirstChild(child), parent_mtx);
    }
    if (EnbMi3Obj_GetNextSibling(child) != NULL) {
        EnbGhostAimIk_PropagateWorldMatrices(
            ik_raw,
            EnbMi3Obj_GetNextSibling(child),
            EnbMi3Obj_GetBindTarget(child));
    }
}

/* 0x002443C0 */
void EnbGhostAimIk_EvalPitch(
    EnbVec3f *out_angles,
    void *ik_raw,
    void *node_raw,
    void *slot_raw,
    const EnbVec3f *target_pos,
    const void *bone_desc_raw) {
    const EnbMi3Obj *node = node_raw;
    const EnbGhostAimIkBoneDesc *desc = bone_desc_raw;
    const EnbGhostAimIkLimits *limits = desc->limits;
    EnbVec3f local_vec;
    f32 horiz;
    f32 raw_angle;
    f32 wrapped;

    (void)ik_raw;
    (void)slot_raw;

    enb_aim_ik_to_parent_local(node, target_pos, &local_vec);
    horiz = sqrtf(local_vec.x * local_vec.x + local_vec.z * local_vec.z);
    raw_angle = Crt_InternalHelper_763(-local_vec.y, horiz);
    wrapped = enb_aim_ik_wrap_pi(raw_angle);

    out_angles->x = enb_aim_ik_clamp_deg(wrapped * limits->scale_a, limits->min_deg_a, limits->max_deg_a);
    out_angles->y = 0.0f;
    out_angles->z = 0.0f;
}

/* 0x002445D0 */
void EnbGhostAimIk_EvalYaw(
    EnbVec3f *out_angles,
    void *ik_raw,
    void *node_raw,
    void *slot_raw,
    const EnbVec3f *target_pos,
    const void *bone_desc_raw) {
    const EnbMi3Obj *node = node_raw;
    const EnbGhostAimIkBoneDesc *desc = bone_desc_raw;
    const EnbGhostAimIkLimits *limits = desc->limits;
    EnbVec3f local_vec;
    f32 raw_angle;
    f32 wrapped;

    (void)ik_raw;
    (void)slot_raw;

    enb_aim_ik_to_parent_local(node, target_pos, &local_vec);
    raw_angle = Crt_InternalHelper_763(local_vec.x, local_vec.z);
    wrapped = enb_aim_ik_wrap_pi(raw_angle);

    out_angles->x = 0.0f;
    out_angles->y = enb_aim_ik_clamp_deg(wrapped * limits->scale_a, limits->min_deg_a, limits->max_deg_a);
    out_angles->z = 0.0f;
}

/* 0x002447D0 */
void EnbGhostAimIk_EvalYawPitch(
    EnbVec3f *out_angles,
    void *ik_raw,
    void *node_raw,
    void *slot_raw,
    const EnbVec3f *target_pos,
    const void *bone_desc_raw) {
    const EnbMi3Obj *node = node_raw;
    const EnbGhostAimIkBoneDesc *desc = bone_desc_raw;
    const EnbGhostAimIkLimits *limits = desc->limits;
    EnbVec3f local_vec;
    f32 raw_yaw;
    f32 wrapped_yaw;
    f32 clamped_yaw;
    f32 horiz;
    f32 raw_pitch;
    f32 wrapped_pitch;
    f32 clamped_pitch;

    (void)ik_raw;
    (void)slot_raw;

    enb_aim_ik_to_parent_local(node, target_pos, &local_vec);

    raw_yaw = Crt_InternalHelper_763(local_vec.x, local_vec.z);
    wrapped_yaw = enb_aim_ik_wrap_pi(raw_yaw);
    clamped_yaw = enb_aim_ik_clamp_deg(wrapped_yaw, limits->min_deg_a, limits->max_deg_a);

    horiz = sqrtf(local_vec.x * local_vec.x + local_vec.z * local_vec.z);
    raw_pitch = Crt_InternalHelper_763(-local_vec.y, horiz);
    wrapped_pitch = enb_aim_ik_wrap_pi(raw_pitch);
    clamped_pitch = enb_aim_ik_clamp_deg(wrapped_pitch, limits->min_deg_b, limits->max_deg_b);

    out_angles->x = clamped_pitch * limits->scale_b;
    out_angles->y = clamped_yaw * limits->scale_a;
    out_angles->z = 0.0f;
}

/* 0x00244AF0 */
void EnbGhostAimIk_PropagateWorldMatrices(void *ik_raw, void *node_raw, const void *parent_mtx_raw) {
    EnbMi3Obj *node = node_raw;
    const EnbMat44 *parent_mtx = parent_mtx_raw;
    EnbMat44 world_mat;
    EnbMi3Obj *sibling;

    if ((node->flags & 0x400U) != 0U) {
        return;
    }

    EnbVu0_MulMatrices(&world_mat, parent_mtx, &node->local_matrix);
    EnbVu0_CopyMat44(node->bind_target, &world_mat);

    if (node->first_child != NULL) {
        enb_aim_ik_propagate_child_and_sibling(ik_raw, node->first_child, &world_mat);
    }

    sibling = node->next_sibling;
    if (sibling != NULL && (sibling->flags & 0x400U) == 0U) {
        EnbMat44 sib_mat;

        EnbVu0_MulMatrices(&sib_mat, parent_mtx, &sibling->local_matrix);
        EnbVu0_CopyMat44(sibling->bind_target, &sib_mat);

        if (sibling->first_child != NULL) {
            enb_aim_ik_propagate_child_and_sibling(ik_raw, sibling->first_child, &sib_mat);
        }

        if (sibling->next_sibling != NULL) {
            enb_aim_ik_propagate_child_and_sibling(
                ik_raw,
                sibling->next_sibling,
                sibling->bind_target);
        }
    }
}

/* 0x00244EB0 */
void *EnbMi3Obj_GetBindTarget(const void *obj_raw) {
    const EnbMi3Obj *obj = obj_raw;
    return obj->bind_target;
}

/* 0x00244EC0 */
void *EnbMi3Obj_GetNextSibling(const void *obj_raw) {
    const EnbMi3Obj *obj = obj_raw;
    return obj->next_sibling;
}

/* 0x00244ED0 */
u32 EnbMi3Obj_GetFlags(const void *obj_raw) {
    const EnbMi3Obj *obj = obj_raw;
    return obj->flags;
}

/* 0x00244EE0 */
void *EnbMi3Obj_GetFirstChild(const void *obj_raw) {
    const EnbMi3Obj *obj = obj_raw;
    return obj->first_child;
}

/* 0x00244EF0 */
void EnbGhostAimIk_Solve(void *ik_raw, s32 bone_idx, const EnbVec3f *target_pos, f32 weight) {
    EnbGhostAimIkState *ik = ik_raw;
    const EnbGhostAimIkPreset *preset;
    f32 step_frames;
    s32 i;

    if ((ik->active_mask & (1U << (u32)bone_idx)) == 0U) {
        return;
    }

    preset = enb_aim_ik_get_preset(ik, bone_idx);
    if (preset->bone_count <= 0) {
        return;
    }

    step_frames = 60.0f * weight;
    for (i = 0; i < preset->bone_count; i++) {
        const EnbGhostAimIkBoneDesc *desc = &preset->bones[i];
        EnbMi3Obj *node;
        EnbGhostAimIkSlot *slot;
        EnbVec3f solved_angles;
        f32 rem_timer;
        f32 alpha;
        f32 dz;
        f32 dy;
        f32 dx;
        f32 tmp_x;
        f32 tmp_y;
        f32 tmp_z;
        EnbVec3f delta_vec;
        const f32 *min_zero = (const void *)kEnbRoData_Table_1128;
        const f32 *max_one = (const void *)kEnbRoData_Table_1129;

        if (desc->solver_mode >= 3U) {
            continue;
        }

        node = enb_aim_ik_get_node(ik, (s32)desc->node_idx);
        slot = &ik->slot_arr.slots[desc->node_idx];

        CRT____ptmf_scall4(
            &solved_angles,
            ik,
            node,
            slot,
            target_pos,
            desc,
            &gEnbBss_Buffer_707[desc->solver_mode * 12U]);

        rem_timer = node->blend_timer - step_frames;
        node->blend_timer = *EnbMath_MaxF32Ptr(&rem_timer, (const void *)kEnbRoData_Table_1124);

        if (slot->fade_frames == 0.0f) {
            alpha = 1.0f;
        } else {
            alpha = 1.0f - (node->blend_timer / slot->fade_frames);
        }

        dz = EnbGhostActionAnimMove_EvalDelta(&solved_angles.z, EnbGhostManip_ReadFloatPtr(&node->rot.z));
        dy = EnbGhostActionAnimMove_EvalDelta(&solved_angles.y, EnbGhostManip_ReadFloatPtr(&node->rot.y));
        dx = EnbGhostActionAnimMove_EvalDelta(&solved_angles.x, EnbGhostManip_ReadFloatPtr(&node->rot.x));

        EnbFloat_AssignPtr(&tmp_x, &dx);
        EnbFloat_AssignPtr(&tmp_y, &dy);
        EnbFloat_AssignPtr(&tmp_z, &dz);
        EnbVec3_SetFromPtrs(&delta_vec, &tmp_x, &tmp_y, &tmp_z);

        alpha = *EnbMath_ClampF32Ptr(min_zero, &alpha, max_one);
        node->rot.x += enb_aim_ik_wrap_pi(delta_vec.x) * alpha;
        node->rot.y += enb_aim_ik_wrap_pi(delta_vec.y) * alpha;
        node->rot.z += enb_aim_ik_wrap_pi(delta_vec.z) * alpha;

        EnbMi3Obj_UpdateLocalMatrix(node);
        {
            EnbMat44 world_mat;

            EnbVu0_MulMatrices(&world_mat, node->parent->bind_target, &node->local_matrix);
            EnbVu0_CopyMat44(node->bind_target, &world_mat);
        }

        if (node->next_sibling != NULL) {
            EnbGhostAimIk_PropagateWorldMatrices(ik, node->next_sibling, node->bind_target);
        }
    }
}

/* 0x00245480 */
s32 EnbGhostAimIk_DisableBone(void *ik_raw, s32 bone_idx, f32 blend_rate) {
    EnbGhostAimIkState *ik = ik_raw;
    const EnbGhostAimIkPreset *preset;
    f32 frames;
    s32 i;

    ik->active_mask &= ~(1U << (u32)bone_idx);
    preset = enb_aim_ik_get_preset(ik, bone_idx);
    if (preset->bone_count <= 0) {
        return 1;
    }

    frames = 60.0f * blend_rate;
    for (i = 0; i < preset->bone_count; i++) {
        s32 node_idx = (s32)preset->bones[i].node_idx;
        EnbMi3Obj *node = enb_aim_ik_get_node(ik, node_idx);

        node->flags &= ~1U;
        node->blend_timer = frames;
        node->flags &= ~0x400U;
        ik->slot_arr.slots[node_idx].bone_desc = NULL;
    }
    return 1;
}

/* 0x002455A0 */
s32 EnbGhostAimIk_EnableBone(void *ik_raw, s32 bone_idx, f32 blend_rate) {
    EnbGhostAimIkState *ik = ik_raw;
    const EnbGhostAimIkPreset *preset = enb_aim_ik_get_preset(ik, bone_idx);
    f32 frames;
    s32 i;

    if (preset->bone_count > 0) {
        frames = 60.0f * blend_rate;
        for (i = 0; i < preset->bone_count; i++) {
            const EnbGhostAimIkBoneDesc *desc = &preset->bones[i];
            s32 node_idx = (s32)desc->node_idx;
            EnbMi3Obj *node = enb_aim_ik_get_node(ik, node_idx);
            EnbGhostAimIkSlot *slot;

            node->flags |= 1U;
            node->blend_timer = frames;
            node->flags |= 0x400U;

            slot = &ik->slot_arr.slots[node_idx];
            CRT__memset(slot, 0, sizeof(*slot));
            slot->bone_desc = desc;
            slot->fade_frames = frames;
        }
    }

    ik->active_mask |= (1U << (u32)bone_idx);
    return 1;
}

/* 0x00245710 */
void EnbGhostAimIk_Cleanup(void *ik_raw) {
    EnbGhostAimIkState *ik = ik_raw;

    if (ik->slot_arr.owned != 0U) {
        EnbMemoryArena_Delete(ik->slot_arr.slots);
        ik->slot_arr.owned = 0U;
    }
    ik->slot_arr.slots = NULL;
    ik->slot_arr.slot_count = 0;
    ik->player = NULL;
    ik->preset_table = NULL;
    ik->active_mask = 0U;
}

/* 0x00245760 */
s32 EnbGhostAimIk_InitBones(void *ik_raw, const void *bone_desc_raw, const void *skin_mats_raw) {
    EnbGhostAimIkState *ik = ik_raw;
    EnbMi3Player *player = (EnbMi3Player *)(uintptr_t)bone_desc_raw;

    EnbGhostAimIk_Cleanup(ik);
    ik->player = player;
    ik->preset_table = skin_mats_raw;
    EnbGhostAimIk_AllocSlots(&ik->slot_arr, player->obj_count, kEnbStr_TMemory_d_33, player->obj_count);
    CRT__memset(ik->slot_arr.slots, 0, (size_t)ik->slot_arr.slot_count * sizeof(EnbGhostAimIkSlot));
    return 1;
}

/* 0x00245800 */
s32 EnbGhostAimIk_AllocSlots(void *arr_raw, s32 count, const char *fmt, ...) {
    EnbGhostAimIkSlotArray *arr = arr_raw;

    if (arr->owned != 0U) {
        EnbMemoryArena_Delete(arr->slots);
        arr->owned = 0U;
    }
    arr->slots = NULL;
    arr->slot_count = 0;

    if (count > 0) {
        char tag_buf[32];
        va_list args;

        va_start(args, fmt);
        enb_aim_ik_format_tag(tag_buf, fmt, args);
        va_end(args);

        arr->slots = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbGhostAimIkSlot)), tag_buf);
        arr->slot_count = count;
        arr->owned = 1U;
    }

    return (arr->slots != NULL) ? 1 : 0;
}

/* 0x00245940 */
void *EnbGhostAimIk_Destroy(void *ik_raw, s16 delete_flag) {
    EnbGhostAimIkState *ik = ik_raw;

    if (ik == NULL) {
        return NULL;
    }

    EnbGhostAimIk_Cleanup(ik);
    if ((s32)delete_flag > 0) {
        if (gEnbMemoryArena_Initialized == 0) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_710);
            gEnbMemoryArena_Initialized = 1;
        }
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ik);
    }

    return ik;
}

/* 0x00245A40 */
void *EnbGhostAimIk_Construct(void *ik_raw) {
    EnbGhostAimIkState *ik = ik_raw;

    ik->slot_arr.slots = NULL;
    ik->slot_arr.slot_count = 0;
    ik->slot_arr.owned = 0U;
    ik->player = NULL;
    ik->preset_table = NULL;
    ik->active_mask = 0U;
    return ik;
}
