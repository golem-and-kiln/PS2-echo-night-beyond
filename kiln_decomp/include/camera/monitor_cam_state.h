#ifndef CAMERA_MONITOR_CAM_STATE_H
#define CAMERA_MONITOR_CAM_STATE_H

#include "common.h"
#include "types/all_types.h"

void EnbMonitorSceneMgr_EnsureDefaultCam(void *mgr_raw);
void EnbMonitorSceneMgr_StepFadeState(void *mgr_raw);
void EnbMonitorSceneMgr_BeginReturnFade(void *mgr_raw);
void EnbMonitorSceneMgr_ForceDone(void *mgr_raw);
s32 EnbMonitorSceneMgr_RequestPastVision(void *mgr_raw, s32 scene_id);
s32 EnbMonitorSceneMgr_RenderDispatch(void *mgr_raw, void *viewport_raw);
f32 EnbMonitorSceneMgr_StepCam(void *mgr_raw, void *input_raw, f32 dt);
void EnbMonitorSceneMgr_Close(void *mgr_raw);
void *EnbMonitorSceneMgr_Destroy(void *self_raw, s16 delete_flag);
s32 EnbMonitorSceneMgr_Open(void *mgr_raw, void *scene_raw);
void *EnbMonitorSceneMgr_Construct(void *mgr_raw);
void *EnbMonitorCamSlot_Destroy(void *self_raw, s16 delete_flag);
const void *EnbMonitorSceneMgr_GetTypeDesc(void *mgr_raw);
void EnbMonitorCamSlot_Noop(void *slot_raw);
void EnbMonitorCamSlot_DrawFilter(void *slot_raw, void *viewport_raw);
void EnbMonitorCamSlot_Step(void *slot_raw, f32 dt);
void EnbMonitorCamSlot_OnDetach(void *slot_raw);
s32 EnbMonitorCamSub_SetActiveLabel(void *sub_raw, const char *label);
s32 EnbMonitorCamSub_CheckAndFade(void *sub_raw);

#endif /* CAMERA_MONITOR_CAM_STATE_H */
