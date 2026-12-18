#include "player/player_action_states.h"
#include "actor/ghost_model_node_ops.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbGhostMotion_StepSprint(void *ctrl_raw, const void *steer_raw, f32 dt);
extern void EnbGhostMotion_IntegrateFreeMove(void *ctrl_raw, f32 dt);
extern void EnbGhostCtrl_StepSteering(void *ctrl_raw, void *state_raw, f32 dt);
extern void EnbPlayerCoord_SetLocomotionMode(void *coord_raw, u32 mode_id);
extern s32 EnbPlayerWalkTrack_PlayClip(void *track_raw, s32 clip_id, s32 force_restart, f32 anim_scale);

/* 0x0020FBD0 */
void *EnbPlayerStateBase_ResetVtables(void *self_raw) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = gEnbData_Table_450;
        obj->vtable_address = gEnbData_Table_461;
        obj->vtable_address = kEnbBaseSceneObject_Vtable;
        obj->vtable_address = kEnbBaseSceneObject_AltVtable;
    }
    return obj;
}

/* 0x0020FC20 */
s32 EnbPlayerStateBase_GetStateId(const void *self_raw) {
    (void)self_raw;
    return 0xA;
}

/* 0x0020FC30 */
const void *EnbPlayerStateBase_GetStateLabel(void) {
    return kEnbRoData_Table_2399;
}

/* 0x0020FC40 */
f32 EnbPlayerStateBase_GetMoveAccelScale(void) {
    const EnbPlayerStateEnvView *env_view = (const void *)gEnbScene_DefaultEnvRootPtr->env_view;

    return env_view->fade_cfg_64->move_accel_scale_1c;
}

/* 0x0020FC60 */
void EnbPlayerStateBase_OnSlot14(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FC70 */
void EnbPlayerStateBase_OnSlot15(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FC80 */
void EnbPlayerStateBase_OnSlot16(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FC90 */
void EnbPlayerStateBase_OnSlot17(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FCA0 */
void EnbPlayerStateBase_OnSlot20(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FCB0 */
void EnbPlayerStateBase_OnSlot21(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FCC0 */
void EnbPlayerStateBase_OnSlot04(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FCD0 */
void EnbPlayerStateBase_OnSlot05(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FCE0 */
void EnbPlayerStateBase_TriggerSlot16(void *self_raw, void *target_raw) {
    EnbPlayerStateTarget *target = target_raw;

    (void)self_raw;
    target->vtable->on_slot_2c(target);
}

/* 0x0020FD00 */
void EnbPlayerStateLink_TransitionNine(void *link_raw) {
    EnbPlayerStateLink *link = link_raw;

    EnbPlayerCoord_SetLocomotionMode(link->player_04, 9);
}

/* 0x0020FD10 */
void EnbPlayerStateBase_OnSlot19(void *self_raw, void *owner_raw) {
    (void)self_raw;
    (void)owner_raw;
}

/* 0x0020FD20 */
void EnbPlayerStateBase_TriggerSlot20(void *self_raw, void *target_raw) {
    EnbPlayerStateTarget *target = target_raw;

    (void)self_raw;
    target->vtable->on_slot_24(target);
}

/* 0x0020FD40 */
void EnbPlayerStateLink_TransitionSeven(void *link_raw) {
    EnbPlayerStateLink *link = link_raw;

    EnbPlayerCoord_SetLocomotionMode(link->player_04, 7);
}

/* 0x0020FD50 */
void EnbPlayerStateIdle_Step(void *state_raw, void *action_raw, void *input_raw, f32 dt) {
    EnbPlayerActionCtx *action = action_raw;
    EnbPlayerActionOwner *player = action->player_04;
    s32 model_clip = (s32)kEnbRoData_Table_853[0];
    s32 body_clip = (s32)kEnbRoData_Table_854[0];

    EnbGhostModelNode_PlayClip(player->model_node_04, model_clip, 0, 1.0f);
    EnbPlayerWalkTrack_PlayClip(action->player_04->body_10, body_clip, 0, 1.0f);
    EnbGhostMotion_StepSprint(action, input_raw, dt);
    EnbGhostCtrl_StepSteering(action, state_raw, dt);
}

/* 0x0020FE00 */
void EnbPlayerStateWalk_Step(void *state_raw, void *action_raw, void *input_raw, f32 dt) {
    EnbPlayerTimedState *state = state_raw;
    EnbPlayerActionCtx *action = action_raw;
    const EnbPlayerStateEnvView *env_view;
    s32 model_clip;
    s32 body_clip;

    (void)input_raw;
    state->timer_04 += dt;
    env_view = (const void *)gEnbScene_DefaultEnvRootPtr->env_view;
    if (state->timer_04 > env_view->fade_cfg_74->walk_timeout_48) {
        void *vm_raw = &gEnbScene_TaskVm;
        EnbPlayerTaskVmHost *vm_host = vm_raw;
        vm_host->vtable->dispatch_cmd(vm_raw, 0x63, 0x004E0007U, 0, 0);
    }

    model_clip = (s32)kEnbRoData_Table_839[0];
    EnbGhostModelNode_PlayClip(action->player_04->model_node_04, model_clip, 0, 1.0f);
    body_clip = (s32)kEnbRoData_Table_840[0];
    EnbPlayerWalkTrack_PlayClip(action->player_04->body_10, body_clip, 0, 1.0f);

    action->vel_2c->x *= 0.9f;
    action->vel_2c->z *= 0.9f;
    *action->speed_30 *= 0.5f;
    EnbGhostMotion_IntegrateFreeMove(action, dt);
}

/* 0x0020FF20 */
void EnbPlayerStateWalk_ResetTimer(void *state_raw) {
    EnbPlayerTimedState *state = state_raw;

    state->timer_04 = 0.0f;
}

/* 0x0020FF30 */
void EnbPlayerStateRun_Step(void *state_raw, void *action_raw, void *input_raw, f32 dt) {
    EnbPlayerTimedState *state = state_raw;
    EnbPlayerActionCtx *action = action_raw;
    s32 model_clip;
    s32 body_clip;

    (void)input_raw;
    state->timer_04 += dt;
    if (state->timer_04 > 0.5f) {
        void *vm_raw = &gEnbScene_TaskVm;
        EnbPlayerTaskVmHost *vm_host = vm_raw;
        vm_host->vtable->dispatch_cmd(vm_raw, 0x63, 0x004E0007U, 0, 0);
    }

    model_clip = (s32)kEnbRoData_Table_851[0];
    EnbGhostModelNode_PlayClip(action->player_04->model_node_04, model_clip, 0, 1.0f);
    body_clip = (s32)kEnbRoData_Table_852[0];
    EnbPlayerWalkTrack_PlayClip(action->player_04->body_10, body_clip, 0, 1.0f);

    action->vel_2c->x *= 0.3f;
    action->vel_2c->z *= 0.3f;
    *action->speed_30 *= 0.5f;
    EnbGhostCtrl_StepSteering(action, state, dt);
}
