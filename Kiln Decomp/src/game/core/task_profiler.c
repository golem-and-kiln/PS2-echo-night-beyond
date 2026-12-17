/* Frame timer counters, task hook nodes, and debug print buffer slots. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "core/task_profiler.h"
#include "core/echo3_app.h"

static u32 enb_read_ee_timer_ticks(void) {
    return EE_T0_COUNT + gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale;
}

static void enb_clear_owned_buf_if_present(EnbOwnedMemBuf *buf) {
    if (buf != NULL) {
        const void *vt = kEnbSceneLinkCursor_Vtable;
        buf->vtable = vt;
        EnbOwnedMemBuf_Clear(buf);
    }
}

/* 0x00132D10 */
EnbPerfSpan *EnbPerfSpan_Init(EnbPerfSpan *span) {
    span->start_ticks = 0U;
    span->elapsed_ticks = 0U;
    span->active_flag = 0U;
    return span;
}

/* 0x00132D30 */
EnbPerfCounter *EnbPerfCounter_Init(EnbPerfCounter *counter) {
    counter->start_ticks = 0U;
    counter->total_ticks = 0U;
    counter->running_flag = 0U;
    return counter;
}

/* 0x00132D50 */
EnbPerfSampleBank *EnbPerfSampleBank_Construct(EnbPerfSampleBank *bank) {
    CRT____construct_array(bank->samples, EnbPerfCounter_StopSample, EnbPerfSpanArray_Destroy, 0x0C, 20);
    bank->base_ptr = bank + 1;
    return bank;
}

/* 0x00132DA0 */
EnbPerfSpan *EnbPerfCounter_StopSample(EnbPerfSpan *span) {
    span->elapsed_ticks = enb_read_ee_timer_ticks();
    return span;
}

/* 0x00132DD0 */
EnbPerfFrameStats *EnbPerfFrameStats_Construct(EnbPerfFrameStats *stats) {
    stats->stat_a = 0U;
    stats->stat_b = 0U;
    stats->active_flag = 0U;
    stats->stat_c = 0U;
    stats->stat_d = 0U;
    stats->sub_flag_a = 0U;
    stats->sub_flag_b = 0U;
    EnbProfileStats_Reset(stats);
    return stats;
}

/* 0x00132E20 */
EnbPerfGraphState *EnbPerfGraphState_SampleStart(EnbPerfGraphState *state) {
    state->start_ticks = enb_read_ee_timer_ticks();
    return state;
}

/* 0x00132E50 */
void *EnbProfileStack_SetActive(void *stack_ptr) {
    gEnbProfile_StackPtr = stack_ptr;
    return stack_ptr;
}

/* 0x00132E60 */
EnbTaskHookNode *EnbPerfTaskDrawNode_Init(EnbTaskHookNode *node) {
    const void *vt = kEnbPerfTaskSub_Vtable;
    node->vtable = vt;
    return node;
}

/* 0x00132E80 */
EnbTaskHookNode *EnbPerfTaskUpdateNode_Init(EnbTaskHookNode *node) {
    const void *vt_menu = &kEnbDebugMenuItem_Vtable;
    const void *vt_group = &kEnbDebugGroupBase_Vtable;
    node->vtable = vt_menu;
    node->vtable = vt_group;
    return node;
}

/* 0x00132EA0 */
void *EnbPrintLineItem_Destroy(void *self_raw, s16 delete_flag) {
    EnbPrintLineItem *item = self_raw;

    if (item != NULL) {
        EnbOwnedMemBuf *buf = &item->text_buf;
        const void *vt_sub = kEnbPrintOwnedBufSub_Vtable;
        const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
        const void *vt_cur = kEnbSceneLinkCursor_Vtable;
        buf->vtable = vt_sub;
        buf->vtable = vt_base;
        EnbOwnedMemBuf_Clear(buf);
        buf->vtable = vt_cur;
        EnbOwnedMemBuf_Clear(buf);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(item);
        }
    }
    return item;
}

/* 0x00132F30 */
void *EnbPrintLineItem_Construct(void *item_raw) {
    EnbPrintLineItem *item = item_raw;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;
    const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
    const void *vt_sub = kEnbPrintOwnedBufSub_Vtable;
    item->state_00 = 0U;
    item->state_04 = 0U;
    item->state_08 = 0U;
    item->active_flag = 0U;
    item->text_buf.vtable = vt_cur;
    item->text_buf.data = NULL;
    item->text_buf.size = 0;
    item->text_buf.owned = 0U;
    item->text_buf.vtable = vt_base;
    item->text_buf.vtable = vt_sub;
    return item;
}

/* 0x00132F80 */
void *EnbPrintOwnedBufSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbOwnedMemBuf *buf = self_raw;

    if (buf != NULL) {
        const void *vt_sub = kEnbPrintOwnedBufSub_Vtable;
        const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
        const void *vt_cur = kEnbSceneLinkCursor_Vtable;
        buf->vtable = vt_sub;
        buf->vtable = vt_base;
        EnbOwnedMemBuf_Clear(buf);
        buf->vtable = vt_cur;
        EnbOwnedMemBuf_Clear(buf);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(buf);
        }
    }
    return buf;
}

/* 0x00133010 */
void *EnbPrintOwnedBufBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbOwnedMemBuf *buf = self_raw;

    if (buf != NULL) {
        const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
        const void *vt_cur = kEnbSceneLinkCursor_Vtable;
        buf->vtable = vt_base;
        EnbOwnedMemBuf_Clear(buf);
        buf->vtable = vt_cur;
        EnbOwnedMemBuf_Clear(buf);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(buf);
        }
    }
    return buf;
}

/* 0x00133090 */
void *EnbPrintSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbPrintSlot *slot = self_raw;

    if (slot != NULL) {
        enb_clear_owned_buf_if_present(&slot->buf_b);
        enb_clear_owned_buf_if_present(&slot->buf_a);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(slot);
        }
    }
    return slot;
}

/* 0x00133110 */
EnbPrintSlot *EnbPrintSlot_Construct(EnbPrintSlot *slot) {
    const void *buf_vt = kEnbSceneLinkCursor_Vtable;

    slot->state_00 = 0U;
    slot->state_28 = 0U;
    slot->state_2c = 0U;
    slot->state_30 = 0U;
    slot->slot_id = -1;
    slot->buf_a.vtable = buf_vt;
    slot->buf_a.data = NULL;
    slot->buf_a.size = 0;
    slot->buf_a.owned = 0U;
    slot->buf_b.vtable = buf_vt;
    slot->buf_b.data = NULL;
    slot->buf_b.size = 0;
    slot->buf_b.owned = 0U;
    return slot;
}
