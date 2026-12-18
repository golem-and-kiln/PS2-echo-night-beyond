#ifndef CORE_TASK_HOOKS_THUNKS_H
#define CORE_TASK_HOOKS_THUNKS_H

#include "common.h"
#include "types/all_types.h"

void *EnbPerfTaskUpdateNode_Destroy(void *self_raw, s16 delete_flag);
void EnbPerfTaskUpdateNode_OnPostUpdate(void *self_raw);
void EnbPerfTaskUpdateNode_OnLateUpdate(void *self_raw);
void EnbPerfTaskUpdateNode_OnUpdate(void *self_raw);
void EnbPerfTaskDrawNode_OnLateUpdate(void *self_raw);
void EnbPerfTaskDrawNode_OnUpdate(void *self_raw);
void *EnbPerfTaskDrawNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneDataLoader_BaseCleanupThunk(void *self_raw, s16 delete_flag);
void EnbEcho3App_BaseNoopStepThunk(void *self_raw);
void *EnbEcho3App_BaseDestroyThunk(void *self_raw, s16 delete_flag);
void *EnbEcho3App_TaskListDestroyThunk(void *self_raw, s16 delete_flag);
void *EnbPtr_AdvanceBytes(void *base, s32 offset);
void *EnbPtr_AdvanceBytesAlt(void *base, s32 offset);
EnbStayDataEntry *EnbStayDataEntry_ResetState(EnbStayDataEntry *entry);
void EnbTweakerPropSchema_ResetState(void *schema_raw);
s32 EnbDebugWidget_HasAncestor(const void *node_raw, const void *target_raw);
void *EnbDebugTextDraw_Destroy(void *self_raw, s16 delete_flag);

#endif /* CORE_TASK_HOOKS_THUNKS_H */
