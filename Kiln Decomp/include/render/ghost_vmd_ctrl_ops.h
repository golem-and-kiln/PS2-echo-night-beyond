#ifndef ENB_RENDER_GHOST_VMD_CTRL_OPS_H
#define ENB_RENDER_GHOST_VMD_CTRL_OPS_H

#include "common.h"
#include "types/all_types.h"

typedef union EnbGhostCtrlRoPtr {
    const void *ro;
    void *rw;
} EnbGhostCtrlRoPtr;

typedef struct EnbGhostVmdSlotSub {
    const void *vtable;
    void *owner;
} EnbGhostVmdSlotSub;

typedef struct EnbGhostVmdFilterSub {
    const void *vtable;
    u32 reserved_04;
    u32 reserved_08;
    void *owner;
    f32 fade_bounds[4];
} EnbGhostVmdFilterSub;

typedef struct EnbGhostVmdRigSub {
    const void *vtable;
    u8 reserved_04[0x28];
    f32 rig_scale;
} EnbGhostVmdRigSub;

typedef struct EnbGhostVmdCtrl {
    const void *vtable;
    EnbAnimCtrl anim_ctrl;
    EnbGhostVmdInterp filter;
    void *reserved_b8;
    EnbGhostTintOverlayState tint_overlay;
    EnbVmdCtrlObject vmd_ctrl;
    const EnbSceneModelUnit *model_unit;
    EnbMat44 *bone_mats;
    s32 bone_count;
    u8 reserved_33c[0x38];
    EnbGhostVmdSlotSub slot_sub;
    EnbGhostVmdEnvelope envelope;
    EnbGhostVmdFilterSub filter_sub;
    EnbGhostVmdRigSub rig_sub;
    s32 camera_param;
    f32 fade_start;
    f32 fade_end;
    f32 fade_duration;
    f32 fade_elapsed;
    f32 fade_current;
    s32 runtime_state_a;
    s32 runtime_state_b;
} EnbGhostVmdCtrl;

void EnbVmdCtrl_SetAlphaBlendMode(void *vmd_ctrl, u8 mode, f32 duration);
void EnbGhostVmdCtrl_UpdateFadeBounds(void *vmd_ctrl, const f32 *fade_bounds);
void EnbGhostVmdCtrl_UpdateWorldPose(void *vmd_ctrl, const EnbMat44 *probe_mtx);
void EnbGhostPoseOwner_UpdateWorldPose(void *owner_raw, const EnbMat44 *parent_mtx);
void EnbGhostPoseNode_PropagateBranch(void *node_raw, const EnbMat44 *parent_mtx, s32 do_child, s32 do_sibling);
EnbMat44 *EnbGhostPoseNode_UpdateWorldMatrix(void *node_raw, const EnbMat44 *parent_mtx);
void EnbGhostVmdCtrl_StepFilterAndScale(void *vmd_ctrl, f32 dt);
void EnbGhostVmdCtrl_ClearRuntime(void *vmd_ctrl);
void EnbGhostVmdCtrl_StepModel(void *vmd_ctrl, f32 dt);
void EnbGhostVmdModel_Cleanup(void *model_raw);
s32 EnbGhostVmdCtrl_InitWithConfig(void *vmd_ctrl, const void *config);
void EnbGhostVmdCtrl_Construct(void *vmd_ctrl);
void *EnbGhostVmdSlotSub_Destroy(void *self_raw, s16 delete_flag);

#endif /* ENB_RENDER_GHOST_VMD_CTRL_OPS_H */
