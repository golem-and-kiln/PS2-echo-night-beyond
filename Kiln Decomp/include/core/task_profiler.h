#ifndef CORE_TASK_PROFILER_H
#define CORE_TASK_PROFILER_H

#include "common.h"
#include "types/all_types.h"

EnbPerfSpan *EnbPerfSpan_Init(EnbPerfSpan *span);
EnbPerfCounter *EnbPerfCounter_Init(EnbPerfCounter *counter);
EnbPerfSampleBank *EnbPerfSampleBank_Construct(EnbPerfSampleBank *bank);
EnbPerfSpan *EnbPerfCounter_StopSample(EnbPerfSpan *span);
EnbPerfFrameStats *EnbPerfFrameStats_Construct(EnbPerfFrameStats *stats);
EnbPerfGraphState *EnbPerfGraphState_SampleStart(EnbPerfGraphState *state);
void *EnbProfileStack_SetActive(void *stack_ptr);
EnbTaskHookNode *EnbPerfTaskDrawNode_Init(EnbTaskHookNode *node);
EnbTaskHookNode *EnbPerfTaskUpdateNode_Init(EnbTaskHookNode *node);
void *EnbPrintLineItem_Destroy(void *self_raw, s16 delete_flag);
void *EnbPrintLineItem_Construct(void *item_raw);
void *EnbPrintOwnedBufSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbPrintOwnedBufBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbPrintSlot_Destroy(void *self_raw, s16 delete_flag);
EnbPrintSlot *EnbPrintSlot_Construct(EnbPrintSlot *slot);

#endif /* CORE_TASK_PROFILER_H */
