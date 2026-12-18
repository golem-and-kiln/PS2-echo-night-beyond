/* Grid cursor indexing, stepping, bounds wrapping, and slot array lookup helpers. */

#include "menu/menu_grid_cursor.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* Cluster-local C3 sibling callees declared before their source files are merged */
extern void EnbListBox_ApplyScroll(void *box_raw);
extern void EnbListSlot_ScrollOffset(void *slot_raw);

typedef s32 (*EnbGridCheckCb)(void *self_raw);
typedef void (*EnbGridOwnerCb)(void *owner_raw, void *cursor_raw);

static void enb_grid_play_changed_se(EnbGridCursorNode *node) {
    const void *const *vt = node->vtable;
    EnbGridCheckCb is_changed = (EnbGridCheckCb)vt[6];

    if (is_changed(node) != 0 && node->se_id_48 != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, node->se_id_48, 1.0f);
    }
}

static void enb_grid_box_step_col(EnbGridCursorNode *box, s32 delta) {
    s32 clamped;

    box->dirty_step_144 = 0U;
    box->prev_col_13C = box->cur_col_138;
    clamped = box->col_clamp_fn_148(0, box->cur_col_138 + delta, box->cols_m1_140);
    if (clamped != box->cur_col_138) {
        box->cur_col_138 = clamped;
        box->dirty_step_144 = 1U;
    }
    EnbListBox_ApplyScroll(box);
}

static void enb_list_slot_step_and_scroll(EnbGridCursorNode *slot, s32 delta) {
    EnbCursorGrid_StepOffset(&slot->sub_range_9C, delta);
    enb_grid_play_changed_se(slot);
    EnbListSlot_ScrollOffset(slot);
}

static void enb_cursor_grid_step_and_notify(EnbGridCursorNode *cursor, s32 delta) {
    s32 clamped;

    cursor->dirty_14 = 0U;
    cursor->prev_idx_0C = cursor->cur_idx_08;
    clamped = cursor->clamp_fn_18(0, cursor->cur_idx_08 + delta, cursor->max_idx_10);
    if (clamped != cursor->cur_idx_08) {
        cursor->cur_idx_08 = clamped;
        cursor->dirty_14 = 1U;
    }
    enb_grid_play_changed_se(cursor);
    if (cursor->owner_38 != NULL) {
        const void *const *owner_vt = *(const void *const **)cursor->owner_38;
        EnbGridOwnerCb on_changed = (EnbGridOwnerCb)owner_vt[4];
        on_changed(cursor->owner_38, cursor);
    }
}

/* 0x001FE850 */
void EnbCursorGrid_Reset(void *range_raw) {
    EnbGridCursorRange *range = range_raw;

    range->cur_slot_00 = 0;
    range->max_slot_04 = 0;
    range->cur_cursor_08 = 0;
    range->max_cursor_10 = 0;
    range->scroll_14 = 0;
    range->cursor_changed_20 = 0U;
    range->scroll_changed_21 = 0U;
    range->at_limit_22 = 0U;
    range->wrap_flag_23 = 0U;
    range->edge_bounds_24[0] = 0;
    range->edge_bounds_24[1] = 0;
    range->snap_bounds_2C[0] = 0;
    range->snap_bounds_2C[1] = 0;
    range->prev_cursor_0C = 0;
    range->prev_scroll_18 = 0;
    range->last_delta_1C = 0;
}

static s32 enb_grid_slot_mod(const EnbGridCursorRange *range) {
    s32 dividend = (s32)((u32)range->scroll_14 + (u32)range->cur_cursor_08);
    s32 divisor = (s32)((u32)range->max_cursor_10 + 2U);

    if (divisor == 0) {
        return dividend;
    }
    if (divisor == -1 && dividend == (-0x7FFFFFFF - 1)) {
        return 0;
    }
    return dividend % divisor;
}

/* 0x001FE8A0 */
void EnbCursorGrid_WrapIndex(void *range_raw, s32 index) {
    EnbGridCursorRange *range = range_raw;
    s32 cur_range = (s32)((u32)range->max_slot_04 - (u32)range->max_cursor_10);

    range->cur_slot_00 = index;
    if (cur_range >= index) {
        range->cur_cursor_08 = 0;
        range->scroll_14 = index;
    } else {
        range->cur_cursor_08 = (s32)((u32)index - (u32)cur_range);
        range->scroll_14 = (s32)((u32)range->max_slot_04 - (u32)range->max_cursor_10);
    }
    range->prev_scroll_18 = range->scroll_14;
}

/* 0x001FE8F0 */
s32 EnbCursorGrid_ClampIndex(const void *range_raw) {
    const EnbGridCursorRange *range = range_raw;
    s32 slot_mod = enb_grid_slot_mod(range);
    s32 shifted = (s32)((u32)slot_mod - (u32)range->last_delta_1C);

    if (shifted < 0) {
        return (s32)((u32)range->max_cursor_10 + 1U);
    }
    if (shifted > range->max_cursor_10) {
        return 0;
    }
    return shifted;
}

/* 0x001FE950 */
s32 EnbCursorGrid_GetWrappedSlot(const void *range_raw) {
    const EnbGridCursorRange *range = range_raw;

    return enb_grid_slot_mod(range);
}

/* 0x001FE980 */
void EnbCursorGrid_StepOffset(void *range_raw, s32 delta) {
    EnbGridCursorRange *range = range_raw;
    s32 dir_idx;
    s32 next_cursor;
    s32 next_slot;

    if (range->max_slot_04 < 0) {
        return;
    }

    dir_idx = (delta > 0) ? 1 : 0;
    range->last_delta_1C = delta;

    next_cursor = (s32)((u32)range->cur_cursor_08 + (u32)delta);
    if (next_cursor < 0) {
        next_cursor = 0;
    } else if (next_cursor > range->max_cursor_10) {
        next_cursor = range->max_cursor_10;
    }

    next_slot = (s32)((u32)range->cur_slot_00 + (u32)delta);
    if (next_slot < 0) {
        next_slot = 0;
    } else if (next_slot > range->max_slot_04) {
        next_slot = range->max_slot_04;
    }

    range->prev_cursor_0C = next_cursor;

    if (range->wrap_flag_23 != 0U) {
        s32 cur_c = range->cur_cursor_08;
        if ((cur_c != 0 || delta >= 0) && (cur_c != range->max_cursor_10 || delta <= 0)) {
            range->cur_cursor_08 = next_cursor;
            range->cursor_changed_20 = 1U;
        } else {
            if (range->cur_slot_00 != next_slot) {
                range->scroll_changed_21 = 1U;
            }
            range->prev_scroll_18 = (s32)((u32)range->scroll_14 + (u32)delta);
        }
    } else {
        if (range->cur_cursor_08 == range->snap_bounds_2C[dir_idx] &&
            range->cur_slot_00 != range->edge_bounds_24[dir_idx]) {
            if (range->cur_slot_00 != next_slot) {
                range->scroll_changed_21 = 1U;
            }
            range->prev_scroll_18 = (s32)((u32)range->scroll_14 + (u32)delta);
        } else {
            if (range->cur_slot_00 != next_slot) {
                range->cursor_changed_20 = 1U;
            }
            range->cur_cursor_08 = next_cursor;
        }
    }

    range->cur_slot_00 = next_slot;
}

/* 0x001FEAC0 */
void EnbGridBox_StepRowPrev(void *box_raw) {
    EnbGridCursorNode *box = box_raw;

    EnbCursorGrid_StepOffset(&box->grid_range_14C, -1);
    EnbListBox_ApplyScroll(box_raw);
}

/* 0x001FEB00 */
void EnbGridBox_StepRowNext(void *box_raw) {
    EnbGridCursorNode *box = box_raw;
    s32 bound = (box->cols_m1_140 + 1) * (box->grid_range_14C.cur_slot_00 + 1);

    if ((box->cur_col_138 + bound) < box->total_items_134) {
        EnbCursorGrid_StepOffset(&box->grid_range_14C, 1);
        EnbListBox_ApplyScroll(box_raw);
    }
}

/* 0x001FEB60 */
void EnbGridBox_StepColPrev(void *box_raw) {
    enb_grid_box_step_col(box_raw, -1);
}

/* 0x001FEBD0 */
void EnbGridBox_StepColNext(void *box_raw) {
    EnbGridCursorNode *box = box_raw;
    s32 bound = (box->cols_m1_140 + 1) * box->grid_range_14C.cur_slot_00;

    if ((box->cur_col_138 + 1 + bound) < box->total_items_134) {
        enb_grid_box_step_col(box, 1);
    }
}

/* 0x001FEC60 */
void EnbListSlot_StepPrev(void *slot_raw) {
    enb_list_slot_step_and_scroll(slot_raw, -1);
}

/* 0x001FECE0 */
void EnbListSlot_StepNext(void *slot_raw) {
    enb_list_slot_step_and_scroll(slot_raw, 1);
}

/* 0x001FED60 */
void EnbCursorGrid_StepPrev(void *cursor_raw) {
    enb_cursor_grid_step_and_notify(cursor_raw, -1);
}

/* 0x001FEE20 */
void EnbCursorGrid_StepNext(void *cursor_raw) {
    enb_cursor_grid_step_and_notify(cursor_raw, 1);
}

/* 0x001FEEE0 */
void *EnbTitleListSlot_Destroy(void *slot_raw, s16 delete_flag) {
    EnbGridCursorNode *slot = slot_raw;

    if (slot_raw != NULL) {
        slot->vtable = gEnbData_Table_425;
        slot->vtable = gEnbData_Table_424;
        slot->vtable = gEnbData_Table_429;
        slot->vtable = kEnbStaySceneSlot_Vtable;
        slot->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_444);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, slot_raw);
        }
    }
    return slot_raw;
}

/* 0x001FEFC0 */
void *EnbGridBox_GetRangePtr(void *box_raw) {
    EnbGridCursorNode *box = box_raw;

    return &box->grid_range_14C;
}

/* 0x001FEFD0 */
s32 EnbListSlot_GetSubSlotVal(const void *slot_raw) {
    const EnbGridCursorNode *slot = slot_raw;

    return slot->sub_range_9C.cur_slot_00;
}

/* 0x001FEFE0 */
s32 EnbGridBox_GetVisibleCount(const void *box_raw) {
    const EnbGridCursorNode *box = box_raw;

    return box->visible_rows_130 + 1;
}

/* 0x001FEFF0 */
void *EnbMenuPtrArray_GetSlotPtr(void *arr_raw, s32 index) {
    u32 *slots = arr_raw;

    return &slots[index];
}

/* 0x001FF000 */
void *EnbMenuPanel_GetFocusStatePtr(void *obj_raw) {
    u8 *bytes = obj_raw;

    return bytes + 0x40;
}
