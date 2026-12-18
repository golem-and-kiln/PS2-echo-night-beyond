#ifndef BOOT_MEMORY_HEAP_H
#define BOOT_MEMORY_HEAP_H

#include "common.h"
#include "types/all_types.h"

s32 EnbHeapIter_CalcTopTailSlack(const EnbHeapBlockIter *iter, s32 req_bytes, s32 align);
EnbHeapBlockIter *EnbHeapIter_SplitAllocTop(EnbHeapBlockIter *out_alloc, const EnbHeapBlockIter *src, s32 alloc_bytes);
EnbHeapBlockIter *EnbHeapIter_SplitTailBlock(EnbHeapBlockIter *out_tail, const EnbHeapBlockIter *src, s32 tail_bytes, s32 mark_allocated);
s32 EnbHeapIter_CalcFrontAlignSkip(const EnbHeapBlockIter *iter, s32 payload_bytes, u32 align);
EnbHeapBlockIter *EnbHeapIter_SplitAllocBottom(EnbHeapBlockIter *out_alloc, EnbHeapBlockIter *iter, s32 alloc_bytes);
EnbHeapBlockIter *EnbHeapIter_SplitFrontPadding(EnbHeapBlockIter *out_alloc, EnbHeapBlockIter *iter, s32 split_bytes, s32 negate_front);
void EnbMemoryHeap_ResetState(EnbMemoryHeap *heap, void *base, u32 size, u32 align, u32 tag, u8 initialized);

s32 EnbMemoryHeap_ContainsBlockHeader(EnbMemoryHeap *heap, const EnbHeapBlockIter *iter);
s32 EnbMemoryHeap_FreeBlock(void *self_raw, void *ptr);
void *EnbMemoryHeap_AllocAlignedTop(void *self_raw, s32 size, s32 align);
EnbHeapBlockHeader *EnbHeapIter_GetBlock(const EnbHeapBlockIter *iter);
s32 EnbHeapIter_GetBlockSizeAbs(const EnbHeapBlockIter *iter);
void EnbHeapIter_FillPayload(const EnbHeapBlockIter *iter, u8 fill_byte);
void *EnbHeapIter_GetPayload(const EnbHeapBlockIter *iter);
s32 EnbHeapIter_GetFreePayloadSize(const EnbHeapBlockIter *iter);
s32 EnbHeapIter_Equals(const EnbHeapBlockIter *lhs, const EnbHeapBlockIter *rhs);
EnbHeapBlockIter *EnbHeapIter_StepPrev(EnbHeapBlockIter *out_prev, EnbHeapBlockIter *iter);
EnbHeapBlockIter *EnbHeapIter_CopyForward(EnbHeapBlockIter *dst, const EnbHeapBlockIter *src);
u32 EnbMemoryHeap_AlignSize(void *unused_self, u32 size, u32 align);
void *EnbMemoryHeap_AllocAligned(void *self_raw, s32 size, s32 align);
EnbHeapBlockIter *EnbHeapIter_StepNext(EnbHeapBlockIter *out_prev, EnbHeapBlockIter *iter);
EnbHeapBlockIter *EnbHeapIter_CopyReverse(EnbHeapBlockIter *dst, const EnbHeapBlockIter *src);
void *EnbMemoryHeap_AllocTop(void *self_raw, s32 size);
u32 EnbMemoryHeap_AlignToHeap(const EnbMemoryHeap *heap, u32 size);
void *EnbMemoryHeap_Alloc(void *self_raw, s32 size);
void EnbMemoryHeap_Cleanup(EnbMemoryHeap *heap);
s32 EnbMemoryHeap_Configure(EnbMemoryHeap *heap, u32 size, u32 align, u32 tag);
EnbMemoryHeap *EnbMemoryHeap_Init(EnbMemoryHeap *heap);

#endif /* BOOT_MEMORY_HEAP_H */
