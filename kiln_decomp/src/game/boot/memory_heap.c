/* Echo Night - Beyond PS2 circular doubly-linked block heap allocator (PS2_Memory.cpp). */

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
#include "boot/memory_heap.h"

#define ENB_HEAP_HEADER_BYTES 16
#define ENB_HEAP_MIN_BLOCK_BYTES 16
#define ENB_HEAP_ALLOC_FILL 0xAAU
#define ENB_HEAP_FREE_FILL 0xDAU

static EnbHeapBlockHeader *enb_heap_block_at_offset(void *blk, s32 byte_offset) {
    u8 *raw = blk;
    void *shifted = raw + byte_offset;
    return shifted;
}

static EnbHeapBlockHeader *enb_heap_block_from_payload(void *payload, u32 header_bytes) {
    u8 *raw = payload;
    void *shifted = raw - header_bytes;
    return shifted;
}

s32 EnbHeapIter_CalcTopTailSlack(const EnbHeapBlockIter *iter, s32 req_bytes, s32 align) {
    EnbHeapBlockHeader *blk = iter->current;
    s32 blk_size = blk->block_size;
    uptr tail_addr = (uptr)blk + (uptr)blk_size - (uptr)req_bytes;
    s32 slack = (s32)((s32)tail_addr % align);

    if (blk_size < req_bytes + slack) {
        return -1;
    }
    return slack;
}

EnbHeapBlockIter *EnbHeapIter_SplitAllocTop(EnbHeapBlockIter *out_alloc, const EnbHeapBlockIter *src, s32 alloc_bytes) {
    EnbHeapBlockHeader *blk = src->current;
    s32 blk_size = blk->block_size;

    if ((u32)(blk_size - alloc_bytes) < (u32)(ENB_HEAP_MIN_BLOCK_BYTES + 1)) {
        blk->block_size = -blk_size;
        out_alloc->anchor = src->anchor;
        out_alloc->current = src->current;
    } else {
        EnbHeapBlockHeader *alloc_blk = enb_heap_block_at_offset(blk, blk_size - alloc_bytes);
        alloc_blk->magic_tag = blk->magic_tag;
        alloc_blk->block_size = -alloc_bytes;
        alloc_blk->prev = src->current;
        alloc_blk->next = src->current->next;
        alloc_blk->next->prev = alloc_blk;
        src->current->next = alloc_blk;
        src->current->block_size -= alloc_bytes;
        out_alloc->anchor = src->current;
        out_alloc->current = alloc_blk;
    }
    return out_alloc;
}

EnbHeapBlockIter *EnbHeapIter_SplitTailBlock(EnbHeapBlockIter *out_tail, const EnbHeapBlockIter *src, s32 tail_bytes, s32 mark_allocated) {
    EnbHeapBlockHeader *blk = src->current;
    s32 blk_size = blk->block_size;
    EnbHeapBlockHeader *tail_blk = enb_heap_block_at_offset(blk, blk_size - tail_bytes);

    tail_blk->magic_tag = blk->magic_tag;
    tail_blk->block_size = (mark_allocated != 0) ? -tail_bytes : tail_bytes;
    tail_blk->prev = src->current;
    tail_blk->next = src->current->next;
    tail_blk->next->prev = tail_blk;
    src->current->next = tail_blk;
    src->current->block_size -= tail_bytes;
    out_tail->anchor = src->current;
    out_tail->current = tail_blk;
    return out_tail;
}

s32 EnbHeapIter_CalcFrontAlignSkip(const EnbHeapBlockIter *iter, s32 payload_bytes, u32 align) {
    EnbHeapBlockHeader *blk = iter->current;
    s32 needed = payload_bytes + ENB_HEAP_HEADER_BYTES;
    u32 mod_rem = (u32)((uptr)blk) % align;
    u32 align_skip = align - mod_rem;

    if (align_skip == (u32)ENB_HEAP_HEADER_BYTES) {
        return 0;
    }
    if ((s32)align_skip < 32) {
        if (blk->block_size < needed + (s32)align + (s32)align_skip) {
            return -1;
        }
        return (s32)align + (s32)align_skip - ENB_HEAP_HEADER_BYTES;
    }
    if (blk->block_size < needed + (s32)align_skip) {
        return -1;
    }
    return (s32)align_skip - ENB_HEAP_HEADER_BYTES;
}

EnbHeapBlockIter *EnbHeapIter_SplitAllocBottom(EnbHeapBlockIter *out_alloc, EnbHeapBlockIter *iter, s32 alloc_bytes) {
    EnbHeapBlockHeader *blk = iter->current;
    s32 blk_size = blk->block_size;

    if ((u32)(blk_size - alloc_bytes) < (u32)(ENB_HEAP_MIN_BLOCK_BYTES + 1)) {
        blk->block_size = -blk_size;
        out_alloc->anchor = iter->anchor;
        out_alloc->current = iter->current;
    } else {
        EnbHeapBlockHeader *rem_blk = enb_heap_block_at_offset(blk, alloc_bytes);
        rem_blk->magic_tag = blk->magic_tag;
        rem_blk->block_size = iter->current->block_size - alloc_bytes;
        rem_blk->prev = iter->current;
        rem_blk->next = iter->current->next;
        rem_blk->next->prev = rem_blk;
        iter->current->next = rem_blk;
        iter->current->block_size = -alloc_bytes;
        iter->anchor = iter->current;
        iter->current = rem_blk;
        out_alloc->anchor = iter->anchor->prev;
        out_alloc->current = iter->anchor;
    }
    return out_alloc;
}

EnbHeapBlockIter *EnbHeapIter_SplitFrontPadding(EnbHeapBlockIter *out_alloc, EnbHeapBlockIter *iter, s32 split_bytes, s32 negate_front) {
    EnbHeapBlockHeader *blk = iter->current;
    EnbHeapBlockHeader *rem_blk = enb_heap_block_at_offset(blk, split_bytes);

    rem_blk->magic_tag = blk->magic_tag;
    rem_blk->block_size = iter->current->block_size - split_bytes;
    rem_blk->prev = iter->current;
    rem_blk->next = iter->current->next;
    rem_blk->next->prev = rem_blk;
    iter->current->next = rem_blk;
    iter->current->block_size = (negate_front != 0) ? -split_bytes : split_bytes;
    iter->anchor = iter->current;
    iter->current = rem_blk;
    out_alloc->anchor = iter->anchor->prev;
    out_alloc->current = iter->anchor;
    return out_alloc;
}

void EnbMemoryHeap_ResetState(EnbMemoryHeap *heap, void *base, u32 size, u32 align, u32 tag, u8 initialized) {
    u32 pow2_align = 1U;
    EnbHeapBlockHeader *root_blk;

    heap->initialized = initialized;
    heap->buffer_base = base;
    heap->buffer_size = size;
    heap->magic_tag = tag;
    heap->used_bytes = 0;

    while ((s32)pow2_align < (s32)align) {
        pow2_align <<= 1;
    }
    heap->alignment = pow2_align;
    heap->cursor_block = heap->buffer_base;
    root_blk = heap->cursor_block;
    if (root_blk != NULL) {
        root_blk->magic_tag = heap->magic_tag;
        root_blk->block_size = (s32)heap->buffer_size;
        root_blk->prev = root_blk;
        root_blk->next = root_blk;
    }
}

s32 EnbMemoryHeap_ContainsBlockHeader(EnbMemoryHeap *heap, const EnbHeapBlockIter *iter) {
    EnbHeapBlockHeader *blk = iter->current;

    if (blk != NULL && blk->magic_tag == heap->magic_tag) {
        heap->cursor_block = blk;
        return 1;
    }
    if (gEnbMemoryHeap_AssertSeekPosFlag != 0U) {
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_PS2_Memory_cpp, 0xDF, kEnbStr_SeekAllocatePos_p_Error, blk);
        gEnbMemoryHeap_AssertSeekPosFlag = (u8)((keep & 0xFF) == 1);
    }
    return 0;
}

s32 EnbMemoryHeap_FreeBlock(void *self_raw, void *ptr) {
    EnbMemoryHeap *heap = self_raw;
    u32 hdr_bytes;
    EnbHeapBlockHeader *blk;
    EnbHeapBlockHeader *next_blk;
    EnbHeapBlockHeader *prev_blk;

    if (ptr == NULL) {
        return 1;
    }

    hdr_bytes = (heap->alignment + 0xFU) & ~(heap->alignment - 1U);
    blk = enb_heap_block_from_payload(ptr, hdr_bytes);
    if (blk->magic_tag != heap->magic_tag) {
        return 0;
    }
    if (blk->block_size > 0) {
        return 0;
    }

    CRT__memset(ptr, (s32)ENB_HEAP_FREE_FILL, (s32)(-(blk->block_size + (s32)hdr_bytes)));
    blk->block_size = -blk->block_size;
    heap->used_bytes -= blk->block_size;
    heap->cursor_block = blk;

    next_blk = blk->next;
    if (next_blk->block_size >= 0 && enb_heap_block_at_offset(blk, blk->block_size) == next_blk) {
        blk->block_size += next_blk->block_size;
        blk->next = next_blk->next;
        next_blk->next->prev = blk;
        if (heap->cursor_block == next_blk) {
            heap->cursor_block = blk;
        }
    }

    prev_blk = blk->prev;
    if (prev_blk->block_size >= 0 && enb_heap_block_at_offset(prev_blk, prev_blk->block_size) == blk) {
        prev_blk->block_size += blk->block_size;
        prev_blk->next = blk->next;
        blk->next->prev = prev_blk;
        if (heap->cursor_block == blk) {
            heap->cursor_block = prev_blk;
        }
    }
    return 1;
}

EnbHeapBlockHeader *EnbHeapIter_GetBlock(const EnbHeapBlockIter *iter) {
    return iter->current;
}

s32 EnbHeapIter_GetBlockSizeAbs(const EnbHeapBlockIter *iter) {
    return (s32)Sce_InternalHelper_887(iter->current->block_size);
}

void EnbHeapIter_FillPayload(const EnbHeapBlockIter *iter, u8 fill_byte) {
    s32 size_abs = (s32)Sce_InternalHelper_887(iter->current->block_size);
    CRT__memset(iter->current + 1, (s32)fill_byte, size_abs - ENB_HEAP_HEADER_BYTES);
}

void *EnbHeapIter_GetPayload(const EnbHeapBlockIter *iter) {
    return iter->current + 1;
}

s32 EnbHeapIter_GetFreePayloadSize(const EnbHeapBlockIter *iter) {
    s32 blk_size = iter->current->block_size;
    if (blk_size < 0) {
        return 0;
    }
    return (s32)Sce_InternalHelper_887(blk_size) - ENB_HEAP_HEADER_BYTES;
}

s32 EnbHeapIter_Equals(const EnbHeapBlockIter *lhs, const EnbHeapBlockIter *rhs) {
    return (lhs->current == rhs->current && lhs->anchor == rhs->anchor) ? 1 : 0;
}

EnbHeapBlockIter *EnbHeapIter_StepPrev(EnbHeapBlockIter *out_prev, EnbHeapBlockIter *iter) {
    iter->anchor = iter->current;
    iter->current = iter->current->prev;
    out_prev->anchor = iter->anchor;
    out_prev->current = iter->current;
    return out_prev;
}

EnbHeapBlockIter *EnbHeapIter_CopyForward(EnbHeapBlockIter *dst, const EnbHeapBlockIter *src) {
    dst->anchor = src->anchor;
    dst->current = src->current;
    return dst;
}

u32 EnbMemoryHeap_AlignSize(void *unused_self, u32 size, u32 align) {
    u32 mask = align - 1U;
    (void)unused_self;
    return (size + mask) & ~mask;
}

EnbHeapBlockIter *EnbHeapIter_StepNext(EnbHeapBlockIter *out_prev, EnbHeapBlockIter *iter) {
    iter->anchor = iter->current;
    iter->current = iter->current->next;
    out_prev->anchor = iter->anchor;
    out_prev->current = iter->current;
    return out_prev;
}

EnbHeapBlockIter *EnbHeapIter_CopyReverse(EnbHeapBlockIter *dst, const EnbHeapBlockIter *src) {
    dst->anchor = src->anchor;
    dst->current = src->current;
    return dst;
}

u32 EnbMemoryHeap_AlignToHeap(const EnbMemoryHeap *heap, u32 size) {
    u32 mask = heap->alignment - 1U;
    return (size + mask) & ~mask;
}

void *EnbMemoryHeap_AllocAlignedTop(void *self_raw, s32 size, s32 align) {
    EnbMemoryHeap *heap = self_raw;
    EnbHeapBlockHeader *cursor = heap->cursor_block;
    EnbHeapBlockIter iter;
    EnbHeapBlockIter start_iter;
    EnbHeapBlockIter tmp_iter;
    EnbHeapBlockIter alloc_it;
    s32 aligned_payload;
    s32 req_bytes;
    void *result;

    iter.current = cursor;
    iter.anchor = cursor->next;
    if (size <= 0) {
        return NULL;
    }

    aligned_payload = (s32)EnbMemoryHeap_AlignSize(heap, (u32)size, (u32)ENB_HEAP_HEADER_BYTES);
    req_bytes = aligned_payload + ENB_HEAP_HEADER_BYTES;
    EnbHeapIter_CopyForward(&start_iter, &iter);

    for (;;) {
        while (EnbHeapIter_GetFreePayloadSize(&iter) < req_bytes) {
            EnbHeapIter_StepPrev(&tmp_iter, &iter);
            if (EnbHeapIter_Equals(&iter, &start_iter) != 0) {
                return NULL;
            }
        }

        {
            s32 slack = EnbHeapIter_CalcTopTailSlack(&iter, req_bytes, align);
            if (slack < 0) {
                EnbHeapIter_StepPrev(&tmp_iter, &iter);
                if (EnbHeapIter_Equals(&iter, &start_iter) != 0) {
                    return NULL;
                }
                continue;
            }
            if (slack > 0) {
                EnbHeapIter_SplitTailBlock(&tmp_iter, &iter, slack, 0);
            }
            EnbHeapIter_SplitAllocTop(&alloc_it, &iter, req_bytes);
            result = EnbHeapIter_GetPayload(&alloc_it);
            EnbHeapIter_FillPayload(&alloc_it, (u8)ENB_HEAP_ALLOC_FILL);
            heap->used_bytes += EnbHeapIter_GetBlockSizeAbs(&alloc_it);
            heap->cursor_block = EnbHeapIter_GetBlock(&iter);
            return result;
        }
    }
}

void *EnbMemoryHeap_AllocAligned(void *self_raw, s32 size, s32 align) {
    EnbMemoryHeap *heap = self_raw;
    EnbHeapBlockHeader *cursor = heap->cursor_block;
    EnbHeapBlockIter iter;
    EnbHeapBlockIter start_iter;
    EnbHeapBlockIter tmp_iter;
    EnbHeapBlockIter alloc_it;
    s32 aligned_payload;
    s32 req_bytes;
    void *result;

    iter.current = cursor;
    iter.anchor = cursor->prev;
    if (size <= 0) {
        return NULL;
    }

    aligned_payload = (s32)EnbMemoryHeap_AlignSize(heap, (u32)size, (u32)ENB_HEAP_HEADER_BYTES);
    req_bytes = aligned_payload + ENB_HEAP_HEADER_BYTES;
    EnbHeapIter_CopyReverse(&start_iter, &iter);

    for (;;) {
        while (EnbHeapIter_GetFreePayloadSize(&iter) < req_bytes) {
            EnbHeapIter_StepNext(&tmp_iter, &iter);
            if (EnbHeapIter_Equals(&iter, &start_iter) != 0) {
                return NULL;
            }
        }

        {
            s32 skip = EnbHeapIter_CalcFrontAlignSkip(&iter, aligned_payload, (u32)align);
            if (skip < 0) {
                EnbHeapIter_StepNext(&tmp_iter, &iter);
                if (EnbHeapIter_Equals(&iter, &start_iter) != 0) {
                    return NULL;
                }
                continue;
            }
            if (skip > 0) {
                EnbHeapIter_SplitFrontPadding(&tmp_iter, &iter, skip, 0);
            }
            EnbHeapIter_SplitAllocBottom(&alloc_it, &iter, req_bytes);
            result = EnbHeapIter_GetPayload(&alloc_it);
            EnbHeapIter_FillPayload(&alloc_it, (u8)ENB_HEAP_ALLOC_FILL);
            heap->used_bytes += EnbHeapIter_GetBlockSizeAbs(&alloc_it);
            heap->cursor_block = EnbHeapIter_GetBlock(&iter);
            return result;
        }
    }
}

void *EnbMemoryHeap_AllocTop(void *self_raw, s32 size) {
    EnbMemoryHeap *heap = self_raw;
    EnbHeapBlockHeader *cursor = heap->cursor_block;
    EnbHeapBlockIter iter;
    EnbHeapBlockIter start_iter;
    EnbHeapBlockIter tmp_iter;
    EnbHeapBlockIter alloc_it;
    s32 req_bytes;

    iter.current = cursor;
    iter.anchor = cursor->next;
    if (size <= 0) {
        return NULL;
    }

    req_bytes = (s32)EnbMemoryHeap_AlignToHeap(heap, (u32)size + (u32)ENB_HEAP_HEADER_BYTES);
    EnbHeapIter_CopyForward(&start_iter, &iter);

    while (EnbHeapIter_GetFreePayloadSize(&iter) < req_bytes) {
        EnbHeapIter_StepPrev(&tmp_iter, &iter);
        if (EnbHeapIter_Equals(&iter, &start_iter) != 0) {
            return NULL;
        }
    }

    EnbHeapIter_SplitAllocTop(&alloc_it, &iter, req_bytes);
    EnbHeapIter_FillPayload(&alloc_it, (u8)ENB_HEAP_ALLOC_FILL);
    heap->used_bytes += EnbHeapIter_GetBlockSizeAbs(&alloc_it);
    return EnbHeapIter_GetPayload(&alloc_it);
}

void *EnbMemoryHeap_Alloc(void *self_raw, s32 size) {
    EnbMemoryHeap *heap = self_raw;
    EnbHeapBlockHeader *cursor = heap->cursor_block;
    EnbHeapBlockIter iter;
    EnbHeapBlockIter start_iter;
    EnbHeapBlockIter tmp_iter;
    EnbHeapBlockIter alloc_it;
    s32 req_bytes;

    iter.current = cursor;
    iter.anchor = cursor->prev;
    if (size <= 0) {
        return NULL;
    }

    req_bytes = (s32)EnbMemoryHeap_AlignToHeap(heap, (u32)size + (u32)ENB_HEAP_HEADER_BYTES);
    EnbHeapIter_CopyReverse(&start_iter, &iter);

    while (EnbHeapIter_GetFreePayloadSize(&iter) < req_bytes) {
        EnbHeapIter_StepNext(&tmp_iter, &iter);
        if (EnbHeapIter_Equals(&iter, &start_iter) != 0) {
            return NULL;
        }
    }

    EnbHeapIter_SplitAllocBottom(&alloc_it, &iter, req_bytes);
    EnbHeapIter_FillPayload(&alloc_it, (u8)ENB_HEAP_ALLOC_FILL);
    heap->used_bytes += EnbHeapIter_GetBlockSizeAbs(&alloc_it);
    return EnbHeapIter_GetPayload(&alloc_it);
}

void EnbMemoryHeap_Cleanup(EnbMemoryHeap *heap) {
    if (heap->initialized != 0U) {
        heap->vtable->op_delete(heap, heap->buffer_base);
    }
    EnbMemoryHeap_ResetState(heap, NULL, 0U, (u32)ENB_HEAP_HEADER_BYTES, 0U, 0U);
}

s32 EnbMemoryHeap_Configure(EnbMemoryHeap *heap, u32 size, u32 align, u32 tag) {
    void *buf;

    if (heap->initialized != 0U) {
        heap->vtable->op_delete(heap, heap->buffer_base);
    }
    EnbMemoryHeap_ResetState(heap, NULL, 0U, (u32)ENB_HEAP_HEADER_BYTES, 0U, 0U);
    buf = heap->vtable->op_new(heap, size);
    if (buf != NULL) {
        EnbMemoryHeap_ResetState(heap, buf, size, align, tag, 1U);
        return 1;
    }
    return 0;
}

EnbMemoryHeap *EnbMemoryHeap_Init(EnbMemoryHeap *heap) {
    heap->vtable = &kEnbMemoryHeap_Vtable;
    heap->initialized = 0U;
    heap->buffer_base = NULL;
    heap->buffer_size = 0U;
    heap->alignment = 0U;
    heap->magic_tag = 0U;
    heap->used_bytes = 0;
    heap->total_bytes = 0U;
    heap->cursor_block = NULL;
    return heap;
}
