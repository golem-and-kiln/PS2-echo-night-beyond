#ifndef GAME_FIELD_SCENE_OBJ_CTRL_CORE_H
#define GAME_FIELD_SCENE_OBJ_CTRL_CORE_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"

void **EnbSceneObj_LookupMgrEntry(void **out_ref, void *scene_obj, s32 msg_tag, void *target_name);
void **EnbSceneObj_LookupMgrEntryConst(void **out_ref, void *scene_obj, s32 msg_tag, void *target_name);
void EnbSceneObj_UpdateFilterSub(void *obj_raw, f32 dt);
s32 EnbSceneObj_EvalDefaultJudge(void *judge_raw);
s32 EnbSceneObj_JudgeFlagEq(void *judge_raw, s32 unused_a1, void *stream_raw);
s32 EnbSceneObj_JudgeSlot0Noop(void *judge_raw);
s32 EnbSceneObj_JudgeKeyEq(void *judge_raw, s32 unused_a1, void *key_raw);
s32 EnbSceneObj_JudgeSlot2Noop(void *judge_raw, s32 val, const s32 *expected_ptr);
s32 EnbSceneObj_BindCmdTable(void *judge_raw, s32 cur_val);
s32 EnbSceneObj_EvalJudgeExpr(void *judge_raw);
void EnbSceneObj_Slot08Noop(void *disp_raw);
s32 EnbSceneObj_DispatchMsgRange(void *judge_raw, s32 frame, u32 msg_type);
void EnbSceneObjStream_EvalExpr(void *judge_raw, s32 trigger_code);

#endif
