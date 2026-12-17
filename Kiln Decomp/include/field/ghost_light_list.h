#ifndef FIELD_GHOST_LIGHT_LIST_H
#define FIELD_GHOST_LIGHT_LIST_H

#include "common.h"
#include "types/all_types.h"

void *EnbGhostLightList_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostLightEntry_DeleteThunk(void *entry_raw);
void *EnbGhostLightEntry_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostLightList_SubmitPass(void *self_raw, void *viewport_raw);

s32 EnbGhostLightList_AddDualScale(void *list_raw, const void *pos_raw, const void *rgba_raw, f32 scale_xz, f32 scale_y);
s32 EnbGhostLightList_AddUniformScale(void *list_raw, const void *pos_raw, const void *rgba_raw, f32 scale);
s32 EnbGhostLightList_AddMatrixEntry(void *list_raw, const void *mat_raw, const void *rgba_raw);
void EnbGhostLightList_ResetCount(void *list_raw);
void EnbGhostLightList_Clear(void *list_raw);
void *EnbDrawLightRig_Construct(void *rig_obj);
void *EnbGhostLightUnit_Destroy(void *self_raw, s16 delete_flag);

void *EnbGhostLightUnit_DestroyThunk(void *sub_raw, s16 delete_flag);
void EnbGhostLightList_SubmitPassThunk(void *sub_raw, void *viewport_raw);
void *EnbGhostLightList_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* FIELD_GHOST_LIGHT_LIST_H */
