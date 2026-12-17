#ifndef GAME_FIELD_SCENE_OBJ_VM_CMDS_H
#define GAME_FIELD_SCENE_OBJ_VM_CMDS_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"

f32 EnbSceneObj_EvalTargetPower(const EnbSceneObjPowerParams *params, const EnbSceneObjTargetBox *target);
s32 EnbSceneObjCmd_CheckEntityActive(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CheckProgressFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_SetProgressFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_SpawnWorldEcho(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_Slot16Noop(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CheckPlayerHasItem(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_SetDualProgressFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_DispatchOpPair(void *disp_raw, s32 raw_id, s32 slot_val, s32 add_mode);
s32 EnbSceneObjCmd_ExecOpPairStream(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_EvalFlagCompare(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_ClearStreamArgs(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_Slot12Noop(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CopyNodeFlagPair(void *disp_raw, void *stream_raw);
void EnbSceneObjCmd_Slot11Noop(void *disp_raw);
s32 EnbSceneObjCmd_RunFlagTableEntry(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CondOpPairOnFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CheckAllKeyItems(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CheckAllMemosRead(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_TestProgressRange(void *disp_raw);
s32 EnbSceneObjCmd_WriteMaskedProgressFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CheckThresholdExpr(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_CondDualProgressFlag(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_PostTaskVmEvent(void *disp_raw, void *stream_raw);
s32 EnbSceneObjCmd_TriggerVoiceCue(void *disp_raw, void *stream_raw);
void EnbSceneObj_UpdateProgressFlag(void *disp_raw, s32 obj_id, u8 add_flag, s32 val);
s32 EnbSceneObjCmd_SetEntityProgressFlag(void *disp_raw, void *stream_raw);

#endif
