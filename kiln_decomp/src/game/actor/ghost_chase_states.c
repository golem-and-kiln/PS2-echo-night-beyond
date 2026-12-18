#include "actor/ghost_chase_states.h"
#include "actor/ghost_ai_step_states.h"
#include "actor/ghost_motion_steering.h"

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

#include <string.h>

extern void EnbGhostModelNode_PlayClip(void *node_raw, s32 clip_id, s32 force_restart, f32 blend_speed);
extern void EnbPadVec_NormalizeXz(void *out_vec_raw, const void *src_vec_raw);
extern void EnbPlayerSubsysGroup_Broadcast(void *group_raw, u32 target_id, u32 msg_id, void *param_raw);
extern void EnbPlayerCoord_SetLocomotionMode(void *coord_raw, u32 mode_id);
extern s32 EnbPlayerWalkTrack_PlayClip(void *track_raw, s32 clip_id, s32 force_restart, f32 anim_scale);
extern void EnbGhostModelNode_SetVerticalBias(void *node_raw, f32 bias);
extern void *EnbGhostMotionProfile_Create(void *factory_raw, s32 mode_id);

static inline f32 enb_ghost_chase_u32_to_f32(u32 bits) {
    f32 out = 0.0f;
    memcpy(&out, &bits, sizeof(out));
    return out;
}

static inline f32 enb_ghost_chase_absf(f32 val) {
    return (val < 0.0f) ? -val : val;
}

/* 0x00210F20 */
void EnbGhostChase_BeginVertical(void *state_raw, void *ctrl_raw, const void *desc_raw) {
    EnbGhostPounceStepState *state = state_raw;
    const EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostChaseInitDesc *desc = desc_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    f32 stride_y = env_view->params_24->step_stride_y_110;
    s32 raw_steps;
    s32 clamped_turn;
    s32 zero_val = 0;

    state->anchor_mat_04 = desc->target_mat;
    raw_steps = (s32)((0.9f + desc->duration / stride_y) - 1.0f);
    state->step_idx_08 = *EnbMath_MaxS32Ptr((const s32 *)kEnbRoData_Table_858, &raw_steps);
    state->turn_count_0c = 0;
    {
        f32 half_weight = 0.5f * desc->weight;
        memcpy(&state->turn_count_0c, &half_weight, sizeof(half_weight));
    }
    state->substep_18 = 0;
    state->timer_1c = 0.0f;

    raw_steps = (s32)((state->anchor_mat_04->m[3][1] - ctrl->body_04->matrix_node_a10.local_mat.m[3][1]) / stride_y);
    clamped_turn = *EnbMath_ClampS32Ptr((const s32 *)kEnbRoData_Table_866, &zero_val, &state->step_idx_08);
    if (raw_steps != 0) {
        clamped_turn = *EnbMath_ClampS32Ptr((const s32 *)kEnbRoData_Table_866, &raw_steps, &state->step_idx_08);
    }
    state->counter_10 = clamped_turn;
    state->mode_14 = (clamped_turn == 0) ? 0 : 1;
}

/* 0x00211050 */
void EnbGhostChase_StepApproach(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt) {
    EnbGhostChaseState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;
    const EnbGhostSteerQuery *query = query_raw;

    if (state->velocity_val_08 < 0.0f) {
        f32 neg_min;
        f32 raw_ratio;
        f32 clamped_ratio;
        f32 min_zero = enb_ghost_chase_u32_to_f32(kEnbRoData_Table_856[0]);
        f32 max_one = enb_ghost_chase_u32_to_f32(kEnbRoData_Table_857[0]);

        state->velocity_val_08 -= dt * params->approach_accel_b0;
        neg_min = -params->approach_min_speed_b4;
        state->velocity_val_08 = *EnbMath_MaxF32Ptr(&state->velocity_val_08, &neg_min);

        raw_ratio = state->elapsed_04 / params->approach_blend_dur_a8;
        clamped_ratio = *EnbMath_ClampF32Ptr(&min_zero, &raw_ratio, &max_one);
        if (clamped_ratio < 1.0f ||
            (query->dir_x_00 == 0.0f && query->dir_z_08 == 0.0f && query->turn_10 == 0.0f)) {
            EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_831[0], 0, 1.0f);
            EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_832[0], 0, 1.0f);
        } else {
            EnbVec4f norm_dir;
            EnbVec3f in_dir;

            in_dir.x = query->dir_x_00;
            in_dir.y = query->dir_y_04;
            in_dir.z = query->dir_z_08;
            EnbPadVec_NormalizeXz(&norm_dir, &in_dir);
            {
                EnbVec3f dir3;
                dir3.x = norm_dir.x;
                dir3.y = norm_dir.y;
                dir3.z = norm_dir.z;
                EnbGhostMotion_SelectTurnClip(ctrl, &dir3, 0, 1.0f);
            }
        }

        {
            EnbVec3f aim_dir;
            aim_dir.x = query->dir_x_00;
            aim_dir.y = query->dir_y_04;
            aim_dir.z = query->dir_z_08;
            EnbGhostMotion_ApplyAimedSpeed(ctrl, &aim_dir, 1.0f - clamped_ratio);
        }
        if (query->turn_10 == 0.0f) {
            *ctrl->speed_30 *= 0.5f;
        } else {
            *ctrl->speed_30 = (params->turn_rate_0c * query->turn_10) * clamped_ratio * ctrl->body_04->speed_scale_b74;
        }
    } else {
        state->velocity_val_08 -= dt * params->decel_rate_ac;
        *ctrl->speed_30 *= 0.5f;
        ctrl->vel_2c->x *= 0.3f;
        ctrl->vel_2c->z *= 0.3f;
    }

    state->elapsed_04 += state->velocity_val_08 * dt;
    if (state->velocity_val_08 < 0.0f && state->elapsed_04 < 0.0f) {
        state->elapsed_04 = 0.0f;
        state->velocity_val_08 = 0.0f;
        ctrl->vtable->slot_08(ctrl);
    }
    EnbGhostModelNode_SetVerticalBias(&ctrl->body_04->matrix_node_a10, state->elapsed_04);
    EnbGhostCtrl_StepSteering(ctrl, state, dt);
}

/* 0x002113E0 */
void EnbGhostChase_BeginApproach(void *state_raw, void *ctrl_raw, const void *query_raw) {
    EnbGhostChaseState *state = state_raw;
    const EnbGhostSteerQuery *query = query_raw;

    (void)ctrl_raw;
    state->elapsed_04 = 0.0f;
    state->velocity_val_08 = query->dir_x_00;
}

/* 0x002113F0 */
void EnbGhostChase_DispatchAlert(void *unused_raw, void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;
    f32 abs_vy;

    (void)unused_raw;
    abs_vy = enb_ghost_chase_absf(ctrl->vel_2c->y);
    EnbPlayerSubsysGroup_Broadcast(&ctrl->event_src_08, 0x5208, 1U, 0);

    if (abs_vy > params->alert_high_a4) {
        ctrl->vtable->slot_28(ctrl);
    } else if (abs_vy > params->alert_low_a0) {
        ctrl->vtable->slot_1c(ctrl, abs_vy);
    } else {
        ctrl->vtable->slot_08(ctrl);
    }
}

/* 0x002114D0 */
void EnbGhostChase_DispatchSlot08(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbPlayerCoord_SetLocomotionMode(ctrl->body_04, 8U);
}

/* 0x002114E0 */
void EnbGhostChase_StepFadeIn(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostEvalStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;

    EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_839[0], 0, 1.0f);
    EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_840[0], 0, 1.0f);
    ctrl->vel_2c->x *= 0.3f;
    ctrl->vel_2c->z *= 0.3f;
    *ctrl->speed_30 *= 0.5f;
    EnbGhostCtrl_StepSteering(ctrl, state, dt);

    state->timer_04 += dt;
    if (state->timer_04 >= env_view->params_74->fade_timeout_98) {
        EnbPlayerSubsysGroup_Broadcast(&ctrl->event_src_08, 0x5208, 3U, 0);
    }
}

/* 0x002115F0 */
void EnbGhostChase_ResetTimer(void *state_raw) {
    EnbGhostEvalStepState *state = state_raw;

    state->timer_04 = 0.0f;
}

/* 0x00211600 */
void EnbGhostChase_StepHover(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostSteerQuery *query = query_raw;
    f32 blend = env_view->params_74->hover_blend_24;

    EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_837[0], 0, blend);
    EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_838[0], 0, blend);
    EnbGhostMotion_SteerWithMoveSpeed(ctrl, query);
    if (query->turn_10 == 0.0f) {
        *ctrl->speed_30 *= 0.5f;
    } else {
        *ctrl->speed_30 = env_view->params_24->turn_rate_0c * query->turn_10 * ctrl->body_04->speed_scale_b74;
    }
    EnbGhostCtrl_StepSteering(ctrl, state_raw, dt);
}

/* 0x00211770 */
void EnbGhostChase_StepTurn(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostSteerQuery *query = query_raw;
    EnbVec4f norm_dir;
    EnbVec3f in_dir;
    EnbVec3f dir3;

    in_dir.x = query->dir_x_00;
    in_dir.y = query->dir_y_04;
    in_dir.z = query->dir_z_08;
    EnbPadVec_NormalizeXz(&norm_dir, &in_dir);
    dir3.x = norm_dir.x;
    dir3.y = norm_dir.y;
    dir3.z = norm_dir.z;

    EnbGhostMotion_SelectTurnClip(ctrl, &dir3, 0, 1.0f);
    EnbGhostMotion_ApplyAimedSpeed(ctrl, &in_dir, 1.0f);
    if (query->turn_10 == 0.0f) {
        *ctrl->speed_30 *= 0.5f;
    } else {
        *ctrl->speed_30 = env_view->params_24->turn_rate_0c * query->turn_10 * ctrl->body_04->speed_scale_b74;
    }
    EnbGhostCtrl_StepSteering(ctrl, state_raw, dt);
}

/* 0x002118C0 */
void EnbGhostChase_StepGlide(void *state_raw, void *ctrl_raw, const void *query_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostSteerQuery *query = query_raw;

    EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_833[0], 0, 1.0f);
    EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_834[0], 0, 1.0f);
    ctrl->vel_2c->x *= 0.3f;
    ctrl->vel_2c->z *= 0.3f;
    if (query->turn_10 == 0.0f) {
        *ctrl->speed_30 *= 0.5f;
    } else {
        *ctrl->speed_30 = env_view->params_24->turn_rate_0c * query->turn_10 * ctrl->body_04->speed_scale_b74;
    }
    EnbGhostCtrl_StepSteering(ctrl, state_raw, dt);
}

/* 0x00211A40 */
void EnbGhostChase_StepIdle(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_831[0], 0, 1.0f);
    EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_832[0], 0, 1.0f);
    ctrl->vel_2c->x *= 0.3f;
    ctrl->vel_2c->z *= 0.3f;
    *ctrl->speed_30 *= 0.5f;
    EnbGhostCtrl_StepSteering(ctrl, state_raw, dt);
}

/* 0x00211B10 */
void *EnbGhostProfile_CreateOrGet(s32 mode_id, s32 mode_flag) {
    if (mode_flag != 0) {
        if (gEnbBss_Buffer_520 == 0) {
            EnbBaseSceneObject *obj = (EnbBaseSceneObject *)gEnbBss_Buffer_522;
            obj->vtable_address = gEnbData_Table_550;
            Crt_InternalHelper_103(gEnbBss_Buffer_522, EnbGhostProfileA_Destroy, gEnbBss_Buffer_521);
            gEnbBss_Buffer_520 = 1;
        }
        return EnbGhostMotionProfile_Create(gEnbBss_Buffer_522, mode_id);
    }

    if (gEnbBss_Buffer_517 == 0) {
        EnbBaseSceneObject *obj = (EnbBaseSceneObject *)gEnbBss_Buffer_519;
        obj->vtable_address = gEnbData_Table_551;
        Crt_InternalHelper_103(gEnbBss_Buffer_519, EnbGhostProfileB_Destroy, gEnbBss_Buffer_518);
        gEnbBss_Buffer_517 = 1;
    }
    return EnbGhostMotionProfile_Create(gEnbBss_Buffer_519, mode_id);
}

/* 0x00211BF0 */
void *EnbGhostProfileB_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *self = self_raw;

    if (self != NULL) {
        self->vtable_address = gEnbData_Table_551;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self);
        }
    }
    return self;
}

/* 0x00211C40 */
void *EnbGhostProfileA_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *self = self_raw;

    if (self != NULL) {
        self->vtable_address = gEnbData_Table_550;
        self->vtable_address = gEnbData_Table_551;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self);
        }
    }
    return self;
}

/* 0x00211CA0 */
void EnbGhostChase_DispatchSteerSlots(void *self_raw, void *ctrl_raw, const void *query_raw) {
    EnbGhostPounceStepState *state = self_raw;
    const EnbGhostSteerQuery *query = query_raw;
    f32 move_bit_weight;

    if (query->dir_x_00 == 0.0f && query->dir_z_08 == 0.0f) {
        if (query->turn_10 == 0.0f) {
            state->vtable->slot_38(state, ctrl_raw, query);
        } else {
            state->vtable->slot_3c(state, ctrl_raw, query);
        }
        return;
    }

    move_bit_weight = (((query->flags_18 >> 1) & 1U) != 0U) ? 1.0f : 0.0f;
    if (move_bit_weight > 0.0f) {
        state->vtable->slot_44(state, ctrl_raw, query);
    } else {
        state->vtable->slot_40(state, ctrl_raw, query);
    }
}

/* 0x00211DB0 */
void *EnbGhostChase_GetTypeDesc(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbStr_Text_31;
}
