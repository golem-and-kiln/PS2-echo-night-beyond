#ifndef ENB_MENU_MENU_GRID_CURSOR_H
#define ENB_MENU_MENU_GRID_CURSOR_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGridCursorRange {
    s32 cur_slot_00;
    s32 max_slot_04;
    s32 cur_cursor_08;
    s32 prev_cursor_0C;
    s32 max_cursor_10;
    s32 scroll_14;
    s32 prev_scroll_18;
    s32 last_delta_1C;
    u8 cursor_changed_20;
    u8 scroll_changed_21;
    u8 at_limit_22;
    u8 wrap_flag_23;
    s32 edge_bounds_24[2];
    s32 snap_bounds_2C[2];
} EnbGridCursorRange;

typedef struct EnbGridCursorNode {
    const void *vtable;
    void *range_04;
    s32 cur_idx_08;
    s32 prev_idx_0C;
    s32 max_idx_10;
    u8 dirty_14;
    u8 pad_15[3];
    s32 (*clamp_fn_18)(s32 min_v, s32 val, s32 max_v);
    u8 pad_1C[0x1C];
    void *owner_38;
    u8 pad_3C[0x0C];
    s32 se_id_48;
    u8 pad_4C[0x50];
    EnbGridCursorRange sub_range_9C;
    u8 pad_D0[0x58];
    s32 cols_128;
    s32 rows_12C;
    s32 visible_rows_130;
    s32 total_items_134;
    s32 cur_col_138;
    s32 prev_col_13C;
    s32 cols_m1_140;
    u8 dirty_step_144;
    u8 pad_145[3];
    s32 (*col_clamp_fn_148)(s32 min_v, s32 val, s32 max_v);
    EnbGridCursorRange grid_range_14C;
} EnbGridCursorNode;

void EnbCursorGrid_Reset(void *range_raw);
void EnbCursorGrid_WrapIndex(void *range_raw, s32 index);
s32 EnbCursorGrid_ClampIndex(const void *range_raw);
s32 EnbCursorGrid_GetWrappedSlot(const void *range_raw);
void EnbCursorGrid_StepOffset(void *range_raw, s32 delta);
void EnbGridBox_StepRowPrev(void *box_raw);
void EnbGridBox_StepRowNext(void *box_raw);
void EnbGridBox_StepColPrev(void *box_raw);
void EnbGridBox_StepColNext(void *box_raw);
void EnbListSlot_StepPrev(void *slot_raw);
void EnbListSlot_StepNext(void *slot_raw);
void EnbCursorGrid_StepPrev(void *cursor_raw);
void EnbCursorGrid_StepNext(void *cursor_raw);
void *EnbTitleListSlot_Destroy(void *slot_raw, s16 delete_flag);
void *EnbGridBox_GetRangePtr(void *box_raw);
s32 EnbListSlot_GetSubSlotVal(const void *slot_raw);
s32 EnbGridBox_GetVisibleCount(const void *box_raw);
void *EnbMenuPtrArray_GetSlotPtr(void *arr_raw, s32 index);
void *EnbMenuPanel_GetFocusStatePtr(void *obj_raw);

#endif
