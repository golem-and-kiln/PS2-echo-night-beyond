#ifndef ENB_ACTOR_GHOST_ACTION_STATES_H
#define ENB_ACTOR_GHOST_ACTION_STATES_H

#include "common.h"
#include "types/all_types.h"

/* Ghost action state handlers (Attack, Fly, AnimMove, Walk, Turn, Wait) (0x00231D30..0x00232CC0). */

typedef struct EnbGhostActionTargetMsg {
    s32 clip_id;
    EnbVec3f target_pos;
} EnbGhostActionTargetMsg;

typedef struct EnbGhostActionFlyParams {
    EnbVec3f target_pos;
    s32 down_clip_id;
    s32 up_clip_id;
} EnbGhostActionFlyParams;

typedef struct EnbGhostActionAttackState {
    const void *vtable;
    void *ctrl;
    u32 state_a;
    u32 state_b;
    EnbVec3f target_pos;
} EnbGhostActionAttackState;

typedef struct EnbGhostActionFlyState {
    const void *vtable;
    void *ctrl;
    u32 reserved_08[2];
    EnbVec3f target_pos;
    u32 reserved_1c;
    s32 down_clip_id;
    s32 up_clip_id;
} EnbGhostActionFlyState;

typedef struct EnbGhostActionAnimMoveState {
    const void *vtable;
    void *ctrl;
    EnbMi2TrackPlayer track;
    EnbMat44 world_mat;
    EnbMat44 local_mat;
    EnbGhostMatrixNode *saved_parent;
} EnbGhostActionAnimMoveState;

typedef struct EnbGhostActionWalkState {
    const void *vtable;
    void *ctrl;
    u32 reserved_08[2];
    EnbVec3f target_pos;
    u32 reserved_1c;
    EnbMi2TrackPlayer track;
} EnbGhostActionWalkState;

typedef struct EnbGhostActionTurnState {
    const void *vtable;
    void *ctrl;
    f32 target_yaw;
} EnbGhostActionTurnState;

typedef struct EnbGhostActionClipReq {
    s32 clip_id;
} EnbGhostActionClipReq;

typedef struct EnbGhostVmdAniFileView {
    u8 reserved_00[0x2C];
    const EnbMi2AniFile *ani_file;
} EnbGhostVmdAniFileView;

void *EnbGhostActionAttack_Cleanup(void *action_raw);
void *EnbGhostActionAttack_GetName(void *action_raw);
s32 EnbGhostActionAttack_OnMsg(void *action_raw, const void *msg_raw);
void EnbGhostActionAttack_Step(void *action_raw, f32 dt);
void EnbGhostActionAttack_Init(void *action_raw, void *ctrl_raw, const void *req_raw);
s32 EnbGhostActionFly_SetParams(void *action_raw, const void *params_raw);
void EnbGhostActionFly_Step(void *action_raw, f32 max_step);
void EnbGhostActionFly_Init(void *action_raw, void *ctrl_raw, const void *req_raw);
void EnbGhostActionAnimMove_Step(void *action_raw, f32 dt);
f32 EnbGhostActionAnimMove_EvalDelta(const f32 *val_ptr, f32 sub_val);
void EnbGhostActionAnimMove_Init(void *action_raw, void *ctrl_raw, const void *req_raw);
void EnbGhostActionAnimMove_BuildTrack(
    EnbMi2TrackPlayer *out_player,
    void *action_raw,
    void *ctrl_raw,
    s32 clip_id,
    u8 loop_flag);
s32 EnbGhostActionWalk_CheckTransition(void *action_raw, const void *msg_raw);
void EnbGhostActionWalk_Step(void *action_raw, f32 dt);
void EnbGhostActionWalk_Init(void *action_raw, void *ctrl_raw, const void *req_raw);
void EnbGhostActionTurn_NoopStep(void *action_raw, f32 dt);
void EnbGhostActionTurn_Init(void *action_raw, void *ctrl_raw, const f32 *yaw_ptr);
void EnbGhostActionWait_NoopStep(void *action_raw, f32 dt);
void EnbGhostActionWait_Init(void *action_raw, void *ctrl_raw, const s32 *clip_id_ptr);
void EnbGhostAction_StepYawTurn(void *action_raw, const f32 *target_yaw_ptr);
void EnbGhostActionBase_Init(void *action_raw, void *ctrl_raw, const void *req_raw);
void *EnbGhostAction_CreateInPlace(s32 action_id, void *buf_desc);

#endif /* ENB_ACTOR_GHOST_ACTION_STATES_H */
