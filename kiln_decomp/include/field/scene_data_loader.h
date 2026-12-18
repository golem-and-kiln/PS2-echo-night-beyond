#pragma once

#include "common.h"
#include "types/all_types.h"

void EnbSceneDataLoader_LoadResourceTxt(void *loader, const char *path);
void *EnbMapEnvStreamSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayOwnedBufSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbStayDataNodeArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbArrayStorage_ResetZero9(void *arr_raw);
void *EnbStayNameAndPtrArray_Construct(void *pair_raw);
void *EnbSceneSubList9bc_Destroy(void *self_raw, s16 delete_flag);
void *EnbDynArrayPtr_BaseDestroy(void *self_raw, s16 delete_flag);
