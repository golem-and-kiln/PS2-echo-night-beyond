#ifndef FIELD_MAIN_GAME_SCENE_MGR_H
#define FIELD_MAIN_GAME_SCENE_MGR_H

#include "common.h"
#include "types/all_types.h"

s32 EnbMainGameSceneMgr_OpenSaveMenu(void *mgr_raw);
s32 EnbMainGameSceneMgr_OpenMainMenu(void *mgr_raw);
s32 EnbMainGameSceneMgr_BeginEvent(void *mgr_raw, void *event_obj);
s32 EnbMainGameSceneMgr_OpenShortcutMenu(void *mgr_raw);
s32 EnbMainGameSceneMgr_BeginObjVision(void *mgr_raw, void *obj_raw);
s32 EnbMainGameSceneMgr_OpenPauseMenu(void *mgr_raw);
s32 EnbMainGameSceneMgr_OpenDramaScene(void *mgr_raw, s32 drama_id);
s32 EnbMainGameSceneMgr_BeginNearestObjVision(void *mgr_raw, void *msg_obj_raw);
s32 EnbMainGameSceneMgr_SetWorldControlLock(void *mgr_raw, s32 lock_flag);
s32 EnbMainGameSceneMgr_DispatchMessage(void *mgr_raw, s32 msg_arg0, s32 msg_id, s32 msg_arg2, s32 msg_arg3);
void EnbMainGameSceneMgr_StepUpdate(void *mgr_raw, void *sprite_cfg_raw, f32 dt);
void EnbMainGameSceneMgr_ResetSubScenes(void *mgr_raw);
void EnbMainGameSceneMgr_InitSubScenes(void *mgr_raw);
void EnbFromLogoSub_Cleanup(void *scene_raw);
void *EnbVoiceMemoryItem_Construct(void *item_raw);
const void *EnbMainGameSceneMgr_GetMsgMap(void);
s32 EnbMainGameSceneMgr_ClearGhostCmd(void *mgr_raw);

#endif /* FIELD_MAIN_GAME_SCENE_MGR_H */
