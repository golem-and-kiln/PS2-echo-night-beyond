#ifndef SAVE_DOC_DESTRUCTORS_H
#define SAVE_DOC_DESTRUCTORS_H

#include "common.h"
#include "types/all_types.h"

void *EnbDocument_DestroyBase(void *self_raw, s16 delete_flag);
void *EnbDocCore_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocDynArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocPoseArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocWatcher_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocSpawnState_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocument_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocGridSet_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocDualDynArrayS32_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocPoseKeyValPair_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocSpawnState_Init(void *self_raw);
void *EnbDocSpawnBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocGridSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocWatcher_Init(void *self_raw);
void *EnbDocWatcher_BaseDestroy(void *self_raw, s16 delete_flag);
void *EnbDocWatcherBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocCore_Init(void *self_raw);
void *EnbDocPoseArrayBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocDynArrayBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDocGridLayer_Destroy(void *self_raw, s16 delete_flag);

#endif /* SAVE_DOC_DESTRUCTORS_H */
