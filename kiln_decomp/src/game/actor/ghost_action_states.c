#include "actor/ghost_action_states.h"
#include "actor/ghost_action_factory.h"
#include "actor/ghost_action_host.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#include <math.h>

static f32 enb_ghost_states_wrap_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    f32 wrapped = angle - (two_pi * (f32)(s32)(angle / two_pi));

    if (wrapped > pi) {
        wrapped -= two_pi;
    } else if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

static void enb_ghost_states_clear_track(EnbMi2TrackPlayer *player) {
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

/* 0x00231D30 */
void *EnbGhostActionAttack_Cleanup(void *action_raw) {
    EnbGhostActionAttackState *action = (EnbGhostActionAttackState *)action_raw;

    if (action != NULL) {
        action->vtable = gEnbData_Table_507;
        action->vtable = gEnbData_Table_513;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return action_raw;
}

/* 0x00231D80 */
void *EnbGhostActionAttack_GetName(void *action_raw) {
    (void)action_raw;
    return (void *)(uptr)kEnbRoData_Table_2542;
}

/* 0x00231D90 */
s32 EnbGhostActionAttack_OnMsg(void *action_raw, const void *msg_raw) {
    EnbGhostActionAttackState *action = (EnbGhostActionAttackState *)action_raw;
    const EnbGhostActionTargetMsg *msg = (const EnbGhostActionTargetMsg *)msg_raw;

    action->target_pos.x = msg->target_pos.x;
    action->target_pos.y = msg->target_pos.y;
    action->target_pos.z = msg->target_pos.z;

    if (EnbGhostActionHostCtrl_IsClipFinished(action->ctrl, msg->clip_id) == 0) {
        EnbGhostActionHostCtrl_ForcePlayClip(action->ctrl, msg->clip_id, -1);
    }
    return 0;
}

/* 0x00231E00 */
void EnbGhostActionAttack_Step(void *action_raw, f32 dt) {
    EnbGhostActionAttackState *action = (EnbGhostActionAttackState *)action_raw;
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)action->ctrl;
    const EnbGhostActorOwnerView *actor = (const EnbGhostActorOwnerView *)ctrl->actor_owner;
    const EnbGhostMatrixNode *matrix_node = actor->matrix_node;
    f32 dx = action->target_pos.x - matrix_node->world_mat.m[3][0];
    f32 dz = action->target_pos.z - matrix_node->world_mat.m[3][2];
    f32 target_yaw = enb_ghost_states_wrap_pi(Crt_InternalHelper_763(dx, dz));

    (void)dt;
    EnbGhostAction_StepYawTurn(action_raw, &target_yaw);
}

/* 0x00231F00 */
void EnbGhostActionAttack_Init(void *action_raw, void *ctrl_raw, const void *req_raw) {
    EnbGhostActionAttackState *action = (EnbGhostActionAttackState *)action_raw;
    const EnbGhostActionTargetMsg *req = (const EnbGhostActionTargetMsg *)req_raw;

    action->ctrl = ctrl_raw;
    EnbGhostActionHostCtrl_ForcePlayClip(ctrl_raw, req->clip_id, -1);
    action->target_pos.x = req->target_pos.x;
    action->target_pos.y = req->target_pos.y;
    action->target_pos.z = req->target_pos.z;
    action->state_a = 0U;
    action->state_b = 0U;
}

/* 0x00231F60 */
s32 EnbGhostActionFly_SetParams(void *action_raw, const void *params_raw) {
    EnbGhostActionFlyState *action = (EnbGhostActionFlyState *)action_raw;
    const EnbGhostActionFlyParams *params = (const EnbGhostActionFlyParams *)params_raw;

    action->target_pos.x = params->target_pos.x;
    action->target_pos.y = params->target_pos.y;
    action->target_pos.z = params->target_pos.z;
    action->down_clip_id = params->down_clip_id;
    action->up_clip_id = params->up_clip_id;
    return 0;
}

/* 0x00231F90 */
void EnbGhostActionFly_Step(void *action_raw, f32 max_step) {
    EnbGhostActionFlyState *action = (EnbGhostActionFlyState *)action_raw;
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)action->ctrl;
    const EnbGhostActorOwnerView *actor = (const EnbGhostActorOwnerView *)ctrl->actor_owner;
    EnbGhostMatrixNode *matrix_node = actor->matrix_node;
    EnbVec4f delta;
    f32 dist;
    s32 reached = 0;
    s32 clip_id;

    delta.x = (action->target_pos.x - matrix_node->world_mat.m[3][0]) * 0.5f;
    delta.y = (action->target_pos.y - matrix_node->world_mat.m[3][1]) * 0.5f;
    delta.z = (action->target_pos.z - matrix_node->world_mat.m[3][2]) * 0.5f;
    delta.w = 1.0f;

    dist = sqrtf((delta.x * delta.x) + (delta.y * delta.y) + (delta.z * delta.z));
    if (dist > max_step) {
        f32 scale = max_step / dist;

        delta.x *= scale;
        delta.y *= scale;
        delta.z *= scale;
    } else if (dist < max_step) {
        reached = 1;
        delta.x = action->target_pos.x - matrix_node->world_mat.m[3][0];
        delta.y = action->target_pos.y - matrix_node->world_mat.m[3][1];
        delta.z = action->target_pos.z - matrix_node->world_mat.m[3][2];
        delta.w = 1.0f;
    }

    {
        EnbVec3f step_vec;

        step_vec.x = delta.x;
        step_vec.y = delta.y;
        step_vec.z = delta.z;
        EnbGhostMatrixNode_TranslateWorld(matrix_node, &step_vec);
    }

    clip_id = (delta.y <= 0.0f) ? action->down_clip_id : action->up_clip_id;
    EnbGhostActionHostCtrl_PlayClip(action->ctrl, clip_id, -1);

    if (reached != 0) {
        EnbGhostActionHostCtrl *owner_ctrl = (EnbGhostActionHostCtrl *)action->ctrl;

        EnbPlayerSubsysGroup_Broadcast(&owner_ctrl->event_vtable_23c, 0x526CU, 1U, NULL);
    }
}

/* 0x00232160 */
void EnbGhostActionFly_Init(void *action_raw, void *ctrl_raw, const void *req_raw) {
    EnbGhostActionFlyState *action = (EnbGhostActionFlyState *)action_raw;
    const EnbGhostActionFlyParams *req = (const EnbGhostActionFlyParams *)req_raw;

    action->ctrl = ctrl_raw;
    action->target_pos.x = req->target_pos.x;
    action->target_pos.y = req->target_pos.y;
    action->target_pos.z = req->target_pos.z;
    action->down_clip_id = req->down_clip_id;
    action->up_clip_id = req->up_clip_id;
}

/* 0x00232190 */
void EnbGhostActionAnimMove_Step(void *action_raw, f32 dt) {
    EnbGhostActionAnimMoveState *action = (EnbGhostActionAnimMoveState *)action_raw;
    f32 frame_dt = 60.0f * dt;
    EnbMi2TrackPlayer before_track;
    EnbMi2TrackPlayer probe_track;
    EnbVec4f before_pos;
    EnbVec3f before_rot;
    EnbVec4f cur_pos;
    EnbVec3f cur_rot;
    EnbVec3f delta_rot;
    EnbGhostMatrixNode scratch_node;
    EnbGhostMatrixNode *matrix_node;
    EnbGhostActionHostCtrl *ctrl;
    const EnbGhostActorOwnerView *actor;
    f32 rot_y_copy;

    EnbMi2TrackPlayer_Advance(&action->track, frame_dt);
    EnbMi2TrackPlayer_Copy(&before_track, &action->track);
    EnbMi2TrackPlayer_Copy(&probe_track, &before_track);
    EnbMi2TrackPlayer_Seek(&probe_track, before_track.cur_frame + frame_dt);

    before_pos.w = 1.0f;
    cur_pos.w = 1.0f;
    EnbMi2TrackPlayer_EvalPose(&before_track, (EnbVec3f *)&before_pos, &before_rot, NULL);
    EnbMi2TrackPlayer_EvalPose(&probe_track, (EnbVec3f *)&cur_pos, &cur_rot, NULL);

    if (before_track.cur_frame <= probe_track.cur_frame) {
        f32 dz = EnbGhostActionAnimMove_EvalDelta(&cur_rot.z, EnbGhostManip_ReadFloatPtr(&before_rot.z));
        f32 dy = EnbGhostActionAnimMove_EvalDelta(&cur_rot.y, EnbGhostManip_ReadFloatPtr(&before_rot.y));
        f32 dx = EnbGhostActionAnimMove_EvalDelta(&cur_rot.x, EnbGhostManip_ReadFloatPtr(&before_rot.x));
        f32 ax;
        f32 ay;
        f32 az;
        f32 *px = EnbFloat_AssignPtr(&ax, &dx);
        f32 *py = EnbFloat_AssignPtr(&ay, &dy);
        f32 *pz = EnbFloat_AssignPtr(&az, &dz);

        EnbVec3_SetFromPtrs(&delta_rot, px, py, pz);
    } else {
        EnbMi2TrackPlayer loop_track;
        EnbVec4f loop_pos;
        EnbVec3f loop_rot;
        f32 dz;
        f32 dy;
        f32 dx;
        f32 ax;
        f32 ay;
        f32 az;
        f32 *px;
        f32 *py;
        f32 *pz;

        loop_pos.w = 1.0f;
        EnbMi2TrackPlayer_Copy(&loop_track, &before_track);
        EnbMi2TrackPlayer_Seek(&loop_track, before_track.end_frame);
        EnbMi2TrackPlayer_EvalPose(&loop_track, (EnbVec3f *)&loop_pos, &loop_rot, NULL);

        dz = EnbGhostActionAnimMove_EvalDelta(&cur_rot.z, EnbGhostManip_ReadFloatPtr(&before_rot.z));
        dy = EnbGhostActionAnimMove_EvalDelta(&cur_rot.y, EnbGhostManip_ReadFloatPtr(&before_rot.y));
        dx = EnbGhostActionAnimMove_EvalDelta(&cur_rot.x, EnbGhostManip_ReadFloatPtr(&before_rot.x));
        px = EnbFloat_AssignPtr(&ax, &dx);
        py = EnbFloat_AssignPtr(&ay, &dy);
        pz = EnbFloat_AssignPtr(&az, &dz);
        EnbVec3_SetFromPtrs(&delta_rot, px, py, pz);
        (void)loop_rot;
    }
    (void)delta_rot;

    sceVu0CopyMatrix(scratch_node.local_mat.m, action->local_mat.m);
    sceVu0CopyMatrix(scratch_node.world_mat.m, action->world_mat.m);
    scratch_node.parent = action->saved_parent;

    EnbGhostMatrixNode_TranslateLocal(&scratch_node, (const EnbVec3f *)&cur_pos);
    rot_y_copy = cur_rot.y;
    EnbGhostMatrixNode_RotateY(&scratch_node, &rot_y_copy);

    ctrl = (EnbGhostActionHostCtrl *)action->ctrl;
    actor = (const EnbGhostActorOwnerView *)ctrl->actor_owner;
    matrix_node = actor->matrix_node;
    sceVu0CopyMatrix(matrix_node->local_mat.m, scratch_node.local_mat.m);
    sceVu0CopyMatrix(matrix_node->world_mat.m, scratch_node.world_mat.m);
    matrix_node->parent = scratch_node.parent;

    if (probe_track.loop_flag == 0U && probe_track.cur_frame >= probe_track.end_frame) {
        EnbGhostActionHostCtrl_RequestBlank(action->ctrl);
    }
}

/* 0x00232430 */
f32 EnbGhostActionAnimMove_EvalDelta(const f32 *val_ptr, f32 sub_val) {
    f32 result = *val_ptr - sub_val;
    return result;
}

/* 0x00232450 */
void EnbGhostActionAnimMove_Init(void *action_raw, void *ctrl_raw, const void *req_raw) {
    EnbGhostActionAnimMoveState *action = (EnbGhostActionAnimMoveState *)action_raw;
    const EnbGhostActionClipReq *req = (const EnbGhostActionClipReq *)req_raw;
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)ctrl_raw;
    const EnbGhostActorOwnerView *actor = (const EnbGhostActorOwnerView *)ctrl->actor_owner;
    const EnbGhostMatrixNode *matrix_node = actor->matrix_node;
    EnbMi2TrackPlayer tmp_track;

    action->ctrl = ctrl_raw;
    EnbGhostActionHostCtrl_BuildTrackPlayer(&tmp_track, ctrl_raw, req->clip_id);
    EnbMi2TrackPlayer_Copy(&action->track, &tmp_track);
    sceVu0CopyMatrix(action->local_mat.m, matrix_node->local_mat.m);
    sceVu0CopyMatrix(action->world_mat.m, matrix_node->world_mat.m);
    action->saved_parent = matrix_node->parent;
}

/* 0x002324C0 */
void EnbGhostActionAnimMove_BuildTrack(
    EnbMi2TrackPlayer *out_player,
    void *action_raw,
    void *ctrl_raw,
    s32 clip_id,
    u8 loop_flag) {
    const EnbGhostActionHostCtrl *ctrl = (const EnbGhostActionHostCtrl *)ctrl_raw;
    const EnbGhostVmdAniFileView *vmd_view = (const EnbGhostVmdAniFileView *)ctrl->vmd_ctrl;
    const EnbMi2AniFile *ani_file = vmd_view->ani_file;
    const EnbMi2ClipEntry *clip_entry;
    EnbMi2MotionRef motion_ref;

    (void)action_raw;
    if (ani_file == NULL) {
        enb_ghost_states_clear_track(out_player);
        return;
    }

    clip_entry = EnbMi2AniFile_FindClipEntry(ani_file, clip_id);
    if (clip_entry == NULL) {
        enb_ghost_states_clear_track(out_player);
        return;
    }

    EnbMi2MotionSlot_GetMotion(&motion_ref, &ani_file->motion_slot, (u32)(s32)clip_entry->motion_index);
    EnbGhostActionHostCtrl_StartTrackClip(out_player, &motion_ref, 0, loop_flag);
}

/* 0x002325A0 */
s32 EnbGhostActionWalk_CheckTransition(void *action_raw, const void *msg_raw) {
    EnbGhostActionWalkState *action = (EnbGhostActionWalkState *)action_raw;
    const EnbGhostActionTargetMsg *msg = (const EnbGhostActionTargetMsg *)msg_raw;

    if (EnbGhostActionHostCtrl_PlayClip(action->ctrl, msg->clip_id, -1) != 0) {
        EnbMi2TrackPlayer tmp_track;

        EnbGhostActionHostCtrl_BuildTrackPlayerWithLoop(&tmp_track, action->ctrl, msg->clip_id, 1U);
        EnbMi2TrackPlayer_Copy(&action->track, &tmp_track);
    }

    action->target_pos.x = msg->target_pos.x;
    action->target_pos.y = msg->target_pos.y;
    action->target_pos.z = msg->target_pos.z;
    return 0;
}

/* 0x00232620 */
void EnbGhostActionWalk_Step(void *action_raw, f32 dt) {
    EnbGhostActionWalkState *action = (EnbGhostActionWalkState *)action_raw;
    f32 frame_dt = 60.0f * dt;
    EnbMi2TrackPlayer before_track;
    EnbVec4f pos_before;
    EnbVec3f rot_before;
    EnbVec4f pos_after;
    EnbVec3f rot_after;
    EnbVec4f move_delta;
    EnbGhostActionHostCtrl *ctrl;
    const EnbGhostActorOwnerView *actor;
    const EnbGhostMatrixNode *matrix_node;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz;
    f32 pitch;
    f32 yaw;
    EnbMat44 rot_mat;
    EnbVec4f rotated_delta;

    EnbMi2TrackPlayer_Copy(&before_track, &action->track);
    EnbMi2TrackPlayer_Advance(&action->track, frame_dt);

    pos_before.w = 1.0f;
    pos_after.w = 1.0f;
    EnbMi2TrackPlayer_EvalPose(&before_track, (EnbVec3f *)&pos_before, &rot_before, NULL);
    EnbMi2TrackPlayer_EvalPose(&action->track, (EnbVec3f *)&pos_after, &rot_after, NULL);

    if (before_track.cur_frame <= action->track.cur_frame) {
        move_delta.x = pos_after.x - pos_before.x;
        move_delta.y = pos_after.y - pos_before.y;
        move_delta.z = pos_after.z - pos_before.z;
        move_delta.w = 1.0f;
    } else {
        EnbMi2TrackPlayer end_track;
        EnbVec4f pos_end;
        EnbVec3f rot_end;

        pos_end.w = 1.0f;
        EnbMi2TrackPlayer_Copy(&end_track, &before_track);
        EnbMi2TrackPlayer_Seek(&end_track, before_track.end_frame);
        EnbMi2TrackPlayer_EvalPose(&end_track, (EnbVec3f *)&pos_end, &rot_end, NULL);

        move_delta.x = (pos_end.x - pos_before.x) + pos_after.x;
        move_delta.y = (pos_end.y - pos_before.y) + pos_after.y;
        move_delta.z = (pos_end.z - pos_before.z) + pos_after.z;
        move_delta.w = 1.0f;
    }

    ctrl = (EnbGhostActionHostCtrl *)action->ctrl;
    actor = (const EnbGhostActorOwnerView *)ctrl->actor_owner;
    matrix_node = actor->matrix_node;

    dx = action->target_pos.x - matrix_node->world_mat.m[3][0];
    dy = action->target_pos.y - matrix_node->world_mat.m[3][1];
    dz = action->target_pos.z - matrix_node->world_mat.m[3][2];
    horiz = sqrtf((dx * dx) + (dz * dz));
    pitch = enb_ghost_states_wrap_pi(Crt_InternalHelper_763(-dy, horiz));
    yaw = enb_ghost_states_wrap_pi(Crt_InternalHelper_763(dx, dz));

    sceVu0UnitMatrix(rot_mat.m);
    sceVu0RotMatrixX(rot_mat.m, rot_mat.m, pitch);
    sceVu0ApplyMatrix(&rotated_delta.x, rot_mat.m, &move_delta.x);
    EnbGhostMatrixNode_TranslateLocal(actor->matrix_node, (const EnbVec3f *)&rotated_delta);
    EnbGhostAction_StepYawTurn(action_raw, &yaw);
}

/* 0x00232A10 */
void EnbGhostActionWalk_Init(void *action_raw, void *ctrl_raw, const void *req_raw) {
    EnbGhostActionWalkState *action = (EnbGhostActionWalkState *)action_raw;
    const EnbGhostActionTargetMsg *req = (const EnbGhostActionTargetMsg *)req_raw;
    EnbMi2TrackPlayer tmp_track;

    action->ctrl = ctrl_raw;
    action->target_pos.x = req->target_pos.x;
    action->target_pos.y = req->target_pos.y;
    action->target_pos.z = req->target_pos.z;
    EnbGhostActionHostCtrl_ForcePlayClip(ctrl_raw, req->clip_id, -1);
    EnbGhostActionAnimMove_BuildTrack(&tmp_track, action_raw, ctrl_raw, req->clip_id, 1U);
    EnbMi2TrackPlayer_Copy(&action->track, &tmp_track);
}

/* 0x00232AA0 */
void EnbGhostActionTurn_NoopStep(void *action_raw, f32 dt) {
    (void)action_raw;
    (void)dt;
}

/* 0x00232AB0 */
void EnbGhostActionTurn_Init(void *action_raw, void *ctrl_raw, const f32 *yaw_ptr) {
    EnbGhostActionTurnState *action = (EnbGhostActionTurnState *)action_raw;

    action->ctrl = ctrl_raw;
    action->target_yaw = *yaw_ptr;
}

/* 0x00232AC0 */
void EnbGhostActionWait_NoopStep(void *action_raw, f32 dt) {
    (void)action_raw;
    (void)dt;
}

/* 0x00232AD0 */
void EnbGhostActionWait_Init(void *action_raw, void *ctrl_raw, const s32 *clip_id_ptr) {
    EnbGhostActionTurnState *action = (EnbGhostActionTurnState *)action_raw;

    action->ctrl = ctrl_raw;
    EnbGhostActionHostCtrl_ForcePlayClip(ctrl_raw, *clip_id_ptr, -1);
}

/* 0x00232AF0 */
void EnbGhostAction_StepYawTurn(void *action_raw, const f32 *target_yaw_ptr) {
    EnbGhostActionAttackState *action = (EnbGhostActionAttackState *)action_raw;
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)action->ctrl;
    const EnbGhostActorOwnerView *actor = (const EnbGhostActorOwnerView *)ctrl->actor_owner;
    EnbGhostMatrixNode *matrix_node = actor->matrix_node;
    f32 cur_yaw = enb_ghost_states_wrap_pi(
        Crt_InternalHelper_763(matrix_node->world_mat.m[2][0], matrix_node->world_mat.m[2][2]));
    f32 yaw_step = enb_ghost_states_wrap_pi(*target_yaw_ptr - cur_yaw) * 0.1f;

    EnbGhostMatrixNode_RotateY(matrix_node, &yaw_step);
}

/* 0x00232CB0 */
void EnbGhostActionBase_Init(void *action_raw, void *ctrl_raw, const void *req_raw) {
    EnbGhostActionAttackState *action = (EnbGhostActionAttackState *)action_raw;

    (void)req_raw;
    action->ctrl = ctrl_raw;
}

/* 0x00232CC0 */
void *EnbGhostAction_CreateInPlace(s32 action_id, void *buf_desc) {
    switch (action_id) {
    case 0:
        return EnbGhostActionBlank_CreateThunk(buf_desc);
    case 1:
        return EnbGhostActionWait_CreateThunk(buf_desc);
    case 2:
        return EnbGhostActionTurn_CreateThunk(buf_desc);
    case 3:
        return EnbGhostActionWalk_CreateThunk(buf_desc);
    case 4:
        return EnbGhostActionAnimMove_CreateThunk(buf_desc);
    case 5:
        return EnbGhostActionFly_CreateThunk(buf_desc);
    case 6:
        return EnbGhostActionAttack_CreateThunk(buf_desc);
    default:
        return NULL;
    }
}
