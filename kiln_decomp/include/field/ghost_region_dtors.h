#ifndef FIELD_GHOST_REGION_DTORS_H
#define FIELD_GHOST_REGION_DTORS_H

#include "common.h"
#include "types/all_types.h"

void *EnbGhostRegionEntryA_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRegionEntryB_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostCamAux_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostZoneNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRegionEntryAList_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRegionStream_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRegionTable7c_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRegionDrawObj_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostCamAux_Construct(void *aux_raw);
void *EnbGhostCamAuxRect_Init(void *rect_raw);
void *EnbGhostRegionTable7c_Construct(void *self_raw);
void *EnbGhostRegionTable7cSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRegionStreamBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostWorldRegionNode_Construct(void *self_raw);
const void *EnbGhostCamAux_GetTypeDesc(void *self_raw);
void EnbGhostCamQuery_SetActorArg(void *query_raw, void *actor_raw);
void EnbGhostCamQuery_TestActor(void *query_raw, void *actor_raw);
s32 EnbGhostCam_RayQuery(void *query_raw, const void *cam_mat, f32 max_dist);

#endif /* FIELD_GHOST_REGION_DTORS_H */
