#ifndef ENB_PLAYER_ACTION_STATES_H
#define ENB_PLAYER_ACTION_STATES_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPlayerStateTargetVtable {
    u32 reserved_00[9];
    void (*on_slot_24)(void *target_raw);
    u32 reserved_28;
    void (*on_slot_2c)(void *target_raw);
} EnbPlayerStateTargetVtable;

typedef struct EnbPlayerStateTarget {
    const EnbPlayerStateTargetVtable *vtable;
} EnbPlayerStateTarget;

typedef struct EnbPlayerStateLink {
    const void *vtable;
    void *player_04;
} EnbPlayerStateLink;

typedef struct EnbPlayerActionOwner {
    u8 reserved_00[0x04];
    void *model_node_04;
    u8 reserved_08[0x08];
    u8 body_10[0x10];
} EnbPlayerActionOwner;

typedef struct EnbPlayerActionCtx {
    const void *vtable;
    EnbPlayerActionOwner *player_04;
    u8 reserved_08[0x24];
    EnbVec3f *vel_2c;
    f32 *speed_30;
} EnbPlayerActionCtx;

typedef struct EnbPlayerTimedState {
    const void *vtable;
    f32 timer_04;
} EnbPlayerTimedState;

typedef struct EnbPlayerStateFadeCfg {
    u8 reserved_00[0x1C];
    f32 move_accel_scale_1c; /* +0x1C (in env->fade_cfg_64) */
    u8 reserved_20[0x28];
    f32 walk_timeout_48;     /* +0x48 (in env->fade_cfg_74) */
} EnbPlayerStateFadeCfg;

typedef struct EnbPlayerStateEnvView {
    u8 reserved_00[0x64];
    const EnbPlayerStateFadeCfg *fade_cfg_64;
    u8 reserved_68[0x0C];
    const EnbPlayerStateFadeCfg *fade_cfg_74;
} EnbPlayerStateEnvView;

typedef struct EnbPlayerTaskVmVtable {
    u32 reserved_00[4];
    s32 (*dispatch_cmd)(void *vm_raw, s32 cmd_group, u32 cmd_id, s32 arg_a, s32 arg_b);
} EnbPlayerTaskVmVtable;

typedef struct EnbPlayerTaskVmHost {
    const EnbPlayerTaskVmVtable *vtable;
} EnbPlayerTaskVmHost;

void *EnbPlayerStateBase_ResetVtables(void *self_raw);
s32 EnbPlayerStateBase_GetStateId(const void *self_raw);
const void *EnbPlayerStateBase_GetStateLabel(void);
f32 EnbPlayerStateBase_GetMoveAccelScale(void);
void EnbPlayerStateBase_OnSlot14(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_OnSlot15(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_OnSlot16(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_OnSlot17(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_OnSlot20(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_OnSlot21(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_OnSlot04(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_OnSlot05(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_TriggerSlot16(void *self_raw, void *target_raw);
void EnbPlayerStateLink_TransitionNine(void *link_raw);
void EnbPlayerStateBase_OnSlot19(void *self_raw, void *owner_raw);
void EnbPlayerStateBase_TriggerSlot20(void *self_raw, void *target_raw);
void EnbPlayerStateLink_TransitionSeven(void *link_raw);
void EnbPlayerStateIdle_Step(void *state_raw, void *action_raw, void *input_raw, f32 dt);
void EnbPlayerStateWalk_Step(void *state_raw, void *action_raw, void *input_raw, f32 dt);
void EnbPlayerStateWalk_ResetTimer(void *state_raw);
void EnbPlayerStateRun_Step(void *state_raw, void *action_raw, void *input_raw, f32 dt);

#endif /* ENB_PLAYER_ACTION_STATES_H */
