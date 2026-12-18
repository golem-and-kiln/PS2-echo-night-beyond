#ifndef GAME_BOOT_MEM_TRACKER_CONTAINERS_H
#define GAME_BOOT_MEM_TRACKER_CONTAINERS_H

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"

void *EnbMemTrackerEntry_Destroy(void *self_raw, s16 delete_flag);
void *EnbMemTrackerPtrArray_Destroy(void *self_raw, s16 delete_flag);
void *EnbMemTrackerPtrStorage_Destroy(void *self_raw, s16 delete_flag);
s32 EnbMemTrackerPtrStorage_Init(EnbArrayStorage *storage, s32 capacity, const char *fmt, ...);
EnbMemTrackerPairIter *EnbMemTrackerPairIter_Init(EnbMemTrackerPairIter *out, void *key_ptr, void *val_ptr);
void **EnbMemTrackerPtrArray_GetData(EnbDynArrayPtr *arr);
void EnbMemTrackerPtrArray_InsertAt(EnbDynArrayPtr *arr, s32 index, void *const *val_ptr);
void **EnbMemTrackerPtrArray_At(EnbDynArrayPtr *arr, s32 index);
void EnbMemTrackerPtrArray_InitWithCap(EnbDynArrayPtr *arr, s32 capacity);
void *EnbMemTracker_Destroy(void *self_raw, s16 delete_flag);
void EnbMemTracker_OnStepNoop(void *tracker_raw);
void **EnbMemTrackerPtrArray_EraseAt(EnbDynArrayPtr *arr, s32 index);
void EnbMemTrackerEntry_OnDrawNoop(void *entry_raw);
void EnbMemTrackerEntry_OnSelectNoop(void *entry_raw);

#endif
