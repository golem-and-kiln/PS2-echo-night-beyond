#include "actor/ghost_ai_mode_vtables.h"
#include "actor/ghost_ai_step_states.h"

#include "globals.h"

static void *enb_ghost_ai_mode_destroy(void *self_raw, const void *vtable_ptr) {
    EnbBaseSceneObject *self = self_raw;

    if (self != NULL) {
        self->vtable_address = vtable_ptr;
        self->vtable_address = gEnbData_Table_461;
        self->vtable_address = kEnbBaseSceneObject_Vtable;
        self->vtable_address = kEnbBaseSceneObject_AltVtable;
    }
    return self;
}

/* 0x00212C10 */
void *EnbGhostMotionCtrl_Construct(void *ctrl_raw, void *body_raw) {
    EnbGhostMotionCtrl *ctrl = ctrl_raw;
    EnbGhostActorBody *body = body_raw;

    ctrl->vtable = (const EnbGhostMotionCtrlVtable *)gEnbData_Table_462;
    ctrl->body_04 = body;
    ctrl->event_src_08.vtable_00 = kEnbGhostSoundSubB_Vtable;
    ctrl->event_src_08.items_08 = ctrl->event_src_08.inline_items_14;
    ctrl->event_src_08.count_0c = 0;
    ctrl->event_src_08.capacity_10 = 4;
    ctrl->event_src_08.vtable_04 = kEnbGhostSoundSubA_Vtable;
    ctrl->vel_2c = (EnbVec4f *)&body->local_vel_b60;
    ctrl->speed_30 = &body->turn_speed_b70;
    return ctrl;
}

/* 0x00212C80 */
void *EnbGhostAiPatrol_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_ai_mode_destroy(self_raw, gEnbData_Table_451);
}

/* 0x00212CD0 */
s32 EnbGhostAiPatrol_GetModeId(void *self_raw) {
    (void)self_raw;
    return 9;
}

/* 0x00212CE0 */
void *EnbGhostAiPatrol_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2400;
}

/* 0x00212CF0 */
s32 EnbGhostAiPatrol_IsActive(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x00212D00 */
f32 EnbGhostAiPatrol_GetBlendWeight(void *self_raw) {
    (void)self_raw;
    return 0.0f;
}

/* 0x00212D10 */
void EnbGhostAiPatrol_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212D20 */
void EnbGhostAiPatrol_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212D30 */
void EnbGhostAiPatrol_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212D40 */
void EnbGhostAiPatrol_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212D50 */
void EnbGhostAiPatrol_OnEvent18(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00212D60 */
void EnbGhostAiPatrol_OnEvent19(void *self_raw) {
    (void)self_raw;
}

/* 0x00212D70 */
void EnbGhostAiPatrol_OnEvent20(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00212D80 */
void *EnbGhostAiStop_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_ai_mode_destroy(self_raw, gEnbData_Table_452);
}

/* 0x00212DD0 */
s32 EnbGhostAiStop_GetModeId(void *self_raw) {
    (void)self_raw;
    return 8;
}

/* 0x00212DE0 */
void *EnbGhostAiStop_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2401;
}

/* 0x00212DF0 */
s32 EnbGhostAiStop_IsActive(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x00212E00 */
f32 EnbGhostAiStop_GetBlendWeight(void *self_raw) {
    (void)self_raw;
    return 0.0f;
}

/* 0x00212E10 */
void EnbGhostAiStop_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212E20 */
void EnbGhostAiStop_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212E30 */
void EnbGhostAiStop_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212E40 */
void EnbGhostAiStop_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212E50 */
void EnbGhostAiStop_OnEvent18(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00212E60 */
void EnbGhostAiStop_OnEvent19(void *self_raw) {
    (void)self_raw;
}

/* 0x00212E70 */
void EnbGhostAiStop_OnEvent20(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00212E80 */
void *EnbGhostAiStandby_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_ai_mode_destroy(self_raw, gEnbData_Table_453);
}

/* 0x00212ED0 */
s32 EnbGhostAiStandby_GetModeId(void *self_raw) {
    (void)self_raw;
    return 7;
}

/* 0x00212EE0 */
void *EnbGhostAiStandby_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2402;
}

/* 0x00212EF0 */
s32 EnbGhostAiStandby_IsActive(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x00212F00 */
f32 EnbGhostAiStandby_GetBlendWeight(void *self_raw) {
    (void)self_raw;
    return 0.0f;
}

/* 0x00212F10 */
void EnbGhostAiStandby_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212F20 */
void EnbGhostAiStandby_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212F30 */
void EnbGhostAiStandby_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212F40 */
void EnbGhostAiStandby_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00212F50 */
void EnbGhostAiStandby_OnEvent18(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00212F60 */
void EnbGhostAiStandby_OnEvent19(void *self_raw) {
    (void)self_raw;
}

/* 0x00212F70 */
void EnbGhostAiStandby_OnEvent20(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00212F80 */
void *EnbGhostAiNone_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_ai_mode_destroy(self_raw, gEnbData_Table_454);
}

/* 0x00212FD0 */
s32 EnbGhostAiNone_GetModeId(void *self_raw) {
    (void)self_raw;
    return 6;
}

/* 0x00212FE0 */
void *EnbGhostAiNone_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2403;
}

/* 0x00212FF0 */
f32 EnbGhostAiNone_GetEnvParam(void *self_raw) {
    const EnbGhostAiEnvView *env_view = (const EnbGhostAiEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;

    (void)self_raw;
    return env_view->params_64->mode_param_1c;
}

/* 0x00213010 */
void EnbGhostAiNone_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00213020 */
void EnbGhostAiNone_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00213030 */
void EnbGhostAiNone_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00213040 */
void EnbGhostAiNone_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00213050 */
void *EnbGhostAiAlert_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_ai_mode_destroy(self_raw, gEnbData_Table_455);
}

/* 0x002130A0 */
s32 EnbGhostAiAlert_GetModeId(void *self_raw) {
    (void)self_raw;
    return 5;
}

/* 0x002130B0 */
void *EnbGhostAiAlert_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2404;
}
