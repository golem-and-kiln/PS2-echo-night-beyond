#ifndef ENB_FIELD_GHOST_SCENE_DISPATCH_H
#define ENB_FIELD_GHOST_SCENE_DISPATCH_H

/* Scene object lookup, actor attachment/spawn placement, rendering, and teardown. */

#include "common.h"

#define ENB_SCENE_COLOR_INV_255_F32 (1.0f / 255.0f)

void *EnbScene_FindObjectByName(void *scene_raw, const char *name);
s32 EnbScene_DetachGhostActor(void *scene_raw, void *actor_raw);
s32 EnbGhostLayout_ApplySpawnPose(void *scene_obj, void *voice_sub, const void *pose_desc);
s32 EnbScene_AttachGhostActor(void *scene_raw, void *actor_raw);
s32 EnbGhostLayout_ApplySpawnIndex(void *scene_obj, void *voice_sub, s32 entry_idx);
void EnbGhostScene_Render(void *scene_obj, void *viewport_raw, void *renderer_raw);
void EnbGhostScene_DefaultRenderPass(void *scene_raw, void *viewport_raw);
void EnbGhostScene_StepDispatchFixed(void *scene_raw, f32 dt);
void EnbGhostLayout_StepFrame(void *scene_obj, f32 dt);
void EnbGhostLayout_Cleanup(void *layout);
const void *EnbGhostScene_GetTypeInfo(void);

#endif /* ENB_FIELD_GHOST_SCENE_DISPATCH_H */
