#ifndef BOOT_MEMORY_ARENA_CORE_H
#define BOOT_MEMORY_ARENA_CORE_H

#include "common.h"
#include "types/all_types.h"

void EnbBoot_ExitSyscall(void);
void *EnbSceneHeap_Destroy(void *self_raw, s16 delete_flag);
void *EnbMemoryHeap_Destroy(void *self_raw, s16 delete_flag);
void *EnbMemoryHeap_OpNewThunk(void *unused_self, u32 size);
void EnbMemoryHeap_OpDeleteThunk(void *unused_self, void *ptr);
void *EnbMemoryArena_Destroy(void *self_raw, s16 delete_flag);
void *EnbDefaultHeap_Destroy(void *self_raw, s16 delete_flag);

void *EnbMemoryArena_OpNew(u32 size, const char *tag_fmt);
void *EnbMemoryArena_OpNewArray(u32 size, const char *tag_fmt);
void EnbMemoryArena_Delete(void *ptr);
void EnbMemoryArena_DeleteArray(void *ptr);
void *EnbMemoryArena_AllocTracked(u32 size);

void EnbHeapScopeGuard_Leave(EnbHeapScopeGuard *guard);
s32 EnbHeapScopeGuard_Enter(EnbHeapScopeGuard *guard);
EnbHeapScopeGuard *EnbHeapScopeGuard_Destroy(EnbHeapScopeGuard *guard, s16 delete_flag);
EnbHeapScopeGuard *EnbHeapScopeGuard_Init(EnbHeapScopeGuard *guard, s32 heap_id, s32 enter_now);
void EnbMemoryArena_TagLastAlloc(void *ptr, const char *fmt, ...);

const char *EnbMemoryArena_GetHeapName(EnbMemoryManager *arena, s32 heap_id);
const char *EnbMemoryArena_GetDefaultHeapLabel(EnbMemoryManager *arena, u8 slot);
void EnbMemoryArena_SyncTrackerNames(EnbMemoryManager *arena);
void EnbMemoryArena_CreateTracker(EnbMemoryManager *arena, void *parent_folder);
EnbMemoryManager *EnbMemoryArena_GetInstance(void);
EnbMemoryHeap *EnbMemoryArena_FindHeapById(EnbMemoryManager *arena, s32 heap_id);
void EnbSceneHeap_ToggleReverseAlloc(EnbMemoryManager *arena);
EnbMemoryHeap *EnbMemoryArena_FindHeapByIdAlias(EnbMemoryManager *arena, s32 heap_id);
s32 EnbMemoryArena_PushHeap(EnbMemoryManager *arena, s32 heap_id);
void EnbMemoryArena_RegisterHeap(EnbMemoryManager *arena, s32 heap_id, EnbMemoryHeap *heap, const char *fmt);

void EnbMemoryArena_FreeInSlot(EnbMemoryManager *arena, u8 slot, void *ptr);
void *EnbMemoryArena_AllocInSlotTagged(EnbMemoryManager *arena, u8 slot, s32 size, const char *fmt, ...);
void *EnbMemoryArena_AllocAlignedInSlot(EnbMemoryManager *arena, u8 slot, s32 size, s32 align);
void *EnbMemoryArena_AllocInSlot(EnbMemoryManager *arena, u8 slot, s32 size);

void EnbMemoryArena_InitHeaps(EnbMemoryManager *arena);
EnbMemoryManager *EnbMemoryArena_Construct(EnbMemoryManager *arena);

void *EnbStackHeap_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneHeap_AllocAligned(void *self_raw, s32 size, s32 align);
void *EnbSceneHeap_Alloc(void *self_raw, s32 size);
s32 EnbStackHeap_FreeBlock(void *self_raw, void *ptr);
void *EnbStackHeap_AllocAligned(void *self_raw, s32 size, s32 align);
void *EnbStackHeap_Alloc(void *self_raw, s32 size);
void EnbScratchMemBuf_FreeThunk(void *unused_self, void *ptr);
void *EnbScratchMemBuf_AllocThunk(void *unused_self, s32 size);
void EnbOwnedMemBuf_FreeSceneBlock(void *self_raw, void *ptr);
void *EnbOwnedMemBuf_AllocSceneBlock(void *self_raw, s32 size);
void *EnbMemTracker_DetachScope(void *scope_obj, s16 delete_flag);
void *EnbMemTracker_TagPtr(void *self_raw, const char *fmt, ...);
void *EnbStackHeap_OpNewThunk(void *unused_self, u32 size);
void EnbStackHeap_OpDeleteThunk(void *unused_self, void *ptr);
void *EnbScratchMemBuf_Destroy(void *self_raw, s16 delete_flag);

#endif /* BOOT_MEMORY_ARENA_CORE_H */
