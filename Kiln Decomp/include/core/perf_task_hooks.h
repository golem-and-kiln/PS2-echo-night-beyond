#ifndef CORE_PERF_TASK_HOOKS_H
#define CORE_PERF_TASK_HOOKS_H

#include "common.h"
#include "types/all_types.h"

s32 EnbTaskHookList_ClearRange(void *list_raw, s32 count, s32 param);
void EnbTaskHook_NoopUpdate0(void *self_raw);
void EnbTaskHook_NoopUpdate1(void *self_raw);
void EnbTaskHook_NoopUpdate2(void *self_raw);
void EnbPerfTaskNode_Noop0(void *self_raw);
void EnbPerfTaskNode_Noop1(void *self_raw);
void EnbPerfTaskNode_Noop2(void *self_raw);
void EnbPerfCounter_Noop1(void *self_raw);
void EnbPerfCounter_Noop2(void *self_raw);
void EnbPerfCounter_Noop3(void *self_raw);
void *EnbPerfCounterTask_Destroy(void *self_raw, s16 delete_flag);
s32 EnbPerfCounterTask_Slot03(void *task_raw);
s32 EnbPerfCounterTask_Slot02(void *task_raw);
void EnbPerfCounterTask_OnUpdate(void *task_raw);
s32 EnbPerfCounterTask_Slot06(void *task_raw);
void EnbPerfCounterTask_Slot05(void *task_raw);
s32 EnbPerfCounterTask_Slot04(void *task_raw);
s32 EnbProfile_TimerIntcHandler(s32 cause);

#endif /* CORE_PERF_TASK_HOOKS_H */
