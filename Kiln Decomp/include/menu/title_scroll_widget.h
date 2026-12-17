#ifndef ENB_MENU_TITLE_SCROLL_WIDGET_H
#define ENB_MENU_TITLE_SCROLL_WIDGET_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbScrollRangeView {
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
    s32 edge_min_24;
    s32 edge_max_28;
    s32 snap_min_2C;
    s32 snap_max_30;
} EnbScrollRangeView;

typedef struct EnbScrollGridMapView {
    const s32 *table_00;
    s32 col_04;
    s32 row_08;
    s32 max_col_0C;
    s32 max_row_10;
    s32 cell_val_14;
    s32 prev_cell_18;
} EnbScrollGridMapView;

typedef struct EnbScrollStorageRangeView {
    u8 pad_00[0x10];
    s32 start_10;
    s32 visible_count_14;
} EnbScrollStorageRangeView;

typedef struct EnbScrollGridAxisView {
    s32 cols_00;
    s32 rows_04;
    s32 visible_rows_08;
    s32 total_items_0C;
    s32 cur_idx_10;
    s32 prev_idx_14;
    s32 cols_m1_18;
    u8 dirty_step_1C;
    u8 pad_1D[3];
    s32 (*clamp_fn_20)(s32 min_v, s32 val, s32 max_v);
    EnbScrollRangeView range_24;
} EnbScrollGridAxisView;

typedef struct EnbScrollInterpView {
    const void *vtable;
    u8 pad_04;
    u8 active_05;
    u8 flags_06;
    u8 pad_07;
    u8 body_08[0x30];
    f32 offset_x_38;
    f32 offset_y_3C;
    f32 scale_40;
} EnbScrollInterpView;

typedef struct EnbScrollWidgetItemView {
    u8 pad_00[0x48];
    u32 ptmf_48[3];
    u8 pad_54[0x0C];
    s32 locked_60;
} EnbScrollWidgetItemView;

typedef struct EnbScrollWidgetSlotFlagView {
    const void *vtable;
    u8 visible_04;
} EnbScrollWidgetSlotFlagView;

typedef struct EnbScrollPanelView {
    u8 pad_00[0x7C];
    u8 widget_array_7C[0x220];
    u8 slot_array_29C[0x2AC];
    u32 focus_bits_548;
} EnbScrollPanelView;

typedef struct EnbScrollDirtyArgView {
    u8 pad_00[0x14];
    u8 dirty_14;
} EnbScrollDirtyArgView;

typedef struct EnbScrollVec2fOut {
    f32 x;
    f32 y;
} EnbScrollVec2fOut;

typedef struct EnbScrollWidgetNodeView {
    const void *vtable;
    EnbScrollStorageRangeView *range_04;
    s32 cur_idx_08;
    s32 prev_idx_0C;
    s32 max_idx_10;
    u8 dirty_14;
    u8 pad_15[3];
    s32 (*clamp_fn_18)(s32 min_v, s32 val, s32 max_v);
    s32 target_slot_1C;
    EnbScrollPanelView *panel_20;
    EnbScrollInterpView *active_interp_24;
    f32 interp_timer_28;
    EnbVec3f pos_2C;
    void *owner_38;
    EnbVec3f cursor_pos_3C;
    s32 se_id_48;
    u8 pos_dirty_4C;
    u8 pad_4D[0x23];
    s32 rect_x0_70;
    s32 rect_y0_74;
    s32 rect_w_78;
    s32 rect_h_7C;
    s32 step_x_80;
    s32 step_y_84;
    s32 stride_x_88;
    s32 stride_y_8C;
    s32 slot_idx_90;
    s32 value_94;
    s32 value_98;
    EnbScrollRangeView sub_range_9C;
    u8 interp_D0[0x58];
    EnbScrollGridAxisView grid_128;
} EnbScrollWidgetNodeView;

void *EnbTitleListSlot_Construct(void *slot_raw);
void *EnbTitleListSlot_ConstructDebug(void *slot_raw);
void EnbScrollList_ResetSelection(void *panel_raw, void *box_raw);
void EnbListBox_ApplyScroll(void *box_raw);
void EnbScrollSlot_SetIndex(void *slot_raw, s32 idx);
void EnbScrollGrid_InitLayout(
    void *grid_raw, s32 cols, s32 rows, s32 visible_rows, s32 total_items);
void EnbScrollGrid_DrawDebugInfo(const void *grid_raw, f32 x, f32 y);
void EnbScrollGrid_ResetLayout(void *grid_raw);
void EnbScrollSlot_DrawDebugInfo(const void *slot_raw, f32 x, f32 y);
void EnbListSlot_InitCellState(
    void *slot_raw, s32 visible_count, s32 row, s32 total_count);
void EnbListSlot_ScrollOffset(void *slot_raw);
void EnbScrollNode_InitVtable(void *node_raw);
void EnbCursorGrid_DrawDebugRatio(const void *cursor_raw, f32 x, f32 y);
void EnbScrollSlot_BeginSlide(void *slot_raw, void *interp_raw);
void EnbScrollSlot_SyncVisibleRows(void *slot_raw);
s32 EnbScrollGrid_GetTotalCapacity(const void *grid_raw);
void EnbListSlot_SyncWindowRows(void *slot_raw);
void EnbScrollSlot_HandlePointer(void *slot_raw, s32 px, s32 py);
void EnbScrollSlot_StepAnim(void *slot_raw, const void *pad_raw, s32 mode_flag, f32 dt);
void EnbTitleWidget_SetPos(void *widget_raw, const EnbVec3f *pos);
void EnbTitleWidget_SetSlotId(void *widget_raw, s32 slot_id);
void EnbTitleWidget_UpdateAppearance(void *widget_raw);
s32 EnbScrollInterp_ReadOffsetXY(const void *interp_raw, void *out_xy_raw);
s32 EnbScrollInterp_ReadScale(const void *interp_raw, void *out_val_raw);
void EnbScrollCursor_CycleNext(void *cursor_raw);
void *EnbCursorGrid_GetCurrentSlot(void *cursor_raw);
void EnbTitleWidget_BindStorage(void *widget_raw, void *storage_raw);
void EnbTitleCursor_ResetState(void *cursor_raw);
void EnbListSlot_StepGridAxis(void *grid_raw, s32 col_dir, s32 row_dir);
void EnbTitleCursor_SelectCell(void *cursor_raw, s32 col, s32 row);

#endif
