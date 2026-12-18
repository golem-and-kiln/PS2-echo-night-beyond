/* EE hardware timer 0 scope profiling stack push. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "core/profile_scope.h"

void *EnbProfileScope_Enter(void *scope_token, u32 sample_tag) {
    u32 timer_ticks = *ENB_EE_T0_COUNT_REG + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
    EnbProfileSample sample;

    sample.sample_tag = sample_tag;
    sample.timestamp_ticks = timer_ticks;
    sample.reserved_word = 0;
    gEnbProfile_StackPtr->stack_cursor--;
    *gEnbProfile_StackPtr->stack_cursor = sample;
    return scope_token;
}
