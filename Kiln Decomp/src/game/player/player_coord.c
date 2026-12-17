#include "player/player_coord.h"
#include "player/player_walk_track.h"
#include "player/player_stress_fx.h"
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
extern void *EnbGhostMotionCtrl_Construct(void *ctrl_raw, void *body_raw);
extern void EnbPlayerStress_AddDirect(void *stress_raw, f32 delta);
extern void EnbPlayerHud_DispatchSlotMsg(void *hud_raw, s32 slot_idx, u8 msg_tag, s32 param);

static f32 enb_wrap_angle_pi(f32 angle) {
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

static void enb_coord_reset_locomotion_mode(EnbPlayerCoordWork *coord, const EnbVec3f *pos) {
    const EnbPlayerCoordEnvHolder *env =
        (const EnbPlayerCoordEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    (void)env;
    coord->act_mode_id = 0;
    coord->mode_pos = *pos;
}

/* 0x002135C0 */
void EnbPlayerCoord_AlignFacingA(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerCoordTurnPair target_pair;
    f32 yaw;

    coord->act_state->vtable->align_a(coord->act_state, coord->act_sub);
    yaw = enb_wrap_angle_pi(
        Crt_InternalHelper_763(coord->matrix_node.local_mat.m[2][0], coord->matrix_node.local_mat.m[2][2]));
    target_pair.pitch = 90.0f * kEnbMath_DegToRadF32;
    target_pair.yaw = yaw;
    EnbPlayerTurnLerp_SetTarget(&coord->turn_vtable, &target_pair, 1.0f);
}

/* 0x002136F0 */
void EnbPlayerCoord_OnLadderChecked(void *coord_raw, s32 has_param) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;

    if (has_param == 0) {
        u8 *assert_enabled = (u8 *)(void *)kEnbRoData_Table_888;
        if (*assert_enabled != 0) {
            s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_PlayerCoord_cpp, 0x2FB, kEnbStr_OnNotify_LadderChecked_p);
            *assert_enabled = (u8)(((u32)res & 0xFFU) == 1U);
        }
        return;
    }
    coord->act_state->vtable->notify_ladder(coord->act_state, coord->act_sub);
}

/* 0x00213770 */
void EnbPlayerCoord_AlignFacingB(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const EnbPlayerCoordEnvHolder *env =
        (const EnbPlayerCoordEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    EnbPlayerCoordTurnPair target_pair;
    f32 yaw;

    coord->act_state->vtable->align_b(coord->act_state, coord->act_sub);
    yaw = enb_wrap_angle_pi(
        Crt_InternalHelper_763(coord->matrix_node.local_mat.m[2][0], coord->matrix_node.local_mat.m[2][2]));
    target_pair.pitch = 90.0f * kEnbMath_DegToRadF32;
    target_pair.yaw = yaw;
    EnbPlayerTurnLerp_SetTarget(&coord->turn_vtable, &target_pair, env->breath_cfg->step_yaw_speed);
}

/* 0x002138A0 */
void EnbPlayerCoord_TriggerStepImpact(void *coord_raw, s32 step_height) {
    const EnbPlayerCoordEnvHolder *env =
        (const EnbPlayerCoordEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbPlayerCoordEnvCfg *cfg = env->coord_cfg;
    f32 height_f = (f32)step_height;
    f32 t_clamped;
    s32 rumble_val;
    s32 vol_level;
    const f32 min_clamp = 0.0f;
    const f32 max_clamp = 1.0f;
    f32 norm_t;
    (void)coord_raw;

    if (height_f < cfg->step_height_min) {
        return;
    }
    norm_t = (height_f - cfg->step_height_min) / (cfg->step_height_cap - cfg->step_height_min);
    t_clamped = *EnbMath_ClampF32Ptr(&min_clamp, &norm_t, &max_clamp);

    rumble_val = (s32)((f32)cfg->step_sfx_lo_r + t_clamped * (f32)(cfg->step_sfx_hi_r - cfg->step_sfx_lo_r));
    vol_level = (s32)((f32)cfg->step_sfx_lo_g + t_clamped * (f32)(cfg->step_sfx_hi_g - cfg->step_sfx_lo_g));

    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 2, t_clamped);
    EnbPadReplay_SetRumble(&gEnbPad_SpriteCtrlPtr->pad_input, (u8)((u32)rumble_val & 0xFFU),
                           (f32)vol_level * (1.0f / 72.0f));
}

/* 0x002139E0 */
void EnbPlayerCoord_NotifySlot06(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerHud_DispatchSlotMsg(coord->hud_ptr_b98, 1, 6U, 0);
}

/* 0x00213A00 */
void EnbPlayerCoord_UpdateFacing(void *coord_raw) {
    u8 *assert_enabled = (u8 *)(void *)kEnbRoData_Table_885;
    if (*assert_enabled != 0) {
        s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_PlayerCoord_cpp, 0x2CD,
                                        (const char *)(const void *)kEnbRoData_Table_2421);
        *assert_enabled = (u8)(((u32)res & 0xFFU) == 1U);
    }
    EnbPlayerCoord_AlignFacingA(coord_raw);
}

/* 0x00213A60 */
void EnbPlayerCoord_NotifySlotBase10(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerHud_DispatchSlotMsg(coord->hud_ptr_b98, 0, (u8)(coord->slot_offset_ad0 + 0x0A), 0);
}

/* 0x00213A80 */
void EnbPlayerCoord_NotifySlotBase20(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerHud_DispatchSlotMsg(coord->hud_ptr_b98, 0, (u8)(coord->slot_offset_ad0 + 0x14), 0);
}

/* 0x00213AA0 */
void EnbPlayerCoord_NotifySlot13(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerHud_DispatchSlotMsg(coord->hud_ptr_b98, 0, 13U, 0);
}

/* 0x00213AC0 */
void EnbPlayerCoord_NotifySlotBase10Alt(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerHud_DispatchSlotMsg(coord->hud_ptr_b98, 0, (u8)(coord->slot_offset_ad0 + 0x0A), 0);
}

/* 0x00213AE0 */
void EnbPlayerCoord_AccumVisionStress(void *coord_raw, const void *list_raw, f32 scale) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const EnbPlayerCoordTargetList *list = (const EnbPlayerCoordTargetList *)list_raw;
    s32 i;

    for (i = 0; i < list->count; i++) {
        const EnbPlayerCoordTargetEntry *entry = &list->entries[i];
        f32 power = EnbSceneObj_EvalTargetPower((const EnbSceneObjPowerParams *)(const void *)entry,
                                                &coord->target_box_ab0);
        EnbPlayerStress_Add(coord->stress_ae4, (s32)entry->trigger_flag, scale * power);
    }
}

/* 0x00213B80 */
void EnbPlayerCoord_AddStress(void *coord_raw, f32 delta) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerStress_AddDirect(coord->stress_ae4, delta);
}

/* 0x00213B90 */
void EnbPlayerCoord_ApplyStress(void *coord_raw, s32 force_flag, f32 delta) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerStress_Add(coord->stress_ae4, force_flag, delta);
}

/* 0x00213BA0 */
void EnbPlayerCoord_FaceTargetPoint(void *coord_raw, const void *look_target_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const EnbVec3f *look_target = look_target_raw;
    EnbVec4f eye_origin;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz_dist;
    f32 pitch_to_look;
    f32 yaw_to_look;
    f32 cur_yaw;
    EnbPlayerCoordTurnPair target_pair;
    EnbVec3f stand_pos;

    EnbPlayerCoord_GetViewOrigin(&eye_origin, coord);
    dx = look_target->x - eye_origin.x;
    dy = look_target->y - eye_origin.y;
    dz = look_target->z - eye_origin.z;
    horiz_dist = sqrtf(dx * dx + dz * dz);

    pitch_to_look = enb_wrap_angle_pi(Crt_InternalHelper_763(-dy, horiz_dist));
    yaw_to_look = enb_wrap_angle_pi(Crt_InternalHelper_763(dx, dz));

    stand_pos.x = coord->matrix_node.local_mat.m[3][0];
    stand_pos.y = coord->matrix_node.local_mat.m[3][1];
    stand_pos.z = coord->matrix_node.local_mat.m[3][2];
    EnbGhostModelNode_PlaceAt(&coord->matrix_node, &stand_pos, &yaw_to_look, 0);

    cur_yaw = enb_wrap_angle_pi(
        Crt_InternalHelper_763(coord->matrix_node.local_mat.m[2][0], coord->matrix_node.local_mat.m[2][2]));
    target_pair.pitch = pitch_to_look;
    target_pair.yaw = cur_yaw;
    EnbPlayerTurnLerp_SetTarget(&coord->turn_vtable, &target_pair, 0.2f);
}

/* 0x00213E70 */
void EnbPlayerCoord_SetLocomotionModePos(void *coord_raw, u32 mode_id, const void *pos_raw) {
    const EnbVec3f *pos = pos_raw;
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const s32 *prio_table = (const s32 *)(const void *)kEnbRoData_Table_883;

    if (mode_id >= 12U) {
        u8 *assert_enabled = (u8 *)(void *)kEnbRoData_Table_884;
        if (*assert_enabled != 0) {
            s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_PlayerCoord_cpp, 0x264,
                                            (const char *)(const void *)kEnbRoData_Table_2422, mode_id);
            *assert_enabled = (u8)(((u32)res & 0xFFU) == 1U);
        }
        return;
    }

    if (coord->act_state != NULL) {
        s32 cur_mode = coord->act_state->vtable->get_mode_id(coord->act_state);
        if (cur_mode != coord->act_mode_id && prio_table[mode_id] < prio_table[cur_mode]) {
            return;
        }
    }

    coord->act_mode_id = (s32)mode_id;
    coord->mode_pos = *pos;
}

/* 0x00213F80 */
void EnbPlayerCoord_SetLocomotionMode(void *coord_raw, u32 mode_id) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const s32 *prio_table = (const s32 *)(const void *)kEnbRoData_Table_883;
    const EnbVec3f *default_pos = (const EnbVec3f *)(const void *)gEnbBss_Buffer_536;

    if (mode_id >= 12U) {
        u8 *assert_enabled = (u8 *)(void *)kEnbRoData_Table_884;
        if (*assert_enabled != 0) {
            s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_PlayerCoord_cpp, 0x264,
                                            (const char *)(const void *)kEnbRoData_Table_2422, mode_id);
            *assert_enabled = (u8)(((u32)res & 0xFFU) == 1U);
        }
        return;
    }

    if (coord->act_state != NULL) {
        s32 cur_mode = coord->act_state->vtable->get_mode_id(coord->act_state);
        if (cur_mode != coord->act_mode_id && prio_table[mode_id] < prio_table[cur_mode]) {
            return;
        }
    }

    coord->act_mode_id = (s32)mode_id;
    coord->mode_pos = *default_pos;
}

/* 0x00214080 */
void EnbPlayerCoord_SetTimeScale(void *coord_raw, f32 time_scale) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    if (coord->time_scale_b74 != time_scale && time_scale >= 1.0f) {
        const EnbPlayerCoordEnvHolder *env =
            (const EnbPlayerCoordEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
        coord->time_scale_b74 = time_scale;
        coord->act_sub->vtable->set_time_scale(coord->act_sub, env->breath_cfg->time_scale_param);
    }
}

/* 0x002140E0 */
void EnbPlayerCoord_ResetMotionState(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbGhostMatrixNode_SyncWorld(&coord->matrix_node);
    coord->active_flag = 0;
    coord->target_node_b90 = NULL;
    coord->target_node_flag_b94 = 0;
}

/* 0x00214120 */
void EnbPlayerCoord_BindTargetNode(void *coord_raw, void *target_node) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const u8 *node_bytes = (const u8 *)target_node;
    coord->target_node_b90 = node_bytes;
    coord->target_node_flag_b94 = (u8)((node_bytes[0x4C5C] & 1U) != 0U);
}

/* 0x00214140 */
void EnbPlayerCoord_GetViewOrigin(EnbVec4f *out_pos, void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const EnbPlayerCoordEnvHolder *env =
        (const EnbPlayerCoordEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbPlayerCoordEnvSoundCfg *sound_cfg = env->sound_cfg;
    EnbVec4f eye_offset;
    EnbMat44 rot_mat;
    f32 local_dir[4];
    f32 world_dir[4];
    s32 row;
    f32 wrapped_yaw;

    EnbPlayerCoord_GetEyeOffset(&eye_offset, coord);
    sceVu0UnitMatrix(rot_mat.m);
    sceVu0RotMatrixX(rot_mat.m, rot_mat.m, coord->turn_pitch);
    wrapped_yaw = enb_wrap_angle_pi(coord->turn_yaw);
    sceVu0RotMatrixY(rot_mat.m, rot_mat.m, wrapped_yaw);

    local_dir[0] = eye_offset.x;
    local_dir[1] = 0.0f;
    local_dir[2] = eye_offset.z + sound_cfg->eye_offset_y;
    local_dir[3] = 1.0f;

    for (row = 0; row < 4; row++) {
        world_dir[row] = rot_mat.m[0][row] * local_dir[0] +
                         rot_mat.m[1][row] * local_dir[1] +
                         rot_mat.m[2][row] * local_dir[2] +
                         rot_mat.m[3][row] * local_dir[3];
    }

    out_pos->x = coord->matrix_node.local_mat.m[3][0] + world_dir[0];
    out_pos->y = coord->matrix_node.local_mat.m[3][1] + world_dir[1] - sound_cfg->eye_offset_x + eye_offset.y;
    out_pos->z = coord->matrix_node.local_mat.m[3][2] + world_dir[2];
    out_pos->w = 1.0f;
}

/* 0x00214330 */
void EnbPlayerCoord_GetEyeOffset(EnbVec4f *out_offset, void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbVec4f eye_vec;

    EnbPlayerWalkTrack_EvalEyeOffset(&eye_vec, (const u8 *)coord + 0x10);
    eye_vec.y += coord->eye_y_offset_ad4;
    *out_offset = eye_vec;
    out_offset->w = 1.0f;
}

/* 0x002143A0 */
void EnbPlayerCoord_InitTransform(void *coord_raw, const void *pos_raw, const void *rot_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    const EnbVec3f *pos = pos_raw;
    const EnbVec3f *rot = rot_raw;
    const s32 *prio_table = (const s32 *)(const void *)kEnbRoData_Table_883;
    const EnbVec3f *default_pos = (const EnbVec3f *)(const void *)gEnbBss_Buffer_536;
    EnbPlayerCoordTurnPair init_turn;

    if (coord->act_state != NULL) {
        s32 cur_mode = coord->act_state->vtable->get_mode_id(coord->act_state);
        if (cur_mode == 0 || prio_table[0] >= prio_table[cur_mode]) {
            enb_coord_reset_locomotion_mode(coord, default_pos);
        }
    } else {
        enb_coord_reset_locomotion_mode(coord, default_pos);
    }

    EnbPlayerStress_Reset(coord->stress_ae4);
    EnbAnimCtrl_PlayClipScaled(&coord->anim_ctrl_998, 0, 0.0f);
    coord->state_28 = -1;
    coord->pos_delta_9c4.x = 0.0f;
    coord->pos_delta_9c4.y = 0.0f;
    coord->forward_dir_x = 0;
    coord->forward_dir_y = 0;
    coord->forward_dir_z = 0;
    coord->move_speed_bits = 0;
    coord->scale_9e4 = 1.0f;

    init_turn.pitch = 0.0f * kEnbMath_DegToRadF32;
    init_turn.yaw = rot->x;
    EnbPlayerTurnLerp_Init(&coord->turn_vtable, &init_turn);

    coord->look_dir_b60.x = 0.0f;
    coord->look_dir_b60.y = 0.0f;
    coord->look_dir_b60.z = 0.0f;
    coord->turn_speed_bits = 0;
    EnbGhostModelNode_PlaceAt(&coord->matrix_node, pos, &rot->x, 1);
}

/* 0x00214500 */
void EnbPlayerCoord_Step(void *coord_raw, void *extra_raw, f32 dt) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    EnbPlayerCoordActSub *act_sub = coord->act_sub;
    s32 target_mode;
    f32 rate;

    if (((coord->stress_flags_afc >> 1) & 1U) != 0U) {
        coord->act_state->vtable->align_b(coord->act_state, act_sub);
    } else {
        coord->act_state->vtable->step_idle(coord->act_state, act_sub, extra_raw);
    }

    target_mode = coord->act_state->vtable->get_mode_id(coord->act_state);
    if (coord->act_mode_id != target_mode) {
        coord->act_state->vtable->exit_mode(coord->act_state, act_sub);
        coord->act_state->vtable->destroy(coord->act_state, -1);
        coord->act_state = (EnbPlayerCoordStateObj *)EnbGhostProfile_CreateOrGet(coord->act_mode_id,
                                                                              coord->target_node_flag_b94);
        coord->act_state->vtable->enter(coord->act_state, act_sub, &coord->mode_pos);
    }

    coord->act_state->vtable->step(coord->act_state, act_sub, extra_raw, dt);
    if (coord->act_state->vtable->blocks_turn(coord->act_state) == 0) {
        f32 yaw = enb_wrap_angle_pi(
            Crt_InternalHelper_763(coord->matrix_node.local_mat.m[2][0], coord->matrix_node.local_mat.m[2][2]));
        EnbPlayerTurnLerp_SetTargetWithDelay(&coord->turn_vtable, &yaw, extra_raw, dt);
    }

    EnbPlayerTurnLerp_Step(&coord->turn_vtable, dt);
    rate = coord->act_state->vtable->get_stress_rate(coord->act_state);
    coord->stress_rate_af0 = rate;
    EnbPlayerStress_Step(coord->stress_ae4, dt);
    coord->breath_timer_ae0 -= dt;

    if (((coord->stress_flags_afc >> 1) & 1U) == 0U && coord->breath_timer_ae0 < 0.0f) {
        const EnbPlayerCoordEnvHolder *env =
            (const EnbPlayerCoordEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
        const EnbPlayerCoordEnvCfg *breath_cfg = env->breath_cfg;
        s32 *choice_last = (s32 *)(void *)kEnbRoData_Table_878;
        s32 *snd_ids = (s32 *)(void *)gEnbBss_Buffer_533;
        s32 choice;
        f32 stress_val = *(const f32 *)(const void *)coord->stress_ae4;
        f32 denom = (f32)(breath_cfg->stress_hi - breath_cfg->stress_lo);
        f32 t_norm = (stress_val - (f32)breath_cfg->stress_lo) / denom;
        const f32 zero_f = 0.0f;
        const f32 one_f = 1.0f;
        f32 t_vol;
        f32 t_rate;
        f32 base_time;
        s32 rng;
        f32 jitter_unit;
        f32 jitter;

        if (gEnbBss_Buffer_532 == 0) {
            snd_ids[0] = 12;
            gEnbBss_Buffer_534 = 11;
            gEnbBss_Buffer_532 = 1;
        }

        choice = SCE__rand() & 1;
        if (choice == *choice_last) {
            gEnbBss_Buffer_535++;
            if (gEnbBss_Buffer_535 >= 3) {
                gEnbBss_Buffer_535 = 0;
                choice = 1 - *choice_last;
            }
        } else {
            gEnbBss_Buffer_535 = 0;
        }
        *choice_last = choice;

        t_vol = *EnbMath_ClampF32Ptr(&zero_f, &t_norm, &one_f);
        if (t_vol > 0.0f) {
            f32 vol_min = breath_cfg->breath_vol_min;
            s32 snd_id = (choice == 0) ? snd_ids[0] : gEnbBss_Buffer_534;
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, snd_id, vol_min + t_vol * (1.0f - vol_min));
        }

        t_norm = (stress_val - (f32)breath_cfg->stress_lo) / denom;
        t_rate = *EnbMath_ClampF32Ptr(&zero_f, &t_norm, &one_f);
        base_time = breath_cfg->breath_min_sec +
                    (1.0f - t_rate) * (breath_cfg->breath_max_sec - breath_cfg->breath_min_sec);
        coord->breath_timer_ae0 = base_time;

        rng = gEnbBss_Buffer_531 * 0x41C64E6D + 0x3039;
        gEnbBss_Buffer_531 = rng;
        jitter_unit = (f32)((rng >> 16) & 0x7FFF) * (1.0f / 32768.0f);
        jitter = -breath_cfg->breath_jitter_amp + (2.0f * breath_cfg->breath_jitter_amp) * jitter_unit;
        coord->breath_timer_ae0 = base_time + base_time * jitter;
    }
}

/* 0x00214AF0 */
s32 EnbPlayerCoord_Construct(void *coord_raw) {
    EnbPlayerCoordWork *coord = (EnbPlayerCoordWork *)coord_raw;
    char path_buf[0x108];
    void *scope_walk;
    void *scope_mdl;
    void *act_sub;

    EnbGhostEffectHolder_Cleanup(coord);
    EnbMemTracker_TagPtr(&scope_walk, (const char *)(const void *)kEnbRoData_Table_2423);
    EnbPathStatic_Format(path_buf, 1, kEnbStr_char_cha_c_c001_walkmode);
    EnbAnimCtrl_Release(&coord->anim_ctrl_998);
    coord->model_sub_2c.vtable->release_model(&coord->model_sub_2c);
    coord->state_28 = -1;
    coord->pos_delta_9c4.x = 0.0f;
    coord->pos_delta_9c4.y = 0.0f;
    coord->forward_dir_x = 0;
    coord->forward_dir_y = 0;
    coord->forward_dir_z = 0;
    coord->move_speed_bits = 0;
    coord->scale_9e4 = 1.0f;

    EnbMemTracker_TagPtr(&scope_mdl, kEnbStr_MDL_File);
    coord->model_sub_2c.vtable->load_model(&coord->model_sub_2c, path_buf);
    EnbMemTracker_DetachScope(&scope_mdl, -1);

    EnbAnimCtrl_InitOwned(&coord->anim_ctrl_998, (EnbMi2AniFile *)(void *)coord->ani_file_74);
    EnbGhostEffectSub_AppendItem(&coord->effect_vtable, coord);
    EnbGhostU32Buf_Append(&coord->sub_list_vtable, coord);
    EnbMemTracker_DetachScope(&scope_walk, -1);

    act_sub = EnbMemoryArena_OpNewArray(0x34U, kEnbStr_CPlayerActManipulator);
    if (act_sub != NULL) {
        act_sub = EnbGhostMotionCtrl_Construct(act_sub, coord);
    }
    coord->act_sub = (EnbPlayerCoordActSub *)act_sub;
    EnbGhostU32Buf_Append(&coord->act_sub->sub_vtable_08, coord);
    return 1;
}
