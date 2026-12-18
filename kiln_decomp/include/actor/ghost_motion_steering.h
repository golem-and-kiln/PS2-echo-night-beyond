#ifndef ACTOR_GHOST_MOTION_STEERING_H
#define ACTOR_GHOST_MOTION_STEERING_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local Ghost steering parameter pairs. */

typedef struct EnbGhostSteerPairArg {
    s32 param_id;
    f32 half_val;
    f32 extra_val;
} EnbGhostSteerPairArg;

/* Exported functions (using scalar, void *, or include/types headers only). */
void EnbGhostMotion_StepSprint(void *ctrl_raw, const void *steer_raw, f32 dt);
void EnbGhostMotion_TransformLocalDir(EnbVec4f *out_dir, const void *ctrl_raw, const EnbVec3f *input_vec);
void EnbGhostMotion_IntegrateFreeMove(void *ctrl_raw, f32 dt);
void EnbGhostCtrl_StepSteering(void *ctrl_raw, void *state_raw, f32 dt);
void EnbGhostChase_InvokeCtrlSlot18(void *self_raw, void *ctrl_raw);
void EnbGhostChase_NoOpSlot19(void *self_raw);
void EnbGhostMotion_SyncTurnParam(void *ctrl_raw, f32 param);
void EnbGhostMotion_SelectTurnClip(void *ctrl_raw, const EnbVec3f *dir, s32 force_restart, f32 blend_time);
void EnbGhostMotion_PlayTableClip(void *ctrl_raw, s32 index, s32 force_restart, f32 blend_time);
void EnbGhostCtrl_StepAnimMove(void *ctrl_raw, f32 dt);
void EnbGhostMotion_DecelerateXZ(void *ctrl_raw, f32 dt);
void EnbGhostMotion_AccelerateClampedXZ(void *ctrl_raw, const EnbVec3f *dir, f32 dt, f32 accel, f32 max_speed);
void EnbGhostMotion_UpdateYawSpeed(void *ctrl_raw, const void *query_raw, f32 scale);
void EnbGhostMotion_SetWalkVelocity(void *ctrl_raw, const EnbVec3f *dir, f32 unused_dt, f32 speed_scale);
void EnbGhostMotion_DampTurnSpeed(void *ctrl_raw);
void EnbGhostMotion_DampVelocityXZ(void *ctrl_raw);
void EnbGhostMotion_SteerWithMoveSpeed(void *ctrl_raw, const void *query_raw);
void EnbGhostMotion_ApplyAimedSpeed(void *ctrl_raw, const EnbVec3f *dir, f32 unused_weight);
void EnbGhostMotion_DispatchParamPair(void *ctrl_raw, s32 param_id, f32 half_val, f32 extra_val);
void EnbGhostMotion_DispatchParamSingle(void *ctrl_raw, f32 val);

#endif /* ACTOR_GHOST_MOTION_STEERING_H */
