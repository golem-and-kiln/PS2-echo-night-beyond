#ifndef CORE_PERF_STATS_OPS_H
#define CORE_PERF_STATS_OPS_H

/* Frame profiler stats reset helpers and hardware timer scope exit. */

#include "common.h"
#include "types/all_types.h"

typedef struct EnbProfilePopSample {
    s32 slot_idx;
    u32 start_ticks;
} EnbProfilePopSample;

typedef struct EnbProfileAccumEntry {
    u8 reserved_00[0x24];
    u32 elapsed_ticks;
} EnbProfileAccumEntry;

typedef struct EnbProfileRuntimeStack {
    u8 stack_storage[0x80];
    EnbProfileSample *stack_cursor;
    u8 reserved_84[0xF0];
    u32 stack_top_sentinel[3];
    EnbProfileAccumEntry *entries;
} EnbProfileRuntimeStack;

void EnbPerfFrameStats_ClearFlags(void *stats);
void EnbPerfFrameStats_Reset(void *stats);
void EnbProfileStats_Reset(void *stats_raw);
s32 EnbProfileScope_Exit(void *scope_token, s32 status);

#endif /* CORE_PERF_STATS_OPS_H */
