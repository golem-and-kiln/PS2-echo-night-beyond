#pragma once

#include "common.h"
#include "types/all_types.h"

void EnbStayData_AttachDebugMenu(EnbSceneDataLoader *stay_data, EnbDebugPanel *panel);
void *EnbDebugDrawList_GetSlot(void *list_raw, s32 index);
void *EnbStayData_GetMapObjSlot(EnbStayAssetStoreView *store, s32 index);
void *EnbStayResHolder_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayData_FindEntrance(EnbStayAssetStoreView *store, s32 ctrl_id);
void *EnbSceneDataLoader_SetActive(void *loader_raw);
void *EnbSceneResDb_SetActiveFlag(void *sub_04_raw);
void *EnbStaySlotB0_Construct(void *slot_raw);
void *EnbSceneNameBuf_Construct(void *buf_raw);
void *EnbStayResHolder_SetActive(void *sub_04_raw);
void *EnbStayFogClut_ClearBuffer(void *clut_buf);
