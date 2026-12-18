#ifndef ACTOR_GHOST_STRATEGY_STATES_H
#define ACTOR_GHOST_STRATEGY_STATES_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostStrategyStateNode {
    const void *vtable;
    void *owner_04;
    u8 reserved_08[0x08];
    u8 embedded_track_10[0x78];
} EnbGhostStrategyStateNode;

typedef struct EnbGhostStrategyStateHolder {
    const void *vtable;
    EnbGhostStrategyStateNode *node_04;
} EnbGhostStrategyStateHolder;

typedef struct EnbGhostStrategyTimerNode {
    const void *vtable;
    void *owner_04;
    u8 reserved_08[0x10];
    f32 elapsed_18;
    f32 scale_1c;
    s32 slot_count_20;
    u8 reserved_24[0x30];
    u32 tail_flag_54;
} EnbGhostStrategyTimerNode;

typedef struct EnbGhostStrategyTrackState {
    const void *vtable;
    EnbMi2TrackPlayer track_a_04;
    EnbMi2TrackPlayer track_b_2c;
    u8 reserved_54[0x0C];
    EnbVec3f dir_60;
    f32 dir_w_6c;
    f32 remaining_70;
    f32 elapsed_74;
} EnbGhostStrategyTrackState;

void *EnbGhostStrategyStates_InitStateBase(void *node_raw);
void *EnbGhostStrategyStates_CreateByKind(s32 kind, void *holder_raw);
void *EnbGhostStrategyStates_CaseFollow(void *holder_raw);
void *EnbGhostStrategyStates_CaseTimer(void *holder_raw);
void *EnbGhostStrategyStates_CasePatrol(void *holder_raw);
void *EnbGhostStrategyStates_CaseWarp(void *holder_raw);
void *EnbGhostStrategyStates_CaseSeek(void *holder_raw);
void *EnbGhostStrategyStates_InitGoalFollowBase(void *node_raw);
void *EnbGhostStrategyStates_GetGoalFollowType(void);
void *EnbGhostStrategyStates_InitWarpBase(void *node_raw);
void *EnbGhostStrategyStates_GetWarpType(void);
void *EnbGhostStrategyStates_DestroyTrackState(void *track_raw, s16 delete_flag);
void *EnbGhostStrategyStates_InitSeekBase(void *node_raw);
void *EnbGhostStrategyStates_GetSeekType(void);
void *EnbGhostStrategyStates_InitLookWarpBase(void *node_raw);
void *EnbGhostStrategyStates_GetLookWarpType(void);
void *EnbGhostStrategyStates_CreatePatrolNode(void *holder_raw);
void *EnbGhostStrategyStates_ConstructTrackState(void *track_raw);
void EnbGhostStrategyStates_ResetTrackState(void *track_raw);
s32 EnbGhostStrategyStates_StepTrackSegment(void *track_raw);
void EnbGhostStrategyStates_AdvanceTrack(void *track_raw, f32 step_dist);
void EnbGhostStrategyStates_InitTrackFromDesc(void *track_raw, const void *desc_raw);

#endif
