/* Echo Night - Beyond event object/fog-link container helpers and search utilities. */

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
#include "event/event_containers.h"

static void enb_event_format_name32_va(char *dst_buf, const char *fmt, va_list args) {
    if (fmt != NULL) {
        CRT__strncpy(dst_buf, kEnbStr_Empty, 31);
        dst_buf[31] = '\0';
        SCE__vsnprintf(dst_buf, 32, fmt, args);
        dst_buf[31] = '\0';
    } else {
        dst_buf[0] = '\0';
    }
}

static void enb_event_free_array_storage(EnbArrayStorage *storage, s32 has_array_hdr) {
    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            if (has_array_hdr != 0) {
                u8 *raw = storage->data;

                EnbMemoryArena_Delete(raw - 16);
            } else {
                EnbMemoryArena_Delete(storage->data);
            }
        }
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

s32 EnbArrayStorageEventPtr_Reset(void *arr_raw, s32 capacity) {
    EnbDynArrayPtr *arr = arr_raw;

    arr->items = NULL;
    arr->count = 0;
    arr->capacity = capacity;
    return EnbArrayStorageEventPtr_AllocTagged(&arr->storage, capacity, kEnbStr_TMemory_d_16, 0);
}

s32 EnbArrayStorageEventPtr_AllocTagged(void *storage_raw, s32 count, const char *fmt, ...) {
    EnbArrayStorage *storage = storage_raw;
    va_list args;

    enb_event_free_array_storage(storage, 0);
    if (count > 0) {
        char tag_buf[32];

        va_start(args, fmt);
        enb_event_format_name32_va(tag_buf, fmt, args);
        va_end(args);
        storage->data = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(void *)), tag_buf);
        storage->capacity = count;
        storage->owned = 1U;
    }
    return (storage->data != NULL) ? 1 : 0;
}

void EnbDynArrayEventPtr_FreeRaw(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbBss_Buffer_48);
        gEnbMemoryArena_Initialized = 1;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

void *EnbEventPair_Init(void *pair_out, void *first, void *second) {
    EnbEventVoidPair *pair = pair_out;

    pair->first = first;
    pair->second = second;
    return pair;
}

void **EnbDynArrayEventPtr_GetData(void *arr_raw) {
    EnbDynArrayPtr *arr = arr_raw;

    return arr->items;
}

void EnbDynArrayEventPtr_InsertAt(void *arr_raw, s32 index, void *elem_raw) {
    EnbDynArrayPtr *arr = arr_raw;
    void **elem_ptr = elem_raw;
    s32 i;

    for (i = arr->count; i > index; i--) {
        arr->items[i] = arr->items[i - 1];
    }
    arr->items[index] = *elem_ptr;
    arr->count += 1;
}

void **EnbDynArrayEventPtr_At(void *arr_raw, s32 index) {
    EnbDynArrayPtr *arr = arr_raw;

    return arr->items + index;
}

char *EnbEvent_FormatTag8(char *dst, const char *fmt, ...) {
    va_list args;

    if (fmt != NULL) {
        va_start(args, fmt);
        SCE__vsnprintf(dst, 8, fmt, args);
        va_end(args);
        *EnbStr_Advance8(dst, 7) = '\0';
    } else {
        *EnbStr_Advance8(dst, 0) = '\0';
    }
    return dst;
}

void EnbDynArrayEventFogLink_SetRange(void *arr_raw, EnbEventFogLinkEntry *items, s32 count) {
    EnbEventDynArrayFogLink *arr = arr_raw;

    arr->items = items;
    arr->count = 0;
    arr->capacity = count;
}

EnbEventFogLinkEntry *EnbEventFogLinkStorage_At(EnbArrayStorage *storage, s32 index) {
    EnbEventFogLinkEntry *base = storage->data;

    return base + index;
}

s32 EnbEventFogLinkArray_Alloc(EnbArrayStorage *storage, s32 count) {
    return EnbEventFogLinkStorage_AllocTagged(storage, count, kEnbStr_TMemory_d_18, 0);
}

s32 EnbEventFogLinkStorage_AllocTagged(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    enb_event_free_array_storage(storage, 1);
    if (count > 0) {
        char tag_buf[32];
        void *raw_mem;

        va_start(args, fmt);
        enb_event_format_name32_va(tag_buf, fmt, args);
        va_end(args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbEventFogLinkEntry) + 16), tag_buf);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbEventFogLink_Construct,
            NULL,
            (s32)sizeof(EnbEventFogLinkEntry),
            count);
        storage->capacity = count;
        storage->owned = 1U;
    }
    return (storage->data != NULL) ? 1 : 0;
}

EnbEventFogLinkEntry *EnbEventFogLink_Construct(EnbEventFogLinkEntry *entry) {
    CRT__strncpy(entry->map_tag, kEnbStr_ReverbDefaultEmpty, 15);
    *EnbStr_AdvanceBytes(entry->map_tag, 15) = '\0';
    entry->fog_level = 0;
    return entry;
}

void EnbDynArrayEventPtr_SetRange(void *arr_raw, void *items_raw, s32 count) {
    EnbDynArrayPtr *arr = arr_raw;

    arr->items = items_raw;
    arr->count = 0;
    arr->capacity = count;
}

void *EnbEventScriptPtrStorage_At(EnbArrayStorage *storage, s32 index) {
    void **base = storage->data;

    return base + index;
}

s32 EnbDynArrayEventPtr_InitStorage(EnbArrayStorage *storage, s32 count) {
    return EnbDynArrayEventPtr_AllocTagged(storage, count, kEnbStr_TMemory_d_19, 0);
}

s32 EnbDynArrayEventPtr_AllocTagged(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    enb_event_free_array_storage(storage, 0);
    if (count > 0) {
        char tag_buf[32];

        va_start(args, fmt);
        enb_event_format_name32_va(tag_buf, fmt, args);
        va_end(args);
        storage->data = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(void *)), tag_buf);
        storage->capacity = count;
        storage->owned = 1U;
    }
    return (storage->data != NULL) ? 1 : 0;
}

s32 EnbEventScriptBank_Alloc(void *bank_raw, s32 count, const char *fmt, ...) {
    EnbEventScriptBank *bank = bank_raw;
    va_list args;

    enb_event_free_array_storage(bank_raw, 1);
    if (count > 0) {
        char tag_buf[32];
        void *raw_mem;

        va_start(args, fmt);
        enb_event_format_name32_va(tag_buf, fmt, args);
        va_end(args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbEventScriptEntry) + 16), tag_buf);
        bank->items = CRT____construct_new_array(
            raw_mem,
            EnbEventScriptEntry_Init,
            NULL,
            (s32)sizeof(EnbEventScriptEntry),
            count);
        bank->count = count;
        bank->owned = 1U;
    }
    return (bank->items != NULL) ? 1 : 0;
}

EnbEventScriptEntry *EnbEventScriptEntry_Init(EnbEventScriptEntry *entry) {
    CRT__strncpy(entry->script_name, kEnbStr_Empty, 31);
    entry->script_name[31] = '\0';
    entry->ctrl_id = -1;
    return entry;
}

void EnbDynArrayEventS32_ClearStorage(EnbDynArrayS32 *arr) {
    EnbDynArrayEventS32_AllocStorage(&arr->storage, 0);
}

void EnbDynArrayEventS32_SetRange(EnbDynArrayS32 *arr, s32 *items, s32 count) {
    arr->items = items;
    arr->count = 0;
    arr->capacity = count;
}

s32 *EnbDynArrayEventS32_StorageAt(EnbArrayStorage *storage, s32 index) {
    s32 *base = storage->data;

    return base + index;
}

s32 EnbDynArrayEventS32_AllocStorage(EnbArrayStorage *storage, s32 count) {
    return EnbDynArrayS32_AllocStorage(storage, count, kEnbStr_TMemory_d_3, 0);
}

void EnbEventFogLinkList_LoadFromIni(EnbDynArrayS32 *out_list, EnbIniTextParser *ini) {
    char key_buf[16];
    s32 link_num;
    s32 i;

    CRT__strncpy(key_buf, kEnbStr_ReverbDefaultEmpty, 15);
    *EnbStr_AdvanceBytes(key_buf, 15) = '\0';
    link_num = (s32)EnbIniParser_GetU8(ini, NULL, kEnbStr_LinkNum);
    EnbDynArrayEventS32_ClearStorage(out_list);
    EnbDynArrayEventS32_AllocStorage(&out_list->storage, link_num);
    if (link_num > 0) {
        EnbDynArrayEventS32_SetRange(out_list, EnbDynArrayEventS32_StorageAt(&out_list->storage, 0), link_num);
    }

    for (i = 0; i < link_num; i++) {
        EnbString_Format(key_buf, kEnbStr_DocFmtPercentD, i);
        out_list->items[out_list->count] = (s32)EnbIniParser_GetU8(ini, NULL, key_buf);
        out_list->count += 1;
    }
}

u8 *EnbByteArray_EraseAt(void *arr_raw, s32 index) {
    EnbEventByteArray *arr = arr_raw;
    s32 i;

    if (arr->count <= 0) {
        return arr->data + arr->count;
    }
    arr->count -= 1;
    for (i = index; i < arr->count; i++) {
        arr->data[i] = arr->data[i + 1];
    }
    return arr->data + index;
}

void *EnbDocSaveWork60_At(void *base_raw, s32 index) {
    u8 *base = base_raw;

    return base + (index * 60);
}

const f32 *EnbAlgo_ClampF32PtrConst(const f32 *min_val, const f32 *val, const f32 *max_val) {
    if (*val < *min_val) {
        return min_val;
    }
    if (*val <= *max_val) {
        return val;
    }
    return max_val;
}

void *EnbAlgo_LowerBoundU32(void *begin_raw, void *end_raw, const void *key_ptr_raw) {
    const u32 *key_ptr = key_ptr_raw;
    u32 *begin = begin_raw;
    u32 *end = end_raw;
    s32 count = (s32)(end - begin);
    u32 key_val;

    if (count <= 0) {
        return begin;
    }

    key_val = *key_ptr;
    while (count > 0) {
        s32 half = count / 2;
        u32 *mid = begin + half;

        if (*mid < key_val) {
            begin = mid + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    return begin;
}
