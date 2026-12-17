#ifndef FIELD_GHOST_MANAGER_H
#define FIELD_GHOST_MANAGER_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GHOST_ID_MIN 200
#define ENB_GHOST_ID_MAX 299
#define ENB_GHOST_ID_SPAN_END 300
#define ENB_GHOST_STATE_MISSING 3
#define ENB_GHOST_MGR_INIT_CAP 0x20
#define ENB_GHOST_RES_MGR_ALLOC_SIZE 0x24
#define ENB_GHOST_ACTOR_ALLOC_SIZE 0x1D0
#define ENB_GHOST_WARN_LOAD_SCENE_LINE 0x2B5
#define ENB_GHOST_WARN_SCENE_MISMATCH_LINE 0x2CB
#define ENB_GHOST_WARN_FOG_PARAM_LINE 0x2F1
#define ENB_GHOST_WARN_RES_LOAD_LINE 0x35C
#define ENB_GHOST_FOG_NOTIFY_ARG1 0x4E20
#define ENB_GHOST_FOG_NOTIFY_ARG2 0x004E0001U

void *EnbGhostMi3ObjArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostManager_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostByteArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostResManager_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostManager_ResetHeader(void *mgr_raw);
s8 EnbGhostManager_GetFlagForId(void *mgr_raw, s32 ghost_id);
s32 EnbGhostManager_SpawnGhost(void *mgr_raw, void *layout_raw, s32 ghost_id, s32 param3);
void *EnbGhostIterPair_Set(void *pair_raw, void *first, void *second);
s8 *EnbGhostByteArray_GetEnd(void *arr_raw);
void EnbGhostByteArray_InsertAt(void *arr_raw, s32 index, const s8 *val_ptr);
s8 *EnbGhostByteArray_At(void *arr_raw, s32 index);
void *EnbGhostManager_AllocActor(void *mgr_raw, s32 ghost_id, void *layout_raw);
void *EnbGhostManager_UpdateSlot(void *mgr_raw, void **slot_ptr, void *layout_raw, f32 dt);
void EnbGhostManager_NotifyFogChanged(void *mgr_raw, const s32 *param);
void EnbGhostManager_MarkIdActive(void *mgr_raw, s32 ghost_id);
void EnbGhostManager_OnLoadScene(void *mgr_raw, void *scene_raw);
void *EnbGhostManager_FindById(void *mgr_raw, s32 ghost_id);
void EnbGhostManager_UpdateAll(void *mgr_raw, void *layout_raw, f32 dt);
void EnbGhostStateList_Clear(void *list_obj);
s32 EnbGhostManager_Init(void *mgr_raw, void *world_or_scene);
void *EnbGhostResRefListSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostResRefListBase_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostByteArray_InitWithCapacity(void *arr_raw, s32 capacity);
s32 EnbGhostArrayStorage_AllocBytes(void *storage_raw, s32 byte_count, const char *fmt, ...);
const void *EnbGhostManager_GetMessageMap(void);

#endif /* FIELD_GHOST_MANAGER_H */
