#include "menu/vmd_debug_orient.h"
#include "render/polyg_trail_exec.h"
#include "render/polyg_noise_math.h"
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

static void enb_vmd_orient_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_583);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static f32 enb_vmd_orient_wrap_pi(f32 angle) {
    const f32 k_pi = 3.1415927f;
    const f32 k_two_pi = 6.2831855f;

    while (angle > k_pi) {
        angle -= k_two_pi;
    }
    while (angle < -k_pi) {
        angle += k_two_pi;
    }
    return angle;
}

static void enb_vmd_orient_add_tweaker_item(EnbVmdOrientTweakerFolder *folder, const char *fmt, s32 *target_val, s32 max_val) {
    void *item_mem;

    enb_vmd_orient_ensure_arena();
    item_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item_mem != NULL) {
        EnbTweakerIntItem_Init(item_mem, fmt, target_val, 0, max_val, 1, 1);
    }
    folder->vtable->add_item(folder, item_mem, 1);
}

static void enb_vmd_orient_init_tweaker(void) {
    if (gEnbBss_Buffer_582 == 0) {
        u32 scope_guard = 0U;
        EnbVmdOrientTweakerFolder *folder;
        s32 *mode_sel = (void *)kEnbRoData_Table_939;
        s32 *sign_mask = (void *)gEnbBss_Buffer_577;
        s32 *mode_extra = (void *)gEnbBss_Buffer_578;

        EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2485);
        folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, (const char *)kEnbRoData_Table_2485);
        enb_vmd_orient_add_tweaker_item(folder, (const char *)kEnbRoData_Table_2486, mode_sel, 8);
        enb_vmd_orient_add_tweaker_item(folder, (const char *)kEnbRoData_Table_2487, sign_mask, 7);
        enb_vmd_orient_add_tweaker_item(folder, (const char *)kEnbRoData_Table_2488, mode_extra, 2);
        gEnbBss_Buffer_582 = 1;
        EnbMemTracker_DetachScope(&scope_guard, -1);
    }
}

/* 0x00221F30 */
s32 EnbVmdDebugOrient_BuildLookAtMatrix(void *unused_ctx, void *out_mat_raw, const void *src_pose_raw, const void *dst_pose_raw) {
    EnbMat44 *out_mat = out_mat_raw;
    const EnbVmdOrientPoseDesc *src = src_pose_raw;
    const EnbVmdOrientPoseDesc *dst = dst_pose_raw;
    EnbVec4f src_pos;
    EnbVec4f dst_pos;
    EnbVec4f fwd;
    EnbVec4f up_ref;
    EnbVec4f right_vec;
    EnbVec4f up_vec;
    EnbMat44 roll_mat;
    f32 roll_angle;

    (void)unused_ctx;
    if (out_mat == NULL || src == NULL || dst == NULL) {
        return 1;
    }

    src_pos = src->pos;
    dst_pos = dst->pos;

    if (src->euler_delta.w == 1.0f) {
        src_pos.x += src->euler_delta.x;
        src_pos.y += src->euler_delta.y;
        src_pos.z += src->euler_delta.z;
        src_pos.w = 1.0f;
    }
    if (dst->euler_delta.w == 1.0f) {
        dst_pos.x += dst->euler_delta.x;
        dst_pos.y += dst->euler_delta.y;
        dst_pos.z += dst->euler_delta.z;
        dst_pos.w = 1.0f;
    }

    roll_angle = src->angle_x;
    if (src->euler_delta.w == 1.0f) {
        roll_angle += src->euler_delta.w;
    }

    EnbPolygMath_SetIdentityMat44(out_mat);

    fwd.x = dst_pos.x - src_pos.x;
    fwd.y = dst_pos.y - src_pos.y;
    fwd.z = dst_pos.z - src_pos.z;
    fwd.w = 0.0f;
    EnbPolygMath_NormalizeVec3(&fwd, &fwd);

    up_ref.x = 0.0f;
    up_ref.y = -1.0f;
    up_ref.z = 0.0f;
    up_ref.w = 0.0f;

    EnbPolygMath_CrossVec3(&right_vec, &fwd, &up_ref);
    EnbPolygMath_NormalizeVec3(&right_vec, &right_vec);

    EnbPolygMath_CrossVec3(&up_vec, &fwd, &right_vec);
    EnbPolygMath_NormalizeVec3(&up_vec, &up_vec);

    out_mat->m[0][0] = right_vec.x;
    out_mat->m[0][1] = right_vec.y;
    out_mat->m[0][2] = right_vec.z;
    out_mat->m[1][0] = up_vec.x;
    out_mat->m[1][1] = up_vec.y;
    out_mat->m[1][2] = up_vec.z;
    out_mat->m[2][0] = fwd.x;
    out_mat->m[2][1] = fwd.y;
    out_mat->m[2][2] = fwd.z;

    if (roll_angle != 0.0f) {
        EnbPolygMath_BuildAxisAngleMat(&roll_mat, &fwd, roll_angle);
        EnbPolygMath_MulMat44(out_mat, out_mat, &roll_mat);
    }

    out_mat->m[3][0] = src_pos.x;
    out_mat->m[3][1] = src_pos.y;
    out_mat->m[3][2] = src_pos.z;
    return 0;
}

/* 0x00222630 */
void EnbVmdDebugOrient_SelectBasisCaseA(void *out_vec_raw, f32 yaw_rad, f32 pitch_rad) {
    EnbPolygMath_BuildBasisFromYawPitch(out_vec_raw, -yaw_rad, pitch_rad, 0.0f);
}

/* 0x00222660 */
void EnbVmdDebugOrient_SelectBasisCaseB(void *out_vec_raw, f32 yaw_rad, f32 pitch_rad) {
    EnbPolygMath_BuildBasisFromYawPitch(out_vec_raw, yaw_rad, -pitch_rad, 0.0f);
}

/* 0x002226B0 */
void EnbVmdDebugOrient_SelectBasisCaseC(void *out_vec_raw, f32 yaw_rad, f32 pitch_rad) {
    EnbPolygMath_BuildBasisFromEulerYXZ(out_vec_raw, yaw_rad, pitch_rad, 0.0f);
}

/* 0x002226E0 */
void EnbVmdDebugOrient_ApplyAxisOrder(void *out_vec_raw, s32 mode, f32 yaw_rad, f32 pitch_rad) {
    switch (mode) {
    case 0:
        EnbPolygMath_BuildBasisFromYawPitch(out_vec_raw, yaw_rad, pitch_rad, 0.0f);
        break;
    case 1:
        EnbVmdDebugOrient_SelectBasisCaseA(out_vec_raw, yaw_rad, pitch_rad);
        break;
    case 2:
        EnbVmdDebugOrient_SelectBasisCaseB(out_vec_raw, yaw_rad, pitch_rad);
        break;
    case 3:
        EnbPolygMath_BuildBasisFromYawPitch(out_vec_raw, -yaw_rad, -pitch_rad, 0.0f);
        break;
    case 4:
        EnbVmdDebugOrient_SelectBasisCaseC(out_vec_raw, yaw_rad, pitch_rad);
        break;
    case 5:
        EnbPolygMath_BuildBasisFromEulerYXZ(out_vec_raw, -yaw_rad, pitch_rad, 0.0f);
        break;
    case 6:
        EnbPolygMath_BuildBasisFromEulerYXZ(out_vec_raw, yaw_rad, -pitch_rad, 0.0f);
        break;
    case 7:
        EnbPolygMath_BuildBasisFromEulerYXZ(out_vec_raw, -yaw_rad, -pitch_rad, 0.0f);
        break;
    default:
        break;
    }
}

/* 0x00222A30 */
void EnbVmdDebugOrient_ApplyTargetSignMask(void *out_pos_raw, const void *target_pos_raw, s32 sign_mask) {
    EnbVec4f *out_pos = out_pos_raw;
    const EnbVec4f *target = target_pos_raw;

    out_pos->x = target->x;
    out_pos->y = target->y;
    out_pos->z = target->z;
    out_pos->w = 0.0f;

    switch (sign_mask) {
    case 1:
        out_pos->x = -out_pos->x;
        break;
    case 2:
        out_pos->z = -out_pos->z;
        break;
    case 3:
        out_pos->x = -out_pos->x;
        out_pos->z = -out_pos->z;
        break;
    case 4:
        out_pos->y = -out_pos->y;
        break;
    case 5:
        out_pos->x = -out_pos->x;
        out_pos->y = -out_pos->y;
        break;
    case 6:
        out_pos->y = -out_pos->y;
        out_pos->z = -out_pos->z;
        break;
    case 7:
        out_pos->x = -out_pos->x;
        out_pos->y = -out_pos->y;
        out_pos->z = -out_pos->z;
        break;
    default:
        break;
    }
}

/* 0x00222AE0 */
void EnbVmdDebugOrient_UpdateDebugReadout(const void *dir_vec_raw) {
    const EnbVec4f *dir = dir_vec_raw;
    f32 len_xz = sqrtf((dir->x * dir->x) + (dir->z * dir->z));
    f32 pitch_rad = Crt_InternalHelper_763(-dir->y, len_xz);
    f32 yaw_rad = Crt_InternalHelper_763(dir->x, dir->z);
    const f32 k_pi = 3.1415927f;

    gEnbBss_Buffer_581 = 0;
    gEnbBss_Buffer_579 = 180.0f * (pitch_rad / k_pi);
    gEnbBss_Buffer_580 = 180.0f * (yaw_rad / k_pi);
}

/* 0x00222210 */
s32 EnbVmdDebugOrient_SolveEulerAngles(void *trail_raw, void *out_mat_raw, const void *pose_raw) {
    EnbMat44 *out_mat = out_mat_raw;
    const EnbVmdOrientPoseDesc *pose = pose_raw;
    const s32 *mode_ptr = (const void *)kEnbRoData_Table_939;
    const s32 *sign_mask_ptr = (const void *)gEnbBss_Buffer_577;
    s32 mode;
    EnbVec4f target_pos;
    EnbVec4f offset_pos;
    EnbVec4f dir_vec;

    enb_vmd_orient_init_tweaker();

    if (out_mat == NULL || pose == NULL) {
        return 1;
    }

    mode = *mode_ptr;
    if (mode < 8) {
        EnbMat44 rot_mat;
        EnbVec4f fwd_vec;
        EnbVec4f up_ref;
        EnbVec4f right_vec;
        EnbVec4f up_vec;
        EnbMat44 roll_mat;
        EnbMat44 key_mat;
        const EnbVec4f *up_src = (const void *)kEnbRoData_Table_940;
        const EnbVec4f *fwd_src = (const void *)kEnbRoData_Table_941;
        f32 pitch = enb_vmd_orient_wrap_pi(pose->angle_x);
        f32 yaw = enb_vmd_orient_wrap_pi(pose->angle_y);
        f32 roll = enb_vmd_orient_wrap_pi(-pose->angle_z);

        EnbPolygMath_SetIdentityMat44(&rot_mat);

        if ((u32)mode < 8U) {
            EnbVmdDebugOrient_ApplyAxisOrder(&rot_mat, mode, yaw, pitch);
        }

        up_ref = *up_src;
        fwd_vec = *fwd_src;

        EnbPolygMath_MulMat33Vec3(&fwd_vec, &fwd_vec, &rot_mat);
        EnbPolygMath_SetIdentityMat44(out_mat);
        EnbPolygMath_NormalizeVec3(&fwd_vec, &fwd_vec);
        EnbPolygMath_CrossVec3(&right_vec, &fwd_vec, &up_ref);
        EnbPolygMath_NormalizeVec3(&right_vec, &right_vec);
        EnbPolygMath_CrossVec3(&up_vec, &fwd_vec, &right_vec);
        EnbPolygMath_NormalizeVec3(&up_vec, &up_vec);

        out_mat->m[0][0] = right_vec.x;
        out_mat->m[0][1] = right_vec.y;
        out_mat->m[0][2] = right_vec.z;
        out_mat->m[1][0] = up_vec.x;
        out_mat->m[1][1] = up_vec.y;
        out_mat->m[1][2] = up_vec.z;
        out_mat->m[2][0] = fwd_vec.x;
        out_mat->m[2][1] = fwd_vec.y;
        out_mat->m[2][2] = fwd_vec.z;

        if (roll != 0.0f) {
            EnbPolygMath_BuildAxisAngleMat(&roll_mat, &fwd_vec, roll);
            EnbPolygMath_MulMat44(out_mat, out_mat, &roll_mat);
        }

        if (pose->euler_delta.w == 1.0f) {
            EnbPolygTrail_FindKeyframeSpan(trail_raw, &key_mat, &pose->euler_delta);
            EnbPolygMath_MulMat44(out_mat, &key_mat, out_mat);
        }
    } else {
        f32 pitch = enb_vmd_orient_wrap_pi(pose->angle_x);
        f32 yaw = enb_vmd_orient_wrap_pi(pose->angle_y);
        EnbPolygMath_BuildBasisFromYawPitch(out_mat, yaw, pitch, 0.0f);
    }

    EnbVmdDebugOrient_ApplyTargetSignMask(&target_pos, &pose->pos, *sign_mask_ptr);

    if (pose->pos.w == 1.0f) {
        offset_pos.x = target_pos.x + pose->extra_offset.x;
        offset_pos.y = target_pos.y + pose->extra_offset.y;
        offset_pos.z = target_pos.z + pose->extra_offset.z;
    } else {
        offset_pos.x = target_pos.x;
        offset_pos.y = target_pos.y;
        offset_pos.z = target_pos.z;
    }

    out_mat->m[3][0] = offset_pos.x;
    out_mat->m[3][1] = offset_pos.y;
    out_mat->m[3][2] = offset_pos.z;

    dir_vec.x = 0.0f;
    dir_vec.y = 0.0f;
    dir_vec.z = 1.0f;
    dir_vec.w = 0.0f;
    EnbPolygMath_MulMat33Vec3(&dir_vec, &dir_vec, out_mat);
    EnbVmdDebugOrient_UpdateDebugReadout(&dir_vec);
    return 0;
}
