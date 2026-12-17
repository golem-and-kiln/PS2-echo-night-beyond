#ifndef FIELD_WORLD_SCENE_MGR_H
#define FIELD_WORLD_SCENE_MGR_H

#include "types/all_types.h"

#define ENB_FOG_STAT_KEY_BASE 0x75300000U
#define ENB_WORLD_SRC_LINE_FOG 0xAE6
#define ENB_WORLD_SRC_LINE_DOOR 0x922
#define ENB_SCENE_SPAWN_ANCHOR_ID 0x4E2F
#define ENB_SCENE_MSG_ENTER 0x50E
#define ENB_SCENE_MSG_EXIT 0x50F
#define ENB_SCENE_MSG_DOOR_NOTIFY 0x51A
#define ENB_SCENE_MSG_SOUND_NOTIFY 0x526
#define ENB_GHOST_SCENE_SIZE 0x4EB0
#define ENB_SFX_STEP_WIDTH 320.0f
#define ENB_SFX_STEP_HEIGHT 200.0f
#define ENB_WORLD_DIST_FLT_MAX_BITS 0x7F7FFFFFU

s32 EnbWorld_OnMsgSetFogStat(void *world_raw, const void *msg_raw);
s32 EnbWorld_HandleSoundMsg(void *world_raw, const void *msg_raw);
char *EnbWorld_FormatSoundBankName(char *dst, const char *fmt, ...);
void *EnbWorld_FindSceneByName(void *world_raw, const char *scene_name);
void *EnbWorld_LoadScene(void *world_raw, const char *scene_name);
void EnbWorld_SendMsgToActiveScene(void *world_raw, void *viewport_raw, void *renderer_raw);
void EnbWorld_TrimOldestScene(void *world_raw);
void EnbWorld_UnloadAllScenes(void *world_raw);
void *EnbWorld_SwitchScene(void *world_raw, const char *scene_name);
void EnbWorld_StepScene(void *world_raw, void *scene_raw, f32 dt);
void EnbWorld_StepActiveVoiceScene(void *world_raw, f32 dt);
void EnbWorld_DeactivateCurrentScene(void *world_raw);
void *EnbWorld_EnterScene(void *world_raw, const char *scene_name);
void *EnbWorld_TransitionToScene(void *world_raw, const char *scene_name, s32 spawn_idx);
void *EnbWorld_TransitionToEntry(void *world_raw, const char *scene_name, s32 entry_idx);
void *EnbWorld_GetInnerTarget5C(void *holder_raw);
void EnbWorld_Reset(void *world_raw);
void *EnbWorld_Construct(void *world_raw, void *app_raw);
void *EnbGhostScene_FindNearestSpawnPoint(void *scene_raw, const EnbVec3f *pos, f32 max_dist);
void *EnbGhostScene_FindNearestSpawnEntry(void *scene_raw, const EnbVec3f *pos, f32 max_dist);

#endif /* FIELD_WORLD_SCENE_MGR_H */
