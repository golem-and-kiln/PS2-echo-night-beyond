#include "actor/ghost_geom_helpers.h"

#include "types/all_types.h"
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

static const EnbGhostGeomTuneParams64 *enb_ghost_geom_get_tune64(void) {
    const EnbGhostGeomEnvView *env_view = (const EnbGhostGeomEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;
    return env_view->params_64;
}

static void *enb_ghost_geom_mode_destroy(void *self_raw, const void *mode_vtable) {
    EnbBaseSceneObject *self = self_raw;

    if (self != NULL) {
        self->vtable_address = mode_vtable;
        self->vtable_address = gEnbData_Table_461;
        self->vtable_address = kEnbBaseSceneObject_Vtable;
        self->vtable_address = kEnbBaseSceneObject_AltVtable;
    }
    return self;
}

/* 0x00249E50 */
f32 EnbGhostAiMode04_GetEnvParam(void *self_raw) {
    (void)self_raw;
    return enb_ghost_geom_get_tune64()->mode_param_24;
}

/* 0x00249E70 */
void EnbGhostAiMode04_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249E80 */
void EnbGhostAiMode04_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249E90 */
void EnbGhostAiMode04_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249EA0 */
void EnbGhostAiMode04_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249EB0 */
void EnbGhostAiMode04_OnEvent18(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00249EC0 */
void EnbGhostAiMode04_OnEvent20(void *self_raw, void *ctrl_raw) {
    (void)self_raw;
    (void)ctrl_raw;
}

/* 0x00249ED0 */
void *EnbGhostAiMode03_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_geom_mode_destroy(self_raw, gEnbData_Table_546);
}

/* 0x00249F20 */
s32 EnbGhostAiMode03_GetModeId(void *self_raw) {
    (void)self_raw;
    return 3;
}

/* 0x00249F30 */
void *EnbGhostAiMode03_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2636;
}

/* 0x00249F40 */
f32 EnbGhostAiMode03_GetEnvParam(void *self_raw) {
    (void)self_raw;
    return enb_ghost_geom_get_tune64()->mode_param_24;
}

/* 0x00249F60 */
void EnbGhostAiMode03_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249F70 */
void EnbGhostAiMode03_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249F80 */
void EnbGhostAiMode03_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249F90 */
void EnbGhostAiMode03_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x00249FA0 */
void *EnbGhostAiMode02_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_geom_mode_destroy(self_raw, gEnbData_Table_547);
}

/* 0x00249FF0 */
s32 EnbGhostAiMode02_GetModeId(void *self_raw) {
    (void)self_raw;
    return 2;
}

/* 0x0024A000 */
void *EnbGhostAiMode02_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2637;
}

/* 0x0024A010 */
f32 EnbGhostAiMode02_GetEnvParam(void *self_raw) {
    (void)self_raw;
    return enb_ghost_geom_get_tune64()->mode_param_20;
}

/* 0x0024A030 */
void EnbGhostAiMode02_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x0024A040 */
void *EnbGhostAiMode01_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_geom_mode_destroy(self_raw, gEnbData_Table_548);
}

/* 0x0024A090 */
s32 EnbGhostAiMode01_GetModeId(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x0024A0A0 */
void *EnbGhostAiMode01_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2638;
}

/* 0x0024A0B0 */
f32 EnbGhostAiMode01_GetEnvParam(void *self_raw) {
    (void)self_raw;
    return enb_ghost_geom_get_tune64()->mode_param_1c;
}

/* 0x0024A0D0 */
void EnbGhostAiMode01_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x0024A0E0 */
void *EnbGhostAiMode00_Destroy(void *self_raw, s16 delete_flag) {
    (void)delete_flag;
    return enb_ghost_geom_mode_destroy(self_raw, gEnbData_Table_549);
}

/* 0x0024A130 */
s32 EnbGhostAiMode00_GetModeId(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x0024A140 */
void *EnbGhostAiMode00_GetModeName(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2639;
}

/* 0x0024A150 */
f32 EnbGhostAiMode00_GetEnvParam(void *self_raw) {
    (void)self_raw;
    return enb_ghost_geom_get_tune64()->mode_param_1c;
}

/* 0x0024A170 */
void EnbGhostAiMode00_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw) {
    (void)self_raw;
    (void)ctrl_raw;
    (void)query_raw;
}

/* 0x0024A180 */
void EnbGhostAiMode_DispatchVtable20(void *unused_self, void *target_raw, const void *args_raw) {
    const EnbGhostModeDispatchTarget *target = target_raw;
    const EnbGhostModeDispatchArgs *args = args_raw;

    (void)unused_self;
    target->vtable->slot_20(target_raw, args->mode_arg, args->param_a, args->param_b);
}
