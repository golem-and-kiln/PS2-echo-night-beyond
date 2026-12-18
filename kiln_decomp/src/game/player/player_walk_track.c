#include "player/player_walk_track.h"
#include "player/player_stress_fx.h"
#include "render/ghost_model_bind.h"
#include "game_protos.h"
#include "globals.h"
#include <math.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void *EnbGhostProfile_CreateOrGet(s32 mode_id, s32 mode_flag);

static f32 enb_walk_wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    s32 turns = (s32)(angle / two_pi);
    f32 wrapped = angle - two_pi * (f32)turns;
    if (wrapped > pi) {
        wrapped -= two_pi;
    } else if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

/* 0x002149D0 */
void EnbGhostEffectHolder_Cleanup(void *holder_raw) {
    EnbGhostEffectHolderWork *holder = (EnbGhostEffectHolderWork *)holder_raw;
    const EnbGhostEffectHolderEnvHolder *env;

    if (holder->act_sub != NULL) {
        EnbGhostEffectHolderActSub *sub = holder->act_sub;
        sub->vtable = gEnbData_Table_462;
        sub->sub_vtable_08 = kEnbGhostSoundSubB_Vtable;
        sub->event_count = 0;
        sub->sub_vtable_0c = kEnbGhostSoundSubA_Vtable;
        sub->sub_vtable_0c = kEnbMapGridSlot_Vtable;
        EnbMemoryArena_DeleteArray(sub);
    }

    EnbAnimCtrl_Release(&holder->walk_track.anim_ctrl);
    holder->walk_track.model_sub_1c.vtable->release_model(&holder->walk_track.model_sub_1c);

    holder->walk_track.active_clip_id = -1;
    holder->walk_track.move_speed = 0.0f;
    holder->walk_track.turn_speed = 0.0f;
    holder->walk_track.move_delta.x = 0.0f;
    holder->walk_track.move_delta.y = 0.0f;
    holder->walk_track.move_delta.z = 0.0f;
    holder->walk_track.step_speed_bits = 0;
    holder->walk_track.anim_speed_scale = 1.0f;

    holder->act_sub = NULL;
    holder->act_state = EnbGhostProfile_CreateOrGet(0, 0U);
    sceVu0UnitMatrix(holder->matrix_node.local_mat.m);
    holder->act_mode_id = 0;
    holder->matrix_node.parent = NULL;

    env = (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    holder->breath_timer_ae0 = env->breath_cfg->breath_timer_init;
    holder->look_dir_b60.x = 0.0f;
    holder->look_dir_b60.y = 0.0f;
    holder->look_dir_b60.z = 0.0f;
    holder->turn_speed_bits = 0;
    holder->time_scale_b74 = 1.0f;
    holder->vel_b80.x = 0.0f;
    holder->vel_b80.y = 0.0f;
    holder->vel_b80.z = 0.0f;
    holder->target_node_flag_b94 = 0;
    holder->target_node_b90 = NULL;
}

/* 0x00214C10 */
void *EnbGhostEffectHolder_Construct(void *holder_raw, void *owner_raw, void *hud_raw) {
    EnbGhostEffectHolderWork *holder = (EnbGhostEffectHolderWork *)holder_raw;
    const EnbGhostEffectHolderEnvHolder *env;
    const f32 *vec_x = (const f32 *)(const void *)kEnbRoData_Table_1874;
    const f32 *vec_y = (const f32 *)(const void *)kEnbRoData_Table_1875;
    const f32 *vec_z = (const f32 *)(const void *)kEnbRoData_Table_1876;

    holder->vtable = kEnbBaseSceneObject_AltVtable;
    holder->vtable = kEnbBaseSceneObject_Vtable;
    holder->vtable = kEnbGhostEffectHolder_Vtable;
    holder->owner = owner_raw;

    EnbGhostEffectTable_Init(&holder->walk_track);
    EnbSceneArchive_Construct(&holder->walk_track.model_sub_1c);
    EnbItemModelUnit_Construct(&holder->walk_track.anim_ctrl);
    EnbSfxVec2f_Init(&holder->walk_track.move_speed);
    EnbVec4_InitWOne(&holder->walk_track.move_delta);
    EnbPlayerWalkTrack_Reset(&holder->walk_track);

    holder->target_box_ab0.min_y_margin = 1.0f;
    holder->slot_offset_ad0 = 0;
    sceVu0UnitMatrix(holder->matrix_node.local_mat.m);
    holder->matrix_node.parent = NULL;

    holder->target_box_ab0.pos.x = *vec_x;
    holder->target_box_ab0.pos.y = *vec_y;
    holder->target_box_ab0.pos.z = *vec_z;
    holder->target_box_aux_a = 0;
    holder->target_box_aux_b = 0;
    holder->active_flag = 0;
    holder->eye_y_offset_ad4 = 0.0f;
    holder->slot_offset_ad0 = 0;

    EnbPlayerHeartState_Reset(holder->heart_b00);

    holder->sub_list_b14.vtable = kEnbGhostSoundSubB_Vtable;
    holder->sub_list_b14.reserved_04 = (u32)(uptr)kEnbMapGridSlot_Vtable;
    holder->sub_list_b14.items = holder->sub_list_inline_b28;
    holder->sub_list_b14.count = 0;
    holder->sub_list_capacity_b24 = 4U;
    holder->sub_list_b14.reserved_04 = (u32)(uptr)kEnbGhostSoundSubA_Vtable;

    EnbPlayerTurnLerp_ResetDefault(holder->stress_ae4);
    EnbPlayerTurnLerp_ResetAngle(holder->stress_ae4, 80.0f);

    holder->turn_lerp_b38.vtable = kEnbBaseSceneObject_AltVtable;
    holder->turn_lerp_b38.vtable = kEnbBaseSceneObject_Vtable;
    holder->turn_lerp_b38.vtable = kEnbGhostEffectHolder_BaseVtable;

    if (gEnbGp_State_114 == 0) {
        *(f32 *)(void *)gEnbGp_State_115 = 0.0f;
        gEnbGp_State_114 = 1;
        gEnbGp_State_116 = 0;
    }

    EnbPlayerTurnLerp_Init(&holder->turn_lerp_b38, gEnbGp_State_115);

    holder->scale_b6c = 1.0f;
    holder->scale_b8c = 1.0f;
    holder->hud_ptr_b98 = hud_raw;
    holder->act_sub = NULL;
    holder->act_state = EnbGhostProfile_CreateOrGet(0, 0U);
    sceVu0UnitMatrix(holder->matrix_node.local_mat.m);
    holder->act_mode_id = 0;
    holder->matrix_node.parent = NULL;

    env = (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    holder->breath_timer_ae0 = env->breath_cfg->breath_timer_init;
    holder->look_dir_b60.x = 0.0f;
    holder->look_dir_b60.y = 0.0f;
    holder->look_dir_b60.z = 0.0f;
    holder->turn_speed_bits = 0;
    holder->time_scale_b74 = 1.0f;
    holder->vel_b80.x = 0.0f;
    holder->vel_b80.y = 0.0f;
    holder->vel_b80.z = 0.0f;
    holder->target_node_flag_b94 = 0;
    holder->target_node_b90 = NULL;
    return holder;
}

/* 0x00214E30 */
void *EnbGhostEffectTable_Init(void *table_raw) {
    EnbGhostEffectTableWork *table = (EnbGhostEffectTableWork *)table_raw;
    table->vtable = kEnbGhostEffectTable_Vtable;
    table->sub_vtable = kEnbMapGridSlot_Vtable;
    table->items = &table->inline_slot_14;
    table->count = 0;
    table->state_flag = 1;
    table->sub_vtable = kEnbVoiceBankSlot_Vtable;
    return table;
}

/* 0x00214E80 */
void *EnbPlayerWalkTrack_GetLabel(void *unused_raw) {
    (void)unused_raw;
    return (void *)(uptr)kEnbStr_Text_32;
}

/* 0x00214E90 */
void EnbPlayerWalkTrack_Reset(void *track_raw) {
    EnbPlayerWalkTrack *track = (EnbPlayerWalkTrack *)track_raw;
    track->active_clip_id = -1;
    track->move_speed = 0.0f;
    track->turn_speed = 0.0f;
    track->move_delta.x = 0.0f;
    track->move_delta.y = 0.0f;
    track->move_delta.z = 0.0f;
    track->step_speed_bits = 0;
    track->anim_speed_scale = 1.0f;
}

/* 0x00214EC0 */
void EnbPlayerWalkTrack_BindActiveClip(EnbMi2TrackPlayer *out_player, const void *track_owner_raw) {
    const EnbPlayerWalkTrack *track = (const EnbPlayerWalkTrack *)track_owner_raw;
    const EnbMi3Obj *obj0 = (track->anim_ctrl.mi3_player.obj_count > 0) ? track->anim_ctrl.mi3_player.objs : NULL;

    if (obj0 == NULL) {
        out_player->cur_frame = 0.0f;
        out_player->start_frame = 0.0f;
        out_player->end_frame = 0.0f;
        out_player->total_frames = 0;
        out_player->node_index = -1;
        out_player->motion_ptr = NULL;
        out_player->node_track_ptr = NULL;
        out_player->cur_keyframe = NULL;
        out_player->loop_flag = 0;
        return;
    }

    EnbMi2TrackPlayer_Copy(out_player, &obj0->anim_player);
}

/* 0x00214F30 */
s32 EnbPlayerWalkTrack_IsClipFinished(void *track_raw) {
    EnbPlayerWalkTrack *track = (EnbPlayerWalkTrack *)track_raw;
    return EnbAnimCtrl_IsClipFinished(&track->anim_ctrl, track->active_clip_id);
}

/* 0x00214F40 */
void EnbPlayerWalkTrack_EvalEyeOffset(EnbVec4f *out_vec, const void *track_owner_raw) {
    const EnbPlayerWalkTrack *track = (const EnbPlayerWalkTrack *)track_owner_raw;
    const EnbGhostEffectHolderEnvHolder *env =
        (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbVec3f *eye_pos = &track->anim_ctrl.mi3_player.objs[1].pos;
    f32 x_val = eye_pos->x;
    f32 y_val = eye_pos->y;
    f32 z_val = eye_pos->z;
    f32 eye_scale = env->sub_24->eye_scale;
    f32 enable_mask = (gEnbGp_State_63 != 0) ? 1.0f : 0.0f;

    if (gEnbGp_State_63 == 0) {
        y_val += 1.7f;
    }

    out_vec->w = 1.0f;
    out_vec->x = x_val * eye_scale * enable_mask;
    out_vec->y = y_val * eye_scale * enable_mask;
    out_vec->z = z_val * eye_scale * enable_mask;
}

/* 0x00214FD0 */
s32 EnbPlayerWalkTrack_PlayClip(void *track_raw, s32 clip_id, s32 force_restart, f32 anim_scale) {
    EnbPlayerWalkTrack *track = (EnbPlayerWalkTrack *)track_raw;
    track->anim_speed_scale = anim_scale;
    if (force_restart == 0 && clip_id == track->active_clip_id) {
        return 0;
    }
    track->active_clip_id = clip_id;
    EnbAnimCtrl_PlayClip(&track->anim_ctrl, clip_id, 0.0f);
    return 1;
}

/* 0x00215020 */
void EnbPlayerWalkTrack_Step(void *track_raw, f32 dt) {
    EnbPlayerWalkTrack *track = (EnbPlayerWalkTrack *)track_raw;
    f32 prev_move = track->move_speed;
    f32 prev_turn = track->turn_speed;
    EnbMi2TrackPlayer start_pose;
    EnbMi2TrackPlayer end_pose;
    EnbMi3Obj *chan_obj;
    f32 next_move;
    f32 next_turn;
    s32 speeds_same;
    EnbVec3f start_pos;
    EnbVec3f start_rot;
    EnbVec3f start_scale;
    EnbVec3f end_pos;
    EnbVec3f end_rot;
    EnbVec3f end_scale;

    EnbPlayerWalkTrack_BindActiveClip(&start_pose, track);
    EnbMi3Player_UpdateAll(&track->anim_ctrl.mi3_player, 60.0f * (dt * track->anim_speed_scale));

    chan_obj = (track->anim_ctrl.mi3_player.obj_count >= 3)
                   ? &track->anim_ctrl.mi3_player.objs[2]
                   : NULL;
    if (chan_obj == NULL) {
        next_move = 0.0f;
        next_turn = 0.0f;
    } else {
        f32 vals[4];
        vals[3] = 1.0f;
        EnbMi2TrackPlayer_EvalScalarChannel(&chan_obj->anim_player, vals, 0, 0);
        next_move = vals[0];
        next_turn = vals[1];
    }

    track->move_speed = next_move;
    track->turn_speed = next_turn;

    speeds_same = 0;
    if (next_move == prev_move && next_turn == prev_turn) {
        speeds_same = 1;
    }

    if (speeds_same == 0 && next_turn != 0.0f) {
        const EnbGhostEffectHolderEnvHolder *env =
            (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
        f32 amp = env->sub_24->rand_time_scale;
        f32 lo = 1.0f - amp;
        f32 hi = 1.0f + amp;
        s32 rng;
        f32 rand_unit;

        EnbGhostEffectSub_Broadcast(track, (void *)0x5209, 0U, NULL);
        rng = gEnbBss_Buffer_531 * 0x41C64E6D + 0x3039;
        gEnbBss_Buffer_531 = rng;
        rand_unit = (f32)((rng >> 16) & 0x7FFF) * (1.0f / 32768.0f);
        EnbMi3Player_SetGroupTimeScale(&track->anim_ctrl.mi3_player, (u32)-1, lo + (hi - lo) * rand_unit);
    }

    EnbPlayerWalkTrack_BindActiveClip(&end_pose, track);
    start_scale.z = 1.0f;
    end_scale.z = 1.0f;
    EnbMi2TrackPlayer_EvalPose(&start_pose, &start_pos, &start_rot, &start_scale);
    EnbMi2TrackPlayer_EvalPose(&end_pose, &end_pos, &end_rot, &end_scale);

    if (start_pose.cur_frame <= end_pose.cur_frame) {
        f32 total_dist = fabsf(fabsf(end_scale.x) - fabsf(start_scale.x));
        track->move_delta.x = end_pos.x - start_pos.x;
        track->move_delta.y = end_pos.y - start_pos.y;
        track->move_delta.z = end_pos.z - start_pos.z;
        track->move_delta.w = 1.0f;
        if (dt > 0.0f) {
            track->step_speed_bits = 0;
            *(f32 *)(void *)&track->step_speed_bits = total_dist / dt;
            track->move_delta.x /= dt;
            track->move_delta.y /= dt;
            track->move_delta.z /= dt;
        } else {
            track->step_speed_bits = 0;
            track->move_delta.x = 0.0f;
            track->move_delta.y = 0.0f;
            track->move_delta.z = 0.0f;
        }
    } else {
        EnbVec3f loop_end_pos;
        EnbVec3f loop_end_rot;
        EnbVec3f loop_end_scale;
        f32 seg1;
        f32 seg2;
        f32 total_dist;

        loop_end_scale.z = 1.0f;
        EnbMi2TrackPlayer_Seek(&start_pose, start_pose.end_frame);
        EnbMi2TrackPlayer_EvalPoseDirect(&start_pose, &loop_end_pos, &loop_end_rot, &loop_end_scale);

        seg1 = fabsf(fabsf(loop_end_scale.x) - fabsf(start_scale.x));
        seg2 = fabsf(fabsf(end_scale.x) - fabsf(loop_end_scale.x));
        total_dist = seg1 + seg2;

        track->move_delta.x = (loop_end_pos.x - start_pos.x) + end_pos.x;
        track->move_delta.y = (loop_end_pos.y - start_pos.y) + end_pos.y;
        track->move_delta.z = (loop_end_pos.z - start_pos.z) + end_pos.z;
        track->move_delta.w = 1.0f;

        if (dt > 0.0f) {
            *(f32 *)(void *)&track->step_speed_bits = total_dist / dt;
            track->move_delta.x /= dt;
            track->move_delta.y /= dt;
            track->move_delta.z /= dt;
        } else {
            track->step_speed_bits = 0;
            track->move_delta.x = 0.0f;
            track->move_delta.y = 0.0f;
            track->move_delta.z = 0.0f;
        }
    }
}

/* 0x00215450 */
void EnbGhostModelNode_UpdateStandPos(void *node_raw, void *ray_arg_raw) {
    EnbGhostModelNodeWork *node = (EnbGhostModelNodeWork *)node_raw;
    const EnbGhostEffectHolderEnvHolder *env =
        (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostModelWorldRef *world_ref = (const EnbGhostModelWorldRef *)gEnbWorld_ActiveInstance;
    EnbGhostModelTargetObj *old_target;
    EnbGhostModelRayHit ray_hit;
    u32 profile_tok;

    EnbProfileScope_Enter(&profile_tok, 13U);
    old_target = node->stand_target;
    node->stand_target = NULL;
    node->scale_b0 = env->sub_24->stand_scale_b;
    node->scale_b4 = env->sub_24->stand_scale_a;

    EnbGhostDrawRef_Init(&ray_hit, world_ref->ray_world);
    EnbGhostDrawRef_Eval(&ray_hit, (const EnbVec3f *)ray_arg_raw, (const EnbVec4f *)(const void *)&node->stand_pos);

    node->stand_target = ray_hit.hit_target;
    if (old_target != NULL && old_target != node->stand_target) {
        old_target->vtable->on_msg(old_target, (void *)(uptr)0x63, 0x004E0004U, NULL, NULL);
    }

    node->stand_state_c0 = ray_hit.hit_state;
    if (node->stand_target != NULL) {
        u32 tag = (node->stand_target != old_target) ? 0x004E0002U : 0x004E0003U;
        node->stand_target->vtable->on_msg(node->stand_target, (void *)(uptr)0x63, tag, NULL, NULL);
    }

    EnbGhostMatrixNode_TranslateWorld(&node->matrix_node, &ray_hit.hit_delta);
    node->stand_pos.x = node->matrix_node.local_mat.m[3][0];
    node->stand_pos.y = node->matrix_node.local_mat.m[3][1];
    node->stand_pos.z = node->matrix_node.local_mat.m[3][2];
    EnbProfileScope_Exit(&profile_tok, -1);
}

/* 0x002155A0 */
void EnbGhostModelNode_SetVerticalBias(void *node_raw, f32 bias) {
    EnbGhostModelNodeWork *node = (EnbGhostModelNodeWork *)node_raw;
    const EnbGhostEffectHolderEnvHolder *env =
        (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    f32 max_bias = env->sub_24->bias_max;
    const f32 min_bias = *(const f32 *)(const void *)kEnbRoData_Table_867;
    node->vertical_bias_c4 = *EnbMath_ClampF32Ptr(&min_bias, &bias, &max_bias);
}

/* 0x002155F0 */
void EnbGhostModelNode_PlaceAt(void *node_raw, const EnbVec3f *pos, const f32 *yaw_ptr, s32 snap_ground) {
    EnbGhostModelNodeWork *node = (EnbGhostModelNodeWork *)node_raw;
    const EnbGhostEffectHolderEnvHolder *env =
        (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    f32 yaw_val = *yaw_ptr;
    f32 zero_a = 0.0f;
    f32 zero_b = 0.0f;
    f32 rot_y = 0.0f;
    f32 *slot_x;
    f32 *slot_y;
    f32 *slot_z;
    EnbVec3f rot_vec;

    slot_x = EnbPlayerFloatSlot_Set(&zero_a, 0.0f);
    slot_y = EnbFloat_AssignPtr(&rot_y, &yaw_val);
    slot_z = EnbPlayerFloatSlot_Set(&zero_b, 0.0f);
    EnbVec3_SetFromPtrs(&rot_vec, slot_x, slot_y, slot_z);
    EnbGhostActor_BuildTransformMatPair((EnbGhostRenderMatrixPair *)&node->matrix_node, pos, &rot_vec);

    node->vertical_bias_c4 = 0.0f;
    node->stand_pos = *pos;
    node->scale_b4 = env->sub_24->stand_scale_a;
    node->scale_b0 = env->sub_24->stand_scale_b;

    if (snap_ground != 0) {
        EnbVec4f nudge;
        EnbVec4f probe_dir;
        nudge.x = 0.0f;
        nudge.y = -0.1f;
        nudge.z = 0.0f;
        nudge.w = 1.0f;
        EnbGhostMatrixNode_TranslateWorld(&node->matrix_node, (const EnbVec3f *)&nudge);

        node->stand_pos.x += 0.0f;
        node->stand_pos.y += -0.1f;
        node->stand_pos.z += 0.0f;

        probe_dir.x = 0.0f;
        probe_dir.y = 1.0f;
        probe_dir.z = 0.0f;
        probe_dir.w = 1.0f;
        EnbGhostModelNode_UpdateStandPos(node, &probe_dir);
    }
}

/* 0x00215750 */
void *EnbPlayerFloatSlot_Set(void *slot_raw, f32 val) {
    f32 *slot = (f32 *)slot_raw;
    *slot = val;
    return slot;
}

/* 0x00215760 */
void EnbGhostEffectSub_Broadcast(void *sub_raw, void *world_raw, u32 msg_id, void *param_raw) {
    EnbGhostEffectSubList *sub = (EnbGhostEffectSubList *)sub_raw;
    u32 masked_msg = (msg_id & 0xFFFFU) | 0x004E0000U;
    s32 i = 0;

    while (i < sub->count) {
        EnbGhostModelTargetObj *item = (EnbGhostModelTargetObj *)sub->items[i];
        item->vtable->on_msg(item, world_raw, masked_msg, param_raw, NULL);
        i++;
    }
}

/* 0x00215810 */
s32 EnbGhostEffectSub_AppendItem(void *sub_raw, void *item_raw) {
    EnbGhostEffectSubList *sub = (EnbGhostEffectSubList *)sub_raw;
    sub->items[sub->count] = item_raw;
    sub->count++;
    return 1;
}

/* 0x00215840 */
void EnbPlayerTurnLerp_Init(void *dst_raw, const void *src_raw) {
    EnbPlayerTurnLerp *dst = (EnbPlayerTurnLerp *)dst_raw;
    const EnbPlayerTurnPairInput *src = (const EnbPlayerTurnPairInput *)src_raw;
    dst->pitch_cur = src->pitch;
    dst->yaw_cur = src->yaw;
    dst->pitch_target = src->pitch;
    dst->yaw_target = src->yaw;
    dst->delay_timer = 0.0f;
    dst->speed_scale = 1.0f;
}

/* 0x00215870 */
void EnbPlayerTurnLerp_SetTargetWithDelay(void *lerp_raw, const f32 *yaw_ptr, const void *mode_state_raw, f32 delay_dt) {
    EnbPlayerTurnLerp *lerp = (EnbPlayerTurnLerp *)lerp_raw;
    const EnbPlayerTurnModeState *mode_state = (const EnbPlayerTurnModeState *)mode_state_raw;
    const EnbGhostEffectHolderEnvHolder *env =
        (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;

    if (lerp->delay_timer > 0.0f) {
        f32 rem = lerp->delay_timer - delay_dt;
        const f32 min_zero = *(const f32 *)(const void *)kEnbRoData_Table_898;
        lerp->delay_timer = *EnbMath_MaxF32Ptr(&rem, &min_zero);
    } else if (((mode_state->flags_18 >> 6) & 1U) != 0U) {
        lerp->pitch_target = 0.0f;
        lerp->delay_timer = env->sub_24->turn_hold_sec;
        lerp->speed_scale = 1.0f;
    } else if (mode_state->yaw_speed_scale != 0.0f) {
        const EnbGhostEffectHolderEnvSub24 *sub_24 = env->sub_24;
        f32 lo = sub_24->turn_max_rate;
        f32 hi = sub_24->turn_max_step;
        f32 next_pitch = lerp->pitch_target + sub_24->turn_gain * mode_state->yaw_speed_scale * delay_dt;
        lerp->pitch_target = *EnbMath_ClampF32PtrAlt(&lo, &next_pitch, &hi);
        lerp->speed_scale = 1.0f;
    }

    lerp->yaw_target = enb_walk_wrap_angle_pi(*yaw_ptr);
}

/* 0x00215A30 */
void EnbPlayerTurnLerp_SetTarget(void *lerp_raw, const void *src_pair_raw, f32 duration) {
    EnbPlayerTurnLerp *lerp = (EnbPlayerTurnLerp *)lerp_raw;
    const EnbPlayerTurnPairInput *src_pair = (const EnbPlayerTurnPairInput *)src_pair_raw;
    const EnbGhostEffectHolderEnvHolder *env =
        (const EnbGhostEffectHolderEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEffectHolderEnvSub24 *sub_24 = env->sub_24;

    lerp->pitch_target = *EnbMath_ClampF32PtrAlt(&sub_24->turn_max_rate, &src_pair->pitch, &sub_24->turn_max_step);
    lerp->yaw_target = enb_walk_wrap_angle_pi(src_pair->yaw);
    lerp->speed_scale = duration;
}

/* 0x00215B20 */
void EnbPlayerTurnLerp_Step(void *lerp_raw, f32 dt) {
    EnbPlayerTurnLerp *lerp = (EnbPlayerTurnLerp *)lerp_raw;
    f32 dpitch = enb_walk_wrap_angle_pi(lerp->pitch_target - lerp->pitch_cur);
    f32 dyaw = enb_walk_wrap_angle_pi(lerp->yaw_target - lerp->yaw_cur);
    f32 half_dpitch = dpitch * 0.5f;
    f32 half_dyaw = dyaw * 0.5f;
    f32 max_step = (360.0f * kEnbMath_DegToRadF32) * lerp->speed_scale * dt;
    f32 neg_max = -max_step;
    f32 step_pitch = *EnbMath_ClampF32PtrAlt(&neg_max, &half_dpitch, &max_step);
    f32 step_yaw = *EnbMath_ClampF32PtrAlt(&neg_max, &half_dyaw, &max_step);

    lerp->pitch_cur = enb_walk_wrap_angle_pi(lerp->pitch_cur + step_pitch);
    lerp->yaw_cur = enb_walk_wrap_angle_pi(lerp->yaw_cur + step_yaw);
}
