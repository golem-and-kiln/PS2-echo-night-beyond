#include "actor/ghost_motion_steering.h"
#include "actor/ghost_ai_step_states.h"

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

extern void EnbGhostModelNode_PlayClip(void *node_raw, s32 clip_id, s32 force_restart, f32 blend_speed);
extern void EnbPadVec_ScaleMoveInput(void *out_vec_raw, const void *src_vec_raw);
extern void EnbPadVec_NormalizeXz(void *out_vec_raw, const void *src_vec_raw);
extern void EnbPlayerCoord_SetLocomotionModePos(void *coord_raw, u32 mode_id, const void *pos_raw);
extern s32 EnbPlayerWalkTrack_PlayClip(void *track_raw, s32 clip_id, s32 force_restart, f32 anim_scale);
extern void EnbPlayerWalkTrack_Step(void *track_raw, f32 dt);
extern void EnbGhostModelNode_UpdateStandPos(void *node_raw, void *ray_arg_raw);
extern void EnbGhostModelNode_SetVerticalBias(void *node_raw, f32 bias);

static f32 enb_ghost_wrap_angle_rad(f32 angle) {
    s32 turns = (s32)(angle / kEnbMath_TwoPiF32);
    f32 wrapped = angle - (kEnbMath_TwoPiF32 * (f32)turns);

    if (wrapped > kEnbMath_PiF32) {
        wrapped -= kEnbMath_TwoPiF32;
    } else if (wrapped < -kEnbMath_PiF32) {
        wrapped += kEnbMath_TwoPiF32;
    }
    return wrapped;
}

static void enb_ghost_transform_dir(EnbVec4f *out, const EnbMat44 *mat, const EnbVec4f *dir) {
    out->x = mat->m[0][0] * dir->x + mat->m[1][0] * dir->y + mat->m[2][0] * dir->z + mat->m[3][0] * dir->w;
    out->y = mat->m[0][1] * dir->x + mat->m[1][1] * dir->y + mat->m[2][1] * dir->z + mat->m[3][1] * dir->w;
    out->z = mat->m[0][2] * dir->x + mat->m[1][2] * dir->y + mat->m[2][2] * dir->z + mat->m[3][2] * dir->w;
    out->w = mat->m[0][3] * dir->x + mat->m[1][3] * dir->y + mat->m[2][3] * dir->z + mat->m[3][3] * dir->w;
}

/* 0x00211DC0 */
void EnbGhostMotion_StepSprint(void *ctrl_raw, const void *steer_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostSteerQuery *steer = steer_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;
    EnbVec4f scaled;
    EnbVec4f local_dir;
    EnbVec4f world_dir;

    EnbPadVec_ScaleMoveInput(&scaled, steer_raw);
    local_dir.x = scaled.x;
    local_dir.y = scaled.y;
    local_dir.z = scaled.z;
    local_dir.w = 0.0f;

    enb_ghost_transform_dir(&world_dir, &ctrl->body_04->matrix_node_a10.local_mat, &local_dir);

    ctrl->vel_2c->x = world_dir.x * 10.0f;
    ctrl->vel_2c->y = world_dir.y * 10.0f;
    ctrl->vel_2c->z = world_dir.z * 10.0f;
    ctrl->vel_2c->w = 1.0f;

    ctrl->vel_2c->y -= dt * params->gravity_default_9c;
    if (steer->turn_10 == 0.0f) {
        *ctrl->speed_30 *= 0.5f;
    } else {
        *ctrl->speed_30 = params->turn_rate_0c * steer->turn_10 * ctrl->body_04->speed_scale_b74;
    }
}

/* 0x00211F70 */
void EnbGhostMotion_TransformLocalDir(EnbVec4f *out_dir, const void *ctrl_raw, const EnbVec3f *input_vec) {
    const EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;
    EnbVec4f local_dir;
    EnbVec4f world_dir;
    f32 z_scale;

    z_scale = (input_vec->z <= 0.0f) ? params->z_back_scale_04 : 1.0f;
    local_dir.x = input_vec->x * params->x_side_scale_08;
    local_dir.y = input_vec->y;
    local_dir.z = input_vec->z * z_scale;
    local_dir.w = 0.0f;

    enb_ghost_transform_dir(&world_dir, &ctrl->body_04->matrix_node_a10.local_mat, &local_dir);

    out_dir->x = world_dir.x;
    out_dir->y = world_dir.y;
    out_dir->z = world_dir.z;
    out_dir->w = 1.0f;
}

/* 0x00212050 */
void EnbGhostMotion_IntegrateFreeMove(void *ctrl_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbGhostActorBody *body = ctrl->body_04;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;
    f32 turn_angle = (*ctrl->speed_30) * dt;
    EnbVec3f world_delta;
    f32 gravity;

    EnbGhostMatrixNode_RotateY(&body->matrix_node_a10, &turn_angle);

    world_delta.x = ctrl->vel_2c->x * dt;
    world_delta.y = ctrl->vel_2c->y * dt;
    world_delta.z = ctrl->vel_2c->z * dt;
    EnbGhostMatrixNode_TranslateWorld(&body->matrix_node_a10, &world_delta);

    body->accel_b80.x = 0.0f;
    body->accel_b80.y = 0.0f;
    body->accel_b80.z = 0.0f;

    gravity = (body->mode_flag_b94 != 0U) ? params->gravity_alt_c0 : params->gravity_default_9c;
    ctrl->vel_2c->y += dt * gravity;
    EnbPlayerWalkTrack_Step(body->sub_model_10, dt);
}

/* 0x00212180 */
void EnbGhostCtrl_StepSteering(void *ctrl_raw, void *state_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbGhostPounceStepState *state = state_raw;
    EnbGhostActorBody *body = ctrl->body_04;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;
    f32 gravity;
    f32 turn_angle;
    EnbVec4f draw_delta;

    if (body->active_flag_aa0 != 0 && ctrl->vel_2c->y >= 0.0f) {
        f32 vx = ctrl->vel_2c->x;
        f32 vz = ctrl->vel_2c->z;
        f32 xz_speed = sqrtf(vx * vx + vz * vz);
        f32 scaled_speed = 1.5f * xz_speed;
        f32 min_bump = 1.0f;
        const f32 *bumped;

        memcpy(&min_bump, kEnbRoData_Table_855, sizeof(min_bump));
        bumped = EnbMath_MaxF32Ptr(&min_bump, &scaled_speed);
        ctrl->vel_2c->y += *bumped;
    }

    gravity = (body->mode_flag_b94 != 0U) ? params->gravity_alt_c0 : params->gravity_default_9c;
    ctrl->vel_2c->y += dt * gravity;

    turn_angle = (*ctrl->speed_30) * dt;
    EnbGhostMatrixNode_RotateY(&body->matrix_node_a10, &turn_angle);

    draw_delta.x = (ctrl->vel_2c->x + body->accel_b80.x) * dt;
    draw_delta.y = (ctrl->vel_2c->y + body->accel_b80.y) * dt;
    draw_delta.z = (ctrl->vel_2c->z + body->accel_b80.z) * dt;
    draw_delta.w = 1.0f;
    EnbGhostModelNode_UpdateStandPos(&body->matrix_node_a10, &draw_delta);

    body->accel_b80.x = 0.0f;
    body->accel_b80.y = 0.0f;
    body->accel_b80.z = 0.0f;
    EnbPlayerWalkTrack_Step(body->sub_model_10, dt);

    if (state != NULL) {
        if (body->active_flag_aa0 != 0) {
            state->vtable->slot_54(state, ctrl);
            ctrl->vel_2c->y = 0.0f;
        } else {
            state->vtable->slot_50(state, ctrl);
        }
    }
}

/* 0x00212390 */
void EnbGhostChase_InvokeCtrlSlot18(void *self_raw, void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    (void)self_raw;
    ctrl->vtable->slot_18(ctrl);
}

/* 0x002123B0 */
void EnbGhostChase_NoOpSlot19(void *self_raw) {
    (void)self_raw;
}

/* 0x002123C0 */
void EnbGhostMotion_SyncTurnParam(void *ctrl_raw, f32 param) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbGhostModelNode_SetVerticalBias(&ctrl->body_04->matrix_node_a10, param);
}

/* 0x002123D0 */
void EnbGhostMotion_SelectTurnClip(void *ctrl_raw, const EnbVec3f *dir, s32 force_restart, f32 blend_time) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    f32 raw_yaw;
    f32 wrapped_yaw;
    f32 quad_step;
    f32 half_step;
    f32 sector_f;
    u32 sector_idx;
    u32 table_offset;

    raw_yaw = Crt_InternalHelper_763(dir->x, dir->z);
    wrapped_yaw = enb_ghost_wrap_angle_rad(raw_yaw);

    quad_step = 90.0f * kEnbMath_DegToRadF32;
    half_step = 45.0f * kEnbMath_DegToRadF32;
    sector_f = ((wrapped_yaw + half_step) / quad_step) + 4.0f;
    sector_idx = (u32)(s32)sector_f & 3U;
    table_offset = sector_idx * 2U;

    EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_835[table_offset], 0, blend_time);
    EnbPlayerWalkTrack_PlayClip(
        ctrl->body_04->sub_model_10,
        (s32)kEnbRoData_Table_836[table_offset],
        force_restart,
        blend_time);
}

/* 0x002125D0 */
void EnbGhostMotion_PlayTableClip(void *ctrl_raw, s32 index, s32 force_restart, f32 blend_time) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    s32 word_idx = index * 2;

    EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_831[word_idx], 0, blend_time);
    EnbPlayerWalkTrack_PlayClip(
        ctrl->body_04->sub_model_10,
        (s32)kEnbRoData_Table_832[word_idx],
        force_restart,
        blend_time);
}

/* 0x00212660 */
void EnbGhostCtrl_StepAnimMove(void *ctrl_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbGhostActorBody *body = ctrl->body_04;
    EnbVec4f local_fwd;
    EnbVec4f world_fwd;
    EnbVec3f world_delta;

    body->accel_b80.x = 0.0f;
    body->accel_b80.y = 0.0f;
    body->accel_b80.z = 0.0f;
    EnbPlayerWalkTrack_Step(body->sub_model_10, dt);

    body->local_vel_b60.x = 0.0f;
    body->local_vel_b60.y = 0.0f;
    body->local_vel_b60.z = 0.0f;

    local_fwd.x = body->forward_dir_9d0.x;
    local_fwd.y = body->forward_dir_9d0.y;
    local_fwd.z = body->forward_dir_9d0.z;
    local_fwd.w = 0.0f;
    enb_ghost_transform_dir(&world_fwd, &body->matrix_node_a10.local_mat, &local_fwd);

    world_delta.x = world_fwd.x * dt;
    world_delta.y = world_fwd.y * dt;
    world_delta.z = world_fwd.z * dt;
    EnbGhostMatrixNode_TranslateWorld(&body->matrix_node_a10, &world_delta);
}

/* 0x00212750 */
void EnbGhostMotion_DecelerateXZ(void *ctrl_raw, f32 dt) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    f32 vx = ctrl->vel_2c->x;
    f32 vz = ctrl->vel_2c->z;
    f32 speed = sqrtf(vx * vx + vz * vz);
    f32 next_speed = speed - dt * env_view->params_24->stop_decel_f4;

    if (next_speed < 0.0f) {
        ctrl->vel_2c->x = 0.0f;
        ctrl->vel_2c->z = 0.0f;
    } else {
        f32 scale = next_speed / speed;
        ctrl->vel_2c->x *= scale;
        ctrl->vel_2c->z *= scale;
    }
}

/* 0x002127E0 */
void EnbGhostMotion_AccelerateClampedXZ(void *ctrl_raw, const EnbVec3f *dir, f32 dt, f32 accel, f32 max_speed) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbVec4f norm_dir;
    EnbVec4f world_dir;
    EnbVec3f norm3;
    f32 step_gain = accel * dt;
    f32 vx;
    f32 vz;
    f32 speed;

    EnbPadVec_NormalizeXz(&norm_dir, dir);
    norm3.x = norm_dir.x;
    norm3.y = norm_dir.y;
    norm3.z = norm_dir.z;
    EnbGhostMotion_TransformLocalDir(&world_dir, ctrl, &norm3);

    ctrl->vel_2c->x += world_dir.x * step_gain;
    ctrl->vel_2c->z += world_dir.z * step_gain;

    vx = ctrl->vel_2c->x;
    vz = ctrl->vel_2c->z;
    speed = sqrtf(vx * vx + vz * vz);
    if (speed > max_speed) {
        f32 clamp_scale = max_speed / speed;
        ctrl->vel_2c->x *= clamp_scale;
        ctrl->vel_2c->z *= clamp_scale;
    }
}

/* 0x002128D0 */
void EnbGhostMotion_UpdateYawSpeed(void *ctrl_raw, const void *query_raw, f32 scale) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostSteerQuery *query = query_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;

    if (query->turn_10 == 0.0f) {
        *ctrl->speed_30 *= 1.0f - (0.5f * params->yaw_damp_c4);
    } else {
        *ctrl->speed_30 = (params->turn_rate_0c * params->yaw_damp_c4) * query->turn_10 * scale;
    }
}

/* 0x002129B0 */
void EnbGhostMotion_SetWalkVelocity(void *ctrl_raw, const EnbVec3f *dir, f32 unused_dt, f32 speed_scale) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbVec4f norm_dir;
    EnbVec4f world_dir;
    EnbVec3f norm3;
    f32 speed;

    (void)unused_dt;
    EnbPadVec_NormalizeXz(&norm_dir, dir);
    norm3.x = norm_dir.x;
    norm3.y = norm_dir.y;
    norm3.z = norm_dir.z;
    EnbGhostMotion_TransformLocalDir(&world_dir, ctrl, &norm3);

    speed = speed_scale * ctrl->body_04->move_speed_9e0;
    ctrl->vel_2c->x = world_dir.x * speed;
    ctrl->vel_2c->z = world_dir.z * speed;
}

/* 0x00212A20 */
void EnbGhostMotion_DampTurnSpeed(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    *ctrl->speed_30 *= 0.5f;
}

/* 0x00212A40 */
void EnbGhostMotion_DampVelocityXZ(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    ctrl->vel_2c->x *= 0.3f;
    ctrl->vel_2c->z *= 0.3f;
}

/* 0x00212A70 */
void EnbGhostMotion_SteerWithMoveSpeed(void *ctrl_raw, const void *query_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostSteerQuery *query = query_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    EnbVec4f norm_dir;
    EnbVec4f world_dir;
    EnbVec3f in_dir;
    EnbVec3f norm3;
    f32 bit_weight;
    f32 speed;

    in_dir.x = query->dir_x_00;
    in_dir.y = query->dir_y_04;
    in_dir.z = query->dir_z_08;
    EnbPadVec_NormalizeXz(&norm_dir, &in_dir);
    norm3.x = norm_dir.x;
    norm3.y = norm_dir.y;
    norm3.z = norm_dir.z;
    EnbGhostMotion_TransformLocalDir(&world_dir, ctrl, &norm3);

    bit_weight = (((query->flags_18 >> 1) & 1U) != 0U) ? 1.0f : 0.0f;
    speed = ctrl->body_04->speed_scale_b74 * (env_view->params_74->hover_speed_mult_20 * (ctrl->body_04->move_speed_9e0 * bit_weight));
    ctrl->vel_2c->x = world_dir.x * speed;
    ctrl->vel_2c->z = world_dir.z * speed;
}

/* 0x00212B30 */
void EnbGhostMotion_ApplyAimedSpeed(void *ctrl_raw, const EnbVec3f *dir, f32 unused_weight) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbVec4f norm_dir;
    EnbVec4f world_dir;
    EnbVec3f norm3;
    f32 speed;

    (void)unused_weight;
    EnbPadVec_NormalizeXz(&norm_dir, dir);
    norm3.x = norm_dir.x;
    norm3.y = norm_dir.y;
    norm3.z = norm_dir.z;
    EnbGhostMotion_TransformLocalDir(&world_dir, ctrl, &norm3);

    speed = ctrl->body_04->speed_scale_b74 * ctrl->body_04->move_speed_9e0;
    ctrl->vel_2c->x = world_dir.x * speed;
    ctrl->vel_2c->z = world_dir.z * speed;
}

/* 0x00212BA0 */
void EnbGhostMotion_DispatchParamPair(void *ctrl_raw, s32 param_id, f32 half_val, f32 extra_val) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbGhostSteerPairArg arg;

    arg.param_id = param_id;
    arg.half_val = 0.5f * half_val;
    arg.extra_val = extra_val;
    EnbPlayerCoord_SetLocomotionModePos(ctrl->body_04, 6U, &arg);
}

/* 0x00212BE0 */
void EnbGhostMotion_DispatchParamSingle(void *ctrl_raw, f32 val) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    f32 arg = val;

    EnbPlayerCoord_SetLocomotionModePos(ctrl->body_04, 5U, &arg);
}
