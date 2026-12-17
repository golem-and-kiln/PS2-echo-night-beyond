#ifndef BOOT_MEMORY_CONTAINERS_H
#define BOOT_MEMORY_CONTAINERS_H

#include <stdarg.h>
#include "common.h"
#include "types/all_types.h"

void *EnbArrayStoragePtr_BaseDestroy(void *self_raw, s16 delete_flag);
void *EnbDynArrayS32_Destroy(void *self_raw, s16 delete_flag);
void EnbArrayStoragePtr_Clear(EnbArrayStorage *storage);
void *EnbDynArrayPtr_Destroy(void *self_raw, s16 delete_flag);
void EnbArrayStorageS32_Clear(EnbArrayStorage *storage);
void *EnbDynArrayName32_Destroy(void *self_raw, s16 delete_flag);
void EnbArrayStorageName32_Clear(EnbArrayStorage *storage);

EnbName32 *EnbName32_Format(EnbName32 *dst, const char *fmt, ...);
void *EnbName32PtrPair_Init(void **pair_out, void *first, void *second);
EnbName32 *EnbDynArrayName32_GetData(EnbDynArrayName32 *arr);
void EnbDynArrayName32_InsertAt(EnbDynArrayName32 *arr, s32 index, const EnbName32 *val);
EnbName32 *EnbName32_Copy(EnbName32 *dst, const char *src);
EnbName32 *EnbDynArrayName32_At(EnbDynArrayName32 *arr, s32 index);
EnbName32 *EnbName32_FormatArg(EnbName32 *dst, const char *fmt, ...);
void *EnbPtrPair_Init(void **pair_out, void *first, void *second);
void **EnbDynArrayPtr_GetData(EnbDynArrayPtr *arr);
void EnbDynArrayPtr_InsertAt(EnbDynArrayPtr *arr, s32 index, void *const *val_ptr);
void EnbDynArrayS32_InsertAt(EnbDynArrayS32 *arr, s32 index, const s32 *val_ptr);
void **EnbDynArrayPtr_At(EnbDynArrayPtr *arr, s32 index);
s32 *EnbDynArrayS32_GetEnd(EnbDynArrayS32 *arr);
s32 *EnbDynArrayS32_GetData(EnbDynArrayS32 *arr);

void EnbDynArrayName32_InitWithCapacity(EnbDynArrayName32 *arr, s32 capacity);
s32 EnbDynArrayName32_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
EnbName32 *EnbName32_Self(EnbName32 *name);
EnbName32 *EnbName32_VFormat(EnbName32 *dst, const char *fmt, va_list args);
EnbName32 *EnbName32_InitEmpty(EnbName32 *dst);
void EnbDynArrayPtr_InitWithCapacity(EnbDynArrayPtr *arr, s32 capacity);
s32 EnbDynArrayPtr_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
void EnbDynArrayS32_InitWithCapacity(EnbDynArrayS32 *arr, s32 capacity);
s32 EnbDynArrayS32_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...);

void *EnbArrayStorageName32_DestroyFree(void *self_raw, s16 delete_flag);
void *EnbHeapSlotList_Destroy(void *self_raw, s16 delete_flag);
void *EnbArrayStoragePtr_DestroyFree(void *self_raw, s16 delete_flag);
void *EnbArrayStorageS32_AliasDestroy(void *self_raw, s16 delete_flag);
void *EnbArrayStorageS32_BaseDestroy(void *self_raw, s16 delete_flag);
void **EnbDynArrayPtr_RemoveAt(EnbDynArrayPtr *arr, s32 index);

void *EnbOwnedMemBuf_Destroy(void *self_raw, s16 delete_flag);
void EnbOwnedMemBuf_Clear(EnbOwnedMemBuf *buf);
void *EnbOwnedMemBuf_ReallocFormatted(EnbOwnedMemBuf *buf, s32 size, const char *fmt, ...);
void *EnbOwnedMemBuf_Realloc(EnbOwnedMemBuf *buf, s32 size);

#endif /* BOOT_MEMORY_CONTAINERS_H */
