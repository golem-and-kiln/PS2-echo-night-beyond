#ifndef GAME_FIELD_SCENE_OBJ_VM_DISPATCH_H
#define GAME_FIELD_SCENE_OBJ_VM_DISPATCH_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "field/scene_obj_vm_cmds.h"

s32 EnbSceneObj_SetNodeStateAndDispatch(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_PushTwoOps(void *disp_raw, void *stream_raw);
s32 EnbSceneObjState_Slot11Noop(void *disp_raw);
s32 EnbSceneObjCmd_SetNodeProgressFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_ExecRandomTargetStep(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_PostSceneTaskEvent(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CheckStreamArgPair(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_PushOneOp(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_WriteSlotWord(void *disp_raw, void *stream_raw);
void EnbSceneObjState_Slot10Noop(void *disp_raw);
s32 EnbSceneObjCmd_CopyNodeWord(void *disp_raw, void *stream_raw);
void EnbSceneObjState_Slot09Noop(void *disp_raw);
s32 EnbSceneObjCmd_CheckNodeWord(void *disp_raw, void *stream_raw);
void EnbSceneObjState_GetTargetOffset(void *disp_raw);
void EnbSceneObjNode_GetRefType(void *node_raw, s32 bit_val);
s32 EnbSceneObjNode_SetWorldFlagA(void *disp_raw);
void EnbSceneObjState_Slot13Noop(void *disp_raw);
s32 EnbSceneObjNode_DispatchAndClearAudio(void *disp_raw, void *stream_raw);
s32 EnbSceneObjNode_PlaySfxDirectional(void *disp_raw, void *stream_raw);
s32 EnbSceneObjNode_Slot15Noop(void *disp_raw);
s32 EnbSceneObjNode_SetStateWord(void *disp_raw, void *stream_raw);
s32 EnbSceneObjNode_SyncKeyframeAudio(void *disp_raw, void *stream_raw, f32 dt);
u8 EnbSceneObjNode_ResetTimerNoop(EnbSceneObjKeyframeIter *iter);
s32 EnbSceneObjNode_GetTimerFlag(const EnbSceneObjKeyframeIter *iter);
void EnbSceneObjNode_SetTimerFlag(EnbSceneObjKeyframeIter *iter);
const u8 **EnbSceneObjNode_GetTimerPtr(EnbSceneObjKeyframeIter *iter);
s32 EnbSceneObjNode_Slot13Noop(void *disp_raw);
s32 EnbSceneObjNode_ReadWorldFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjNode_ReadWorldWord(void *disp_raw, void *stream_raw);
void EnbSceneObjNode_SetEnabled(void *node_raw, s32 enabled);
s32 EnbSceneObjNode_CheckFlagTrigger(void *disp_raw, void *stream_raw);
s32 EnbSceneObjNode_GetFlagValue(void *disp_raw, void *stream_raw);
s32 EnbSceneObjStream_SetParam(void *disp_raw, void *stream_raw);
s32 EnbSceneObjStream_GetParam(void *disp_raw, void *stream_raw);
void EnbSceneObjNode_Slot10Noop(void *disp_raw);
s32 EnbSceneObjStream_EvalCond(void *disp_raw);
s32 EnbSceneObjStream_ApplyProgressOp(void *disp_raw, void *stream_raw);
s32 EnbSceneObjStream_TriggerRandomFilter(void *disp_raw, void *stream_raw);
s32 EnbSceneObjStream_RollRandomChoice(void *disp_raw, void *stream_raw);

s32 EnbSceneObj_EvalJudgeExpr(void *judge_raw);

#endif
