#include "actor/ghost_steer_states.h"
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

static const EnbGhostSteerEnvView *enb_ghost_steer_env(void) {
    const EnbGhostSteerEnvRootView *root =
        (const EnbGhostSteerEnvRootView *)(const void *)gEnbScene_DefaultEnvRootPtr;

    return root->env_view;
}

static void *enb_ghost_steer_cleanup_vtables(void *state_raw, const void *leaf_vtable) {
    EnbGhostSteerState *state = (EnbGhostSteerState *)state_raw;

    if (state != NULL) {
        state->vtable = leaf_vtable;
        state->vtable = gEnbData_Table_461;
        state->vtable = kEnbBaseSceneObject_Vtable;
        state->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return state_raw;
}

/* 0x00249540 */
void EnbGhostLandState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt) {
    EnbGhostSteerState *state = (EnbGhostSteerState *)state_raw;
    EnbGhostSteerCtrlView *ctrl = (EnbGhostSteerCtrlView *)ctrl_raw;
    const EnbGhostSteerInputVec *input = (const EnbGhostSteerInputVec *)input_raw;
    const EnbGhostSteerParam24 *param = enb_ghost_steer_env()->cfg_24;

    if (state->vel_y < 0.0f) {
        f32 neg_max_fall = -param->land_max_fall_speed;
        f32 cand_ratio;
        f32 ratio;
        f32 blend;

        state->vel_y -= dt * param->land_fall_accel;
        state->vel_y = *EnbMath_MaxF32Ptr(&state->vel_y, &neg_max_fall);
        cand_ratio = state->elapsed / param->land_blend_duration;
        ratio = *EnbMath_ClampF32Ptr(
            (const f32 *)(const void *)kEnbRoData_Table_1150,
            &cand_ratio,
            (const f32 *)(const void *)kEnbRoData_Table_1151);

        if (ratio < 1.0f || (input->x == 0.0f && input->z == 0.0f && input->extra_10 == 0.0f)) {
            EnbGhostMotion_PlayTableClip(ctrl_raw, 0, 0, 1.0f);
        } else {
            EnbGhostMotion_PlayTableClip(ctrl_raw, 2, 0, 1.0f);
        }

        blend = 1.0f - ratio;
        EnbGhostMotion_ApplyAimedSpeed(ctrl_raw, (const EnbVec3f *)input_raw, blend);
        EnbGhostMotion_UpdateYawSpeed(ctrl_raw, input_raw, blend);
    } else {
        state->vel_y -= dt * param->land_rise_accel;
        EnbGhostMotion_DampTurnSpeed(ctrl_raw);
        EnbGhostMotion_DampVelocityXZ(ctrl_raw);
    }

    state->elapsed += dt;
    if (state->vel_y < 0.0f && state->elapsed < 0.0f) {
        state->elapsed = 0.0f;
        state->vel_y = 0.0f;
        ctrl->vtable->on_land_done(ctrl_raw);
    }
    EnbGhostMotion_SyncTurnParam(ctrl_raw, state->elapsed);
    EnbGhostCtrl_StepSteering(ctrl_raw, state_raw, dt);
}

/* 0x002497C0 */
void EnbGhostLandState_Enter(void *state_raw, void *ctrl_raw, const f32 *vel_ptr) {
    EnbGhostSteerState *state = (EnbGhostSteerState *)state_raw;

    (void)ctrl_raw;
    state->elapsed = 0.0f;
    state->vel_y = *vel_ptr;
}

/* 0x002497D0 */
void EnbGhostFallState_OnGroundContact(void *state_raw, void *ctrl_raw) {
    EnbGhostSteerCtrlView *ctrl = (EnbGhostSteerCtrlView *)ctrl_raw;
    const EnbGhostSteerParam24 *param = enb_ghost_steer_env()->cfg_24;
    f32 fall_speed = ctrl->body_2c->vel_y;

    (void)state_raw;
    if (fall_speed < 0.0f) {
        fall_speed = -fall_speed;
    }

    EnbPlayerSubsysGroup_Broadcast(ctrl->subsys_group_08, 0x5208U, 2U, NULL);
    if (fall_speed > param->hard_land_threshold) {
        ctrl->vtable->enter_hard_land(ctrl_raw);
    } else if (fall_speed > param->soft_land_threshold) {
        ctrl->vtable->enter_land(ctrl_raw, fall_speed);
    } else {
        ctrl->vtable->on_land_done(ctrl_raw);
    }
}

/* 0x002498B0 */
void EnbGhostFallState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt) {
    EnbGhostSteerState *state = (EnbGhostSteerState *)state_raw;
    EnbGhostSteerCtrlView *ctrl = (EnbGhostSteerCtrlView *)ctrl_raw;
    const EnbGhostSteerParam74 *param74 = enb_ghost_steer_env()->cfg_74;

    (void)input_raw;
    EnbGhostMotion_PlayTableClip(ctrl_raw, 7, 0, 1.0f);
    EnbGhostMotion_DecelerateXZ(ctrl_raw, dt);
    EnbGhostMotion_DampTurnSpeed(ctrl_raw);
    EnbGhostCtrl_StepSteering(ctrl_raw, state_raw, dt);
    state->elapsed += dt;
    if (state->elapsed >= param74->fall_timeout) {
        EnbPlayerSubsysGroup_Broadcast(ctrl->subsys_group_08, 0x5208U, 3U, NULL);
    }
}

/* 0x00249970 */
void EnbGhostFallState_Enter(void *state_raw, void *ctrl_raw, const void *param_raw) {
    EnbGhostSteerState *state = (EnbGhostSteerState *)state_raw;

    (void)ctrl_raw;
    (void)param_raw;
    state->elapsed = 0.0f;
}

/* 0x00249980 */
void EnbGhostSteerState_ResetTimers(void *state_raw) {
    EnbGhostLeapState *state = (EnbGhostLeapState *)state_raw;

    state->elapsed = 0.0f;
    state->phase = 0;
}

/* 0x00249990 */
void EnbGhostLeapState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt) {
    EnbGhostLeapState *state = (EnbGhostLeapState *)state_raw;
    EnbGhostSteerCtrlView *ctrl = (EnbGhostSteerCtrlView *)ctrl_raw;
    const EnbGhostSteerParam24 *param = enb_ghost_steer_env()->cfg_24;
    s32 prev_phase = state->phase;

    state->elapsed += dt;
    switch (state->phase) {
    case 0:
        EnbGhostMotion_PlayTableClip(ctrl_raw, 0, 0, 1.0f);
        EnbGhostMotion_AccelerateClampedXZ(
            ctrl_raw,
            (const EnbVec3f *)input_raw,
            dt,
            param->leap_accel,
            param->leap_max_speed);
        EnbGhostMotion_UpdateYawSpeed(ctrl_raw, input_raw, 1.0f);
        if (state->elapsed >= param->leap_delay) {
            state->phase += 1;
        }
        break;
    case 1:
        EnbGhostMotion_AccelerateClampedXZ(
            ctrl_raw,
            (const EnbVec3f *)input_raw,
            dt,
            param->leap_air_speed,
            param->leap_air_speed);
        ctrl->body_2c->vel_y = -param->leap_jump_vel;
        state->phase += 1;
        break;
    case 2:
        ctrl->vtable->on_leap_done(ctrl_raw);
        break;
    default:
        break;
    }

    if (state->phase != prev_phase) {
        state->elapsed = 0.0f;
    }
    EnbGhostCtrl_StepSteering(ctrl_raw, state_raw, dt);
}

/* 0x00249B30 */
void EnbGhostWalkSteerState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt) {
    const EnbGhostSteerParam24 *param = enb_ghost_steer_env()->cfg_24;
    EnbVec3f norm_dir;

    EnbPadVec_NormalizeXz(&norm_dir, input_raw);
    EnbGhostMotion_SelectTurnClip(ctrl_raw, &norm_dir, 0, param->steer_blend_time);
    EnbGhostMotion_SetWalkVelocity(ctrl_raw, (const EnbVec3f *)input_raw, dt, 1.0f);
    EnbGhostMotion_UpdateYawSpeed(ctrl_raw, input_raw, 1.0f);
    EnbGhostCtrl_StepSteering(ctrl_raw, state_raw, dt);
}

/* 0x00249BE0 */
void EnbGhostGlideSteerState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt) {
    const EnbGhostSteerParam24 *param = enb_ghost_steer_env()->cfg_24;

    EnbGhostMotion_PlayTableClip(ctrl_raw, 1, 0, param->steer_blend_time);
    EnbGhostMotion_DampVelocityXZ(ctrl_raw);
    EnbGhostMotion_UpdateYawSpeed(ctrl_raw, input_raw, 1.0f);
    EnbGhostCtrl_StepSteering(ctrl_raw, state_raw, dt);
}

/* 0x00249C80 */
void EnbGhostIdleSteerState_Step(void *state_raw, void *ctrl_raw, const void *input_raw, f32 dt) {
    const EnbGhostSteerParam24 *param = enb_ghost_steer_env()->cfg_24;

    (void)input_raw;
    EnbGhostMotion_PlayTableClip(ctrl_raw, 0, 0, param->steer_blend_time);
    EnbGhostMotion_DampVelocityXZ(ctrl_raw);
    EnbGhostMotion_DampTurnSpeed(ctrl_raw);
    EnbGhostCtrl_StepSteering(ctrl_raw, state_raw, dt);
}

/* 0x00249D00 */
void *EnbGhostLandState_Cleanup(void *state_raw) {
    return enb_ghost_steer_cleanup_vtables(state_raw, gEnbData_Table_544);
}

/* 0x00249D50 */
s32 EnbGhostLandState_GetId(void *state_raw) {
    (void)state_raw;
    return 5;
}

/* 0x00249D60 */
const void *EnbGhostLandState_GetName(void *state_raw) {
    (void)state_raw;
    return kEnbRoData_Table_2634;
}

/* 0x00249D70 */
f32 EnbGhostLandState_GetParam1C(void *state_raw) {
    (void)state_raw;
    return enb_ghost_steer_env()->cfg_64->gravity_scale;
}

/* 0x00249D90 */
void EnbGhostLandState_NoOpSlot20(void *state_raw) {
    (void)state_raw;
}

/* 0x00249DA0 */
void EnbGhostLandState_NoOpSlot12(void *state_raw) {
    (void)state_raw;
}

/* 0x00249DB0 */
void EnbGhostLandState_NoOpSlot13(void *state_raw) {
    (void)state_raw;
}

/* 0x00249DC0 */
void EnbGhostLandState_NoOpSlot14(void *state_raw) {
    (void)state_raw;
}

/* 0x00249DD0 */
void EnbGhostLandState_NoOpSlot15(void *state_raw) {
    (void)state_raw;
}

/* 0x00249DE0 */
void *EnbGhostFallState_Cleanup(void *state_raw) {
    return enb_ghost_steer_cleanup_vtables(state_raw, gEnbData_Table_545);
}

/* 0x00249E30 */
s32 EnbGhostFallState_GetId(void *state_raw) {
    (void)state_raw;
    return 4;
}

/* 0x00249E40 */
const void *EnbGhostFallState_GetName(void *state_raw) {
    (void)state_raw;
    return kEnbRoData_Table_2635;
}
