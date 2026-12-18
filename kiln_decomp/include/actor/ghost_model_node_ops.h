#ifndef ENB_ACTOR_GHOST_MODEL_NODE_OPS_H
#define ENB_ACTOR_GHOST_MODEL_NODE_OPS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostModelNodeVtable {
    u32 reserved_00[10];
    void (*submit_model)(void *node_raw, void *view_raw);
} EnbGhostModelNodeVtable;

typedef struct EnbGhostModelMatrixSlot {
    u8 reserved_00[0x1F0];
    void *anim_group_1f0;
} EnbGhostModelMatrixSlot;

typedef struct EnbGhostModelPoseOwner {
    u8 reserved_00[0x10];
    s32 bone_count_10;
    EnbMat44 *bone_mats_14;
} EnbGhostModelPoseOwner;

typedef struct EnbGhostModelParentSub {
    u8 reserved_00[0x30];
    const EnbMat44 *parent_mat_30;
} EnbGhostModelParentSub;

typedef struct EnbGhostModelViewArg {
    u8 reserved_00[0xA0];
    EnbMat44 base_rot_a0;
    u8 reserved_e0[0x40];
    EnbMat44 work_mat_120;
    EnbMat44 work_mat_160;
    EnbMat44 work_mat_1a0;
    u8 reserved_1e0[0x2A0];
    const EnbGhostModelParentSub *parent_node_480;
} EnbGhostModelViewArg;

typedef struct EnbGhostModelSubMatrixOwner {
    u8 reserved_00[0x14];
    void (*apply_sub_mat)(void *sub_raw, const EnbMat44 *mat);
} EnbGhostModelSubMatrixOwner;

typedef struct EnbGhostModelSlotAccess {
    const EnbGhostModelNodeVtable *vtable; /* +0x000 */
    u8 reserved_04[0x970];                 /* +0x004 */
    EnbGhostModelMatrixSlot matrix_slot_974; /* +0x974 (size >= 0x1F4? no, only sub-vtable at +0x974) */
} EnbGhostModelSlotAccess;

typedef struct EnbGhostModelNodeState {
    const EnbGhostModelNodeVtable *vtable; /* +0x000 */
    u8 reserved_04[0x970];                 /* +0x004 */
    const void *matrix_slot_vtable_974;    /* +0x974 */
    u8 reserved_978[0x08];                 /* +0x978 */
    const EnbMat44 *world_mat_980;         /* +0x980 */
    u8 reserved_984[0x08];                 /* +0x984 */
    void *anim_group_98c;                  /* +0x98C */
    s32 cur_anim_id_990;                   /* +0x990 */
    EnbAnimCtrl anim_ctrl_994;             /* +0x994 */
    EnbGhostModelPoseOwner pose_owner_9a4; /* +0x9A4 */
    f32 anim_speed_9c0;                    /* +0x9C0 */
} EnbGhostModelNodeState;

typedef struct EnbGhostModelSubTarget {
    const EnbGhostModelSubMatrixOwner *vtable;
} EnbGhostModelSubTarget;

void EnbGhostModelNode_InitAnimState(void *node_raw);
void EnbGhostModelNode_PlayAnimGroupClip(void *node_raw, s32 delay_frames);
void EnbGhostModelNode_PlayClip(void *node_raw, s32 clip_id, s32 force_restart, f32 blend_speed);
void EnbGhostModelNode_DrawWithParentMatrix(void *node_raw, void *view_raw);
void EnbGhostModelNode_SubmitDraw(void *node_raw, void *view_raw);
void EnbGhostModelNode_StepPose(void *node_raw, const void *parent_mtx_raw);
const void *EnbGhostModelNode_GetTypeName(void);
void EnbGhostModelNode_SubmitDrawThunk(void *sub_raw, void *view_raw);
void *EnbGhostModelNode_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* ENB_ACTOR_GHOST_MODEL_NODE_OPS_H */
