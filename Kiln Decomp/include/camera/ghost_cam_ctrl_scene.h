#ifndef CAMERA_GHOST_CAM_CTRL_SCENE_H
#define CAMERA_GHOST_CAM_CTRL_SCENE_H

#include "common.h"
#include "types/all_types.h"

void *EnbMonitorCamSceneBase_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostSceneTimer_Update(void *self_raw, f32 dt);
void EnbGhostSceneTimer_Trigger(void *self_raw, s32 arg);
void EnbGhostVisionBase_Noop00(void *self_raw);
s32 EnbGhostVisionBase_ReturnZero03(void *self_raw);
s32 EnbGhostVisionBase_ReturnOne01(void *self_raw);
s32 EnbGhostVisionBase_ReturnZero04(void *self_raw);
void EnbGhostVisionBase_Noop06(void *self_raw);
s32 EnbGhostVisionSub_ReturnOne04(void *self_raw);
u32 EnbGhostCamCtrl_GetPresetModeWord(const void *ctrl_raw);
const void *EnbGhostCamCtrl_GetPresetDocPtr(const void *ctrl_raw);
void EnbGhostCamCtrl_ForwardMsg1C(void *ctrl_raw, void *target_raw);
void *EnbGhostTriggerSlot_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostCamCtrl_CanActivate(void *ctrl_raw);
void EnbGhostCamCtrl_Slot00Noop(void *ctrl_raw);
void EnbGhostCamCtrl_Slot03Noop(void *ctrl_raw);
void EnbGhostCamCtrl_Slot04Noop(void *ctrl_raw);
void EnbGhostCamCtrl_Slot05Noop(void *ctrl_raw);
void EnbGhostSceneMgr_InitChannelsThunk(void *mgr_raw);
void EnbGhostSceneMgr_Slot06Noop(void *mgr_raw);
void EnbGhostSceneMgr_Slot07Noop(void *mgr_raw);
void *EnbMonitorSceneMgr_BaseDestroy(void *self_raw, s16 delete_flag);
void *EnbPtrArray_IndexU32(void *base_raw, s32 index);
void *EnbByteOffset_Add(void *base_raw, s32 offset);
const f32 *EnbMath_ClampF32PtrAlt(const f32 *min_v, const f32 *val, const f32 *max_v);
void EnbMonitorCamSub_RenderThunk(void *sub_raw, void *viewport_raw);
void *EnbGhostSubsys_DestroyThunk(void *sub_raw, s16 delete_flag);
void EnbMonitorCamSlot_DrawFilterThunk(void *sub_raw, void *viewport_raw);
void *EnbMonitorCamSlot_DestroyThunk(void *sub_raw, s16 delete_flag);
s32 EnbMonitorSceneMgr_RenderDispatchThunk(void *sub_raw, void *viewport_raw);
void *EnbMonitorSceneMgr_BaseDestroyThunk(void *sub_raw, s16 delete_flag);
void EnbGhostCamCtrl_NoopThunk(void *sub_raw);
void *EnbGhostTriggerSlot_DestroyThunk(void *sub_raw, s16 delete_flag);
s32 EnbGhostCamCtrl_CanActivateSubThunk(void *sub_raw);

#endif /* CAMERA_GHOST_CAM_CTRL_SCENE_H */
