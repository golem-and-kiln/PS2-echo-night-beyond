#ifndef EVENT_EVENT_CONTAINERS_H
#define EVENT_EVENT_CONTAINERS_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 EnbArrayStorageEventPtr_Reset(void *arr_raw, s32 capacity);
s32 EnbArrayStorageEventPtr_AllocTagged(void *storage_raw, s32 count, const char *fmt, ...);
void EnbDynArrayEventPtr_FreeRaw(void *ptr);
void *EnbEventPair_Init(void *pair_out, void *first, void *second);
void **EnbDynArrayEventPtr_GetData(void *arr_raw);
void EnbDynArrayEventPtr_InsertAt(void *arr_raw, s32 index, void *elem_raw);
void **EnbDynArrayEventPtr_At(void *arr_raw, s32 index);
char *EnbEvent_FormatTag8(char *dst, const char *fmt, ...);
void EnbDynArrayEventFogLink_SetRange(void *arr_raw, EnbEventFogLinkEntry *items, s32 count);
EnbEventFogLinkEntry *EnbEventFogLinkStorage_At(EnbArrayStorage *storage, s32 index);
s32 EnbEventFogLinkArray_Alloc(EnbArrayStorage *storage, s32 count);
s32 EnbEventFogLinkStorage_AllocTagged(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
EnbEventFogLinkEntry *EnbEventFogLink_Construct(EnbEventFogLinkEntry *entry);
void EnbDynArrayEventPtr_SetRange(void *arr_raw, void *items_raw, s32 count);
void *EnbEventScriptPtrStorage_At(EnbArrayStorage *storage, s32 index);
s32 EnbDynArrayEventPtr_InitStorage(EnbArrayStorage *storage, s32 count);
s32 EnbDynArrayEventPtr_AllocTagged(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
s32 EnbEventScriptBank_Alloc(void *bank_raw, s32 count, const char *fmt, ...);
EnbEventScriptEntry *EnbEventScriptEntry_Init(EnbEventScriptEntry *entry);
void EnbDynArrayEventS32_ClearStorage(EnbDynArrayS32 *arr);
void EnbDynArrayEventS32_SetRange(EnbDynArrayS32 *arr, s32 *items, s32 count);
s32 *EnbDynArrayEventS32_StorageAt(EnbArrayStorage *storage, s32 index);
s32 EnbDynArrayEventS32_AllocStorage(EnbArrayStorage *storage, s32 count);
void EnbEventFogLinkList_LoadFromIni(EnbDynArrayS32 *out_list, EnbIniTextParser *ini);
u8 *EnbByteArray_EraseAt(void *arr_raw, s32 index);
void *EnbDocSaveWork60_At(void *base_raw, s32 index);
const f32 *EnbAlgo_ClampF32PtrConst(const f32 *min_val, const f32 *val, const f32 *max_val);
void *EnbAlgo_LowerBoundU32(void *begin_raw, void *end_raw, const void *key_ptr);

#ifdef __cplusplus
}
#endif

#endif /* EVENT_EVENT_CONTAINERS_H */
