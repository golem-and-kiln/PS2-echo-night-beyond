#ifndef FIELD_GHOST_LAYOUT_INIT_H
#define FIELD_GHOST_LAYOUT_INIT_H

#include "types/all_types.h"

const char *EnbGhostLayout_GetDefaultEmptyName(void *unused_obj);
void *EnbMapEnvLayerC_Destroy(void *layer_raw, s16 delete_flag);
void *EnbRefCountedHandle_Destroy(void *handle_raw, s16 delete_flag);
void *EnbMapObjGroupNode_Destroy(void *node_raw, s16 delete_flag);
void *EnbMapEnvLayerB_Destroy(void *layer_raw, s16 delete_flag);
void *EnbMapEnvLayerA_Destroy(void *layer_raw, s16 delete_flag);
void *EnbGhostSub4E60_Construct(void *sub_raw);
void *EnbGhostDrawHookNode_Construct(void *node_raw);
void *EnbMapEnvGroupSubA_Destroy(void *sub_raw, s16 delete_flag);
void *EnbMapEnvGroupSubB_Destroy(void *sub_raw, s16 delete_flag);
void *EnbMapEnvLayerC_Construct(void *layer_raw);
void *EnbMapEnvLayerC_DestroyBase(void *layer_raw, s16 delete_flag);
void *EnbGhostHandle4D6C_Construct(void *handle_raw);
void *EnbArrayStorage_ConstructEmpty(void *arr_raw);
void *EnbGhostExtra4CE0_Construct(void *extra_raw);
void *EnbMapObjGroupNode_Construct(void *node_raw);
void *EnbMapObjSubGroup_DestroyBase(void *sub_raw, s16 delete_flag);
void *EnbArrayStorage_ConstructAltA(void *arr_raw);
void *EnbArrayStorage_ConstructAltB(void *arr_raw);
void *EnbNavCountPair_Construct(void *pair_raw);
void *EnbMapEnvLayerB_Construct(void *layer_raw);
void *EnbGhostFogWrap_ConstructWrap(void *wrap_raw);
void *EnbMapEnvLayerA_Construct(void *layer_raw);
void *EnbArrayStorage_ConstructNameSlot(void *arr_raw);
void *EnbGhostModelSystem_Construct(void *sys_raw);
void *EnbGhostPathChain_Construct(void *chain_raw);

#endif /* FIELD_GHOST_LAYOUT_INIT_H */
