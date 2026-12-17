#ifndef ACTOR_GHOST_AI_MODE_VTABLES_H
#define ACTOR_GHOST_AI_MODE_VTABLES_H

#include "common.h"
#include "types/all_types.h"

/* Exported functions (using scalar, void *, or include/types headers only). */
void *EnbGhostMotionCtrl_Construct(void *ctrl_raw, void *body_raw);

void *EnbGhostAiPatrol_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiPatrol_GetModeId(void *self_raw);
void *EnbGhostAiPatrol_GetModeName(void *self_raw);
s32 EnbGhostAiPatrol_IsActive(void *self_raw);
f32 EnbGhostAiPatrol_GetBlendWeight(void *self_raw);
void EnbGhostAiPatrol_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiPatrol_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiPatrol_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiPatrol_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiPatrol_OnEvent18(void *self_raw, void *ctrl_raw);
void EnbGhostAiPatrol_OnEvent19(void *self_raw);
void EnbGhostAiPatrol_OnEvent20(void *self_raw, void *ctrl_raw);

void *EnbGhostAiStop_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiStop_GetModeId(void *self_raw);
void *EnbGhostAiStop_GetModeName(void *self_raw);
s32 EnbGhostAiStop_IsActive(void *self_raw);
f32 EnbGhostAiStop_GetBlendWeight(void *self_raw);
void EnbGhostAiStop_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStop_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStop_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStop_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStop_OnEvent18(void *self_raw, void *ctrl_raw);
void EnbGhostAiStop_OnEvent19(void *self_raw);
void EnbGhostAiStop_OnEvent20(void *self_raw, void *ctrl_raw);

void *EnbGhostAiStandby_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiStandby_GetModeId(void *self_raw);
void *EnbGhostAiStandby_GetModeName(void *self_raw);
s32 EnbGhostAiStandby_IsActive(void *self_raw);
f32 EnbGhostAiStandby_GetBlendWeight(void *self_raw);
void EnbGhostAiStandby_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStandby_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStandby_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStandby_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiStandby_OnEvent18(void *self_raw, void *ctrl_raw);
void EnbGhostAiStandby_OnEvent19(void *self_raw);
void EnbGhostAiStandby_OnEvent20(void *self_raw, void *ctrl_raw);

void *EnbGhostAiNone_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiNone_GetModeId(void *self_raw);
void *EnbGhostAiNone_GetModeName(void *self_raw);
f32 EnbGhostAiNone_GetEnvParam(void *self_raw);
void EnbGhostAiNone_OnSteerZero(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiNone_OnSteerTurn(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiNone_OnSteerStop(void *self_raw, void *ctrl_raw, const void *query_raw);
void EnbGhostAiNone_OnSteerMove(void *self_raw, void *ctrl_raw, const void *query_raw);

void *EnbGhostAiAlert_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostAiAlert_GetModeId(void *self_raw);
void *EnbGhostAiAlert_GetModeName(void *self_raw);

#endif /* ACTOR_GHOST_AI_MODE_VTABLES_H */
