/* Echo Night - Beyond EE scratchpad qword bump allocator. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "boot/scratch_heap.h"

u32 EnbScratchHeap_FreeLastBlock(void) {
    s32 cur_idx = gEnbScratchHeap.current_qword_index;
    u32 *hdr = gEnbScratchHeap.base_ptr;
    u32 qwords = hdr[cur_idx * 4];
    s32 next_idx = cur_idx + (s32)qwords;

    gEnbScratchHeap.current_qword_index = next_idx;
    return (u32)next_idx;
}

void *EnbScratchHeap_Alloc(u32 size_bytes) {
    u32 block_qwords = ((size_bytes + 0xFU) >> 4) + 1U;
    s32 cur_idx = gEnbScratchHeap.current_qword_index - (s32)block_qwords;
    u32 *base_words = gEnbScratchHeap.base_ptr;

    gEnbScratchHeap.current_qword_index = cur_idx;
    base_words[cur_idx * 4] = block_qwords;
    base_words[cur_idx * 4 + 1] = 0U;
    base_words[cur_idx * 4 + 2] = 0U;
    base_words[cur_idx * 4 + 3] = 0U;
    return &base_words[(cur_idx + 1) * 4];
}

void EnbScratchHeap_Init(void *base, u32 size_bytes) {
    u32 total_qwords;

    if (gEnbScratchHeap.active != 0U) {
        EnbMemoryArena_Delete(gEnbScratchHeap.base_ptr);
        gEnbScratchHeap.active = 0U;
    }

    total_qwords = size_bytes >> 4;
    gEnbScratchHeap.base_ptr = base;
    gEnbScratchHeap.active = 0U;
    gEnbScratchHeap.total_qwords = total_qwords;
    gEnbScratchHeap.current_qword_index = (s32)(total_qwords - 1U);
}
