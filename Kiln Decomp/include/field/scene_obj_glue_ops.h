#ifndef GAME_FIELD_SCENE_OBJ_GLUE_OPS_H
#define GAME_FIELD_SCENE_OBJ_GLUE_OPS_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "field/scene_obj_ctrl_core.h"

void EnbSceneObjCtrl_DispatchWorldMsgs(void *disp_raw, s32 target_id, s32 msg_id, s32 param3);
void EnbSceneObjCtrl_RunJudgeStream(void *disp_raw, s32 trigger_code);
void EnbSceneObjCtrl_SetWorldInt(void *disp_raw, s32 index, s32 val);
s32 EnbSceneObjCtrl_GetWorldInt(void *disp_raw, s32 index);
void EnbSceneObjCtrl_SetWorldFlag(void *disp_raw, s32 index, u8 val);
s32 EnbSceneObjCtrl_GetWorldFlag(void *disp_raw, s32 index);
s32 EnbSceneObjCtrl_ApplyFilterSlot(void *target_raw, void *pair_raw);
void EnbSceneObjCtrl_InvokeCmdTable(void *judge_raw, const u32 *cmd_word_ptr);
void *EnbAudioChannelAdapter_Destroy(void *self_raw, s16 delete_flag);
void EnbSceneObjCtrl_ConstructAdapter(void *disp_raw);
void EnbSceneObjNode_GetSubSlot22(void *self_raw);
void EnbSceneObjCtrl_TriggerSoundStream(void *disp_raw, s32 unused_arg, const EnbSceneObjSoundStreamReq *req);
void EnbSceneObjCtrl_ResetTypeSlot(void *disp_raw);
void EnbSceneObjCtrl_IsTargetActive(void *disp_raw, s32 unused_arg, const EnbVec3f *local_vec);
void EnbSceneObjCtrl_RegisterVmCmds(void *disp_raw, void *msg_raw);
void EnbSceneObjCtrl_RegisterNoop(void *disp_raw);
void EnbSceneObjCtrl_ResolveTargetId(void *disp_raw, const EnbSceneObjCmdMsg *msg);
void EnbSceneObjCtrl_PlaySfxAtWorldPos(void *disp_raw, const EnbSceneObjCmdMsg *msg);
void EnbSceneObjCtrl_PlaySfxFromEntity(void *disp_raw, const EnbSceneObjCmdMsg *msg_holder, const EnbSceneObjSfxMsg *sfx_msg);
void EnbSceneObjCtrl_PlaySfxFromWorld(void *disp_raw, const EnbSceneObjCmdMsg *msg);
void EnbSceneObjCtrl_RegisterSfxCmds(void *disp_raw, const EnbSceneObjCmdMsg *msg);
s32 EnbSceneObjNode_Destroy(void *node_raw, s32 a1, s32 a2, s32 a3, s32 a4);
void EnbSceneObjNode_ResetAndEval(void *node_raw, const EnbSceneInstance *scene_inst);

#endif
