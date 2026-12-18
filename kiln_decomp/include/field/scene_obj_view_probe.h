#ifndef GAME_FIELD_SCENE_OBJ_VIEW_PROBE_H
#define GAME_FIELD_SCENE_OBJ_VIEW_PROBE_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "field/scene_obj_vm_dispatch.h"

s32 EnbSceneObj_DebugDrawWorldPose(void *obj_raw, s32 target_id, f32 max_dist_sq, f32 min_deg, f32 max_deg);
s32 EnbSceneObj_DebugDrawLocalPose(void *obj_raw, f32 max_dist_sq, f32 min_deg, f32 max_deg, f32 max_abs_dy);
s32 EnbSceneObj_GetWorldFrameFlag(void *disp_raw);
void EnbSceneObj_LoadFilterTag(void *obj_raw, void *tag_name_arg, void *extra_arg);
void EnbSceneObj_SyncKeyframeTimers(void *obj_raw, u8 mode);

#endif
