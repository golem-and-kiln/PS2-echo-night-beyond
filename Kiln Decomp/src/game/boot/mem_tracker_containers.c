#include <stdarg.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#include "boot/mem_tracker_containers.h"

static void enb_mem_tracker_free_in_slot3(void *ptr) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_75);
        gEnbMemoryArena_Initialized = 1;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, ptr);
}

void *EnbMemTrackerEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbMemTrackerEntry *entry = self_raw;
    if (entry != NULL) {
        entry->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_mem_tracker_free_in_slot3(entry);
        }
    }
    return entry;
}

void *EnbMemTrackerPtrArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayPtr *arr = self_raw;
    if (arr != NULL) {
        const void *vt_arr = gEnbData_Table_266;
        const void *vt_base = gEnbData_Table_267;
        arr->vtable = vt_arr;
        if (arr->storage.owned != 0U) {
            EnbMemoryArena_Delete(arr->storage.data);
            arr->storage.owned = 0U;
        }
        arr->storage.data = NULL;
        arr->storage.capacity = 0;
        arr->vtable = vt_base;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

void *EnbMemTrackerPtrStorage_Destroy(void *self_raw, s16 delete_flag) {
    EnbDynArrayPtr *arr = self_raw;
    if (arr != NULL) {
        const void *vt_base = gEnbData_Table_267;
        arr->vtable = vt_base;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

s32 EnbMemTrackerPtrStorage_Init(EnbArrayStorage *storage, s32 capacity, const char *fmt, ...) {
    char tag[64];

    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (capacity > 0) {
        va_list args;
        strncpy(tag, kEnbStr_Empty, 0x1F);
        tag[0x1F] = '\0';

        va_start(args, fmt);
        if (fmt != NULL) {
            vsnprintf(tag, 0x20, fmt, args);
            tag[0x1F] = '\0';
        } else {
            tag[0] = '\0';
        }
        va_end(args);

        storage->data = EnbMemoryArena_OpNew((u32)capacity * 4U, tag);
        storage->capacity = capacity;
        storage->owned = 1U;
    }
    return storage->data != NULL;
}

EnbMemTrackerPairIter *EnbMemTrackerPairIter_Init(EnbMemTrackerPairIter *out, void *key_ptr, void *val_ptr) {
    out->key_ptr = key_ptr;
    out->val_ptr = val_ptr;
    return out;
}

void **EnbMemTrackerPtrArray_GetData(EnbDynArrayPtr *arr) {
    return arr->items;
}

void EnbMemTrackerPtrArray_InsertAt(EnbDynArrayPtr *arr, s32 index, void *const *val_ptr) {
    s32 i;
    for (i = arr->count; i > index; i--) {
        arr->items[i] = arr->items[i - 1];
    }
    arr->items[index] = *val_ptr;
    arr->count += 1;
}

void **EnbMemTrackerPtrArray_At(EnbDynArrayPtr *arr, s32 index) {
    return &arr->items[index];
}

void EnbMemTrackerPtrArray_InitWithCap(EnbDynArrayPtr *arr, s32 capacity) {
    EnbMemTrackerPtrStorage_Init(&arr->storage, capacity, kEnbStr_TMemory_d_21, capacity);
    if (capacity > 0) {
        arr->items = arr->storage.data;
        arr->count = 0;
        arr->capacity = capacity;
    }
}

void *EnbMemTracker_Destroy(void *self_raw, s16 delete_flag) {
    EnbMemTracker *tracker = self_raw;
    if (tracker != NULL) {
        const void *vt_arr = gEnbData_Table_266;
        const void *vt_base = gEnbData_Table_267;
        const void *vt_mgr = &kEnbSceneMgrB_Vtable;

        tracker->vtable = vt_mgr;
        tracker->panels.vtable = vt_arr;
        if (tracker->panels.storage.owned != 0U) {
            EnbMemoryArena_Delete(tracker->panels.storage.data);
            tracker->panels.storage.owned = 0U;
        }
        tracker->panels.storage.data = NULL;
        tracker->panels.storage.capacity = 0;
        tracker->panels.vtable = vt_base;

        if (tracker->blocks_owned != 0U) {
            CRT____destroy_new_array3(tracker->blocks, EnbMemTrackerEntry_Destroy, EnbGhostLightEntry_DeleteThunk, 0);
            tracker->blocks_owned = 0U;
        }
        tracker->blocks = NULL;
        tracker->block_count = 0;

        EnbMemTrackerPtrArray_Destroy(&tracker->folder_items, -1);
        EnbDynArrayPtr_Destroy(&tracker->heap_ids, -1);
        gEnbMemTracker_ActivePtr = NULL;
        tracker->vtable = vt_mgr;

        if (delete_flag > 0) {
            enb_mem_tracker_free_in_slot3(tracker);
        }
    }
    return tracker;
}

void EnbMemTracker_OnStepNoop(void *tracker_raw) {
    (void)tracker_raw;
}

void **EnbMemTrackerPtrArray_EraseAt(EnbDynArrayPtr *arr, s32 index) {
    s32 i;
    if (arr->count <= 0) {
        return arr->items + arr->count;
    }
    arr->count -= 1;
    for (i = index; i < arr->count; i++) {
        arr->items[i] = arr->items[i + 1];
    }
    return &arr->items[index];
}

void EnbMemTrackerEntry_OnDrawNoop(void *entry_raw) {
    (void)entry_raw;
}

void EnbMemTrackerEntry_OnSelectNoop(void *entry_raw) {
    (void)entry_raw;
}
