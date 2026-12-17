#ifndef FIELD_GHOST_ACTOR_H
#define FIELD_GHOST_ACTOR_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GHOST_CAM_REGION_STRIDE 0x1480
#define ENB_GHOST_EVENT_AREA_COUNT 2U
#define ENB_GHOST_EVENT_CODE_SPECIAL 0x63
#define ENB_GHOST_VMD_ACTION_MODE9 9
#define ENB_GHOST_VMD_ACTION_MODE3 3
#define ENB_GHOST_LINE_STEP_Y 0x14
#define ENB_GHOST_WARN_EVENT_AREA_LINE 0x223
#define ENB_GHOST_WARN_LOOK_CAM_LINE 0x204

void *EnbGhostScriptSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSoundRef_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostVmdModel_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSoundSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSoundSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSceneObj_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostFilterObj_Destroy(void *self_raw, s16 delete_flag);
const char *EnbGhostActor_GetNamePtr(void *actor_raw);
void *EnbGhostSub1A8_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRenderHook_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostTrackSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbWorldTrackSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSub1A8_Construct(void *sub_raw);
void *EnbGhostSub1AC_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRenderHook_Construct(void *hook_raw);
void *EnbGhostRenderHookBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSoundArray_ResetZero(void *storage_raw);
void *EnbGhostMi3Array_ResetZero(void *storage_raw);
void *EnbGhostSub_IdentityPtr(void *sub);
void *EnbGhostActor_ConstructBase(void *actor_raw);
s32 EnbGhostActor_GetField18(const void *actor_raw);
void EnbGhost_Noop(void);
void EnbGhostActor_InitRuntimeState(void *actor_raw);
s32 EnbGhostActor_SetSpeedPercent(void *actor_raw, s32 percent);
s32 EnbGhostActor_SetEventArea(void *actor_raw, u32 area_id);
s32 EnbGhostActor_TriggerModelAction(void *actor_raw);
s32 EnbGhostActor_LookCamera(void *actor_raw, u32 cam_id);
s32 EnbGhostActor_HandleEventCode(void *actor_raw, s32 code);
void EnbGhostActor_TriggerVmdMode9(void *actor_raw);
void EnbGhostActor_TriggerVmdMode3(void *actor_raw);
s32 EnbGhostActor_DispatchSlot10(void *actor_raw, s32 p1, s32 p2, s32 p3, s32 p4);
s32 EnbGhostActor_SetVmdAlphaMode(void *actor_raw, u8 mode);
void EnbGhostActor_DrawDebugOverlay(void *actor_raw, s32 x, s32 y);

#endif /* FIELD_GHOST_ACTOR_H */
