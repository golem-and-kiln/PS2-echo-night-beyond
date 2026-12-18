#ifndef CAMERA_MONITOR_CAM_SCENE_H
#define CAMERA_MONITOR_CAM_SCENE_H

#include "common.h"
#include "types/all_types.h"

void EnbMonitorCamSub_StepInput(void *sub_raw, void *pad_input_raw, f32 dt);
void *EnbMonitorCamSub_GetActiveCamSlot(const void *sub_raw);
void EnbMonitorCamSub_Render(void *sub_raw, void *viewport_raw);
void EnbMonitorCamSub_UpdateSubWindowLayouts(void *layout_tbl_raw);
void EnbMonitorCamSub_Step(void *sub_raw, void *pad_input_raw, f32 dt);
void EnbMonitorCamSub_ResetSceneRef(void *sub_raw);
void EnbMonitorCamSub_ActivateScene(void *sub_raw);
s32 EnbMonitorCamSub_BindScene(void *sub_raw, void *scene_raw);
s32 EnbMonitorCamRefArray_AllocFormatted(void *arr_raw, s32 count, const char *fmt, ...);
void *EnbMonitorCamRef_Construct(void *ref_raw);
const void *EnbMonitorCamSub_GetTypeDesc(void *sub_raw);

#endif /* CAMERA_MONITOR_CAM_SCENE_H */
