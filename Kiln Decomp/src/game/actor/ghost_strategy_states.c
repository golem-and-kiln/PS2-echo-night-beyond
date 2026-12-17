#include "actor/ghost_strategy_states.h"
#include "game_protos.h"
#include "globals.h"
#include <math.h>

static void *EnbGhostStrategyStates_InitSeekNodeInternal(void *holder_raw) {
    EnbGhostStrategyStateHolder *holder = (EnbGhostStrategyStateHolder *)holder_raw;
    EnbGhostStrategyStateNode *node = holder->node_04;

    if (node != NULL) {
        node->vtable = kEnbBaseSceneObject_AltVtable;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = gEnbData_Table_524;
        node->owner_04 = NULL;
        node->vtable = gEnbData_Table_523;
    }
    return node;
}

static void *EnbGhostStrategyStates_InitWarpNodeInternal(void *holder_raw) {
    EnbGhostStrategyStateHolder *holder = (EnbGhostStrategyStateHolder *)holder_raw;
    EnbGhostStrategyStateNode *node = holder->node_04;

    if (node != NULL) {
        node->vtable = kEnbBaseSceneObject_AltVtable;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = gEnbData_Table_524;
        node->owner_04 = NULL;
        node->vtable = gEnbData_Table_522;
    }
    return node;
}

static void *EnbGhostStrategyStates_InitTimerNodeInternal(void *holder_raw) {
    EnbGhostStrategyStateHolder *holder = (EnbGhostStrategyStateHolder *)holder_raw;
    EnbGhostStrategyTimerNode *node = (EnbGhostStrategyTimerNode *)holder->node_04;

    if (node != NULL) {
        node->vtable = kEnbBaseSceneObject_AltVtable;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = gEnbData_Table_524;
        node->owner_04 = NULL;
        node->vtable = gEnbData_Table_519;
        node->scale_1c = 1.0f;
    }
    return node;
}

static void *EnbGhostStrategyStates_InitFollowNodeInternal(void *holder_raw) {
    EnbGhostStrategyStateHolder *holder = (EnbGhostStrategyStateHolder *)holder_raw;
    EnbGhostStrategyTimerNode *node = (EnbGhostStrategyTimerNode *)holder->node_04;

    if (node != NULL) {
        node->vtable = kEnbBaseSceneObject_AltVtable;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = gEnbData_Table_524;
        node->owner_04 = NULL;
        node->vtable = gEnbData_Table_518;
        node->slot_count_20 = 3;
        node->elapsed_18 = 0.0f;
        node->scale_1c = 0.0f;
        node->tail_flag_54 = 0U;
    }
    return node;
}

static void EnbGhostStrategyStates_ClearTrackPlayerFields(EnbMi2TrackPlayer *player) {
    player->cur_frame = 0.0f;
    player->start_frame = 0.0f;
    player->end_frame = 0.0f;
    player->total_frames = 0;
    player->node_index = -1;
    player->motion_ptr = NULL;
    player->node_track_ptr = NULL;
    player->cur_keyframe = NULL;
    player->loop_flag = 0U;
}

/* 0x00235A80 */
void *EnbGhostStrategyStates_InitStateBase(void *node_raw) {
    EnbGhostStrategyStateNode *node = (EnbGhostStrategyStateNode *)node_raw;

    node->vtable = kEnbBaseSceneObject_AltVtable;
    node->vtable = kEnbBaseSceneObject_Vtable;
    node->vtable = gEnbData_Table_524;
    node->owner_04 = NULL;
    return node;
}

/* 0x00235AB0 */
void *EnbGhostStrategyStates_CreateByKind(s32 kind, void *holder_raw) {
    switch (kind) {
        case 0:
            return EnbGhostStrategyStates_InitSeekNodeInternal(holder_raw);
        case 1:
            return EnbGhostStrategyStates_InitWarpNodeInternal(holder_raw);
        case 2:
            return EnbGhostStrategyStates_CreatePatrolNode(holder_raw);
        case 3:
            return EnbGhostStrategyStates_InitTimerNodeInternal(holder_raw);
        case 4:
        default:
            return EnbGhostStrategyStates_InitFollowNodeInternal(holder_raw);
    }
}

/* 0x00235AE0 */
void *EnbGhostStrategyStates_CaseFollow(void *holder_raw) {
    return EnbGhostStrategyStates_InitFollowNodeInternal(holder_raw);
}

/* 0x00235AF0 */
void *EnbGhostStrategyStates_CaseTimer(void *holder_raw) {
    return EnbGhostStrategyStates_InitTimerNodeInternal(holder_raw);
}

/* 0x00235B00 */
void *EnbGhostStrategyStates_CasePatrol(void *holder_raw) {
    return EnbGhostStrategyStates_CreatePatrolNode(holder_raw);
}

/* 0x00235B10 */
void *EnbGhostStrategyStates_CaseWarp(void *holder_raw) {
    return EnbGhostStrategyStates_InitWarpNodeInternal(holder_raw);
}

/* 0x00235B20 */
void *EnbGhostStrategyStates_CaseSeek(void *holder_raw) {
    return EnbGhostStrategyStates_InitSeekNodeInternal(holder_raw);
}

/* 0x00235B30 */
void *EnbGhostStrategyStates_InitGoalFollowBase(void *node_raw) {
    EnbGhostStrategyStateNode *node = (EnbGhostStrategyStateNode *)node_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_519;
        node->vtable = gEnbData_Table_524;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return node;
}

/* 0x00235B80 */
void *EnbGhostStrategyStates_GetGoalFollowType(void) {
    return (void *)(uptr)kEnbRoData_Table_2561;
}

/* 0x00235B90 */
void *EnbGhostStrategyStates_InitWarpBase(void *node_raw) {
    EnbGhostStrategyStateNode *node = (EnbGhostStrategyStateNode *)node_raw;

    if (node != NULL) {
        EnbGhostStrategyTrackState *track = (EnbGhostStrategyTrackState *)node->embedded_track_10;

        node->vtable = gEnbData_Table_520;
        track->vtable = gEnbData_Table_521;
        node->vtable = gEnbData_Table_524;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return node;
}

/* 0x00235BF0 */
void *EnbGhostStrategyStates_GetWarpType(void) {
    return (void *)(uptr)kEnbRoData_Table_2562;
}

/* 0x00235C00 */
void *EnbGhostStrategyStates_DestroyTrackState(void *track_raw, s16 delete_flag) {
    EnbGhostStrategyTrackState *track = (EnbGhostStrategyTrackState *)track_raw;

    if (track != NULL) {
        track->vtable = gEnbData_Table_521;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(track);
        }
    }
    return track;
}

/* 0x00235C50 */
void *EnbGhostStrategyStates_InitSeekBase(void *node_raw) {
    EnbGhostStrategyStateNode *node = (EnbGhostStrategyStateNode *)node_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_522;
        node->vtable = gEnbData_Table_524;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return node;
}

/* 0x00235CA0 */
void *EnbGhostStrategyStates_GetSeekType(void) {
    return (void *)(uptr)kEnbRoData_Table_2563;
}

/* 0x00235CB0 */
void *EnbGhostStrategyStates_InitLookWarpBase(void *node_raw) {
    EnbGhostStrategyStateNode *node = (EnbGhostStrategyStateNode *)node_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_523;
        node->vtable = gEnbData_Table_524;
        node->vtable = kEnbBaseSceneObject_Vtable;
        node->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return node;
}

/* 0x00235D00 */
void *EnbGhostStrategyStates_GetLookWarpType(void) {
    return (void *)(uptr)kEnbRoData_Table_2564;
}

/* 0x00235DB0 */
void *EnbGhostStrategyStates_CreatePatrolNode(void *holder_raw) {
    EnbGhostStrategyStateHolder *holder = (EnbGhostStrategyStateHolder *)holder_raw;
    EnbGhostStrategyStateNode *node = holder->node_04;

    if (node != NULL) {
        EnbGhostStrategyStates_InitStateBase(node);
        node->vtable = gEnbData_Table_520;
        EnbGhostStrategyStates_ConstructTrackState(node->embedded_track_10);
    }
    return node;
}

/* 0x00235E00 */
void *EnbGhostStrategyStates_ConstructTrackState(void *track_raw) {
    EnbGhostStrategyTrackState *track = (EnbGhostStrategyTrackState *)track_raw;

    track->vtable = gEnbData_Table_521;
    EnbGhostStrategyStates_ClearTrackPlayerFields(&track->track_a_04);
    EnbGhostStrategyStates_ClearTrackPlayerFields(&track->track_b_2c);
    track->dir_w_6c = 1.0f;
    EnbGhostStrategyStates_ResetTrackState(track);
    return track;
}

/* 0x00235F70 */
void EnbGhostStrategyStates_ResetTrackState(void *track_raw) {
    EnbGhostStrategyTrackState *track = (EnbGhostStrategyTrackState *)track_raw;
    const f32 *ro_vec = (const f32 *)kEnbRoData_Table_1886;

    EnbGhostStrategyStates_ClearTrackPlayerFields(&track->track_a_04);
    EnbGhostStrategyStates_ClearTrackPlayerFields(&track->track_b_2c);
    track->elapsed_74 = 0.0f;
    track->remaining_70 = 0.0f;
    track->dir_60.x = ro_vec[0];
    track->dir_60.y = *(const f32 *)kEnbRoData_Table_1887;
    track->dir_60.z = ro_vec[2];
    track->dir_w_6c = 1.0f;
}

/* 0x00236000 */
s32 EnbGhostStrategyStates_StepTrackSegment(void *track_raw) {
    EnbGhostStrategyTrackState *track = (EnbGhostStrategyTrackState *)track_raw;
    EnbVec3f prev_pos;
    EnbVec3f next_pos;
    f32 len;
    f32 norm_len;

    EnbMi2TrackPlayer_Copy(&track->track_a_04, &track->track_b_2c);
    if (EnbMi2TrackPlayer_StepNextKey(&track->track_b_2c, 1) == 0) {
        track->elapsed_74 = 0.0f;
        track->remaining_70 = 0.0f;
        return 0;
    }

    EnbMi2TrackPlayer_EvalScalarChannel(&track->track_b_2c, &next_pos.x, 0, 0);
    EnbMi2TrackPlayer_EvalScalarChannel(&track->track_a_04, &prev_pos.x, 0, 0);

    track->dir_60.x = next_pos.x - prev_pos.x;
    track->dir_60.y = next_pos.y - prev_pos.y;
    track->dir_60.z = next_pos.z - prev_pos.z;
    track->dir_w_6c = 1.0f;
    track->elapsed_74 = 0.0f;

    len = sqrtf((track->dir_60.x * track->dir_60.x) +
                (track->dir_60.y * track->dir_60.y) +
                (track->dir_60.z * track->dir_60.z));
    track->remaining_70 = len;

    norm_len = sqrtf((track->dir_60.x * track->dir_60.x) +
                     (track->dir_60.y * track->dir_60.y) +
                     (track->dir_60.z * track->dir_60.z));
    if (norm_len > 0.0f) {
        track->dir_60.x /= norm_len;
        track->dir_60.y /= norm_len;
        track->dir_60.z /= norm_len;
    }

    return 1;
}

/* 0x00236150 */
void EnbGhostStrategyStates_AdvanceTrack(void *track_raw, f32 step_dist) {
    EnbGhostStrategyTrackState *track = (EnbGhostStrategyTrackState *)track_raw;

    while (track->remaining_70 < step_dist) {
        step_dist -= track->remaining_70;
        if (EnbGhostStrategyStates_StepTrackSegment(track) == 0) {
            step_dist = 0.0f;
        }
    }

    track->remaining_70 -= step_dist;
    track->elapsed_74 += step_dist;
}

/* 0x002361D0 */
void EnbGhostStrategyStates_InitTrackFromDesc(void *track_raw, const void *desc_raw) {
    EnbGhostStrategyTrackState *track = (EnbGhostStrategyTrackState *)track_raw;
    const f32 *ro_vec = (const f32 *)kEnbRoData_Table_1886;

    EnbGhostStrategyStates_ClearTrackPlayerFields(&track->track_a_04);
    EnbGhostStrategyStates_ClearTrackPlayerFields(&track->track_b_2c);
    track->elapsed_74 = 0.0f;
    track->remaining_70 = 0.0f;
    track->dir_60.x = ro_vec[0];
    track->dir_60.y = *(const f32 *)kEnbRoData_Table_1887;
    track->dir_60.z = ro_vec[2];
    track->dir_w_6c = 1.0f;

    EnbMi2TrackPlayer_Copy(&track->track_b_2c, (const EnbMi2TrackPlayer *)desc_raw);
    EnbGhostStrategyStates_StepTrackSegment(track);
}
