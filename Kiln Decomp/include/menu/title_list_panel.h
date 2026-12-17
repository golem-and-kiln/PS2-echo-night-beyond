#ifndef ENB_MENU_TITLE_LIST_PANEL_H
#define ENB_MENU_TITLE_LIST_PANEL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbListPadInputView {
    u32 pad_00;
    u32 held_buttons_04;
    u32 pressed_buttons_08;
    u8 pad_0C[0x2C];
    u32 active_mask_38;
} EnbListPadInputView;

typedef struct EnbListCursorRangeView {
    u8 pad_00[0x10];
    s32 start_10;
} EnbListCursorRangeView;

typedef struct EnbListWidgetFlagView {
    u8 pad_00[0x04];
    u8 visible_04;
} EnbListWidgetFlagView;

typedef struct EnbListBoxInterpView {
    u8 pad_00[0x05];
    u8 active_05;
    u8 bit_flags_06;
    u8 pad_07;
    s32 base_x_08;
    s32 base_y_0C;
    u8 pad_10[0x0C];
    s32 dir_x_1C;
    s32 dir_y_20;
} EnbListBoxInterpView;

typedef struct EnbListPanelHostView {
    u8 pad_00[0x7C];
    u8 widget_array_7C[0x220];
    u8 slot_array_29C[0x2AC];
    s32 focus_slot_548;
} EnbListPanelHostView;

typedef struct EnbListStepAxisView {
    s32 range_total_00;
    s32 cur_idx_04;
    s32 prev_idx_08;
    s32 step_arg_0C;
    u8 dirty_10;
    u8 pad_11[3];
    s32 (*clamp_fn_14)(s32 min_v, s32 val, s32 max_v);
    s32 col_stride_18;
} EnbListStepAxisView;

typedef struct EnbListGridBoxView {
    const void *vtable;
    u8 pad_04[0x130];
    EnbListStepAxisView row_axis_134;
} EnbListGridBoxView;

typedef struct EnbListCursorNodeView {
    const void *vtable;
    EnbListCursorRangeView *range_04;
    s32 cur_idx_08;
    s32 prev_idx_0C;
    s32 max_idx_10;
    u8 dirty_14;
    u8 pad_15[3];
    s32 (*clamp_fn_18)(s32 min_v, s32 val, s32 max_v);
    s32 target_slot_1C;
    EnbListPanelHostView *panel_20;
    EnbListBoxInterpView *active_interp_24;
    u8 pad_28[0x10];
    void *owner_38;
    EnbVec3f pos_3C;
    s32 se_id_48;
    u8 storage_50[0x20];
    const s32 *grid_ptr_70;
    s32 col_74;
    s32 row_78;
    s32 max_col_7C;
    s32 max_row_80;
    s32 cell_val_84;
    s32 step_x_88;
    s32 step_y_8C;
    u8 pad_90[0x0C];
    u8 sub_cursor_9C[0x34];
    EnbListBoxInterpView interp_D0;
} EnbListCursorNodeView;

typedef struct EnbTitleCursorModeView {
    u8 pad_00[0x38];
    s32 mode_38;
} EnbTitleCursorModeView;

u8 EnbListCursor_IsDirty(const void *cursor_raw);
void EnbListCursor_SetSoundAndPos(void *cursor_raw, s32 se_id, const EnbVec3f *pos);
void EnbGridBox_HandleInput(void *box_raw, const void *pad_raw);
void EnbListCursor_Handle4WayInput(void *cursor_raw, const void *pad_raw);
void EnbListCursor_HandleVerticalInput(void *cursor_raw, const void *pad_raw);
void EnbListCursor_HandleHorizontalInput(void *cursor_raw, const void *pad_raw);
void EnbCursorGrid_HandleTriggerInput(void *cursor_raw, const void *pad_raw);
void EnbCursorGrid_HandleVerticalInput(void *cursor_raw, const void *pad_raw);
void EnbCursorGrid_HandleHorizontalInput(void *cursor_raw, const void *pad_raw);
void EnbListBox_OnMove(void *box_raw);
void EnbListBox_SlideNegX(void *box_raw);
void EnbListBox_OnSelect(void *box_raw);
void EnbListBox_SlidePosX(void *box_raw);
void EnbListSlot_UpdateAndScroll(void *slot_raw, const void *pad_raw, s32 mode_flag, f32 dt);
void EnbTitlePanel_SetupCursor(
    void *panel_raw, s32 a1, s32 a2, const void *rect_raw, s32 a4, s32 a5, s32 a6);
void EnbTitleCursor_SetMode(void *cursor_raw, s32 mode);

#endif
