#ifndef RENDER_DRAW_TARGET_POOL_H
#define RENDER_DRAW_TARGET_POOL_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

void EnbDrawTargetPool_AddDoorRig(void *pool_obj, void *slot_obj, void *door_obj);
void EnbDrawTargetPool_RemoveDoorRig(void *pool_obj, void *slot_obj, void *door_obj);
void EnbDrawTargetPool_DestroySlotArray(EnbDrawTargetPool *pool, EnbDrawTargetNodeSlot *slot);
void EnbDrawTargetPool_SpawnTransformedNodes(EnbDrawTargetPool *pool, EnbDrawTargetNodeSlot *slot, const EnbGhostTargetLightDesc *lights, s32 count, const EnbMat44 *mat);
EnbGhostTargetNode *EnbDrawTargetPool_AllocNodeArray(EnbDrawTargetNodeSlot *slot, s32 count, const char *fmt, ...);
void EnbDrawTargetPool_RenderScene(void *pool_obj, void *render_ctx, void *render_flags, void *render_param);
void EnbDrawTargetPool_ClearFlags(EnbDrawTargetPool *pool);
void EnbGhostTargetPool_StepFixed(void *pool_head, f32 dt);
void EnbGhostTargetPool_StepFrame(void *pool_head);
void EnbGhostTargetPool_Reset(void *pool_head);
void *EnbDrawTargetPool_Cleanup(void *self_raw, s16 delete_flag);
void *EnbDrawTargetPool_Construct(void *pool_raw);
void EnbDrawTargetFrustum_DefaultInit(EnbSpanFrustumState *frustum);

#endif /* RENDER_DRAW_TARGET_POOL_H */
