#ifndef ACTOR_GHOST_GEOM_HELPERS_H
#define ACTOR_GHOST_GEOM_HELPERS_H

#include "common.h"


typedef struct EnbGhostGeomTuneParams64 {
    u8 reserved_00[0x1C];
    f32 mode_param_1c;
    f32 mode_param_20;
    f32 mode_param_24;
} EnbGhostGeomTuneParams64;

typedef struct EnbGhostGeomEnvView {
    u8 reserved_00[0x64];
    const EnbGhostGeomTuneParams64 *params_64;
} EnbGhostGeomEnvView;

typedef struct EnbGhostModeDispatchVtable {
    u32 reserved_00[8];
    void (*slot_20)(void *self, s32 mode_arg, f32 param_a, f32 param_b);
} EnbGhostModeDispatchVtable;

typedef struct EnbGhostModeDispatchTarget {
    const EnbGhostModeDispatchVtable *vtable;
} EnbGhostModeDispatchTarget;

typedef struct EnbGhostModeDispatchArgs {
    s32 mode_arg;
    f32 param_a;
    f32 param_b;
} EnbGhostModeDispatchArgs;

f32 EnbGhostAiMode04_GetEnvParam(void *self_raw);
void EnbGhostAiMode04_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiMode04_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiMode04_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiMode04_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiMode04_OnEvent18(void *self_raw, void *ctrl_raw);
void EnbGhostAiMode04_OnEvent20(void *self_raw, void *ctrl_raw);

void *EnbGhostAiMode03_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiMode03_GetModeId(void *self_raw);
void *EnbGhostAiMode03_GetModeName(void *self_raw);
f32 EnbGhostAiMode03_GetEnvParam(void *self_raw);
void EnbGhostAiMode03_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiMode03_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiMode03_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiMode03_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw);

void *EnbGhostAiMode02_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiMode02_GetModeId(void *self_raw);
void *EnbGhostAiMode02_GetModeName(void *self_raw);
f32 EnbGhostAiMode02_GetEnvParam(void *self_raw);
void EnbGhostAiMode02_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw);

void *EnbGhostAiMode01_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiMode01_GetModeId(void *self_raw);
void *EnbGhostAiMode01_GetModeName(void *self_raw);
f32 EnbGhostAiMode01_GetEnvParam(void *self_raw);
void EnbGhostAiMode01_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw);

void *EnbGhostAiMode00_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiMode00_GetModeId(void *self_raw);
void *EnbGhostAiMode00_GetModeName(void *self_raw);
f32 EnbGhostAiMode00_GetEnvParam(void *self_raw);
void EnbGhostAiMode00_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw);

void EnbGhostAiMode_DispatchVtable20(void *unused_self, void *target_raw, const void *args_raw);

#endif /* ACTOR_GHOST_GEOM_HELPERS_H */
