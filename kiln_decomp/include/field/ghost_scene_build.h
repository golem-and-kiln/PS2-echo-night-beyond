#ifndef ENB_FIELD_GHOST_SCENE_BUILD_H
#define ENB_FIELD_GHOST_SCENE_BUILD_H

/* Scene runtime object construction, array allocation, resource loading, and destructors. */

#include "common.h"
#include "types/all_types.h"

#define ENB_SCENE_RENDER_SLOT_NODE_ALLOC_BYTES 0xB0U
#define ENB_SCENE_OBJ_ELEM_SIZE                0x160
#define ENB_CHARA_SLOT_ELEM_SIZE               0x1D0
#define ENB_MONITOR_CAM_ELEM_SIZE              0x1480
#define ENB_SCENE_COLOR_INV_255                (1.0f / 255.0f)
#define ENB_SCENE_SHADOW_PARAM_A_F32           0.35f
#define ENB_SCENE_SHADOW_PARAM_B_F32           0.40f
#define ENB_SCENE_DOC_FLAG_STAGE_MASK          0x75300000U
#define ENB_SCENE_WORLD_CPP_ERR_LINE           0x544

void *EnbGhostRenderSlotNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSceneObjRoot_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostScene_BuildScene(void *scene_raw, const void *load_args);
s32 EnbGhostScene_AllocMapObjArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
s32 EnbGhostScene_AllocCharaArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
void *EnbGhostCharaSlot_Construct(void *chara_raw);
void *EnbGhostSceneObjSlot_Construct(void *obj_raw);
void *EnbGhostSubNodeA_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSubNodeB_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSubNodeC_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSubNodeD_Destroy(void *self_raw, s16 delete_flag);
void EnbPtrArrayCursor_Init(void *cursor_raw, void *items, s32 capacity);
void *EnbPtrArrayCursor_GetSlot(void *cursor_raw, s32 idx);
s32 EnbPtrStorage_AllocDefault(EnbArrayStorage *arr, s32 count);
s32 EnbPtrStorage_AllocTagged(EnbArrayStorage *arr, s32 count, const char *fmt, ...);
s32 EnbGhostLayout_LoadResources(void *scene_obj, const void *load_args);

#endif /* ENB_FIELD_GHOST_SCENE_BUILD_H */
