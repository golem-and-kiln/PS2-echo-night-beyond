#ifndef FIELD_POLIGEKI_SUBGAME_SCENES_H
#define FIELD_POLIGEKI_SUBGAME_SCENES_H

#include "common.h"
#include "types/all_types.h"

void EnbDramaScene_Reset(void *scene_raw);
void EnbDramaScene_StepEnter(void *scene_raw);
void *EnbDramaScene_Construct(void *scene_raw, void *world_raw);
const void *EnbDramaScene_GetMsgMap(void);
void EnbSubGameScene_OnGameOverMsg(void *scene_raw, void *msg_param);
s32 EnbSubGameScene_OnEndingMsg(void *scene_raw);
void EnbSubGameScene_OnToTitleMsg(void *scene_raw, void *msg_param);
s32 EnbSubGameScene_OnReturnTitleMsg(void *scene_raw);
s32 EnbSubGameScene_OnEnterMainMsg(void *scene_raw);
s32 EnbSubGameScene_OnMapChangeMsg(void *scene_raw, void *param_raw);
s32 EnbSubGameScene_OnDoorChangeMsg(void *scene_raw, void *msg_obj_raw);
void EnbSubGameScene_EnterPauseMenu(void *scene_raw);
void EnbSubGameScene_EnterMainMenu(void *scene_raw);
void EnbSubGameScene_EnterSaveMenu(void *scene_raw);
void EnbDramaStage_Exit(void *scene_raw);
void EnbDramaStage_Step(void *scene_raw, void *input_raw, f32 dt);
void EnbDramaStage_Enter(void *scene_raw);
void *EnbSubGameScene_Construct(void *scene_raw, void *world_raw, void *doc_raw, void *stay_sub_raw);
void *EnbMainGameSubScene_Construct(void *scene_raw);
void *EnbMainGameSubScene_Destroy(void *self_raw, s16 delete_flag);
const void *EnbSubGameScene_GetMsgMap(void);
void EnbDramaView_Reset(void *view_raw);
void EnbDramaView_OnDraw(void *view_raw);
void EnbDramaView_Step(void *view_raw, void *input_raw, f32 dt);
void EnbDramaView_Enter(void *view_raw);
void *EnbDramaView_Construct(void *view_raw);

#endif /* FIELD_POLIGEKI_SUBGAME_SCENES_H */
