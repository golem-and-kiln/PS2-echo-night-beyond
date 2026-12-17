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
extern void EnbPlayerSubsysGroup_Broadcast(void *group_raw, u32 target_id, u32 msg_id, void *param_raw);
extern void EnbPlayerCoord_SetLocomotionMode(void *coord_raw, u32 mode_id);
extern s32 EnbPlayerWalkTrack_IsClipFinished(void *track_raw);
extern s32 EnbPlayerWalkTrack_PlayClip(void *track_raw, s32 clip_id, s32 force_restart, f32 anim_scale);

typedef void (*EnbGhostPounceStepFn)(void *state_raw, void *ctrl_raw, f32 dt);

static inline f32 enb_ghost_step_u32_to_f32(u32 bits) {
    f32 out = 0.0f;
    memcpy(&out, &bits, sizeof(out));
    return out;
}

static void enb_ghost_step_reset_clip_state(
    EnbGhostPounceStepState *state,
    EnbGhostMotionCtrl *ctrl,
    const u32 *clip_table_a,
    const u32 *clip_table_b,
    s32 force_restart) {
    EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)clip_table_a[0], 0, 1.0f);
    EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)clip_table_b[0], force_restart, 1.0f);
    state->substep_18 += 1;
}

static void enb_ghost_step_finish_phase(EnbGhostPounceStepState *state, EnbGhostMotionCtrl *ctrl) {
    EnbPlayerSubsysGroup_Broadcast(&ctrl->event_src_08, 0x5208, 0U, 0);
    state->mode_14 = 2;
    state->substep_18 = 0;
    state->timer_1c = 0.0f;
}

/* 0x00210050 */
void EnbGhostEvalStateB_Begin(void *state_raw, void *ctrl_raw) {
    EnbGhostEvalStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    state->timer_04 = 0.0f;
    EnbPlayerSubsysGroup_Broadcast(&ctrl->event_src_08, 0x5208, 4U, 0);
}

/* 0x00210070 */
void EnbGhostEvalStateB_Step(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostEvalStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    EnbGhostTaskVmView *task_vm = (EnbGhostTaskVmView *)&gEnbScene_TaskVm;

    state->timer_04 += dt;
    if (state->timer_04 > env_view->params_74->eval_timeout_4c) {
        EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_849[0], 0, 1.0f);
        EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_850[0], 0, 1.0f);
        ctrl->vel_2c->x *= 0.3f;
        ctrl->vel_2c->z *= 0.3f;
        *ctrl->speed_30 *= 0.5f;
        EnbGhostCtrl_StepSteering(ctrl, state, dt);
        task_vm->vtable->post_event(task_vm, 0x63, 0x4E0007U, 0, 0);
    }
}

/* 0x002101A0 */
void EnbGhostEvalStateB_ResetTimer(void *state_raw) {
    EnbGhostEvalStepState *state = state_raw;

    state->timer_04 = 0.0f;
}

/* 0x002101B0 */
void EnbGhostStep_BuildAnchorMatrix(EnbMat44 *out_mat, const void *state_raw, f32 ratio, s32 step_index) {
    const EnbGhostPounceStepState *state = state_raw;
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostTuneParams24 *params = env_view->params_24;
    const EnbMat44 *anchor = state->anchor_mat_04;
    EnbMat44 work_mat;
    f32 local_y;
    f32 local_z;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;

    local_y = -(f32)step_index * params->step_stride_y_110;
    local_z = -(params->step_height_min_108 + ratio * (params->step_height_max_10c - params->step_height_min_108));

    sceVu0CopyMatrix(&work_mat, anchor);

    delta_x = anchor->m[1][0] * local_y + anchor->m[2][0] * local_z;
    delta_y = anchor->m[1][1] * local_y + anchor->m[2][1] * local_z;
    delta_z = anchor->m[1][2] * local_y + anchor->m[2][2] * local_z;

    work_mat.m[3][0] += delta_x;
    work_mat.m[3][1] += delta_y;
    work_mat.m[3][2] += delta_z;

    sceVu0CopyMatrix(out_mat, &work_mat);
}

/* 0x002102D0 */
void EnbGhostPounce_StepEndWait(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostPounceStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    if (state->substep_18 == 0) {
        enb_ghost_step_reset_clip_state(state, ctrl, kEnbRoData_Table_847, kEnbRoData_Table_848, 1);
    } else if (state->substep_18 != 1) {
        return;
    }

    EnbGhostCtrl_StepAnimMove(ctrl, dt);
    if (EnbPlayerWalkTrack_IsClipFinished(ctrl->body_04->sub_model_10) == 0) {
        ctrl->vel_2c->x = enb_ghost_step_u32_to_f32(kEnbRoData_Table_1874[0]);
        ctrl->vel_2c->y = enb_ghost_step_u32_to_f32(kEnbRoData_Table_1875[0]);
        ctrl->vel_2c->z = enb_ghost_step_u32_to_f32(kEnbRoData_Table_1876[0]);
        ctrl->vel_2c->w = 1.0f;
        EnbGhostCtrl_StepSteering(ctrl, NULL, dt);
        ctrl->vtable->slot_08(ctrl);
    }
}

/* 0x002103F0 */
void EnbGhostPounce_ResetSlot00(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbPlayerCoord_SetLocomotionMode(ctrl->body_04, 0U);
}

/* 0x00210400 */
void EnbGhostPounce_StepRecover(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostPounceStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    if (state->substep_18 == 0) {
        enb_ghost_step_reset_clip_state(state, ctrl, kEnbRoData_Table_843, kEnbRoData_Table_844, 1);
    } else if (state->substep_18 != 1) {
        return;
    }

    EnbGhostCtrl_StepAnimMove(ctrl, dt);
    if (EnbPlayerWalkTrack_IsClipFinished(ctrl->body_04->sub_model_10) == 0) {
        state->mode_14 = 2;
        state->substep_18 = 0;
        state->timer_1c = 0.0f;
        state->counter_10 -= 1;
        if (state->counter_10 == 0) {
            ctrl->vtable->slot_08(ctrl);
        } else {
            EnbGhostCtrl_StepSteering(ctrl, NULL, dt);
            EnbPlayerSubsysGroup_Broadcast(&ctrl->event_src_08, 0x5208, 0U, 0);
        }
    }
}

/* 0x00210530 */
void EnbGhostPounce_StepImpact(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostPounceStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    if (state->substep_18 == 0) {
        EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_841[0], 0, 1.0f);
        EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_841[1], 1, 1.0f);
        state->substep_18 += 1;
    } else if (state->substep_18 != 1) {
        return;
    }

    EnbGhostCtrl_StepAnimMove(ctrl, dt);
    if (EnbPlayerWalkTrack_IsClipFinished(ctrl->body_04->sub_model_10) == 0) {
        state->counter_10 += 1;
        enb_ghost_step_finish_phase(state, ctrl);
    }
}

/* 0x00210630 */
void EnbGhostPounce_NoOpSlotA(void *state_raw, void *ctrl_raw, f32 dt) {
    (void)state_raw;
    (void)ctrl_raw;
    (void)dt;
}

/* 0x00210640 */
void EnbGhostPounce_NoOpSlotB(void *state_raw, void *ctrl_raw, f32 dt) {
    (void)state_raw;
    (void)ctrl_raw;
    (void)dt;
}

/* 0x00210650 */
void EnbGhostPounce_StepRise(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostPounceStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    if (state->substep_18 == 0) {
        EnbMat44 anchor_mat;
        EnbGhostMatrixNode tmp_node;
        EnbVec3f shifted_pos;

        EnbGhostStep_BuildAnchorMatrix(&anchor_mat, state, 0.0f, state->step_idx_08);
        sceVu0CopyMatrix(&tmp_node.local_mat, &anchor_mat);
        sceVu0CopyMatrix(&tmp_node.world_mat, &anchor_mat);
        tmp_node.parent = NULL;

        shifted_pos.x = tmp_node.local_mat.m[2][0] * 0.5f + tmp_node.local_mat.m[3][0];
        shifted_pos.y = tmp_node.local_mat.m[2][1] * 0.5f + tmp_node.local_mat.m[3][1];
        shifted_pos.z = tmp_node.local_mat.m[2][2] * 0.5f + tmp_node.local_mat.m[3][2];

        EnbGhostStep_SetMatTranslation(&tmp_node.local_mat, &shifted_pos);
        EnbGhostStep_SyncNodeWorld(&tmp_node);

        sceVu0CopyMatrix(&ctrl->body_04->matrix_node_a10.world_mat, &tmp_node.local_mat);
        sceVu0CopyMatrix(&ctrl->body_04->matrix_node_a10.local_mat, &tmp_node.local_mat);
        ctrl->body_04->matrix_node_a10.parent = NULL;

        enb_ghost_step_reset_clip_state(state, ctrl, kEnbRoData_Table_845, kEnbRoData_Table_846, 1);
    } else if (state->substep_18 != 1) {
        return;
    }

    EnbGhostCtrl_StepAnimMove(ctrl, dt);
    if (EnbPlayerWalkTrack_IsClipFinished(ctrl->body_04->sub_model_10) == 0) {
        state->counter_10 -= 1;
        enb_ghost_step_finish_phase(state, ctrl);
    }
}

/* 0x00210830 */
void EnbGhostStep_SyncNodeWorld(EnbGhostMatrixNode *node) {
    if (node->parent != NULL) {
        EnbMat44 inv_parent;
        EnbMat44 out_world;

        sceVu0InversMatrix(&inv_parent, &node->parent->world_mat);
        EnbVu0_MulMatrices(&out_world, &inv_parent, &node->local_mat);
        sceVu0CopyMatrix(&node->world_mat, &out_world);
    } else {
        sceVu0CopyMatrix(&node->world_mat, &node->local_mat);
    }
}

/* 0x00210910 */
void *EnbGhostStep_SetMatTranslation(EnbMat44 *mat, const EnbVec3f *pos) {
    mat->m[3][0] = pos->x;
    mat->m[3][1] = pos->y;
    mat->m[3][2] = pos->z;
    mat->m[3][3] = 1.0f;
    return mat;
}

/* 0x00210940 */
void EnbGhostPounce_StepPrepare(void *state_raw, void *ctrl_raw, f32 dt) {
    EnbGhostPounceStepState *state = state_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    if (state->substep_18 == 0) {
        EnbMat44 anchor_mat;

        EnbGhostStep_BuildAnchorMatrix(&anchor_mat, state, 0.0f, 0);
        sceVu0CopyMatrix(&ctrl->body_04->matrix_node_a10.world_mat, &anchor_mat);
        sceVu0CopyMatrix(&ctrl->body_04->matrix_node_a10.local_mat, &anchor_mat);
        ctrl->body_04->matrix_node_a10.parent = NULL;

        EnbGhostModelNode_PlayClip(ctrl->body_04->model_ctrl_04, (s32)kEnbRoData_Table_841[0], 0, 1.0f);
        EnbPlayerWalkTrack_PlayClip(ctrl->body_04->sub_model_10, (s32)kEnbRoData_Table_841[1], 1, 1.0f);
        state->substep_18 += 1;
    } else if (state->substep_18 != 1) {
        return;
    }

    EnbGhostCtrl_StepAnimMove(ctrl, dt);
    if (EnbPlayerWalkTrack_IsClipFinished(ctrl->body_04->sub_model_10) == 0) {
        state->counter_10 += 1;
        enb_ghost_step_finish_phase(state, ctrl);
    }
}

/* 0x00210A80 */
void EnbGhostEval_InvokeCtrlSlot18(void *self_raw, void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    (void)self_raw;
    ctrl->vtable->slot_18(ctrl);
}

/* 0x00210AA0 */
void EnbGhostEval_DispatchSlot04(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbPlayerCoord_SetLocomotionMode(ctrl->body_04, 4U);
}

/* 0x00210AB0 */
void EnbGhostEval_DispatchSteerReaction(void *self_raw, void *ctrl_raw, const void *query_raw) {
    EnbGhostPounceStepState *state = self_raw;
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    const EnbGhostSteerQuery *query = query_raw;
    f32 move_bit_weight;

    if ((query->flags_18 & 1U) != 0U) {
        s32 mode = state->mode_14;
        if (mode == 2 || mode == 3 || mode == 4 || mode == 5) {
            ctrl->vtable->slot_18(ctrl);
            return;
        }
    }

    if (state->mode_14 == 2) {
        if (query->dir_z_08 > 0.0f) {
            if (state->counter_10 == state->step_idx_08 - 1) {
                state->mode_14 = 6;
            } else {
                state->mode_14 = 4;
            }
            state->substep_18 = 0;
            state->timer_1c = 0.0f;
        } else if (query->dir_z_08 < 0.0f) {
            state->mode_14 = 5;
            state->substep_18 = 0;
            state->timer_1c = 0.0f;
        }
    }

    if (query->dir_x_00 == 0.0f && query->dir_z_08 == 0.0f) {
        if (query->turn_10 == 0.0f) {
            state->vtable->slot_38(state, ctrl, query);
        } else {
            state->vtable->slot_3c(state, ctrl, query);
        }
        return;
    }

    move_bit_weight = (((query->flags_18 >> 1) & 1U) != 0U) ? 1.0f : 0.0f;
    if (move_bit_weight > 0.0f) {
        state->vtable->slot_44(state, ctrl, query);
    } else {
        state->vtable->slot_40(state, ctrl, query);
    }
}

/* 0x00210C90 */
void EnbGhostEval_InvokeCtrlSlot10(void *self_raw, void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    (void)self_raw;
    ctrl->vtable->slot_10(ctrl);
}

/* 0x00210CB0 */
void EnbGhostEval_DispatchSlot02(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbPlayerCoord_SetLocomotionMode(ctrl->body_04, 2U);
}

/* 0x00210CC0 */
void EnbGhostEval_InvokeCtrlSlot14(void *self_raw, void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    (void)self_raw;
    ctrl->vtable->slot_14(ctrl);
}

/* 0x00210CE0 */
void EnbGhostEval_DispatchSlot03(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbPlayerCoord_SetLocomotionMode(ctrl->body_04, 3U);
}

/* 0x00210CF0 */
void EnbGhostEval_InvokeCtrlSlot0C(void *self_raw, void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    (void)self_raw;
    ctrl->vtable->slot_0c(ctrl);
}

/* 0x00210D10 */
void EnbGhostEval_DispatchSlot01(void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    EnbPlayerCoord_SetLocomotionMode(ctrl->body_04, 1U);
}

/* 0x00210D20 */
void EnbGhostEval_InvokeCtrlSlot08(void *self_raw, void *ctrl_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;

    (void)self_raw;
    ctrl->vtable->slot_08(ctrl);
}

/* 0x00210D40 */
void EnbGhostPounce_DispatchModeStep(void *state_raw, void *ctrl_raw, f32 dt) {
    static const EnbGhostPounceStepFn s_step_handlers[7] = {
        EnbGhostPounce_StepPrepare,
        EnbGhostPounce_StepRise,
        EnbGhostPounce_NoOpSlotB,
        EnbGhostPounce_NoOpSlotA,
        EnbGhostPounce_StepImpact,
        EnbGhostPounce_StepRecover,
        EnbGhostPounce_StepEndWait
    };
    EnbGhostPounceStepState *state = state_raw;
    s32 prev_mode;
    s32 prev_substep;

    if (gEnbBss_Buffer_530 == 0U) {
        memcpy(gEnbBss_Buffer_523, kEnbRoData_Table_859, 12U);
        memcpy(gEnbBss_Buffer_524, kEnbRoData_Table_860, 12U);
        memcpy(gEnbBss_Buffer_525, kEnbRoData_Table_861, 12U);
        memcpy(gEnbBss_Buffer_526, kEnbRoData_Table_862, 12U);
        memcpy(gEnbBss_Buffer_527, kEnbRoData_Table_863, 12U);
        memcpy(gEnbBss_Buffer_528, kEnbRoData_Table_864, 12U);
        memcpy(gEnbBss_Buffer_529, kEnbRoData_Table_865, 12U);
        gEnbBss_Buffer_530 = 1U;
    }

    prev_mode = state->mode_14;
    prev_substep = state->substep_18;
    if ((u32)prev_mode < ARRAY_COUNT(s_step_handlers)) {
        s_step_handlers[prev_mode](state, ctrl_raw, dt);
    }

    if (state->mode_14 == prev_mode) {
        if (state->substep_18 == prev_substep) {
            state->timer_1c += dt;
        } else {
            state->timer_1c = 0.0f;
        }
    }
}

/* 0x00210F10 */
void EnbGhostEval_NoOpSlot05(void *self_raw) {
    (void)self_raw;
}
