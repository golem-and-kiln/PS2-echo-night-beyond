/* Frame profiler stats reset helpers and hardware timer scope exit. */

#include "core/perf_stats_ops.h"
#include "globals.h"
#include "game_protos.h"
#include "hw/ee_regs.h"

/* 0x001CBF40 */
void EnbPerfFrameStats_ClearFlags(void *stats) {
    (void)stats;
}

/* 0x001CBF50 */
void EnbPerfFrameStats_Reset(void *stats) {
    (void)stats;
}

/* 0x001CBF60 */
void EnbProfileStats_Reset(void *stats_raw) {
    EnbPerfFrameStats *stats = stats_raw;

    /* R5900 clears byte +0x59 (pad_59[0]), distinct from sub_flag_b at +0x58. */
    stats->pad_59[0] = 0U;
}

/* 0x001CBF70 */
s32 EnbProfileScope_Exit(void *scope_token, s32 status) {
    union {
        void *ptr;
        sptr val;
    } ret_token;
    void *stack_raw;
    EnbProfileRuntimeStack *stack;
    EnbProfilePopSample popped;
    u32 now_ticks;
    u32 delta_ticks;
    void *cursor_addr;
    void *top_addr;

    ret_token.ptr = scope_token;
    if (scope_token == NULL) {
        return 0;
    }

    stack_raw = gEnbProfile_StackPtr;
    stack = stack_raw;
    EnbProfileScope_PopSample(&popped, &stack->stack_cursor);

    now_ticks = *ENB_EE_T0_COUNT_REG + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
    delta_ticks = now_ticks - popped.start_ticks;
    stack->entries[popped.slot_idx].elapsed_ticks += delta_ticks;

    cursor_addr = stack->stack_cursor;
    top_addr = stack->stack_top_sentinel;
    if (cursor_addr != top_addr) {
        u32 child_now = *ENB_EE_T0_COUNT_REG + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
        stack->stack_cursor->reserved_word += (child_now - popped.start_ticks);
    }

    if ((s16)status > 0) {
        EnbMemoryArena_DeleteArray(scope_token);
    }

    return (s32)ret_token.val;
}
