#ifndef MENU_VMD_DEBUG_ORIENT_H
#define MENU_VMD_DEBUG_ORIENT_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbVmdOrientTweakerFolderVtable {
    u32 rtti_slots[2];
    void *funcs[8];
    void (*add_item)(void *folder_raw, void *item_raw, s32 own_flag);
} EnbVmdOrientTweakerFolderVtable;

typedef struct EnbVmdOrientTweakerFolder {
    const EnbVmdOrientTweakerFolderVtable *vtable;
} EnbVmdOrientTweakerFolder;

typedef struct EnbVmdOrientPoseDesc {
    EnbVec4f pos;
    f32 angle_x;
    f32 angle_y;
    f32 angle_z;
    f32 angle_w;
    EnbVec4f extra_offset;
    EnbVec4f euler_delta;
} EnbVmdOrientPoseDesc;

/* 0x00221F30 */ s32 EnbVmdDebugOrient_BuildLookAtMatrix(void *unused_ctx, void *out_mat_raw, const void *src_pose_raw, const void *dst_pose_raw);
/* 0x00222210 */ s32 EnbVmdDebugOrient_SolveEulerAngles(void *trail_raw, void *out_mat_raw, const void *pose_raw);
/* 0x00222630 */ void EnbVmdDebugOrient_SelectBasisCaseA(void *out_vec_raw, f32 yaw_rad, f32 pitch_rad);
/* 0x00222660 */ void EnbVmdDebugOrient_SelectBasisCaseB(void *out_vec_raw, f32 yaw_rad, f32 pitch_rad);
/* 0x002226B0 */ void EnbVmdDebugOrient_SelectBasisCaseC(void *out_vec_raw, f32 yaw_rad, f32 pitch_rad);
/* 0x002226E0 */ void EnbVmdDebugOrient_ApplyAxisOrder(void *out_vec_raw, s32 mode, f32 yaw_rad, f32 pitch_rad);
/* 0x00222A30 */ void EnbVmdDebugOrient_ApplyTargetSignMask(void *out_pos_raw, const void *target_pos_raw, s32 sign_mask);
/* 0x00222AE0 */ void EnbVmdDebugOrient_UpdateDebugReadout(const void *dir_vec_raw);

#endif /* MENU_VMD_DEBUG_ORIENT_H */
