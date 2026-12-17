#ifndef ACTOR_GHOST_STRATEGY_MOTION_H
#define ACTOR_GHOST_STRATEGY_MOTION_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostStrategyBodyView {
    u8 reserved_00[0x70];
    EnbVec3f pos_70;
} EnbGhostStrategyBodyView;

typedef struct EnbGhostStrategyCamSubView {
    u8 reserved_00[0x44];
} EnbGhostStrategyCamSubView;

typedef struct EnbGhostStrategyEnvSubView {
    u8 reserved_00[0x3C];
    f32 y_offset_3c;
    f32 cam_dist_40;
} EnbGhostStrategyEnvSubView;

typedef struct EnbGhostStrategyEnvView {
    u8 reserved_00[0x74];
    EnbGhostStrategyEnvSubView *cam_cfg_74;
} EnbGhostStrategyEnvView;

typedef struct EnbGhostStrategyEnvRoot {
    u32 header_word;
    EnbGhostStrategyEnvView *env_view;
} EnbGhostStrategyEnvRoot;

typedef struct EnbGhostStrategyCamListView {
    u8 reserved_00[0x4CA0];
    void *items_4ca0;
    s32 count_4ca4;
} EnbGhostStrategyCamListView;

typedef struct EnbGhostStrategyCamSlotEntry {
    u8 entry_bytes[0x1480];
} EnbGhostStrategyCamSlotEntry;

typedef struct EnbGhostStrategyRangeCfg {
    u8 reserved_00[0x38];
    f32 max_dist_38;
} EnbGhostStrategyRangeCfg;

typedef struct EnbGhostStrategySyncSubVtable {
    u32 reserved_00[17];
    const char *(*get_name)(void *self);
} EnbGhostStrategySyncSubVtable;

typedef struct EnbGhostStrategySyncSub {
    const EnbGhostStrategySyncSubVtable *vtable;
    u8 reserved_04[0x38];
    const EnbGhostStrategyRangeCfg *range_cfg_3c;
    u32 reserved_40;
    const f32 *min_dist_ptr_44;
} EnbGhostStrategySyncSub;

typedef struct EnbGhostStrategySyncView {
    const void *vtable;
    EnbGhostStrategySyncSub *sub_04;
    void *anim_ctrl_08;
    u8 reserved_0c[0x34];
    u8 look_ctrl_40[0x20];
    u8 reserved_60[0xB0];
    EnbGhostStrategyBodyView *body_110;
} EnbGhostStrategySyncView;

typedef struct EnbGhostStrategyOwnerView {
    const void *vtable;
    u8 subsys_group_04[0x24];
    EnbGhostStrategySyncView *sync_28;
} EnbGhostStrategyOwnerView;

typedef struct EnbGhostStrategyMatNode {
    EnbMat44 world_mat;
    EnbMat44 local_mat;
    void *parent_80;
} EnbGhostStrategyMatNode;

typedef struct EnbGhostStrategyWarpTask {
    const void *vtable;
    EnbGhostStrategyOwnerView *owner_04;
    u8 reserved_08[0x04];
    u8 state_0c;
    u8 pad_0d[3];
    s32 sub_state_10;
    f32 timer_14;
    EnbVec3f target_pos_10;
    s32 anim_a_20;
    u32 reserved_24;
    s32 anim_b_28;
    u32 reserved_2c;
    EnbGhostStrategyMatNode mat_node_30;
    u8 reserved_b4[0x0C];
    s32 step_state_c0;
    f32 step_timer_c4;
    s32 step_phase_c8;
    f32 step_timer_cc;
} EnbGhostStrategyWarpTask;

typedef struct EnbGhostStrategyWarpBodyTask {
    const void *vtable;
    EnbGhostStrategyOwnerView *owner_04;
    u32 reserved_08;
    u8 state_0c;
    u8 pad_0d[3];
    s32 sub_state_10;
    f32 timer_14;
    EnbVec3f target_pos_10;
    s32 anim_a_20;
    s32 anim_b_24;
    s32 anim_c_28;
    u32 reserved_2c;
    EnbGhostStrategyMatNode mat_node_30;
    u8 reserved_b4[0x0C];
    s32 step_state_c0;
    f32 step_timer_c4;
    s32 step_phase_c8;
    f32 step_timer_cc;
} EnbGhostStrategyWarpBodyTask;

typedef struct EnbGhostStrategyWarpDesc {
    u8 reserved_00[0x30];
    s32 anim_a_30;
    s32 anim_b_34;
    s32 anim_c_38;
} EnbGhostStrategyWarpDesc;

typedef struct EnbGhostStrategyPatrolDesc {
    u8 reserved_00[0x28];
    s32 anim_id_28;
    u32 broadcast_param_2c;
} EnbGhostStrategyPatrolDesc;

typedef struct EnbGhostStrategyMoveInitDesc {
    s32 mode_00;
    s32 anim_id_04;
} EnbGhostStrategyMoveInitDesc;

typedef struct EnbGhostStrategyPatrolTask {
    const void *vtable;
    EnbGhostStrategyOwnerView *owner_04;
    u32 reserved_08;
    u8 state_0c;
    u8 pad_0d[3];
    u8 track_state_10[0x60];
    EnbVec3f dir_70;
    u32 reserved_7c;
    u32 reserved_80;
    f32 scale_84;
    u8 reserved_88[0x08];
    u8 ready_90;
    u8 pad_91[3];
    s32 anim_id_94;
    u32 broadcast_param_98;
} EnbGhostStrategyPatrolTask;

typedef struct EnbGhostStrategyPatrolOverlay {
    u8 reserved_00[0x14];
    f32 track_time_14;
    u32 reserved_18;
    f32 track_duration_1c;
    u8 reserved_20[0x18];
    u8 loop_flag_38;
} EnbGhostStrategyPatrolOverlay;

typedef struct EnbGhostStrategySeekTask {
    const void *vtable;
    EnbGhostStrategyOwnerView *owner_04;
    u32 reserved_08;
    u8 state_0c;
    u8 pad_0d[3];
    s32 sub_state_10;
    f32 timer_14;
    s32 anim_id_18;
    s32 clip_id_1c;
    s32 keep_y_20;
    u8 reserved_24[0x9C];
    s32 step_state_c0;
    s32 step_sub_c4;
    s32 step_phase_c8;
    f32 step_timer_cc;
} EnbGhostStrategySeekTask;

typedef struct EnbGhostStrategySeekDesc {
    u8 reserved_00[0x3C];
    s32 anim_id_3c;
    s32 clip_id_40;
    s32 keep_y_44;
} EnbGhostStrategySeekDesc;

typedef struct EnbGhostStrategyPlayerState {
    u8 reserved_00[0x30];
    EnbVec3f pos_30;
    u32 reserved_3c;
    u8 active_flag_40;
    u8 reserved_41[3];
    f32 rel_x_44;
    f32 rel_z_48;
} EnbGhostStrategyPlayerState;

typedef struct EnbGhostStrategyWorldHost {
    u8 reserved_00[0x10];
    u8 voice_sub_10[0x10];
} EnbGhostStrategyWorldHost;

typedef struct EnbGhostStrategyVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} EnbGhostStrategyVec4;

void EnbGhostStrategy_BuildCamTargetMatPair(void *out_pair_raw, void *task_raw);
void *EnbGhostStrategy_FindClosestCamSlot(void *task_raw);
void EnbGhostStrategy_ResetClipState(void *task_raw);
void EnbGhostStrategy_StepMoveAndReveal(void *task_raw);
void EnbGhostStrategy_StepWaitOrAlert(void *task_raw, f32 dt);
void EnbGhostStrategy_StepWarpByCam(void *task_raw);
void EnbGhostStrategy_StepLookAtCam(void *task_raw);
void EnbGhostStrategy_DispatchWarpStep(void *task_raw, f32 dt);
void EnbGhostStrategy_BindWarpTask(void *task_raw, void *owner_raw, const void *desc_raw);
void *EnbGhostStrategy_GetWarpName(void);
s32 EnbGhostStrategy_BindPatrolAnim(void *task_raw, const void *desc_raw);
void EnbGhostStrategy_StepPatrolTrack(void *task_raw);
void EnbGhostStrategyVec4_AddWithWOne(void *out_vec_raw, const void *lhs_raw, const void *rhs_raw);
void EnbGhostStrategyVec4_ScaleXYZWithWOne(void *out_vec_raw, const void *src_raw, f32 scale);
void EnbGhostStrategy_EvalTrackVec4(void *out_vec_raw, void *track_player_raw);
void EnbGhostStrategy_BindPatrolTask(void *task_raw, void *owner_raw, const void *desc_raw);
void *EnbGhostStrategy_GetPatrolName(void);
void EnbGhostStrategy_StepTrackPlayerToPos(void *task_raw);
void EnbGhostStrategy_StepApproachPlayer(void *task_raw);
void EnbGhostStrategy_DispatchSeekStep(void *task_raw, f32 dt);
void EnbGhostStrategy_BindSeekTask(void *task_raw, void *owner_raw, const void *desc_raw);
void EnbGhostStrategy_StepSeekNoop(void);
void EnbGhostStrategy_SetOwnerA(void *task_raw, void *owner_raw);
void EnbGhostStrategy_SetOwnerB(void *task_raw, void *owner_raw);

#endif
