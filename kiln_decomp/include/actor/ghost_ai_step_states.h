#ifndef ACTOR_GHOST_AI_STEP_STATES_H
#define ACTOR_GHOST_AI_STEP_STATES_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local Ghost AI, body, environment, and steering layouts (0x00210050..0x002130B0). */

typedef struct EnbGhostTuneParams24 {
    u8 reserved_00[0x04];
    f32 z_back_scale_04;
    f32 x_side_scale_08;
    f32 turn_rate_0c;
    u8 reserved_10[0x8C];
    f32 gravity_default_9c;
    f32 alert_low_a0;
    f32 alert_high_a4;
    f32 approach_blend_dur_a8;
    f32 decel_rate_ac;
    f32 approach_accel_b0;
    f32 approach_min_speed_b4;
    u8 reserved_b8[0x08];
    f32 gravity_alt_c0;
    f32 yaw_damp_c4;
    u8 reserved_c8[0x2C];
    f32 stop_decel_f4;
    u8 reserved_f8[0x10];
    f32 step_height_min_108;
    f32 step_height_max_10c;
    f32 step_stride_y_110;
} EnbGhostTuneParams24;

typedef struct EnbGhostTuneParams64 {
    u8 reserved_00[0x1C];
    f32 mode_param_1c;
} EnbGhostTuneParams64;

typedef struct EnbGhostTuneParams74 {
    u8 reserved_00[0x20];
    f32 hover_speed_mult_20;
    f32 hover_blend_24;
    u8 reserved_28[0x24];
    f32 eval_timeout_4c;
    u8 reserved_50[0x48];
    f32 fade_timeout_98;
} EnbGhostTuneParams74;

typedef struct EnbGhostAiEnvView {
    u8 reserved_00[0x24];
    EnbGhostTuneParams24 *params_24;
    u8 reserved_28[0x3C];
    EnbGhostTuneParams64 *params_64;
    u8 reserved_68[0x0C];
    EnbGhostTuneParams74 *params_74;
} EnbGhostAiEnvView;

typedef struct EnbGhostActorBody {
    u32 header_word_00;
    void *model_ctrl_04;
    u8 reserved_08[0x08];
    u8 sub_model_10[0x9C0];
    EnbVec3f forward_dir_9d0;
    u8 reserved_9dc[0x04];
    f32 move_speed_9e0;
    u8 reserved_9e4[0x2C];
    EnbGhostMatrixNode matrix_node_a10;
    u8 reserved_a98[0x08];
    s32 active_flag_aa0;
    u8 reserved_aa4[0xBC];
    EnbVec3f local_vel_b60;
    u32 vel_pad_b6c;
    f32 turn_speed_b70;
    f32 speed_scale_b74;
    u8 reserved_b78[0x08];
    EnbVec3f accel_b80;
    u8 reserved_b8c[0x08];
    u8 mode_flag_b94;
    u8 tail_pad_b95[3];
} EnbGhostActorBody;

typedef struct EnbGhostActorListenerVtable {
    u32 reserved_00[4];
    void (*on_event)(void *self, s32 msg_id, u32 flags, s32 param, s32 zero_arg);
} EnbGhostActorListenerVtable;

typedef struct EnbGhostActorListener {
    const EnbGhostActorListenerVtable *vtable;
} EnbGhostActorListener;

typedef struct EnbGhostEventSource {
    const void *vtable_00;
    const void *vtable_04;
    EnbGhostActorListener **items_08;
    s32 count_0c;
    s32 capacity_10;
    EnbGhostActorListener *inline_items_14[4];
} EnbGhostEventSource;

typedef struct EnbGhostMotionCtrlVtable {
    u32 reserved_00[2];
    void (*slot_08)(void *self);
    void (*slot_0c)(void *self);
    void (*slot_10)(void *self);
    void (*slot_14)(void *self);
    void (*slot_18)(void *self);
    void (*slot_1c)(void *self, f32 val);
    u32 reserved_20[2];
    void (*slot_28)(void *self);
} EnbGhostMotionCtrlVtable;

typedef struct EnbGhostMotionCtrl {
    const EnbGhostMotionCtrlVtable *vtable;
    EnbGhostActorBody *body_04;
    EnbGhostEventSource event_src_08;
    EnbVec4f *vel_2c;
    f32 *speed_30;
} EnbGhostMotionCtrl;

typedef struct EnbGhostSteerQuery {
    f32 dir_x_00;
    f32 dir_y_04;
    f32 dir_z_08;
    f32 reserved_0c;
    f32 turn_10;
    u32 reserved_14;
    u8 flags_18;
    u8 pad_19[3];
} EnbGhostSteerQuery;

typedef struct EnbGhostEvalStepState {
    const void *vtable;
    f32 timer_04;
} EnbGhostEvalStepState;

typedef struct EnbGhostPounceStateVtable {
    u32 reserved_00[14];
    void (*slot_38)(void *self, void *ctrl, const void *query);
    void (*slot_3c)(void *self, void *ctrl, const void *query);
    void (*slot_40)(void *self, void *ctrl, const void *query);
    void (*slot_44)(void *self, void *ctrl, const void *query);
    void (*slot_48)(void *self, void *ctrl);
    void (*slot_4c)(void *self);
    void (*slot_50)(void *self, void *ctrl);
    void (*slot_54)(void *self, void *ctrl);
} EnbGhostPounceStateVtable;

typedef struct EnbGhostPounceStepState {
    const EnbGhostPounceStateVtable *vtable;
    const EnbMat44 *anchor_mat_04;
    s32 step_idx_08;
    s32 turn_count_0c;
    s32 counter_10;
    s32 mode_14;
    s32 substep_18;
    f32 timer_1c;
} EnbGhostPounceStepState;

typedef struct EnbGhostPtmfSlot {
    s16 delta;
    s16 vtable_idx;
    u32 fn_word;
    u32 pad_08;
} EnbGhostPtmfSlot;

typedef struct EnbGhostTaskVmVtable {
    u32 reserved_00[4];
    void (*post_event)(void *self, s32 msg_id, u32 flags, s32 param_a, s32 param_b);
} EnbGhostTaskVmVtable;

typedef struct EnbGhostTaskVmView {
    const EnbGhostTaskVmVtable *vtable;
} EnbGhostTaskVmView;

/* Exported functions (using scalar, void *, or include/types headers only). */
void EnbGhostEvalStateB_Begin(void *state_raw, void *ctrl_raw);
void EnbGhostEvalStateB_Step(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostEvalStateB_ResetTimer(void *state_raw);
void EnbGhostStep_BuildAnchorMatrix(EnbMat44 *out_mat, const void *state_raw, f32 ratio, s32 step_index);
void EnbGhostPounce_StepEndWait(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostPounce_ResetSlot00(void *ctrl_raw);
void EnbGhostPounce_StepRecover(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostPounce_StepImpact(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostPounce_NoOpSlotA(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostPounce_NoOpSlotB(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostPounce_StepRise(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostStep_SyncNodeWorld(EnbGhostMatrixNode *node);
void *EnbGhostStep_SetMatTranslation(EnbMat44 *mat, const EnbVec3f *pos);
void EnbGhostPounce_StepPrepare(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostEval_InvokeCtrlSlot18(void *self_raw, void *ctrl_raw);
void EnbGhostEval_DispatchSlot04(void *ctrl_raw);
void EnbGhostEval_DispatchSteerReaction(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostEval_InvokeCtrlSlot10(void *self_raw, void *ctrl_raw);
void EnbGhostEval_DispatchSlot02(void *ctrl_raw);
void EnbGhostEval_InvokeCtrlSlot14(void *self_raw, void *ctrl_raw);
void EnbGhostEval_DispatchSlot03(void *ctrl_raw);
void EnbGhostEval_InvokeCtrlSlot0C(void *self_raw, void *ctrl_raw);
void EnbGhostEval_DispatchSlot01(void *ctrl_raw);
void EnbGhostEval_InvokeCtrlSlot08(void *self_raw, void *ctrl_raw);
void EnbGhostPounce_DispatchModeStep(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostEval_NoOpSlot05(void *self_raw);

#endif /* ACTOR_GHOST_AI_STEP_STATES_H */
