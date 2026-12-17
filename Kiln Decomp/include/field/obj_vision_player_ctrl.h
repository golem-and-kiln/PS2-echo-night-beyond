#ifndef FIELD_OBJ_VISION_PLAYER_CTRL_H
#define FIELD_OBJ_VISION_PLAYER_CTRL_H

#include "common.h"
#include "types/all_types.h"

void EnbObjVisionScene_Reset(void *scene_raw);
void EnbObjVisionScene_Draw(void *scene_raw, void *viewport_raw);
void EnbObjVisionScene_Step(void *scene_raw, void *input_raw, f32 dt);
void EnbObjVisionScene_NoOp(void *scene_raw);
s32 EnbPlayerCtrlScene_ResetState(void *scene_raw);
s32 EnbPlayerCtrlScene_RequestTimeStop(void *scene_raw, void *caller_raw);
s32 EnbPlayerCtrlScene_ClearTimeStop(void *scene_raw);
s32 EnbPlayerCtrlScene_BeginFadeOutSub(void *scene_raw, void *sub_raw);
s32 EnbPlayerCtrlScene_BeginFadeOutSaveMenu(void *scene_raw);
s32 EnbPlayerCtrlScene_BeginFadeOutMenuByCmd(void *scene_raw, const void *cmd_raw);
s32 EnbPlayerCtrlScene_BeginFadeOutMainMenu(void *scene_raw);
s32 EnbPlayerCtrlScene_HandlePauseRequest(void *scene_raw);
s32 EnbPlayerCtrlScene_BeginFadeOutPauseMenu(void *scene_raw);
void EnbPlayerCtrlScene_RenderScene(void *scene_raw, EnbDrawViewport *viewport, s32 draw_filter);
void EnbPlayerCtrlScene_PushAlphaReg(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbPlayerCtrlScene_PushTestReg(EnbGifStreamCursor *cursor, const u64 *reg_val);
s32 EnbPlayerCtrlScene_PollMenuInput(void *scene_raw, const void *input_raw);
void EnbPlayerCtrlScene_StepFadeOutPause(void *scene_raw, void *input_raw, f32 dt);
void EnbPlayerCtrlScene_StepFadeOutMenu(void *scene_raw, const void *input_raw);
void EnbPlayerCtrlScene_StepActive(void *scene_raw, void *input_raw, f32 dt);
void EnbPlayerCtrlScene_Exit(void *scene_raw);
void EnbPlayerCtrlScene_Draw(void *scene_raw, EnbDrawViewport *viewport);
void EnbPlayerCtrlScene_Step(void *scene_raw, void *input_raw, f32 dt);
void EnbPlayerCtrlScene_Enter(void *scene_raw);
void *EnbPlayerCtrlScene_Construct(void *scene_raw, void *world_raw, void *ui_ctrl_raw);

#endif /* FIELD_OBJ_VISION_PLAYER_CTRL_H */
