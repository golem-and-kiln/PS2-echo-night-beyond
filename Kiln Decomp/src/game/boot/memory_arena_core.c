/* Echo Night - Beyond global memory arena, heap stack, and scope guards. */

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
#include "boot/scratch_heap.h"
#include "boot/memory_containers.h"
#include "boot/memory_arena_core.h"

static EnbMemoryManager *enb_ensure_memory_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbMemoryArena_AtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    return &gEnbMemoryArena;
}

static u32 enb_pack_fourcc_tag(const char *tag) {
    return (u32)(u8)tag[0] | ((u32)(u8)tag[1] << 8) | ((u32)(u8)tag[2] << 16) | ((u32)(u8)tag[3] << 24);
}

static EnbMemoryHeap **enb_get_default_heap_slot(EnbMemoryManager *arena, u8 slot) {
    return Crt_InternalHelper_092(&arena->default_heaps[0], (s32)slot);
}

void EnbBoot_ExitSyscall(void) {
    ExitThread();
}

void *EnbMemoryHeap_OpNewThunk(void *unused_self, u32 size) {
    (void)unused_self;
    return Sce_InternalHelper_917(size);
}

void EnbMemoryHeap_OpDeleteThunk(void *unused_self, void *ptr) {
    (void)unused_self;
    CRT__free(ptr);
}

void *EnbStackHeap_OpNewThunk(void *unused_self, u32 size) {
    (void)unused_self;
    return Sce_InternalHelper_917(size);
}

void EnbStackHeap_OpDeleteThunk(void *unused_self, void *ptr) {
    (void)unused_self;
    CRT__free(ptr);
}

void *EnbMemoryHeap_Destroy(void *self_raw, s16 delete_flag) {
    EnbMemoryHeap *heap = self_raw;

    if (heap != NULL) {
        heap->vtable = &kEnbMemoryHeap_Vtable;
        EnbMemoryHeap_Cleanup(heap);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(heap);
        }
    }
    return heap;
}

void *EnbDefaultHeap_Destroy(void *self_raw, s16 delete_flag) {
    EnbMemoryHeap *heap = self_raw;

    if (heap != NULL) {
        heap->vtable = &kEnbMemoryHeap_Vtable;
        EnbMemoryHeap_Cleanup(heap);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(heap);
        }
    }
    return heap;
}

void *EnbSceneHeap_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneHeap *heap = self_raw;

    if (heap != NULL) {
        heap->base.vtable = &kEnbSceneHeap_Vtable;
        EnbMemoryHeap_Cleanup(&heap->base);
        heap->cursor.vtable = &kEnbOwnedMemBuf_Vtable;
        EnbOwnedMemBuf_Clear(&heap->cursor);
        heap->base.vtable = &kEnbDefaultHeap_Vtable;
        EnbMemoryHeap_Destroy(&heap->base, 0);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(heap);
        }
    }
    return heap;
}

void *EnbStackHeap_Destroy(void *self_raw, s16 delete_flag) {
    EnbStackHeap *heap = self_raw;

    if (heap != NULL) {
        heap->base.vtable = &kEnbStackHeap_Vtable;
        heap->registered_heaps.vtable = &kEnbArrayStoragePtr_Vtable;
        EnbArrayStorageS32_BaseDestroy(&heap->registered_heaps, 0);
        heap->base.vtable = &kEnbMemoryHeap_Vtable;
        EnbMemoryHeap_Cleanup(&heap->base);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(heap);
        }
    }
    return heap;
}

void *EnbScratchMemBuf_Destroy(void *self_raw, s16 delete_flag) {
    EnbOwnedMemBuf *buf = self_raw;

    if (buf != NULL) {
        buf->vtable = &kEnbScratchMemBuf_Vtable;
        if (buf->owned != 0U) {
            buf->vtable->free_buf(buf, buf->data);
            buf->owned = 0U;
        }
        buf->data = NULL;
        buf->size = 0U;
        buf->vtable = &kEnbOwnedMemBuf_Vtable;
        EnbOwnedMemBuf_Clear(buf);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(buf);
        }
    }
    return buf;
}

void *EnbMemoryArena_Destroy(void *self_raw, s16 delete_flag) {
    EnbMemoryManager *arena = self_raw;

    if (arena != NULL) {
        EnbDynArrayName32_Destroy(&arena->id_to_name_vals, -1);
        EnbDynArrayPtr_Destroy(&arena->id_to_name_keys, -1);
        EnbDynArrayS32_Destroy(&arena->id_to_heap_vals, -1);
        EnbDynArrayPtr_Destroy(&arena->id_to_heap_keys, -1);
        arena->stack_heap.base.vtable = &kEnbStackHeap_Vtable;
        EnbArrayStoragePtr_BaseDestroy(&arena->stack_heap.registered_heaps, -1);
        EnbMemoryHeap_Destroy(&arena->stack_heap.base, 0);
        arena->debug_heap.vtable = &kEnbDefaultHeap_Vtable;
        EnbMemoryHeap_Destroy(&arena->debug_heap, 0);
        arena->temporary_heap.vtable = &kEnbDefaultHeap_Vtable;
        EnbMemoryHeap_Destroy(&arena->temporary_heap, 0);
        arena->sfx_heap.vtable = &kEnbDefaultHeap_Vtable;
        EnbMemoryHeap_Destroy(&arena->sfx_heap, 0);
        arena->mon_heap.vtable = &kEnbDefaultHeap_Vtable;
        EnbMemoryHeap_Destroy(&arena->mon_heap, 0);
        arena->scene_heap.base.vtable = &kEnbSceneHeap_Vtable;
        EnbMemoryHeap_Cleanup(&arena->scene_heap.base);
        EnbOwnedMemBuf_Destroy(&arena->scene_heap.cursor, -1);
        EnbDefaultHeap_Destroy(&arena->scene_heap.base, 0);
        arena->sys_heap.vtable = &kEnbDefaultHeap_Vtable;
        EnbMemoryHeap_Destroy(&arena->sys_heap, 0);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arena);
        }
    }
    return arena;
}

EnbMemoryManager *EnbMemoryArena_GetInstance(void) {
    return enb_ensure_memory_arena();
}

void *EnbMemoryArena_OpNew(u32 size, const char *tag_fmt) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    return EnbMemoryArena_AllocInSlotTagged(arena, 0U, (s32)size, tag_fmt);
}

void *EnbMemoryArena_OpNewArray(u32 size, const char *tag_fmt) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    return EnbMemoryArena_AllocInSlotTagged(arena, 0U, (s32)size, tag_fmt);
}

void EnbMemoryArena_Delete(void *ptr) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    EnbMemoryHeap **slot0;

    if (arena->mem_tracker != NULL) {
        EnbMemTracker_UnregisterBlock(arena->mem_tracker, 0U, ptr);
    }
    slot0 = enb_get_default_heap_slot(arena, 0U);
    (*slot0)->vtable->free_block(*slot0, ptr);
}

void EnbMemoryArena_DeleteArray(void *ptr) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    EnbMemoryHeap **slot0;

    if (arena->mem_tracker != NULL) {
        EnbMemTracker_UnregisterBlock(arena->mem_tracker, 0U, ptr);
    }
    slot0 = enb_get_default_heap_slot(arena, 0U);
    (*slot0)->vtable->free_block(*slot0, ptr);
}

void *EnbMemoryArena_AllocTracked(u32 size) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    EnbMemoryHeap **slot0 = enb_get_default_heap_slot(arena, 0U);
    void *block = (*slot0)->vtable->alloc(*slot0, (s32)size);

    if (arena->mem_tracker != NULL) {
        EnbMemTracker_RegisterBlock(arena->mem_tracker, 0U, block, size);
    }
    return block;
}

void EnbMemoryArena_TagLastAlloc(void *ptr, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    EnbMemTracker_SetBlockTagVa(gEnbMemTracker_ActivePtr, ptr, fmt, args);
    va_end(args);
}

EnbMemoryHeap *EnbMemoryArena_FindHeapById(EnbMemoryManager *arena, s32 heap_id) {
    s32 *first = arena->id_to_heap_keys.items;
    s32 *last = first + arena->id_to_heap_keys.count;
    s32 *found = Crt_InternalHelper_093(first, last, &heap_id);

    if (found != last && *found == heap_id) {
        s32 idx = (s32)(found - first);
        return arena->id_to_heap_vals.items[idx];
    }
    return NULL;
}

EnbMemoryHeap *EnbMemoryArena_FindHeapByIdAlias(EnbMemoryManager *arena, s32 heap_id) {
    return EnbMemoryArena_FindHeapById(arena, heap_id);
}

void EnbSceneHeap_ToggleReverseAlloc(EnbMemoryManager *arena) {
    EnbHeapBlockIter iter;
    EnbHeapBlockHeader *base_blk = arena->scene_heap.base.buffer_base;

    if (arena->scene_heap.reverse_alloc_mode != 0U) {
        arena->scene_heap.reverse_alloc_mode = 0U;
        iter.anchor = base_blk;
        iter.current = base_blk;
    } else {
        EnbHeapBlockHeader *tail_blk = base_blk->prev;
        arena->scene_heap.reverse_alloc_mode = 1U;
        iter.anchor = tail_blk;
        iter.current = tail_blk;
    }
    EnbMemoryHeap_ContainsBlockHeader(&arena->scene_heap.base, &iter);
}

s32 EnbMemoryArena_PushHeap(EnbMemoryManager *arena, s32 heap_id) {
    EnbMemoryHeap *heap = EnbMemoryArena_FindHeapById(arena, heap_id);

    if (heap != NULL) {
        if (arena->stack_heap.stack_top > &arena->stack_heap.stack_slots[0]) {
            arena->stack_heap.stack_top--;
            *arena->stack_heap.stack_top = heap;
            return 1;
        }
        if (gEnbMemoryArena_AssertPushHeapFlag != 0U) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Memory_cpp, 0xAB, kEnbStr_PushHeapStackFull);
            gEnbMemoryArena_AssertPushHeapFlag = (u8)((keep & 0xFF) == 1);
        }
    }
    return 0;
}

void EnbHeapScopeGuard_Leave(EnbHeapScopeGuard *guard) {
    if (guard->active != 0U) {
        enb_ensure_memory_arena();
        gEnbMemoryArena.stack_heap.stack_top++;
        guard->active = 0U;
    }
}

s32 EnbHeapScopeGuard_Enter(EnbHeapScopeGuard *guard) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    EnbMemoryHeap *top_heap;
    void *top_slot_ptr = arena->stack_heap.stack_top;
    void *sentinel_ptr = &arena->stack_heap.registered_heaps;
    s32 cur_heap_id = 0;

    if (top_slot_ptr == sentinel_ptr) {
        top_heap = NULL;
    } else {
        top_heap = *arena->stack_heap.stack_top;
    }

    if (top_heap != NULL) {
        s32 i;
        for (i = 0; i < arena->id_to_heap_keys.count; i++) {
            if (arena->id_to_heap_vals.items[i] == top_heap) {
                cur_heap_id = arena->id_to_heap_keys.items[i];
                break;
            }
        }
    }

    if (guard->active == 0U) {
        if (cur_heap_id == guard->heap_id) {
            return 1;
        }
        guard->active = (u8)EnbMemoryArena_PushHeap(arena, guard->heap_id);
        if (guard->active != 0U) {
            return 1;
        }
        if (gEnbMemoryArena_AssertBeginHeapFlag != 0U) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Memory_cpp, 0x2A1, kEnbStr_BeginHeapFailed);
            gEnbMemoryArena_AssertBeginHeapFlag = (u8)((keep & 0xFF) == 1);
        }
        return 0;
    }
    return 1;
}

EnbHeapScopeGuard *EnbHeapScopeGuard_Destroy(EnbHeapScopeGuard *guard, s16 delete_flag) {
    if (guard != NULL) {
        EnbHeapScopeGuard_Leave(guard);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(guard);
        }
    }
    return guard;
}

EnbHeapScopeGuard *EnbHeapScopeGuard_Init(EnbHeapScopeGuard *guard, s32 heap_id, s32 enter_now) {
    guard->heap_id = heap_id;
    guard->active = 0U;
    if (enter_now != 0) {
        EnbHeapScopeGuard_Enter(guard);
    }
    return guard;
}

const char *EnbMemoryArena_GetHeapName(EnbMemoryManager *arena, s32 heap_id) {
    s32 *first = arena->id_to_name_keys.items;
    s32 *last = first + arena->id_to_name_keys.count;
    s32 *found = Crt_InternalHelper_094(first, last, &heap_id);

    if (found != last && *found == heap_id) {
        s32 idx = (s32)(found - first);
        return arena->id_to_name_vals.items[idx].text;
    }
    return kEnbStr_Text_11;
}

const char *EnbMemoryArena_GetDefaultHeapLabel(EnbMemoryManager *arena, u8 slot) {
    if (slot == 3U) {
        return kEnbStr_DebugLabel;
    }
    if (slot == 2U) {
        return kEnbStr_TemporaryLabel;
    }
    if (slot == 1U) {
        return kEnbStr_SFXFullWidth;
    }
    if (slot == 0U) {
        EnbMemoryHeap *top_heap;
        void *top_slot_ptr = arena->stack_heap.stack_top;
        void *sentinel_ptr = &arena->stack_heap.registered_heaps;
        s32 cur_heap_id = 0;

        if (top_slot_ptr == sentinel_ptr) {
            top_heap = NULL;
        } else {
            top_heap = *arena->stack_heap.stack_top;
        }
        if (top_heap != NULL) {
            s32 i;
            for (i = 0; i < arena->id_to_heap_keys.count; i++) {
                if (arena->id_to_heap_vals.items[i] == top_heap) {
                    cur_heap_id = arena->id_to_heap_keys.items[i];
                    break;
                }
            }
        }
        return EnbMemoryArena_GetHeapName(arena, cur_heap_id);
    }
    return kEnbStr_Text_11;
}

void EnbMemoryArena_SyncTrackerNames(EnbMemoryManager *arena) {
    s32 i;

    if (arena->mem_tracker == NULL || arena->id_to_heap_keys.count == 0) {
        return;
    }

    for (i = 0; i < arena->id_to_heap_keys.count; i++) {
        s32 key = arena->id_to_heap_keys.items[i];
        void *heap = arena->id_to_heap_vals.items[i];
        s32 *first = arena->id_to_name_keys.items;
        s32 *last = first + arena->id_to_name_keys.count;
        s32 *found = Crt_InternalHelper_093(first, last, &key);
        EnbName32 *matched_name = arena->id_to_name_vals.items + arena->id_to_name_vals.count;

        if (found != last && *found == key) {
            matched_name = &arena->id_to_name_vals.items[(s32)(found - first)];
        }

        if (key == 5 || found == last) {
            EnbName32 fallback_name;
            EnbName32_InitEmpty(&fallback_name);
            EnbName32_Format(&fallback_name, kEnbStr_HeapIndexFmt, key);
            EnbMemTracker_AuditHeapBlocks(arena->mem_tracker, heap, fallback_name.text);
        } else {
            EnbMemTracker_AuditHeapBlocks(arena->mem_tracker, heap, matched_name->text);
        }
    }
}

void EnbMemoryArena_CreateTracker(EnbMemoryManager *arena, void *parent_folder) {
    if (arena->mem_tracker == NULL) {
        EnbMemoryManager *mgr = EnbMemoryArena_GetInstance();
        void *raw = EnbMemoryArena_AllocInSlot(mgr, 3U, 0x184);
        if (raw != NULL) {
            raw = EnbMemTracker_Init(raw, arena, parent_folder);
        }
        arena->mem_tracker = raw;
    }
}

void EnbMemoryArena_FreeInSlot(EnbMemoryManager *arena, u8 slot, void *ptr) {
    EnbMemoryHeap **heap_slot;

    if (arena->mem_tracker != NULL) {
        EnbMemTracker_UnregisterBlock(arena->mem_tracker, (u32)slot, ptr);
    }
    heap_slot = enb_get_default_heap_slot(arena, slot);
    (*heap_slot)->vtable->free_block(*heap_slot, ptr);
}

void *EnbMemoryArena_AllocInSlotTagged(EnbMemoryManager *arena, u8 slot, s32 size, const char *fmt, ...) {
    va_list args;
    EnbMemoryHeap **heap_slot;
    void *block;

    va_start(args, fmt);
    heap_slot = enb_get_default_heap_slot(arena, slot);
    block = (*heap_slot)->vtable->alloc(*heap_slot, size);
    if (arena->mem_tracker != NULL) {
        EnbMemTracker_RegisterBlock(arena->mem_tracker, (u32)slot, block, (u32)size);
        EnbMemTracker_SetBlockTagVa(arena->mem_tracker, block, fmt, args);
    }
    va_end(args);
    return block;
}

void *EnbMemoryArena_AllocAlignedInSlot(EnbMemoryManager *arena, u8 slot, s32 size, s32 align) {
    EnbMemoryHeap **heap_slot = enb_get_default_heap_slot(arena, slot);
    void *block = (*heap_slot)->vtable->alloc_aligned(*heap_slot, size, align);

    if (arena->mem_tracker != NULL) {
        EnbMemTracker_RegisterBlock(arena->mem_tracker, (u32)slot, block, (u32)size);
    }
    return block;
}

void *EnbMemoryArena_AllocInSlot(EnbMemoryManager *arena, u8 slot, s32 size) {
    EnbMemoryHeap **heap_slot = enb_get_default_heap_slot(arena, slot);
    void *block = (*heap_slot)->vtable->alloc(*heap_slot, size);

    if (arena->mem_tracker != NULL) {
        EnbMemTracker_RegisterBlock(arena->mem_tracker, (u32)slot, block, (u32)size);
    }
    return block;
}

void EnbMemoryArena_RegisterHeap(EnbMemoryManager *arena, s32 heap_id, EnbMemoryHeap *heap, const char *fmt) {
    void *pair_tmp[2];
    EnbName32 formatted;
    EnbName32 copied_name;
    s32 *first;
    s32 *last;
    s32 *pos;
    s32 idx;

    first = arena->id_to_heap_keys.items;
    last = first + arena->id_to_heap_keys.count;
    pos = Crt_InternalHelper_093(first, last, &heap_id);
    idx = (s32)(pos - first);
    if (pos != last && *pos == heap_id) {
        *EnbDynArrayPtr_At(&arena->id_to_heap_vals, idx) = heap;
    } else {
        void *heap_ptr = heap;
        EnbDynArrayS32_InsertAt(&arena->id_to_heap_keys, idx, &heap_id);
        EnbDynArrayPtr_InsertAt(&arena->id_to_heap_vals, idx, &heap_ptr);
        EnbPtrPair_Init(pair_tmp, pos, &arena->id_to_heap_vals.items[idx]);
    }

    EnbName32_FormatArg(&formatted, fmt);
    copied_name = formatted;

    first = arena->id_to_name_keys.items;
    last = first + arena->id_to_name_keys.count;
    pos = Crt_InternalHelper_093(first, last, &heap_id);
    idx = (s32)(pos - first);
    if (pos != last && *pos == heap_id) {
        EnbName32_Copy(EnbDynArrayName32_At(&arena->id_to_name_vals, idx), copied_name.text);
    } else {
        EnbDynArrayS32_InsertAt(&arena->id_to_name_keys, idx, &heap_id);
        EnbDynArrayName32_InsertAt(&arena->id_to_name_vals, idx, &copied_name);
        EnbName32PtrPair_Init(pair_tmp, pos, &arena->id_to_name_vals.items[idx]);
    }

    arena->stack_heap.registered_heaps.items[arena->stack_heap.registered_heaps.count] = heap;
    arena->stack_heap.registered_heaps.count++;
}

EnbMemoryManager *EnbMemoryArena_Construct(EnbMemoryManager *arena) {
    EnbMemoryHeap_Init(&arena->sys_heap);
    arena->sys_heap.vtable = &kEnbDefaultHeap_Vtable;

    EnbMemoryHeap_Init(&arena->scene_heap.base);
    arena->scene_heap.base.vtable = &kEnbSceneHeap_Vtable;
    arena->scene_heap.cursor.vtable = &kEnbOwnedMemBuf_Vtable;
    arena->scene_heap.cursor.data = NULL;
    arena->scene_heap.cursor.size = 0U;
    arena->scene_heap.cursor.owned = 0U;
    arena->scene_heap.reverse_alloc_mode = 0U;

    EnbMemoryHeap_Init(&arena->mon_heap);
    arena->mon_heap.vtable = &kEnbDefaultHeap_Vtable;

    EnbMemoryHeap_Init(&arena->sfx_heap);
    arena->sfx_heap.vtable = &kEnbDefaultHeap_Vtable;

    EnbMemoryHeap_Init(&arena->temporary_heap);
    arena->temporary_heap.vtable = &kEnbDefaultHeap_Vtable;

    EnbMemoryHeap_Init(&arena->debug_heap);
    arena->debug_heap.vtable = &kEnbDefaultHeap_Vtable;

    EnbMemoryHeap_Init(&arena->stack_heap.base);
    arena->stack_heap.base.vtable = &kEnbStackHeap_Vtable;
    {
        void *stack_end = &arena->stack_heap.registered_heaps;
        arena->stack_heap.stack_top = stack_end;
    }
    arena->stack_heap.registered_heaps.items = &arena->stack_heap.registered_heaps.inline_data[0];
    arena->stack_heap.registered_heaps.count = 0;
    arena->stack_heap.registered_heaps.capacity = 16;
    arena->stack_heap.registered_heaps.vtable = &kEnbArrayStoragePtr_Vtable;

    arena->id_to_heap_keys.items = NULL;
    arena->id_to_heap_keys.count = 0;
    arena->id_to_heap_keys.capacity = 0;
    arena->id_to_heap_keys.storage.data = NULL;
    arena->id_to_heap_keys.storage.capacity = 0;
    arena->id_to_heap_keys.storage.owned = 0U;
    arena->id_to_heap_keys.vtable = &kEnbDynArrayS32_Vtable;

    arena->id_to_heap_vals.items = NULL;
    arena->id_to_heap_vals.count = 0;
    arena->id_to_heap_vals.capacity = 0;
    arena->id_to_heap_vals.storage.data = NULL;
    arena->id_to_heap_vals.storage.capacity = 0;
    arena->id_to_heap_vals.storage.owned = 0U;
    arena->id_to_heap_vals.vtable = &kEnbDynArrayPtr_Vtable;

    arena->id_to_name_keys.items = NULL;
    arena->id_to_name_keys.count = 0;
    arena->id_to_name_keys.capacity = 0;
    arena->id_to_name_keys.storage.data = NULL;
    arena->id_to_name_keys.storage.capacity = 0;
    arena->id_to_name_keys.storage.owned = 0U;
    arena->id_to_name_keys.vtable = &kEnbDynArrayS32_Vtable;

    arena->id_to_name_vals.items = NULL;
    arena->id_to_name_vals.count = 0;
    arena->id_to_name_vals.capacity = 0;
    arena->id_to_name_vals.storage.data = NULL;
    arena->id_to_name_vals.storage.capacity = 0;
    arena->id_to_name_vals.storage.owned = 0U;
    arena->id_to_name_vals.vtable = &kEnbDynArrayName32_Vtable;

    *enb_get_default_heap_slot(arena, 0U) = &arena->sys_heap;
    *enb_get_default_heap_slot(arena, 1U) = &arena->sfx_heap;
    *enb_get_default_heap_slot(arena, 2U) = &arena->temporary_heap;
    *enb_get_default_heap_slot(arena, 3U) = &arena->scene_heap.base;
    arena->mem_tracker = NULL;
    return arena;
}

void EnbMemoryArena_InitHeaps(EnbMemoryManager *arena) {
    *enb_get_default_heap_slot(arena, 0U) = &arena->sys_heap;
    EnbScratchHeap_Init(EE_SPR_BUFFER, EE_SPR_SIZE_BYTES);

    EnbMemoryHeap_Configure(&arena->sys_heap, 0x00D00000, 0x10U, enb_pack_fourcc_tag(kEnbStr_SYS));
    EnbMemoryHeap_Configure(&arena->scene_heap.base, 0x00A00000, 0x10U, enb_pack_fourcc_tag(kEnbStr_SCN));
    EnbMemoryHeap_Configure(&arena->mon_heap, 0x00200000, 0x10U, enb_pack_fourcc_tag(kEnbStr_MON));
    EnbMemoryHeap_Configure(&arena->sfx_heap, 0x00080000, 0x10U, enb_pack_fourcc_tag(kEnbStr_SFX));
    EnbMemoryHeap_Configure(&arena->temporary_heap, 0x00100000, 0x10U, enb_pack_fourcc_tag(kEnbStr_TEMP));
    EnbMemoryHeap_Configure(&arena->debug_heap, 0x00070000, 0x10U, enb_pack_fourcc_tag(kEnbStr_DBUG));

    if (arena->stack_heap.stack_top > &arena->stack_heap.stack_slots[0]) {
        arena->stack_heap.stack_top--;
        *arena->stack_heap.stack_top = &arena->sys_heap;
    } else if (gEnbMemoryArena_AssertPushHeapFlag != 0U) {
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Memory_cpp, 0xAB, kEnbStr_PushHeapStackFull);
        gEnbMemoryArena_AssertPushHeapFlag = (u8)((keep & 0xFF) == 1);
    }

    *enb_get_default_heap_slot(arena, 0U) = &arena->stack_heap.base;
    EnbDynArrayS32_InitWithCapacity(&arena->id_to_heap_keys, 16);
    EnbDynArrayPtr_InitWithCapacity(&arena->id_to_heap_vals, 16);
    EnbDynArrayS32_InitWithCapacity(&arena->id_to_name_keys, 16);
    EnbDynArrayName32_InitWithCapacity(&arena->id_to_name_vals, 16);

    EnbMemoryArena_RegisterHeap(arena, 0, &arena->sys_heap, kEnbStr_SystemLabel);
    EnbMemoryArena_RegisterHeap(arena, 1, &arena->scene_heap.base, kEnbStr_SceneLabel);
    EnbMemoryArena_RegisterHeap(arena, 2, &arena->mon_heap, kEnbStr_MonitorScreenLabel);
    EnbMemoryArena_RegisterHeap(arena, 3, &arena->sfx_heap, kEnbStr_SFXFullWidth);
    EnbMemoryArena_RegisterHeap(arena, 4, &arena->temporary_heap, kEnbStr_TemporaryLabel);
    EnbMemoryArena_RegisterHeap(arena, 5, &arena->debug_heap, kEnbStr_DebugLabel);
}

void *EnbSceneHeap_AllocAligned(void *self_raw, s32 size, s32 align) {
    EnbSceneHeap *heap = self_raw;

    if (heap->reverse_alloc_mode != 0U) {
        return EnbMemoryHeap_AllocAlignedTop(&heap->base, size, align);
    }
    return EnbMemoryHeap_AllocAligned(&heap->base, size, align);
}

void *EnbSceneHeap_Alloc(void *self_raw, s32 size) {
    EnbSceneHeap *heap = self_raw;

    if (heap->reverse_alloc_mode != 0U) {
        return EnbMemoryHeap_AllocTop(&heap->base, size);
    }
    return EnbMemoryHeap_Alloc(&heap->base, size);
}

s32 EnbStackHeap_FreeBlock(void *self_raw, void *ptr) {
    EnbStackHeap *heap = self_raw;
    s32 i;
    uptr target_addr = (uptr)ptr;

    for (i = 0; i < heap->registered_heaps.count; i++) {
        EnbMemoryHeap *sub_heap = heap->registered_heaps.items[i];
        uptr base_addr = (uptr)sub_heap->buffer_base;

        if (target_addr >= base_addr && target_addr < base_addr + (uptr)sub_heap->buffer_size) {
            return sub_heap->vtable->free_block(sub_heap, ptr);
        }
    }
    return 0;
}

void *EnbStackHeap_AllocAligned(void *self_raw, s32 size, s32 align) {
    EnbStackHeap *heap = self_raw;
    void *top_slot_ptr = heap->stack_top;
    void *sentinel_ptr = &heap->registered_heaps;

    if (top_slot_ptr != sentinel_ptr) {
        EnbMemoryHeap *active = *heap->stack_top;
        return active->vtable->alloc_aligned(active, size, align);
    }
    return NULL;
}

void *EnbStackHeap_Alloc(void *self_raw, s32 size) {
    EnbStackHeap *heap = self_raw;
    void *top_slot_ptr = heap->stack_top;
    void *sentinel_ptr = &heap->registered_heaps;

    if (top_slot_ptr != sentinel_ptr) {
        EnbMemoryHeap *active = *heap->stack_top;
        return active->vtable->alloc(active, size);
    }
    return NULL;
}

void EnbScratchMemBuf_FreeThunk(void *unused_self, void *ptr) {
    (void)unused_self;
    (void)ptr;
    EnbScratchHeap_FreeLastBlock();
}

void *EnbScratchMemBuf_AllocThunk(void *unused_self, s32 size) {
    (void)unused_self;
    return EnbScratchHeap_Alloc((u32)size);
}

void EnbOwnedMemBuf_FreeSceneBlock(void *self_raw, void *ptr) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    EnbMemoryHeap **slot0;
    (void)self_raw;

    if (arena->mem_tracker != NULL) {
        EnbMemTracker_UnregisterBlock(arena->mem_tracker, 0U, ptr);
    }
    slot0 = enb_get_default_heap_slot(arena, 0U);
    (*slot0)->vtable->free_block(*slot0, ptr);
}

void *EnbOwnedMemBuf_AllocSceneBlock(void *self_raw, s32 size) {
    EnbMemoryManager *arena = enb_ensure_memory_arena();
    EnbMemoryHeap **slot0;
    void *block;
    (void)self_raw;

    slot0 = enb_get_default_heap_slot(arena, 0U);
    block = (*slot0)->vtable->alloc(*slot0, size);
    if (arena->mem_tracker != NULL) {
        EnbMemTracker_RegisterBlock(arena->mem_tracker, 0U, block, (u32)size);
    }
    return block;
}

void *EnbMemTracker_DetachScope(void *scope_obj, s16 delete_flag) {
    if (scope_obj != NULL) {
        EnbMemTracker_FlushPending(gEnbMemTracker_ActivePtr);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(scope_obj);
        }
    }
    return scope_obj;
}

void *EnbMemTracker_TagPtr(void *self_raw, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    EnbMemTracker_SetPendingTagVa(gEnbMemTracker_ActivePtr, fmt, args);
    va_end(args);
    return self_raw;
}
