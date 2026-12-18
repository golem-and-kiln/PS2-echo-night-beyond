/* Title and menu list panel input handling, sliding animations, and cursor setup. */

#include "menu/title_list_panel.h"
#include "globals.h"
#include "game_protos.h"

/* Cluster-local C3 sibling callees declared before their source files are merged */
extern void EnbListBox_ApplyScroll(void *box_raw);
extern void EnbListSlot_ScrollOffset(void *slot_raw);
extern void EnbScrollSlot_StepAnim(void *slot_raw, const void *pad_raw, s32 mode_flag, f32 dt);
extern void EnbListSlot_StepGridAxis(void *grid_raw, s32 col_dir, s32 row_dir);
extern void EnbCursorGrid_StepOffset(void *grid_raw, s32 delta);
extern void *EnbMenuPtrArray_GetSlotPtr(void *arr_raw, s32 index);
extern void EnbScrollList_UpdateRows(
    void *panel_raw, s32 mode, s32 start_idx, s32 end_idx, void *attr_val_raw);

typedef s32 (*EnbListPanelCheckCb)(void *self_raw);
typedef void (*EnbListPanelNotifyCb)(void *owner_raw, void *cursor_raw);
typedef s32 (*EnbListPanelCountCb)(void *self_raw);

static void enb_panel_play_changed_se(EnbListCursorNodeView *cursor) {
    const void *const *vt = cursor->vtable;
    EnbListPanelCheckCb is_changed = (EnbListPanelCheckCb)vt[6];

    if (is_changed(cursor) != 0 && cursor->se_id_48 != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, cursor->se_id_48, 1.0f);
    }
}

static void enb_panel_handle_subcursor_step(
    EnbListCursorNodeView *cursor, const EnbListPadInputView *pad, u32 dec_mask, u32 inc_mask) {
    u32 held = pad->held_buttons_04 & pad->active_mask_38;

    if ((held & dec_mask) != 0U) {
        EnbCursorGrid_StepOffset(cursor->sub_cursor_9C, -1);
        enb_panel_play_changed_se(cursor);
        EnbListSlot_ScrollOffset(cursor);
    } else if ((held & inc_mask) != 0U) {
        EnbCursorGrid_StepOffset(cursor->sub_cursor_9C, 1);
        enb_panel_play_changed_se(cursor);
        EnbListSlot_ScrollOffset(cursor);
    }
}

static void enb_panel_step_clamp_axis(EnbListCursorNodeView *cursor, s32 delta) {
    s32 clamped;

    cursor->dirty_14 = 0U;
    cursor->prev_idx_0C = cursor->cur_idx_08;
    clamped = cursor->clamp_fn_18(0, cursor->cur_idx_08 + delta, cursor->max_idx_10);
    if (clamped != cursor->cur_idx_08) {
        cursor->cur_idx_08 = clamped;
        cursor->dirty_14 = 1U;
    }
    enb_panel_play_changed_se(cursor);
    if (cursor->owner_38 != NULL) {
        const void *const *owner_vt = *(const void *const **)cursor->owner_38;
        EnbListPanelNotifyCb on_changed = (EnbListPanelNotifyCb)owner_vt[4];
        on_changed(cursor->owner_38, cursor);
    }
}

static void enb_panel_handle_clamp_input(
    EnbListCursorNodeView *cursor, const EnbListPadInputView *pad, u32 dec_mask, u32 inc_mask) {
    u32 held = pad->held_buttons_04 & pad->active_mask_38;

    if ((held & dec_mask) != 0U) {
        enb_panel_step_clamp_axis(cursor, -1);
    } else if ((held & inc_mask) != 0U) {
        enb_panel_step_clamp_axis(cursor, 1);
    }
}

static void enb_list_box_begin_slide(EnbListCursorNodeView *box, s32 dir_x, s32 dir_y) {
    const void *const *vt = box->vtable;
    EnbListPanelCountCb get_visible_count = (EnbListPanelCountCb)vt[8];
    s32 start_idx = box->range_04->start_10;
    s32 end_idx = start_idx + get_visible_count(box) - 1;
    void **slot_ptr;
    EnbListWidgetFlagView *flag_view;

    box->interp_D0.base_x_08 = 0;
    box->interp_D0.base_y_0C = 0;
    box->interp_D0.dir_x_1C = dir_x;
    box->interp_D0.dir_y_20 = dir_y;
    box->interp_D0.bit_flags_06 = (u8)((box->interp_D0.bit_flags_06 & 0xFEU) | 1U);

    EnbScrollList_UpdateRows(box->panel_20, 2, start_idx, end_idx, NULL);

    box->active_interp_24 = &box->interp_D0;
    box->active_interp_24->active_05 = 1U;
    box->panel_20->focus_slot_548 = 0;

    slot_ptr = EnbMenuPtrArray_GetSlotPtr(box->panel_20->slot_array_29C, box->target_slot_1C);
    flag_view = (*slot_ptr != NULL) ? *slot_ptr : (void *)gEnbBss_Buffer_453;
    flag_view->visible_04 = 0U;
}

/* 0x001FC240 */
u8 EnbListCursor_IsDirty(const void *cursor_raw) {
    const EnbListCursorNodeView *cursor = cursor_raw;

    return cursor->dirty_14;
}

/* 0x001FC250 */
void EnbListCursor_SetSoundAndPos(void *cursor_raw, s32 se_id, const EnbVec3f *pos) {
    EnbListCursorNodeView *cursor = cursor_raw;
    EnbVec3f local_pos = *pos;

    cursor->se_id_48 = se_id;
    cursor->pos_3C = local_pos;
}

/* 0x001FC2A0 */
void EnbGridBox_HandleInput(void *box_raw, const void *pad_raw) {
    EnbListGridBoxView *box = box_raw;
    const EnbListPadInputView *pad = pad_raw;
    u32 held = pad->held_buttons_04 & pad->active_mask_38;

    if ((held & 0x80U) != 0U) {
        s32 next_row;
        box->row_axis_134.dirty_10 = 0U;
        box->row_axis_134.prev_idx_08 = box->row_axis_134.cur_idx_04;
        next_row = box->row_axis_134.clamp_fn_14(
            0, box->row_axis_134.cur_idx_04 - 1, box->row_axis_134.step_arg_0C);
        if (next_row != box->row_axis_134.cur_idx_04) {
            box->row_axis_134.cur_idx_04 = next_row;
            box->row_axis_134.dirty_10 = 1U;
        }
        EnbListBox_ApplyScroll(box_raw);
    } else if ((held & 0x20U) != 0U) {
        s32 bound = (box->row_axis_134.step_arg_0C + 1) * box->row_axis_134.col_stride_18;
        if ((box->row_axis_134.cur_idx_04 + 1 + bound) < box->row_axis_134.range_total_00) {
            s32 next_row;
            box->row_axis_134.dirty_10 = 0U;
            box->row_axis_134.prev_idx_08 = box->row_axis_134.cur_idx_04;
            next_row = box->row_axis_134.clamp_fn_14(
                0, box->row_axis_134.cur_idx_04 + 1, box->row_axis_134.step_arg_0C);
            if (next_row != box->row_axis_134.cur_idx_04) {
                box->row_axis_134.cur_idx_04 = next_row;
                box->row_axis_134.dirty_10 = 1U;
            }
            EnbListBox_ApplyScroll(box_raw);
        }
    }

    if ((held & 0x10U) != 0U) {
        EnbCursorGrid_StepOffset(&box->row_axis_134.col_stride_18, -1);
        EnbListBox_ApplyScroll(box_raw);
    } else if ((held & 0x40U) != 0U) {
        s32 bound = (box->row_axis_134.col_stride_18 + 1) * (box->row_axis_134.step_arg_0C + 1);
        if ((box->row_axis_134.cur_idx_04 + bound) < box->row_axis_134.range_total_00) {
            EnbCursorGrid_StepOffset(&box->row_axis_134.col_stride_18, 1);
            EnbListBox_ApplyScroll(box_raw);
        }
    }
}

/* 0x001FC430 */
void EnbListCursor_Handle4WayInput(void *cursor_raw, const void *pad_raw) {
    enb_panel_handle_subcursor_step(cursor_raw, pad_raw, 0x80U | 0x10U, 0x20U | 0x40U);
}

/* 0x001FC540 */
void EnbListCursor_HandleVerticalInput(void *cursor_raw, const void *pad_raw) {
    enb_panel_handle_subcursor_step(cursor_raw, pad_raw, 0x10U, 0x40U);
}

/* 0x001FC640 */
void EnbListCursor_HandleHorizontalInput(void *cursor_raw, const void *pad_raw) {
    enb_panel_handle_subcursor_step(cursor_raw, pad_raw, 0x80U, 0x20U);
}

/* 0x001FC740 */
void EnbCursorGrid_HandleTriggerInput(void *cursor_raw, const void *pad_raw) {
    enb_panel_handle_clamp_input(cursor_raw, pad_raw, 0x400U, 0x800U);
}

/* 0x001FC8D0 */
void EnbCursorGrid_HandleVerticalInput(void *cursor_raw, const void *pad_raw) {
    enb_panel_handle_clamp_input(cursor_raw, pad_raw, 0x10U, 0x40U);
}

/* 0x001FCA60 */
void EnbCursorGrid_HandleHorizontalInput(void *cursor_raw, const void *pad_raw) {
    enb_panel_handle_clamp_input(cursor_raw, pad_raw, 0x80U, 0x20U);
}

/* 0x001FCBF0 */
void EnbListBox_OnMove(void *box_raw) {
    EnbListCursorNodeView *box = box_raw;

    enb_list_box_begin_slide(box, 0, -box->step_y_8C);
}

/* 0x001FCCF0 */
void EnbListBox_SlideNegX(void *box_raw) {
    EnbListCursorNodeView *box = box_raw;

    enb_list_box_begin_slide(box, -box->step_x_88, 0);
}

/* 0x001FCDF0 */
void EnbListBox_OnSelect(void *box_raw) {
    EnbListCursorNodeView *box = box_raw;

    enb_list_box_begin_slide(box, 0, box->step_y_8C);
}

/* 0x001FCEF0 */
void EnbListBox_SlidePosX(void *box_raw) {
    EnbListCursorNodeView *box = box_raw;

    enb_list_box_begin_slide(box, box->step_x_88, 0);
}

/* 0x001FCFF0 */
void EnbListSlot_UpdateAndScroll(void *slot_raw, const void *pad_raw, s32 mode_flag, f32 dt) {
    EnbListCursorNodeView *slot = slot_raw;
    const EnbListPadInputView *pad = pad_raw;
    void *widget_ptr;
    u32 held;
    s32 col_dir = 0;
    s32 row_dir = 0;

    if (slot->cur_idx_08 != -1) {
        void **arr_slot = EnbPtrArray_IndexU32(
            slot->panel_20->widget_array_7C, slot->range_04->start_10 + slot->cur_idx_08);
        widget_ptr = (*arr_slot != NULL) ? *arr_slot : gEnbBss_Buffer_451;
    } else {
        widget_ptr = NULL;
    }

    if (widget_ptr == NULL) {
        return;
    }

    held = pad->held_buttons_04 & pad->active_mask_38;
    if ((held & 0x80U) != 0U) {
        col_dir = -1;
    }
    if ((held & 0x20U) != 0U) {
        col_dir = 1;
    }
    if ((held & 0x10U) != 0U) {
        row_dir = -1;
    }
    if ((held & 0x40U) != 0U) {
        row_dir = 1;
    }

    EnbListSlot_StepGridAxis(&slot->grid_ptr_70, col_dir, row_dir);
    enb_panel_play_changed_se(slot);

    if (slot->cell_val_84 != slot->cur_idx_08) {
        slot->cur_idx_08 = slot->cell_val_84;
        slot->dirty_14 = 1U;
    }
    if (slot->owner_38 != NULL) {
        const void *const *owner_vt = *(const void *const **)slot->owner_38;
        EnbListPanelNotifyCb on_changed = (EnbListPanelNotifyCb)owner_vt[4];
        on_changed(slot->owner_38, slot);
    }
    EnbScrollSlot_StepAnim(slot_raw, pad_raw, mode_flag, dt);
}

/* 0x001FD1A0 */
void EnbTitlePanel_SetupCursor(
    void *panel_raw, s32 a1, s32 a2, const void *rect_raw, s32 a4, s32 a5, s32 a6) {
    EnbListCursorNodeView *cursor = panel_raw;
    const EnbVec3f *default_pos = (const void *)gEnbGp_State_41;
    EnbVec3f local_pos = *default_pos;
    s32 cell_val;

    EnbTitleWidget_BindStorage(panel_raw, cursor->storage_50);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)panel_raw, (u32)a1, a2);
    EnbTitleWidget_SetPos(panel_raw, &local_pos);
    EnbTitleCursor_SetMode(panel_raw, 0);

    if (rect_raw != NULL) {
        cursor->grid_ptr_70 = rect_raw;
        cursor->max_col_7C = a4 - 1;
        cursor->max_row_80 = a5 - 1;
    }
    cursor->col_74 = 0;
    cursor->row_78 = 0;
    cell_val = cursor->grid_ptr_70[cursor->row_78 * (cursor->max_col_7C + 1) + cursor->col_74];
    if (cell_val != cursor->cell_val_84 && cell_val != -1) {
        cursor->cell_val_84 = cell_val;
    }
    cursor->owner_38 = (void *)(sptr)a6;
}

/* 0x001FD2E0 */
void EnbTitleCursor_SetMode(void *cursor_raw, s32 mode) {
    EnbTitleCursorModeView *cursor = cursor_raw;

    cursor->mode_38 = mode;
}
