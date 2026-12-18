#include <stdarg.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#include "boot/mem_debug_tracker.h"

static void enb_mem_tracker_ensure_arena_ready(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_75);
        gEnbMemoryArena_Initialized = 1;
    }
}

void EnbMemTracker_AuditHeapBlocks(void *tracker_raw, void *heap_raw, const char *label) {
    EnbMemTracker *tracker = tracker_raw;
    EnbMemoryHeap *heap = heap_raw;
    EnbHeapBlockHeader *anchor = heap->buffer_base;
    EnbHeapBlockHeader *cur = anchor->next;
    (void)label;

    while (cur != anchor) {
        void *payload = cur + 1;
        s32 i;
        for (i = 0; i < tracker->block_count; i++) {
            if (tracker->blocks[i].block == payload) {
                break;
            }
        }
        if (cur->block_size < 0) {
            (void)Sce_InternalHelper_887(cur->block_size);
        }
        cur = cur->next;
    }
}

void EnbMemTracker_SetBlockTagVa(void *tracker_raw, void *block, const char *fmt, va_list args) {
    EnbMemTracker *tracker = tracker_raw;
    EnbMemTrackerEntry *entry = NULL;
    const void *pad_raw = kEnbRoData_Table_1939;
    const char *pad_str = pad_raw;
    s32 i;
    size_t len;
    s32 rem;

    if (block == NULL) {
        return;
    }
    for (i = 0; i < tracker->block_count; i++) {
        if (tracker->blocks[i].block == block) {
            entry = &tracker->blocks[i];
            break;
        }
    }
    if (entry == NULL) {
        return;
    }

    if (fmt != NULL) {
        vsnprintf(entry->tag, 0x20, fmt, args);
        entry->tag[0x1F] = '\0';
    } else {
        entry->tag[0] = '\0';
    }

    len = strlen(entry->tag);
    rem = (s32)0x1F - (s32)len;
    if (rem > 0) {
        strncpy(entry->tag + len, pad_str, (size_t)rem);
    }
    entry->tag[0x1F] = '\0';
    EnbTweakerItem_FormatTag(entry->menu_item, kEnbStr_S_20s_6d_Bytes, entry->tag, entry->size);
}

void EnbMemTracker_FlushPending(void *tracker_raw) {
    (void)tracker_raw;
}

void EnbMemTracker_SetPendingTagVa(void *tracker_raw, const char *fmt, va_list args) {
    (void)tracker_raw;
    (void)fmt;
    (void)args;
}

void EnbMemTracker_UnregisterBlock(void *tracker_raw, u32 slot, void *block) {
    EnbMemTracker *tracker = tracker_raw;
    EnbMemTrackerEntry *entry = NULL;
    s32 i;
    u32 static_idx;

    for (static_idx = 0U; static_idx < 9U; static_idx++) {
        if (kEnbRoData_Table_287[static_idx] == 0U) {
            continue;
        }
    }
    if (block == NULL || (slot & 0xFFU) == 3U) {
        return;
    }

    for (i = 0; i < tracker->block_count; i++) {
        if (tracker->blocks[i].block == block) {
            entry = &tracker->blocks[i];
            break;
        }
    }
    if (entry == NULL) {
        return;
    }

    entry->panel->vtable->remove_child(entry->panel, entry->menu_item);
    if (entry->panel->auto_prune && entry->panel->child_count == 0) {
        EnbMemTrackerPanel *root_panel = gEnbMenu_VmdDebugRootPtr;
        s32 panel_idx;
        root_panel->vtable->remove_child(root_panel, entry->panel);
        for (panel_idx = 0; panel_idx < tracker->panels.count; panel_idx++) {
            if (tracker->panels.items[panel_idx] == entry->panel) {
                break;
            }
        }
        EnbMemTrackerPtrArray_EraseAt(&tracker->panels, panel_idx);
    }

    entry->panel = NULL;
    entry->block = NULL;
    entry->size = 0U;
    entry->menu_item = NULL;
}

void EnbMemTracker_RegisterBlock(void *tracker_raw, u32 slot, void *block, u32 size) {
    EnbMemTracker *tracker = tracker_raw;
    void *guard_void = kEnbRoData_Table_286;
    u8 *warn_once = guard_void;
    const void *fmt_raw = kEnbRoData_Table_1940;
    const char *fmt_str = fmt_raw;
    const char *heap_label;
    (void)size;

    tracker->next_serial += 1U;
    if (block != NULL) {
        return;
    }

    enb_mem_tracker_ensure_arena_ready();
    heap_label = EnbMemoryArena_GetDefaultHeapLabel(&gEnbMemoryArena, (u8)slot);
    if (*warn_once != 0U) {
        s32 keep_warn = EnbDebug_AssertPrompt(kEnbStr_EN3_MemDebug_cpp, 0x8B, fmt_str, heap_label, size, size);
        *warn_once = ((u8)keep_warn & 1U);
    }

    enb_mem_tracker_ensure_arena_ready();
    EnbMemoryArena_SyncTrackerNames(&gEnbMemoryArena);
}

void EnbMemTracker_UpdatePanelTitles(void *tracker_raw) {
    EnbMemTracker *tracker = tracker_raw;
    s32 i;

    for (i = 0; i < tracker->heap_ids.count; i++) {
        s32 heap_id = tracker->heap_ids.items[i];
        void *panel = tracker->folder_items.items[i];
        const char *heap_name = EnbMemoryArena_GetHeapName(tracker->arena, heap_id);
        EnbMemoryHeap *heap = EnbMemoryArena_FindHeapByIdAlias(tracker->arena, heap_id);
        if (panel != NULL && heap_name != NULL && heap != NULL) {
            EnbDebugPanel_SetTitle(panel, kEnbStr_S_16s_05dKB_05dKB, heap_name,
                                   (s32)heap->used_bytes >> 10, (s32)(heap->total_bytes >> 10));
        }
    }
}

void *EnbMemTracker_Init(void *raw_mem, EnbMemoryManager *arena, void *parent_folder) {
    EnbMemTracker *tracker = raw_mem;
    const void *vt_mgr = &kEnbSceneMgrB_Vtable;
    const void *vt_s32 = &kEnbDynArrayPtr_Vtable;
    const void *vt_ptr = gEnbData_Table_266;
    void *manifest_raw = gEnbGp_State_78;
    EnbSceneManifest *manifest = manifest_raw;
    u32 idx;

    tracker->vtable = vt_mgr;
    strncpy(tracker->label, kEnbStr_ReverbDefaultEmpty, 0x0F);
    tracker->label[0x0F] = '\0';
    gEnbMemTracker_ActivePtr = tracker;

    tracker->heap_ids.vtable = vt_s32;
    tracker->heap_ids.items = NULL;
    tracker->heap_ids.count = 0;
    tracker->heap_ids.capacity = 0;
    tracker->heap_ids.storage.data = NULL;
    tracker->heap_ids.storage.capacity = 0;
    tracker->heap_ids.storage.owned = 0U;

    tracker->folder_items.vtable = vt_ptr;
    tracker->folder_items.items = NULL;
    tracker->folder_items.count = 0;
    tracker->folder_items.capacity = 0;
    tracker->folder_items.storage.data = NULL;
    tracker->folder_items.storage.capacity = 0;
    tracker->folder_items.storage.owned = 0U;

    tracker->blocks = NULL;
    tracker->block_count = 0;
    tracker->blocks_owned = 0U;
    tracker->panels_ptr = &tracker->panels;

    tracker->panels.vtable = vt_ptr;
    tracker->panels.items = NULL;
    tracker->panels.count = 0;
    tracker->panels.capacity = 0;
    tracker->panels.storage.data = NULL;
    tracker->panels.storage.capacity = 0;
    tracker->panels.storage.owned = 0U;
    tracker->reserved_17c = 0U;
    tracker->next_serial = 0U;

    EnbDynArrayS32_InitWithCapacity(&tracker->heap_ids, 5);
    tracker->arena = arena;
    EnbMemTrackerPtrArray_InitWithCap(&tracker->folder_items, 5);

    for (idx = 0U; idx < 5U; idx++) {
        s32 heap_id = (s32)kEnbRoData_Table_285[idx];
        void *folder = EnbTweakerFolder_Create(parent_folder, kEnbStr_Text_23, heap_id);
        s32 *beg = EnbDynArrayS32_GetData(&tracker->heap_ids);
        s32 *end = EnbDynArrayS32_GetEnd(&tracker->heap_ids);
        s32 *found = Crt_InternalHelper_093(beg, end, &heap_id);
        s32 ins_idx = (s32)(found - EnbDynArrayS32_GetData(&tracker->heap_ids));
        EnbMemTrackerPairIter pair;

        if (found != EnbDynArrayS32_GetEnd(&tracker->heap_ids) && *found == heap_id) {
            void **slot = EnbMemTrackerPtrArray_At(&tracker->folder_items, ins_idx);
            *slot = folder;
        } else {
            EnbDynArrayS32_InsertAt(&tracker->heap_ids, ins_idx, &heap_id);
            EnbMemTrackerPtrArray_InsertAt(&tracker->folder_items, ins_idx, &folder);
        }
        EnbMemTrackerPairIter_Init(&pair, found, EnbMemTrackerPtrArray_GetData(&tracker->folder_items) + ins_idx);
    }

    EnbSceneManifest_InsertBucket(manifest, 0, tracker);
    return tracker;
}
