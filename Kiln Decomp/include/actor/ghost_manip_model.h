#ifndef ACTOR_GHOST_MANIP_MODEL_H
#define ACTOR_GHOST_MANIP_MODEL_H

#include "common.h"
#include "types/math.h"

typedef struct EnbGhostManipOwnerVtable {
    u32 reserved_00[19];
    s32 (*get_entrance_id)(void *self);
} EnbGhostManipOwnerVtable;

typedef struct EnbGhostManipOwnerActor {
    const EnbGhostManipOwnerVtable *vtable;
    u8 reserved_04[0xFC];
    u8 act_node_100[0x10];
} EnbGhostManipOwnerActor;

typedef struct EnbGhostManipSyncView {
    const void *vtable;
    u8 u32_buf_04[0x18];
} EnbGhostManipSyncView;

typedef struct EnbGhostManipModelWork {
    const void *vtable;
    void *actor_04;
    u8 filter_obj_08[0xD0];
    u8 link_cursor_d8[0x10];
    const void *sub_vtable_e8;
    EnbGhostManipOwnerActor *actor_ec;
    const void *ctrl_vtable_f0;
    const void *sub_vtable_f4;
    void *sub_buf_ptr_f8;
    u32 sub_count_fc;
    u32 sub_cap_100;
    u32 sub_inline_buf_104[0x10];
    void *act_ctrl_144;
    EnbGhostManipSyncView *sync_ctrl_148;
    void *type_id_14c;
    void *scr_cmd_task_150;
} EnbGhostManipModelWork;

typedef struct EnbGhostManipSlotTargetVtable {
    u32 reserved_00[12];
    s32 (*eval_scale)(void *self, f32 *out_scale, const EnbVec3f *dir);
} EnbGhostManipSlotTargetVtable;

typedef struct EnbGhostManipSlotTarget {
    const EnbGhostManipSlotTargetVtable *vtable;
} EnbGhostManipSlotTarget;

typedef struct EnbGhostManipSlotWork {
    u8 header_00[0x10];
    EnbVec3f dir_10;
    u32 reserved_1c;
    EnbVec3f scaled_vec_20;
    u32 reserved_2c;
    u8 active_30;
    u8 reserved_31[0x1F];
    u32 reset_state;
} EnbGhostManipSlotWork;

typedef struct EnbGhostGoalEntitySubVtable {
    u32 reserved_00[16];
    const void *(*get_matrix)(void *self);
} EnbGhostGoalEntitySubVtable;

typedef struct EnbGhostGoalEntitySub {
    const EnbGhostGoalEntitySubVtable *vtable;
} EnbGhostGoalEntitySub;

typedef struct EnbGhostGoalEntityVtable {
    u32 reserved_00[21];
    EnbGhostGoalEntitySub *(*get_ctrl)(void *self);
} EnbGhostGoalEntityVtable;

typedef struct EnbGhostGoalEntity {
    const EnbGhostGoalEntityVtable *vtable;
} EnbGhostGoalEntity;

typedef struct EnbGhostGoalBodyView {
    u8 reserved_00[0x70];
    EnbVec3f pos_70;
} EnbGhostGoalBodyView;

typedef struct EnbGhostGoalSyncView {
    u8 reserved_00[0x110];
    EnbGhostGoalBodyView *body_110;
} EnbGhostGoalSyncView;

typedef struct EnbGhostGoalOwnerView {
    u8 reserved_00[0x28];
    EnbGhostGoalSyncView *sync_28;
} EnbGhostGoalOwnerView;

typedef struct EnbGhostGoalFollowTask {
    const void *vtable;
    EnbGhostGoalOwnerView *owner_04;
    u32 reserved_08;
    u8 state_0c;
    u8 pad_0d[3];
    s32 sub_state_10;
    f32 timer_14;
    u8 reserved_18[0x40];
    s32 target_id_58;
    s32 idle_anim_5c;
    f32 threshold_60;
    s32 walk_anim_64;
    f32 inner_dist_68;
    s32 run_anim_6c;
    f32 outer_dist_70;
} EnbGhostGoalFollowTask;

typedef struct EnbGhostGoalFollowDesc {
    u8 reserved_00[0x48];
    s32 target_id_48;
    s32 idle_anim_4c;
    f32 threshold_50;
    s32 walk_anim_54;
    f32 inner_dist_58;
    s32 run_anim_5c;
    f32 outer_dist_60;
} EnbGhostGoalFollowDesc;

typedef struct EnbGhostStayEntranceView {
    u8 header_00[0x08];
    char name_08[0x20];
} EnbGhostStayEntranceView;

void EnbGhostManipModel_Construct(void *manip_mem, void *actor_raw);
void EnbGhostManipModel_SetupCollider(void *model_obj);
void *EnbGhostManipSlot_GetName(void);
void EnbGhostManipSlot_Noop00(void);
void EnbGhostManipSlot_Noop01(void);
void EnbGhostManipSlot_StepLookAt(void *slot_raw, void *target_raw);
void EnbGhostManipSlot_Noop03(void);
void EnbGhostManipSlot_Noop04(void);
void EnbGhostManipSlot_Noop05(void);
void *EnbGhostGoalFollow_InitBase(void *follow_raw);
void *EnbGhostGoalFollow_GetTypeDesc(void);
void EnbGhostGoalFollow_NoopA(void);
void EnbGhostGoalFollow_NoopB(void);
void EnbGhostGoalFollow_StepUpdate(void *follow_raw);
void EnbGhostGoalFollow_DispatchStep(void *follow_raw, f32 dt);
void EnbGhostGoalFollow_BindTask(void *follow_raw, void *owner_raw, const void *desc_raw);
void EnbGhostGoalFollow_StepNoop(void);

#endif
