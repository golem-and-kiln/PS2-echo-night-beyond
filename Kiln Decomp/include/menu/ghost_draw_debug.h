#ifndef ENB_MENU_GHOST_DRAW_DEBUG_H
#define ENB_MENU_GHOST_DRAW_DEBUG_H

/* Scene draw-order debug menu initialization, raycast queries, and env layer accessors. */

#include "common.h"
#include "types/all_types.h"

#define ENB_DRAW_ORDER_INIT_MIN_F32 (-100.0f)
#define ENB_DRAW_ORDER_INIT_MAX_F32 100.0f
#define ENB_DRAW_ORDER_INIT_MAX_NUM 1000
#define ENB_DRAW_ORDER_BUCKET_COUNT 14

void EnbGhostModelSys_InitDrawOrderMenu(void *model_sys_raw, void *scene_raw);
void EnbGhostDraw_RaycastMeshPool(void *query_raw, void *ray_pos, void *pool_storage);
void EnbGhostDraw_RaycastQuery(void *query_obj, const EnbVec4f *origin, const EnbVec4f *dir);
void EnbGhostRayQuery_UpdateFromSlotB(void *query_raw, void *collider_raw);
void EnbGhostRayQuery_SetHitObj(void *query_raw, void *hit_obj);
void EnbGhostRayQuery_UpdateFromSlotA(void *query_raw, void *collider_raw);
u8 EnbGhostRayQuery_EvalSegment(void *query_raw, const void *seg_raw);
void *EnbGhostRayQuery_Construct(void *query_raw, void *scene_raw);
void *EnbMapEnvLayerA_FindTextureById(void *layer_raw, s32 tex_id);
void *EnbMapEnvLayerA_GetEnvGroup(void *layer_raw, s32 group_idx);
void *EnbMapEnvLayerA_GetLinkSlotElem(void *layer_raw, s32 slot_idx, s32 elem_idx);

#endif /* ENB_MENU_GHOST_DRAW_DEBUG_H */
