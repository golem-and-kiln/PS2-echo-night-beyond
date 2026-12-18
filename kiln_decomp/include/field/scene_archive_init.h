#pragma once

#include "common.h"
#include "types/all_types.h"

void *EnbSceneArchive_Construct(void *loader_raw);
void *EnbSceneStreamSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneStreamSlotAlt1_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneStreamSlotAlt2_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneStreamSlotAlt4_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneStreamSlotAlt6_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocPoseMap_Construct(void *pair_raw);
void *EnbDocKeyMap_Construct(void *pair_raw);
void *EnbDocGridSet_Construct(void *grid_raw);
void *EnbDocDynArrayPair_Construct(void *pair_raw);
void *EnbDocDynArrayPair_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocDynArrayBase_ResetVtable(void *self_raw, s16 delete_flag);
void *EnbStayOwnedBufSub_Construct(void *self_raw);
void *EnbStayOwnedBufBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayDataNodeList_Construct(void *self_raw);
void *EnbStayDataNodeBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbArrayStorage_ConstructZero9(void *arr_raw);
s32 EnbDebugShaderArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
void *EnbDebugShaderEntry_Construct(void *entry_raw);
s32 EnbMapEnvLayer_LoadCharaModels(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
