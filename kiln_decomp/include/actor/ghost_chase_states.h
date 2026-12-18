#ifndef ACTOR_GHOST_CHASE_STATES_H
#define ACTOR_GHOST_CHASE_STATES_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local Ghost chase and approach state views. */

typedef struct EnbGhostChaseInitDesc {
    const EnbMat44 *target_mat;
    f32 weight;
    f32 duration;
} EnbGhostChaseInitDesc;

typedef struct EnbGhostChaseState {
    const void *vtable;
    f32 elapsed_04;
    f32 velocity_val_08;
} EnbGhostChaseState;

/* Exported functions (using scalar, void *, or include/types headers only). */
void EnbGhostChase_BeginVertical(void *state_raw, void *ctrl_raw, const void *desc_raw);
void EnbGhostChase_StepApproach(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt);
void EnbGhostChase_BeginApproach(void *state_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostChase_DispatchAlert(void *unused_raw, void *ctrl_raw);
void EnbGhostChase_DispatchSlot08(void *ctrl_raw);
void EnbGhostChase_StepFadeIn(void *state_raw, void *ctrl_raw, f32 dt);
void EnbGhostChase_ResetTimer(void *state_raw);
void EnbGhostChase_StepHover(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt);
void EnbGhostChase_StepTurn(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt);
void EnbGhostChase_StepGlide(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt);
void EnbGhostChase_StepIdle(void *state_raw, void *ctrl_raw, f32 dt);
void *EnbGhostProfile_CreateOrGet(s32 mode_id, s32 mode_flag);
void *EnbGhostProfileB_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostProfileA_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostChase_DispatchSteerSlots(void *self_raw, void *ctrl_raw, const void *query_raw);
void *EnbGhostChase_GetTypeDesc(void *self_raw);

#endif /* ACTOR_GHOST_CHASE_STATES_H */
