/* Echo Night - Beyond dynamic containers, fixed names, and owned buffers. */

#include <stdarg.h>
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "boot/memory_containers.h"

static void *enb_get_array_raw_header(void *items_ptr) {
    EnbNewArrayHeader *hdr = items_ptr;
    return hdr - 1;
}

static void enb_nuke_name32_null_terminator(EnbName32 *dst, s32 idx) {
    char *slot = Crt_InternalHelper_091(dst->text, idx);
    *slot = '\0';
}

void *EnbArrayStoragePtr_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *storage = self_raw;

    if (storage != NULL) {
        storage->data = NULL;
        storage->capacity = 0;
        storage->owned = 0U;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(storage);
        }
    }
    return storage;
}

void EnbArrayStoragePtr_Clear(EnbArrayStorage *storage) {
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

void EnbArrayStorageS32_Clear(EnbArrayStorage *storage) {
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

void EnbArrayStorageName32_Clear(EnbArrayStorage *storage) {
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(enb_get_array_raw_header(storage->data));
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

void *EnbDynArrayS32_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayS32 *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = &kEnbDynArrayS32_Vtable;
        if (arr->storage.owned != 0U) {
            EnbMemoryArena_Delete(arr->storage.data);
            arr->storage.owned = 0U;
        }
        arr->storage.data = NULL;
        arr->storage.capacity = 0;
        EnbArrayStoragePtr_Clear(&arr->storage);
        arr->vtable = &kEnbHeapSlotList_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

void *EnbDynArrayPtr_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayPtr *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = &kEnbDynArrayPtr_Vtable;
        if (arr->storage.owned != 0U) {
            EnbMemoryArena_Delete(arr->storage.data);
            arr->storage.owned = 0U;
        }
        arr->storage.data = NULL;
        arr->storage.capacity = 0;
        EnbArrayStorageS32_Clear(&arr->storage);
        arr->vtable = &kEnbHeapSlotList_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

void *EnbDynArrayName32_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayName32 *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = &kEnbDynArrayName32_Vtable;
        if (arr->storage.owned != 0U) {
            void *data = arr->storage.data;
            if (data != NULL) {
                data = enb_get_array_raw_header(data);
            }
            EnbMemoryArena_Delete(data);
            arr->storage.owned = 0U;
        }
        arr->storage.data = NULL;
        arr->storage.capacity = 0;
        EnbArrayStorageName32_Clear(&arr->storage);
        arr->vtable = &kEnbHeapSlotList_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

EnbName32 *EnbName32_Format(EnbName32 *dst, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(dst->text, 32, fmt, args);
        enb_nuke_name32_null_terminator(dst, 31);
    } else {
        enb_nuke_name32_null_terminator(dst, 0);
    }
    va_end(args);
    return dst;
}

EnbName32 *EnbName32_FormatArg(EnbName32 *dst, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(dst->text, 32, fmt, args);
        enb_nuke_name32_null_terminator(dst, 31);
    } else {
        enb_nuke_name32_null_terminator(dst, 0);
    }
    va_end(args);
    return dst;
}

EnbName32 *EnbName32_VFormat(EnbName32 *dst, const char *fmt, va_list args) {
    if (fmt != NULL) {
        SCE__vsnprintf(dst->text, 32, fmt, args);
        enb_nuke_name32_null_terminator(dst, 31);
    } else {
        enb_nuke_name32_null_terminator(dst, 0);
    }
    return dst;
}

EnbName32 *EnbName32_InitEmpty(EnbName32 *dst) {
    const char *empty_str = kEnbStr_Empty;

    if (empty_str != NULL) {
        CRT__strncpy(dst->text, empty_str, 31);
        enb_nuke_name32_null_terminator(dst, 31);
    } else {
        enb_nuke_name32_null_terminator(dst, 0);
    }
    return dst;
}

EnbName32 *EnbName32_Self(EnbName32 *name) {
    return name;
}

EnbName32 *EnbName32_Copy(EnbName32 *dst, const char *src) {
    CRT__strcpy(dst->text, src);
    return dst;
}

void *EnbName32PtrPair_Init(void **pair_out, void *first, void *second) {
    pair_out[0] = first;
    pair_out[1] = second;
    return pair_out;
}

EnbName32 *EnbDynArrayName32_GetData(EnbDynArrayName32 *arr) {
    return arr->items;
}

EnbName32 *EnbDynArrayName32_At(EnbDynArrayName32 *arr, s32 index) {
    return &arr->items[index];
}

void EnbDynArrayName32_InsertAt(EnbDynArrayName32 *arr, s32 index, const EnbName32 *val) {
    s32 i = arr->count;

    while (i > index) {
        CRT__strcpy(arr->items[i].text, arr->items[i - 1].text);
        i--;
    }
    CRT__strcpy(arr->items[index].text, val->text);
    arr->count++;
}

void *EnbPtrPair_Init(void **pair_out, void *first, void *second) {
    pair_out[0] = first;
    pair_out[1] = second;
    return pair_out;
}

void **EnbDynArrayPtr_GetData(EnbDynArrayPtr *arr) {
    return arr->items;
}

void **EnbDynArrayPtr_At(EnbDynArrayPtr *arr, s32 index) {
    return &arr->items[index];
}

void EnbDynArrayPtr_InsertAt(EnbDynArrayPtr *arr, s32 index, void *const *val_ptr) {
    s32 i = arr->count;

    while (i > index) {
        arr->items[i] = arr->items[i - 1];
        i--;
    }
    arr->items[index] = *val_ptr;
    arr->count++;
}

s32 *EnbDynArrayS32_GetEnd(EnbDynArrayS32 *arr) {
    return arr->items + arr->count;
}

s32 *EnbDynArrayS32_GetData(EnbDynArrayS32 *arr) {
    return arr->items;
}

void EnbDynArrayS32_InsertAt(EnbDynArrayS32 *arr, s32 index, const s32 *val_ptr) {
    s32 i = arr->count;

    while (i > index) {
        arr->items[i] = arr->items[i - 1];
        i--;
    }
    arr->items[index] = *val_ptr;
    arr->count++;
}

void **EnbDynArrayPtr_RemoveAt(EnbDynArrayPtr *arr, s32 index) {
    s32 i;

    if (arr->count <= 0) {
        return arr->items + arr->count;
    }
    arr->count--;
    for (i = index; i < arr->count; i++) {
        arr->items[i] = arr->items[i + 1];
    }
    return &arr->items[index];
}

s32 EnbDynArrayName32_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    EnbArrayStorageName32_Clear(storage);
    if (count > 0) {
        EnbName32 tag_buf;
        void *raw_mem;

        EnbName32_InitEmpty(&tag_buf);
        EnbName32_VFormat(&tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * 32 + 16), EnbName32_Self(&tag_buf)->text);
        storage->data = CRT____construct_new_array(raw_mem, EnbName32_InitEmpty, NULL, 32, count);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

void EnbDynArrayName32_InitWithCapacity(EnbDynArrayName32 *arr, s32 capacity) {
    EnbDynArrayName32_AllocStorage(&arr->storage, capacity, kEnbStr_TMemory_d, capacity);
    if (capacity > 0) {
        arr->items = arr->storage.data;
        arr->count = 0;
        arr->capacity = capacity;
    }
}

s32 EnbDynArrayPtr_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    EnbArrayStoragePtr_Clear(storage);
    if (count > 0) {
        EnbName32 tag_buf;

        EnbName32_InitEmpty(&tag_buf);
        EnbName32_VFormat(&tag_buf, fmt, args);
        storage->data = EnbMemoryArena_OpNew((u32)(count * 4), EnbName32_Self(&tag_buf)->text);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

void EnbDynArrayPtr_InitWithCapacity(EnbDynArrayPtr *arr, s32 capacity) {
    EnbDynArrayPtr_AllocStorage(&arr->storage, capacity, kEnbStr_TMemory_d_2, capacity);
    if (capacity > 0) {
        arr->items = arr->storage.data;
        arr->count = 0;
        arr->capacity = capacity;
    }
}

s32 EnbDynArrayS32_AllocStorage(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    EnbArrayStorageS32_Clear(storage);
    if (count > 0) {
        EnbName32 tag_buf;

        EnbName32_InitEmpty(&tag_buf);
        EnbName32_VFormat(&tag_buf, fmt, args);
        storage->data = EnbMemoryArena_OpNew((u32)(count * 4), EnbName32_Self(&tag_buf)->text);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

void EnbDynArrayS32_InitWithCapacity(EnbDynArrayS32 *arr, s32 capacity) {
    EnbDynArrayS32_AllocStorage(&arr->storage, capacity, kEnbStr_TMemory_d_3, capacity);
    if (capacity > 0) {
        arr->items = arr->storage.data;
        arr->count = 0;
        arr->capacity = capacity;
    }
}

void *EnbArrayStorageName32_DestroyFree(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *storage = self_raw;

    if (storage != NULL) {
        if (storage->owned != 0U) {
            void *data = storage->data;
            if (data != NULL) {
                data = enb_get_array_raw_header(data);
            }
            EnbMemoryArena_Delete(data);
            storage->owned = 0U;
        }
        storage->data = NULL;
        storage->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(storage);
        }
    }
    return storage;
}

void *EnbHeapSlotList_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayS32 *list = self_raw;

    if (list != NULL) {
        list->vtable = &kEnbHeapSlotList_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(list);
        }
    }
    return list;
}

void *EnbArrayStoragePtr_DestroyFree(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *storage = self_raw;

    if (storage != NULL) {
        if (storage->owned != 0U) {
            EnbMemoryArena_Delete(storage->data);
            storage->owned = 0U;
        }
        storage->data = NULL;
        storage->capacity = 0;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(storage);
        }
    }
    return storage;
}

void *EnbArrayStorageS32_AliasDestroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayS32 *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = &kEnbArrayStorageName32_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

void *EnbArrayStorageS32_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayS32 *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = &kEnbArrayStorageS32_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

void *EnbOwnedMemBuf_Destroy(void *self_raw, s16 delete_flag) {
    EnbOwnedMemBuf *buf = self_raw;

    if (buf != NULL) {
        buf->vtable = &kEnbOwnedMemBuf_Vtable;
        if (buf->owned != 0U) {
            buf->vtable->free_buf(buf, buf->data);
            buf->owned = 0U;
        }
        buf->data = NULL;
        buf->size = 0U;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(buf);
        }
    }
    return buf;
}

void EnbOwnedMemBuf_Clear(EnbOwnedMemBuf *buf) {
    if (buf->owned != 0U) {
        buf->vtable->free_buf(buf, buf->data);
        buf->owned = 0U;
    }
    buf->data = NULL;
    buf->size = 0U;
}

void *EnbOwnedMemBuf_ReallocFormatted(EnbOwnedMemBuf *buf, s32 size, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (buf->owned != 0U) {
        buf->vtable->free_buf(buf, buf->data);
        buf->data = NULL;
    }
    if (size > 0) {
        buf->data = buf->vtable->alloc(buf, size);
        if (buf->data != NULL) {
            buf->size = (u32)size;
            buf->owned = 1U;
        }
    } else {
        buf->data = NULL;
    }
    if (buf->data != NULL) {
        EnbMemTracker_SetBlockTagVa(gEnbMemTracker_ActivePtr, buf->data, fmt, args);
    }
    va_end(args);
    return buf->data;
}

void *EnbOwnedMemBuf_Realloc(EnbOwnedMemBuf *buf, s32 size) {
    if (buf->owned != 0U) {
        buf->vtable->free_buf(buf, buf->data);
        buf->data = NULL;
    }
    if (size <= 0) {
        return NULL;
    }
    buf->data = buf->vtable->alloc(buf, size);
    if (buf->data != NULL) {
        buf->size = (u32)size;
        buf->owned = 1U;
    }
    return buf->data;
}
