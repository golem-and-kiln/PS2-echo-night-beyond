#ifndef BOOT_SCRATCH_HEAP_H
#define BOOT_SCRATCH_HEAP_H

#include "common.h"
#include "types/all_types.h"

u32 EnbScratchHeap_FreeLastBlock(void);
void *EnbScratchHeap_Alloc(u32 size_bytes);
void EnbScratchHeap_Init(void *base, u32 size_bytes);

#endif /* BOOT_SCRATCH_HEAP_H */
