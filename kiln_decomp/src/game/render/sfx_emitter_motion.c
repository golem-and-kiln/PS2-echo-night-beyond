#include "render/sfx_emitter_motion.h"

#include <math.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static f32 enb_motion_wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    s32 q = (s32)(angle / two_pi);
    f32 rem = angle - (two_pi * (f32)q);

    if (rem > pi) {
        rem -= two_pi;
    } else if (rem < -pi) {
        rem += two_pi;
    }
    return rem;
}

static void enb_motion_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_319);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_motion_sync_from_matrix(EnbSfxMotionState *state, const EnbMat44 *mat) {
    EnbVec4f world_pos;
    EnbVec3f world_pos3;
    f32 yaw;
    f32 pitch;
    EnbVec2f angles;

    EnbMath_TransformPoint3(&world_pos, mat, &state->pos_10);
    world_pos3.x = world_pos.x;
    world_pos3.y = world_pos.y;
    world_pos3.z = world_pos.z;
    EnbVec4_CopyVec3UnitW(&state->pos_10, &world_pos3);

    yaw = EnbMath_MatrixYawWrapPi(mat);
    pitch = EnbMath_MatrixPitchWrapPi(mat);
    EnbMath_StoreVec2fPtrs(&angles, &yaw, &pitch);
    EnbMath_AccumWrapAnglePi(&state->rot_x_30, angles.x);
    EnbMath_AccumWrapAnglePi(&state->rot_y_34, angles.y);
}

/* 0x001CF350 */
void *EnbSfxBehavior_Construct(void *behavior_raw, s16 arena_reg) {
    if (behavior_raw != NULL) {
        EnbSfxBehaviorState *beh = behavior_raw;

        beh->vtable = gEnbData_Table_314;
        beh->sub_vt_24 = gEnbData_Table_319;
        beh->sub_vt_24 = gEnbData_Table_318;
        beh->vtable = gEnbData_Table_317;
        beh->vtable = kEnbGhostVmdSlotA_Vtable;

        if (arena_reg > 0) {
            enb_motion_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 1U, behavior_raw);
        }
    }
    return behavior_raw;
}

/* 0x001CF440 */
void EnbSfxEmitter_StepKinematics(void *em_raw, void *target_raw, f32 dt) {
    EnbSfxBehaviorState *em = em_raw;
    EnbSfxMotionState *target = target_raw;

    if (em->child_count_2c != 0) {
        EnbSfxKinematicsChild **read_ptr = em->children_28;
        EnbSfxKinematicsChild **write_ptr = read_ptr;
        s32 rem = em->child_count_2c;
        s32 frame_int;
        s32 kept;

        em->timer_or_rot_x_20 += 60.0f * dt;
        frame_int = (s32)em->timer_or_rot_x_20;

        while (rem > 0) {
            EnbSfxKinematicsChild *child = *read_ptr++;
            if (child->vtable->step_active(child, frame_int) != 0) {
                *write_ptr++ = child;
            }
            rem--;
        }
        kept = (s32)(write_ptr - em->children_28);
        if (kept < em->child_count_2c) {
            em->child_count_2c = kept;
        }
    }

    em->vel_y_0c += em->gravity_08 * dt;
    {
        f32 step_scale = em->speed_scale_04 * dt;
        target->pos_10.x += em->vel_or_pos_10.x * step_scale;
        target->pos_10.y += em->vel_or_pos_10.y * step_scale;
        target->pos_10.z += em->vel_or_pos_10.z * step_scale;
    }
    target->pos_10.y += em->vel_y_0c * dt;
}

/* 0x001CF5E0 */
void EnbSfxAttachParentBehavior_Step(void *beh_raw, void *state_raw, void *owner_raw) {
    EnbSfxBehaviorState *beh = beh_raw;
    EnbSfxMotionState *state = state_raw;
    EnbSfxBehaviorOwner *owner = owner_raw;
    const void *id_mat_raw = kEnbStr_EmptySceneName;
    const u32 *pair_words;
    EnbMat44 rot_mat;

    if (owner->mat_30 != NULL) {
        enb_motion_sync_from_matrix(state, owner->mat_30);
    }

    {
        u8 *sub_bytes = owner->sub_34->sub_ptr_14;
        void *pair_ptr_raw = sub_bytes + 0x0C;
        const u32 *const *pair_ptr = pair_ptr_raw;
        pair_words = *pair_ptr;
    }

    beh->node_a_target_40 = &beh->speed_scale_04;
    beh->node_a_param_44 = pair_words[0];
    {
        void *node_a_raw = &beh->node_a_vt_3c;
        beh->children_28[beh->child_count_2c++] = node_a_raw;
    }

    beh->node_b_target_4c = &beh->gravity_08;
    beh->node_b_param_50 = pair_words[1];
    {
        void *node_b_raw = &beh->node_b_vt_48;
        beh->children_28[beh->child_count_2c++] = node_b_raw;
    }

    sceVu0RotMatrixZ(rot_mat.m, id_mat_raw, state->rot_z_38);
    sceVu0RotMatrixX(rot_mat.m, rot_mat.m, state->rot_x_30);
    sceVu0RotMatrixY(rot_mat.m, rot_mat.m, state->rot_y_34);

    beh->vel_or_pos_10.x = rot_mat.m[2][0];
    beh->vel_or_pos_10.y = rot_mat.m[2][1];
    beh->vel_or_pos_10.z = rot_mat.m[2][2];
}

/* 0x001CF7A0 */
f32 *EnbMath_AccumWrapAnglePi(f32 *angle_ptr, f32 delta) {
    *angle_ptr = enb_motion_wrap_angle_pi(*angle_ptr + delta);
    return angle_ptr;
}

/* 0x001CF840 */
EnbVec2f *EnbMath_StoreVec2fPtrs(EnbVec2f *out, const f32 *px, const f32 *py) {
    out->x = *px;
    out->y = *py;
    return out;
}

/* 0x001CF860 */
f32 EnbMath_MatrixYawWrapPi(const EnbMat44 *mat) {
    return enb_motion_wrap_angle_pi(Crt_InternalHelper_763(mat->m[2][0], mat->m[2][2]));
}

/* 0x001CF910 */
f32 EnbMath_MatrixPitchWrapPi(const EnbMat44 *mat) {
    f32 horiz = sqrtf((mat->m[2][0] * mat->m[2][0]) + (mat->m[2][2] * mat->m[2][2]));
    return enb_motion_wrap_angle_pi(Crt_InternalHelper_763(-mat->m[2][1], horiz));
}

/* 0x001CF9E0 */
void EnbMath_TransformPoint3(EnbVec4f *out, const EnbMat44 *mat, const EnbVec4f *vec) {
    f32 x = (mat->m[0][0] * vec->x) + (mat->m[1][0] * vec->y) + (mat->m[2][0] * vec->z) +
            (mat->m[3][0] * vec->w);
    f32 y = (mat->m[0][1] * vec->x) + (mat->m[1][1] * vec->y) + (mat->m[2][1] * vec->z) +
            (mat->m[3][1] * vec->w);
    f32 z = (mat->m[0][2] * vec->x) + (mat->m[1][2] * vec->y) + (mat->m[2][2] * vec->z) +
            (mat->m[3][2] * vec->w);

    out->x = x;
    out->y = y;
    out->z = z;
    out->w = 1.0f;
}

/* 0x001CFA40 */
void EnbSfxGeneralBehavior_Step(void *beh_raw, void *state_raw, f32 dt) {
    EnbSfxSpinBehavior *beh = beh_raw;
    EnbSfxMotionState *state = state_raw;
    f32 rate = beh->rot_x_or_rate_20;
    f32 base_yaw;
    f32 base_pitch;
    EnbVec4f world_pos;

    (void)dt;
    EnbMath_TransformPoint3(&world_pos, beh->parent_mat_28, &beh->local_pos_10);
    state->pos_10.x = world_pos.x;
    state->pos_10.y = world_pos.y;
    state->pos_10.z = world_pos.z;
    state->pos_10.w = 1.0f;

    base_yaw = EnbMath_MatrixYawWrapPi(beh->parent_mat_28);
    {
        f32 wrapped_yaw = enb_motion_wrap_angle_pi(base_yaw + rate);
        EnbFloat_AssignPtr(&state->rot_x_30, &wrapped_yaw);
    }

    base_pitch = EnbMath_MatrixPitchWrapPi(beh->parent_mat_28);
    {
        f32 wrapped_pitch = enb_motion_wrap_angle_pi(base_pitch + beh->rot_y_24);
        EnbFloat_AssignPtr(&state->rot_y_34, &wrapped_pitch);
    }
}

/* 0x001CFD60 */
s32 EnbSfxGeneralBehavior_Init(void *beh_raw, void *state_raw, const void *owner_raw) {
    EnbSfxSpinBehavior *beh = beh_raw;
    EnbSfxMotionState *state = state_raw;
    const EnbSfxBehaviorOwner *owner = owner_raw;
    const void *id_mat_raw = kEnbStr_EmptySceneName;
    f32 yaw;
    f32 pitch;
    EnbVec2f angles;

    beh->local_pos_10.x = state->pos_10.x;
    beh->local_pos_10.y = state->pos_10.y;
    beh->local_pos_10.z = state->pos_10.z;
    beh->local_pos_10.w = 1.0f;
    beh->rot_x_or_rate_20 = state->rot_x_30;
    beh->rot_y_24 = state->rot_y_34;
    beh->parent_mat_28 = (owner->mat_30 != NULL) ? owner->mat_30 : id_mat_raw;

    {
        EnbVec4f tmp_pos;
        EnbVec3f tmp_pos3;
        EnbMath_TransformPoint3(&tmp_pos, beh->parent_mat_28, &state->pos_10);
        tmp_pos3.x = tmp_pos.x;
        tmp_pos3.y = tmp_pos.y;
        tmp_pos3.z = tmp_pos.z;
        EnbVec4_CopyVec3UnitW(&state->pos_10, &tmp_pos3);
    }

    yaw = EnbMath_MatrixYawWrapPi(beh->parent_mat_28);
    pitch = EnbMath_MatrixPitchWrapPi(beh->parent_mat_28);
    EnbMath_StoreVec2fPtrs(&angles, &yaw, &pitch);
    EnbMath_AccumWrapAnglePi(&state->rot_x_30, EnbFloat_ReadPtr(&angles.x));
    EnbMath_AccumWrapAnglePi(&state->rot_y_34, EnbFloat_ReadPtr(&angles.y));
    return 1;
}

/* 0x001CFE70 */
void EnbSfxNoMoveBehavior_NoOp(void) {
}

/* 0x001CFE80 */
s32 EnbSfxNoMoveBehavior_Step(void *unused_raw, void *state_raw, const void *owner_raw) {
    EnbSfxMotionState *state = state_raw;
    const EnbSfxBehaviorOwner *owner = owner_raw;
    (void)unused_raw;

    if (owner->mat_30 != NULL) {
        enb_motion_sync_from_matrix(state, owner->mat_30);
    }
    return 1;
}

/* 0x001CFF40 */
void *EnbSfxBehavior_CreateByType(const void *kind_obj_raw) {
    const s32 *kind_ptr = kind_obj_raw;
    s32 kind = *kind_ptr;

    enb_motion_ensure_arena();
    if (kind == 1) {
        EnbSfxSpinBehavior *beh =
            EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 1U, 0x40, kEnbStr_SfxAttachParentBehavior);
        if (beh != NULL) {
            beh->vtable = kEnbGhostVmdSlotA_Vtable;
            beh->vtable = gEnbData_Table_317;
            beh->vtable = gEnbData_Table_320;
            beh->local_pos_10.w = 1.0f;
        }
        return beh;
    }

    if (kind == 2) {
        EnbSfxBehaviorState *beh =
            EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 1U, 0x60, kEnbStr_SfxGeneralBehavior);
        if (beh != NULL) {
            beh->vtable = kEnbGhostVmdSlotA_Vtable;
            beh->vtable = gEnbData_Table_317;
            beh->vtable = gEnbData_Table_314;
            beh->vel_or_pos_10.w = 1.0f;
            beh->sub_vt_24 = gEnbData_Table_318;
            {
                void *slot34_raw = beh->slot_34;
                beh->children_28 = slot34_raw;
            }
            beh->child_count_2c = 0;
            beh->child_cap_30 = 2;
            beh->sub_vt_24 = gEnbData_Table_319;
            beh->node_a_vt_3c = gEnbData_Table_316;
            beh->node_a_vt_3c = gEnbData_Table_315;
            beh->node_b_vt_48 = gEnbData_Table_316;
            beh->node_b_vt_48 = gEnbData_Table_315;
            beh->speed_scale_04 = 0.0f;
            beh->gravity_08 = 0.0f;
            beh->vel_y_0c = 0.0f;
        }
        return beh;
    }

    {
        const void **beh =
            EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 1U, 4, kEnbStr_SfxNoMoveBehavior);
        if (beh != NULL) {
            *beh = kEnbGhostVmdSlotA_Vtable;
            *beh = gEnbData_Table_317;
            *beh = gEnbData_Table_321;
        }
        return beh;
    }
}
