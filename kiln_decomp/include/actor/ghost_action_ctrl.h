#ifndef ENB_ACTOR_GHOST_ACTION_CTRL_H
#define ENB_ACTOR_GHOST_ACTION_CTRL_H

#include "common.h"
#include "types/all_types.h"
#include "actor/ghost_action_host.h"

/* Ghost action host controller step, aim driver, and destructors (0x00230A60..0x00231CB0). */

typedef struct EnbGhostActionVtableBase {
    const void *vtable;
} EnbGhostActionVtableBase;

typedef struct EnbGhostActorOwnerSlotVtable {
    u32 reserved_00[21];
    void *(*get_scene_obj)(void *actor_raw);
} EnbGhostActorOwnerSlotVtable;

typedef struct EnbGhostActorOwnerDetailView {
    const EnbGhostActorOwnerSlotVtable *vtable;
    u8 reserved_04[0xE8];
    void *vmd_ctrl;
} EnbGhostActorOwnerDetailView;

typedef struct EnbGhostSkinMatsView {
    u8 reserved_00[0x10];
    u8 skin_mats[4];
} EnbGhostSkinMatsView;

typedef struct EnbGhostVmdAnimDescView {
    u32 reserved_00;
    const EnbMat44 *default_mat;
    u32 has_default_mat;
    u32 reserved_0c;
    u8 bone_desc[0x18];
    const EnbGhostSkinMatsView *skin_obj;
} EnbGhostVmdAnimDescView;

typedef struct EnbGhostAimTargetView {
    f32 cur_pitch;
    f32 cur_yaw;
    u32 reserved_08[2];
    EnbVec3f solved_pos;
    f32 solved_w;
    EnbVec3f target_pos;
    f32 target_w;
    void *pos_ref;
    f32 blend_duration;
    u8 reserved_38[0x28];
    u8 ik_active;
    u8 pad_61[3];
    u8 aim_ik[0x18];
    const EnbMat44 *default_mat;
    void *look_sub_ptr;
    u8 reserved_84[0x0C];
    EnbGhostLookSub look_sub;
    u8 reserved_9c[0x34];
    EnbGhostMatrixNode *matrix_node;
} EnbGhostAimTargetView;

typedef struct EnbGhostTrackEvalVec {
    f32 ch0;
    f32 ch1;
    f32 ch2;
    f32 ch3;
} EnbGhostTrackEvalVec;

typedef struct EnbGhostEnvTimerSlot {
    u8 reserved_00[0x44];
    f32 blend_rate;
} EnbGhostEnvTimerSlot;

typedef struct EnbGhostEnvViewBlend {
    u8 reserved_00[0x74];
    const EnbGhostEnvTimerSlot *timer_slot;
} EnbGhostEnvViewBlend;

typedef struct EnbGhostEventArrayOwner {
    u32 reserved_00;
    EnbDynArrayS32 listeners;
} EnbGhostEventArrayOwner;

void EnbGhostActionHostCtrl_SetRootMatrix(void *ctrl_raw, const EnbMat44 *mtx);
void EnbGhostActionHostCtrl_Step(void *ctrl_raw, f32 dt);
void *EnbGhostActionBase_CleanupVtable(void *action_raw);
void EnbGhostActionHostCtrl_ResetAimDriver(void *ctrl_raw);
void *EnbGhostActionHostCtrl_Construct(void *ctrl_raw, void *actor_raw, void *matrix_node_raw);
void *EnbGhostAimTarget_Reset(void *target_raw);
void EnbGhostLookSub_ApplyAim(void *sub_raw, void *target_raw);
void *EnbGhostAimDriver_InitVtables(void *driver_raw);
void EnbGhostAimDriver_SetLookTarget(void *driver_raw, const void *pos_raw);
void EnbGhostAimDriver_SyncFromDefault(void *driver_raw);
void EnbGhostAimDriver_Step(void *driver_raw, f32 dt);
void EnbGhostLookSub_Noop(void *sub_raw);
s32 EnbGhostAimDriver_InitFromAnim(void *driver_raw, const void *anim_desc_raw);
void EnbGhostAimDriver_StepAngles(void *driver_raw, const EnbMat44 *base_mat, f32 dt);
void EnbGhostAimDriver_ResetFromMatrix(void *driver_raw, const EnbMat44 *mat);
void *EnbGhostAimTarget_CleanupVtable(void *target_raw);
void EnbGhostAimTarget_Noop(void *target_raw);
void *EnbGhostActionHostCtrl_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostLookHost_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostLookSub_CleanupVtable(void *sub_raw);
void EnbGhostEventSource_RemoveListener(void *src_raw, void *listener_raw);

#endif /* ENB_ACTOR_GHOST_ACTION_CTRL_H */
