/* Title/menu scroll widgets, cursor grid cells, and transition appearance helpers. */

#include "menu/title_scroll_widget.h"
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

/* External callees not yet declared in game_protos.h */
extern s32 EnbMenuTween_StepDelta(void *tween_raw, f32 *cur_time_io);
extern void EnbMenuTween_Init(void *tween_raw);

/* Cluster-local C3 sibling callees declared before their source files are merged */
extern void EnbCursorGrid_Reset(void *range_raw);
extern void *EnbMenuPtrArray_GetSlotPtr(void *arr_raw, s32 index);
extern void EnbTitleViewport_ApplyAttr(
    void *panel_raw, s32 attr_id, s32 slot_idx, void *attr_val_raw);
extern void EnbScrollList_UpdateRows(
    void *panel_raw, s32 attr_id, s32 start_idx, s32 end_idx, void *attr_val_raw);

typedef s32 (*EnbScrollCheckCb)(void *self_raw);
typedef s32 (*EnbScrollCountCb)(void *self_raw);
typedef void (*EnbScrollRectCb)(void *self_raw, EnbRect4i *out_rect);
typedef void (*EnbScrollOwnerItemCb)(void *owner_raw, void *item_raw, s32 snap_flag);
typedef void (*EnbScrollOwnerChangeCb)(void *owner_raw, void *item_raw);
typedef s32 (*EnbScrollAttrEvalCb)(void *interp_raw, void *out_buf);
typedef void (*EnbScrollSlotDoneCb)(void *slot_raw, s32 done_flag);
typedef void (*EnbScrollSlotStepCb)(
    void *slot_flag_raw, void *widget_raw, s32 mode_flag, f32 dt);
typedef void (*EnbScrollSlotPtrCb)(
    void *slot_flag_raw, s32 px, void *widget_raw, s32 py);

static void enb_scroll_clear_base_cursor(EnbScrollWidgetNodeView *node) {
    node->cur_idx_08 = 0;
    node->prev_idx_0C = 0;
    node->max_idx_10 = 0;
    node->dirty_14 = 0U;
    node->clamp_fn_18 = EnbMath_ClampS32Range;
    node->target_slot_1C = 0;
    node->panel_20 = NULL;
    node->active_interp_24 = NULL;
    node->interp_timer_28 = 0.0f;
    node->owner_38 = NULL;
    node->se_id_48 = 0;
    node->cursor_pos_3C = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
}

static EnbScrollWidgetSlotFlagView *enb_scroll_get_target_slot_flag(
    EnbScrollPanelView *panel, s32 target_slot) {
    void **slot_ptr = EnbMenuPtrArray_GetSlotPtr(panel->slot_array_29C, target_slot);

    return (*slot_ptr != NULL) ? *slot_ptr : (void *)gEnbBss_Buffer_453;
}

static EnbScrollWidgetItemView *enb_scroll_get_widget_or_fallback(
    EnbScrollPanelView *panel, s32 widget_idx) {
    void **arr_slot = EnbPtrArray_IndexU32(panel->widget_array_7C, widget_idx);

    return (*arr_slot != NULL) ? *arr_slot : (void *)gEnbBss_Buffer_451;
}

static void enb_scroll_setup_range_bounds(
    EnbScrollRangeView *range, s32 visible_count, s32 col_offset, s32 total_items, s32 stride_rows) {
    s32 max_row = stride_rows;

    EnbCursorGrid_Reset(range);
    if (total_items <= visible_count) {
        max_row = visible_count;
        range->at_limit_22 = 1U;
    }
    range->cur_slot_00 = (total_items != 0) ? 0 : -1;
    range->max_slot_04 = visible_count - 1;
    range->max_cursor_10 = max_row - 1;
    range->edge_min_24 = col_offset;
    range->edge_max_28 = visible_count - col_offset - 1;
    range->snap_min_2C = col_offset;
    range->snap_max_30 = max_row - col_offset - 1;
    range->wrap_flag_23 = (col_offset == 0) ? 1U : 0U;
}

static void enb_scroll_draw_row_status(
    const EnbScrollRangeView *range, f32 x, f32 y) {
    s32 mod = range->scroll_14 % (range->max_cursor_10 + 2);
    s32 free_slot = (mod > 0) ? (mod - 1) : (range->max_cursor_10 + 1);
    s32 cur_slot = (range->scroll_14 + range->cur_cursor_08) % (range->max_cursor_10 + 2);

    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_free_d_start_d_cursor_d,
        (f64)x,
        (f64)(30.0f + y),
        free_slot,
        range->cur_cursor_08,
        cur_slot);
}

static void enb_scroll_play_changed_se(EnbScrollWidgetNodeView *node) {
    const void *const *vt = node->vtable;
    EnbScrollCheckCb is_changed = (EnbScrollCheckCb)vt[6];

    if (is_changed(node) != 0 && node->se_id_48 != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, node->se_id_48, 1.0f);
    }
}

/* 0x001FD2F0 */
void *EnbTitleListSlot_Construct(void *slot_raw) {
    EnbScrollWidgetNodeView *slot = slot_raw;

    slot->vtable = &kEnbMiBase_Vtable;
    slot->vtable = kEnbStaySceneSlot_Vtable;
    slot->vtable = gEnbData_Table_429;
    slot->range_04 = NULL;
    enb_scroll_clear_base_cursor(slot);
    slot->vtable = gEnbData_Table_424;
    slot->rect_y0_74 = 0;
    slot->step_x_80 = 0;
    slot->rect_x0_70 = 0;
    slot->step_y_84 = 0;
    slot->stride_x_88 = -1;
    slot->stride_y_8C = -1;
    return slot_raw;
}

/* 0x001FD3C0 */
void *EnbTitleListSlot_ConstructDebug(void *slot_raw) {
    EnbScrollWidgetNodeView *slot = EnbTitleListSlot_Construct(slot_raw);

    slot->vtable = gEnbData_Table_425;
    slot->rect_x0_70 = (s32)(uptr)kEnbRoData_Table_2345;
    slot->step_y_84 = 2;
    slot->stride_x_88 = 3;
    return slot_raw;
}

/* 0x001FD410 */
void EnbScrollList_ResetSelection(void *panel_raw, void *box_raw) {
    EnbScrollDirtyArgView *box = box_raw;

    (void)panel_raw;
    box->dirty_14 = 0U;
}

/* 0x001FD420 */
void EnbListBox_ApplyScroll(void *box_raw) {
    EnbScrollWidgetNodeView *box = box_raw;
    EnbScrollRangeView *range = &box->grid_128.range_24;
    s32 combined;

    if (box->grid_128.dirty_step_1C != 0U ||
        range->cursor_changed_20 != 0U ||
        range->scroll_changed_21 != 0U) {
        if (box->se_id_48 != 0) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, box->se_id_48, 1.0f);
        }
    }

    if (range->scroll_changed_21 != 0U && box->owner_38 != NULL) {
        s32 mod = range->scroll_14 % (range->max_cursor_10 + 2);
        s32 wrap_row = (mod > 0) ? (mod - 1) : (range->max_cursor_10 + 1);
        const void *const *owner_vt = *(const void *const **)box->owner_38;
        EnbScrollOwnerItemCb notify_item = (EnbScrollOwnerItemCb)owner_vt[2];

        box->slot_idx_90 = wrap_row * (box->grid_128.cols_m1_18 + 1);
        if (range->cur_cursor_08 == range->snap_min_2C) {
            box->value_94 = box->rect_x0_70;
            box->value_98 = box->rect_y0_74 - box->stride_y_8C;
            notify_item(box->owner_38, box_raw, 1);
        } else {
            const void *const *box_vt = box->vtable;
            EnbScrollRectCb get_bounds = (EnbScrollRectCb)box_vt[11];
            EnbRect4i bounds;

            get_bounds(box_raw, &bounds);
            box->value_94 = box->rect_x0_70;
            box->value_98 = box->rect_y0_74 + box->step_y_84 + (bounds.y1 - bounds.y0);
            notify_item(box->owner_38, box_raw, 0);
        }
    }

    box->grid_128.dirty_step_1C = 0U;
    range->cursor_changed_20 = 0U;
    range->scroll_changed_21 = 0U;
    range->scroll_14 = range->prev_scroll_18;
    range->prev_cursor_0C = range->cur_cursor_08;

    combined = (box->grid_128.cols_m1_18 + 1) * ((range->scroll_14 + range->cur_cursor_08) % (range->max_cursor_10 + 2)) +
               box->grid_128.cur_idx_10;
    if (combined != box->cur_idx_08) {
        box->cur_idx_08 = combined;
        box->dirty_14 = 1U;
    }
}

/* 0x001FD5F0 */
void EnbScrollSlot_SetIndex(void *slot_raw, s32 idx) {
    EnbScrollWidgetNodeView *slot = slot_raw;

    if (idx != slot->cur_idx_08) {
        slot->cur_idx_08 = idx;
        slot->dirty_14 = 1U;
    }
}

/* 0x001FD610 */
void EnbScrollGrid_InitLayout(
    void *grid_raw, s32 cols, s32 rows, s32 visible_rows, s32 total_items) {
    EnbScrollWidgetNodeView *grid = grid_raw;
    s32 row_count = (total_items + cols - 1) / cols;

    grid->grid_128.cols_00 = cols;
    grid->grid_128.rows_04 = rows;
    grid->grid_128.visible_rows_08 = visible_rows;
    grid->grid_128.total_items_0C = total_items;
    grid->grid_128.cur_idx_10 = 0;
    grid->grid_128.cols_m1_18 = cols - 1;

    enb_scroll_setup_range_bounds(&grid->grid_128.range_24, visible_rows, rows, row_count, rows);
}

/* 0x001FD6F0 */
void EnbScrollGrid_DrawDebugInfo(const void *grid_raw, f32 x, f32 y) {
    const EnbScrollWidgetNodeView *grid = grid_raw;
    const EnbScrollRangeView *range = &grid->grid_128.range_24;
    s32 cur_item = grid->grid_128.cur_idx_10 + (grid->grid_128.cols_m1_18 + 1) * range->cur_slot_00;

    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_scroll_d_cursor_d_d_item,
        (f64)x,
        (f64)y,
        range->scroll_14,
        range->cur_cursor_08,
        range->max_cursor_10,
        cur_item,
        grid->grid_128.total_items_0C - 1,
        grid->grid_128.cur_idx_10,
        range->max_slot_04,
        range->cur_slot_00,
        range->max_slot_04);
    enb_scroll_draw_row_status(range, x, y);
}

/* 0x001FD7E0 */
void EnbScrollGrid_ResetLayout(void *grid_raw) {
    EnbScrollWidgetNodeView *grid = grid_raw;

    grid->grid_128.cols_00 = 0;
    grid->grid_128.rows_04 = 0;
    grid->grid_128.total_items_0C = 0;
    grid->grid_128.cur_idx_10 = 0;
    grid->grid_128.cols_m1_18 = 0;
    grid->grid_128.prev_idx_14 = 0;
    grid->grid_128.dirty_step_1C = 0U;
    grid->grid_128.clamp_fn_20 = EnbMath_ClampS32Range;
    EnbCursorGrid_Reset(&grid->grid_128.range_24);
    grid->grid_128.visible_rows_08 = 0;
}

/* 0x001FD840 */
void EnbScrollSlot_DrawDebugInfo(const void *slot_raw, f32 x, f32 y) {
    const EnbScrollWidgetNodeView *slot = slot_raw;
    const EnbScrollRangeView *range = &slot->sub_range_9C;

    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_scroll_d_cursor_d_d_item_2,
        (f64)x,
        (f64)y,
        range->scroll_14,
        range->cur_cursor_08,
        range->max_cursor_10,
        range->cur_slot_00,
        slot->grid_128.rows_04 - 1);
    enb_scroll_draw_row_status(range, x, y);
}

/* 0x001FD910 */
void EnbListSlot_InitCellState(
    void *slot_raw, s32 visible_count, s32 row, s32 total_count) {
    EnbScrollWidgetNodeView *slot = slot_raw;
    s32 cur_total = visible_count;

    if (total_count >= visible_count) {
        slot->grid_128.visible_rows_08 = visible_count;
    }
    slot->grid_128.visible_rows_08 = visible_count;
    EnbCursorGrid_Reset(&slot->sub_range_9C);
    slot->grid_128.rows_04 = total_count;

    if (total_count < cur_total) {
        cur_total = total_count;
        slot->sub_range_9C.at_limit_22 = 1U;
    }
    slot->sub_range_9C.cur_slot_00 = (total_count != 0) ? 0 : -1;
    slot->sub_range_9C.max_slot_04 = total_count - 1;
    slot->sub_range_9C.max_cursor_10 = cur_total - 1;
    slot->sub_range_9C.edge_min_24 = row;
    slot->sub_range_9C.edge_max_28 = total_count - row - 1;
    slot->sub_range_9C.snap_min_2C = row;
    slot->sub_range_9C.snap_max_30 = cur_total - row - 1;
    slot->sub_range_9C.wrap_flag_23 = (row == 0) ? 1U : 0U;
}

/* 0x001FD9E0 */
void EnbListSlot_ScrollOffset(void *slot_raw) {
    EnbScrollWidgetNodeView *slot = slot_raw;
    EnbScrollRangeView *range = &slot->sub_range_9C;
    s32 next_idx;

    if (range->cursor_changed_20 == 0U && range->scroll_changed_21 != 0U && slot->owner_38 != NULL) {
        s32 mod = range->scroll_14 % (range->max_cursor_10 + 2);
        s32 wrap_row = (mod > 0) ? (mod - 1) : (range->max_cursor_10 + 1);
        const void *const *owner_vt = *(const void *const **)slot->owner_38;
        EnbScrollOwnerItemCb notify_item = (EnbScrollOwnerItemCb)owner_vt[2];

        slot->slot_idx_90 = wrap_row + slot->range_04->start_10;
        if (range->cur_cursor_08 == range->snap_min_2C) {
            if (slot->pos_dirty_4C != 0U) {
                slot->value_94 = slot->rect_x0_70 - (slot->rect_w_78 + slot->step_x_80);
                slot->value_98 = slot->rect_y0_74;
            } else {
                slot->value_94 = slot->rect_x0_70;
                slot->value_98 = slot->rect_y0_74 - (slot->rect_h_7C + slot->step_y_84);
            }
            notify_item(slot->owner_38, slot_raw, 1);
        } else {
            const void *const *slot_vt = slot->vtable;
            EnbScrollRectCb get_bounds = (EnbScrollRectCb)slot_vt[11];
            EnbRect4i bounds;

            get_bounds(slot_raw, &bounds);
            if (slot->pos_dirty_4C != 0U) {
                slot->value_94 = slot->rect_x0_70 + slot->step_x_80 + (bounds.x1 - bounds.x0);
                slot->value_98 = slot->rect_y0_74;
            } else {
                slot->value_94 = slot->rect_x0_70;
                slot->value_98 = slot->rect_y0_74 + slot->step_y_84 + (bounds.y1 - bounds.y0);
            }
            notify_item(slot->owner_38, slot_raw, 0);
        }
    }

    if (slot->owner_38 != NULL) {
        const void *const *owner_vt = *(const void *const **)slot->owner_38;
        EnbScrollOwnerChangeCb on_change = (EnbScrollOwnerChangeCb)owner_vt[3];
        on_change(slot->owner_38, slot_raw);
    }

    range->cursor_changed_20 = 0U;
    range->scroll_changed_21 = 0U;
    range->scroll_14 = range->prev_scroll_18;
    range->prev_cursor_0C = range->cur_cursor_08;

    next_idx = (range->scroll_14 + range->cur_cursor_08) % (range->max_cursor_10 + 2);
    if (next_idx != slot->cur_idx_08) {
        slot->cur_idx_08 = next_idx;
        slot->dirty_14 = 1U;
    }
}

/* 0x001FDBF0 */
void EnbScrollNode_InitVtable(void *node_raw) {
    EnbScrollWidgetNodeView *node = node_raw;

    node->rect_x0_70 = 0;
    node->rect_y0_74 = 0;
    node->rect_w_78 = 0;
    node->rect_h_7C = 0;
    node->owner_38 = NULL;
    node->pos_2C = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    node->slot_idx_90 = 0;
    node->value_94 = 0;
    node->value_98 = 0;
    EnbCursorGrid_Reset(&node->sub_range_9C);
    EnbMenuTween_Init(node->interp_D0);
}

/* 0x001FDC90 */
void EnbCursorGrid_DrawDebugRatio(const void *cursor_raw, f32 x, f32 y) {
    const EnbScrollWidgetNodeView *cursor = cursor_raw;

    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_d_d_2,
        (f64)x,
        (f64)y,
        cursor->cur_idx_08,
        cursor->max_idx_10 + 1);
}

/* 0x001FDCB0 */
void EnbScrollSlot_BeginSlide(void *slot_raw, void *interp_raw) {
    EnbScrollWidgetNodeView *slot = slot_raw;
    const void *const *vt = slot->vtable;
    EnbScrollCountCb get_count = (EnbScrollCountCb)vt[8];
    s32 start_idx = slot->range_04->start_10;
    s32 end_idx = start_idx + get_count(slot_raw) - 1;
    EnbScrollWidgetSlotFlagView *flag_view;

    EnbScrollList_UpdateRows(slot->panel_20, 2, start_idx, end_idx, NULL);
    slot->active_interp_24 = interp_raw;
    slot->active_interp_24->active_05 = 1U;
    slot->panel_20->focus_bits_548 = 0U;

    flag_view = enb_scroll_get_target_slot_flag(slot->panel_20, slot->target_slot_1C);
    flag_view->visible_04 = 0U;
}

/* 0x001FDD90 */
void EnbScrollSlot_SyncVisibleRows(void *slot_raw) {
    EnbScrollWidgetNodeView *slot = slot_raw;
    s32 pos_pair[2] = {0, 0};
    const void *const *interp_vt = slot->active_interp_24->vtable;
    EnbScrollAttrEvalCb eval_pos = (EnbScrollAttrEvalCb)interp_vt[4];
    const void *const *slot_vt = slot->vtable;
    EnbScrollCountCb get_count = (EnbScrollCountCb)slot_vt[8];

    eval_pos(slot->active_interp_24, pos_pair);
    EnbScrollList_UpdateRows(slot->panel_20, 4, 0, get_count(slot_raw) - 1, pos_pair);
}

/* 0x001FDE00 */
s32 EnbScrollGrid_GetTotalCapacity(const void *grid_raw) {
    const EnbScrollWidgetNodeView *grid = grid_raw;

    return (grid->grid_128.rows_04 + 1) * grid->grid_128.cols_00;
}

/* 0x001FDE20 */
void EnbListSlot_SyncWindowRows(void *slot_raw) {
    EnbScrollWidgetNodeView *slot = slot_raw;
    s32 pos_pair[2] = {0, 0};
    const void *const *interp_vt = slot->active_interp_24->vtable;
    EnbScrollAttrEvalCb eval_pos = (EnbScrollAttrEvalCb)interp_vt[4];
    s32 start_idx = slot->range_04->start_10;
    s32 end_idx = start_idx + slot->range_04->visible_count_14;

    eval_pos(slot->active_interp_24, pos_pair);
    EnbScrollList_UpdateRows(slot->panel_20, 4, start_idx, end_idx, pos_pair);
}

/* 0x001FDE80 */
void EnbScrollSlot_HandlePointer(void *slot_raw, s32 px, s32 py) {
    EnbScrollWidgetNodeView *slot = slot_raw;
    EnbScrollWidgetItemView *item_w;
    EnbScrollWidgetSlotFlagView *flag_view;

    if (slot->cur_idx_08 == -1 || slot->target_slot_1C < 0) {
        return;
    }

    item_w = enb_scroll_get_widget_or_fallback(slot->panel_20, slot->range_04->start_10 + slot->cur_idx_08);
    if (item_w == NULL) {
        return;
    }

    flag_view = enb_scroll_get_target_slot_flag(slot->panel_20, slot->target_slot_1C);
    if (flag_view->visible_04 != 0U &&
        Sce_InternalHelper_108(item_w->ptmf_48) != 0 &&
        item_w->locked_60 == 0) {
        const void *const *vt = flag_view->vtable;
        EnbScrollSlotPtrCb on_ptr = (EnbScrollSlotPtrCb)vt[3];
        on_ptr(flag_view, px, item_w, py);
    }
}

/* 0x001FDFD0 */
void EnbScrollSlot_StepAnim(void *slot_raw, const void *pad_raw, s32 mode_flag, f32 dt) {
    EnbScrollWidgetNodeView *slot = slot_raw;
    EnbScrollWidgetItemView *item_w;

    if (slot->active_interp_24 != NULL) {
        s32 step_res = EnbMenuTween_StepDelta(slot->active_interp_24, &slot->interp_timer_28);
        u8 done_flag = (step_res == 0) ? 1U : 0U;
        const void *const *vt = slot->vtable;
        EnbScrollSlotDoneCb on_step = (EnbScrollSlotDoneCb)vt[5];

        on_step(slot_raw, (s32)done_flag);
        if (done_flag != 0U) {
            EnbScrollWidgetSlotFlagView *flag_view;

            slot->interp_timer_28 = 0.0f;
            slot->active_interp_24 = NULL;
            flag_view = enb_scroll_get_target_slot_flag(slot->panel_20, slot->target_slot_1C);
            flag_view->visible_04 = 1U;
            slot->interp_timer_28 = 0.0f;
            slot->active_interp_24 = NULL;
            slot->panel_20->focus_bits_548 |= 0xFFFFFFFFU;
        }
    }

    if (slot->target_slot_1C < 0) {
        return;
    }

    item_w = (slot->cur_idx_08 != -1)
                 ? enb_scroll_get_widget_or_fallback(slot->panel_20, slot->range_04->start_10 + slot->cur_idx_08)
                 : NULL;
    if (item_w != NULL) {
        EnbScrollWidgetSlotFlagView *flag_view = enb_scroll_get_target_slot_flag(slot->panel_20, slot->target_slot_1C);
        const void *const *vt = flag_view->vtable;
        EnbScrollSlotStepCb step_cb = (EnbScrollSlotStepCb)vt[2];
        step_cb(flag_view, item_w, mode_flag, dt);
    }

    if (Sce_InternalHelper_108(&slot->pos_2C) != 0 && slot->cur_idx_08 >= 0 && mode_flag != 0) {
        CRT____ptmf_scall(slot_raw, pad_raw, &slot->pos_2C);
    }
}

/* 0x001FE1E0 */
void EnbTitleWidget_SetPos(void *widget_raw, const EnbVec3f *pos) {
    EnbScrollWidgetNodeView *widget = widget_raw;
    EnbVec3f local_pos = *pos;

    widget->pos_dirty_4C = 1U;
    if (CRT____ptmf_cmpr(&local_pos, kEnbRoData_Table_739) == 0 ||
        CRT____ptmf_cmpr(&local_pos, kEnbRoData_Table_740) == 0 ||
        CRT____ptmf_cmpr(&local_pos, kEnbRoData_Table_741) == 0) {
        widget->pos_dirty_4C = 0U;
    }
    widget->pos_2C = local_pos;
}

/* 0x001FE290 */
void EnbTitleWidget_SetSlotId(void *widget_raw, s32 slot_id) {
    EnbScrollWidgetNodeView *widget = widget_raw;

    if (slot_id != widget->cur_idx_08) {
        widget->cur_idx_08 = slot_id;
        widget->dirty_14 = 1U;
    }
}

/* 0x001FE2B0 */
void EnbTitleWidget_UpdateAppearance(void *widget_raw) {
    EnbScrollWidgetNodeView *widget = widget_raw;
    const void *const *vt = widget->active_interp_24->vtable;
    EnbScrollAttrEvalCb eval_offset = (EnbScrollAttrEvalCb)vt[4];
    EnbScrollAttrEvalCb eval_color = (EnbScrollAttrEvalCb)vt[3];
    EnbScrollAttrEvalCb eval_scale = (EnbScrollAttrEvalCb)vt[5];
    s32 offset_val[2] = {0, 0};
    u32 color_val = 0U;
    s32 scale_val = 0;
    s32 i;

    if (eval_offset(widget->active_interp_24, offset_val) != 0) {
        for (i = 0; i < widget->range_04->visible_count_14; i++) {
            EnbTitleViewport_ApplyAttr(
                widget->panel_20, 4, widget->range_04->start_10 + i, offset_val);
        }
    }

    if (eval_color(widget->active_interp_24, &color_val) != 0) {
        for (i = 0; i < widget->range_04->visible_count_14; i++) {
            EnbTitleViewport_ApplyAttr(
                widget->panel_20, 6, widget->range_04->start_10 + i, &color_val);
        }
    }

    if (eval_scale(widget->active_interp_24, &scale_val) != 0) {
        for (i = 0; i < widget->range_04->visible_count_14; i++) {
            EnbTitleViewport_ApplyAttr(
                widget->panel_20, 7, widget->range_04->start_10 + i, &scale_val);
        }
    }
}

/* 0x001FE410 */
s32 EnbScrollInterp_ReadOffsetXY(const void *interp_raw, void *out_xy_raw) {
    const EnbScrollInterpView *interp = interp_raw;
    EnbScrollVec2fOut *out_xy = out_xy_raw;
    u32 bit = (interp->flags_06 >> 1) & 1U;

    if (bit != 0U) {
        out_xy->x = interp->offset_x_38;
        out_xy->y = interp->offset_y_3C;
    }
    return (bit != 0U) ? 1 : 0;
}

/* 0x001FE450 */
s32 EnbScrollInterp_ReadScale(const void *interp_raw, void *out_val_raw) {
    const EnbScrollInterpView *interp = interp_raw;
    f32 *out_val = out_val_raw;
    u32 bit = (interp->flags_06 >> 2) & 1U;

    if (bit != 0U) {
        *out_val = interp->scale_40;
    }
    return (bit != 0U) ? 1 : 0;
}

/* 0x001FE490 */
void EnbScrollCursor_CycleNext(void *cursor_raw) {
    EnbScrollWidgetNodeView *cursor = cursor_raw;
    s32 clamped;

    cursor->dirty_14 = 0U;
    cursor->prev_idx_0C = cursor->cur_idx_08;
    clamped = cursor->clamp_fn_18(0, cursor->cur_idx_08 + 1, cursor->max_idx_10);
    if (clamped != cursor->cur_idx_08) {
        cursor->cur_idx_08 = clamped;
        cursor->dirty_14 = 1U;
    }
    enb_scroll_play_changed_se(cursor);
    if (cursor->owner_38 != NULL) {
        const void *const *owner_vt = *(const void *const **)cursor->owner_38;
        EnbScrollOwnerChangeCb on_change = (EnbScrollOwnerChangeCb)owner_vt[4];
        on_change(cursor->owner_38, cursor_raw);
    }
}

/* 0x001FE550 */
void *EnbCursorGrid_GetCurrentSlot(void *cursor_raw) {
    EnbScrollWidgetNodeView *cursor = cursor_raw;

    if (cursor->cur_idx_08 == -1) {
        return NULL;
    }
    return enb_scroll_get_widget_or_fallback(
        cursor->panel_20, cursor->range_04->start_10 + cursor->cur_idx_08);
}

/* 0x001FE5D0 */
void EnbTitleWidget_BindStorage(void *widget_raw, void *storage_raw) {
    EnbScrollWidgetNodeView *widget = widget_raw;
    const EnbVec3f *default_pos = (const void *)gEnbGp_State_41;
    const EnbVec3f *pos_a = (const void *)kEnbRoData_Table_738;
    const EnbVec3f *pos_b = (const void *)kEnbRoData_Table_739;

    widget->range_04 = storage_raw;
    enb_scroll_clear_base_cursor(widget);
    widget->cursor_pos_3C = *default_pos;
    widget->se_id_48 = 0x11;
    widget->cursor_pos_3C = *pos_a;
    widget->cursor_pos_3C = *pos_b;
}

/* 0x001FE690 */
void EnbTitleCursor_ResetState(void *cursor_raw) {
    EnbScrollWidgetNodeView *cursor = cursor_raw;

    enb_scroll_clear_base_cursor(cursor);
}

/* 0x001FE6F0 */
void EnbListSlot_StepGridAxis(void *grid_raw, s32 col_dir, s32 row_dir) {
    EnbScrollGridMapView *grid = grid_raw;
    s32 cur_col = grid->col_04;
    s32 cur_row = grid->row_08;
    s32 moved = 0;

    grid->prev_cell_18 = grid->cell_val_14;
    while (1) {
        s32 next_col = cur_col + col_dir;
        s32 next_row = cur_row + row_dir;
        s32 cell_val;

        if (next_col < 0) {
            next_col = 0;
        } else if (next_col > grid->max_col_0C) {
            next_col = grid->max_col_0C;
        }

        if (next_row < 0) {
            next_row = 0;
        } else if (next_row > grid->max_row_10) {
            next_row = grid->max_row_10;
        }

        if (next_col == cur_col && next_row == cur_row) {
            if (moved != 0) {
                grid->col_04 = cur_col;
                grid->row_08 = cur_row;
            }
            return;
        }

        cell_val = grid->table_00[next_row * (grid->max_col_0C + 1) + next_col];
        if (cell_val != -1 && cell_val != grid->cell_val_14) {
            if (moved != 0) {
                grid->col_04 = cur_col;
                grid->row_08 = cur_row;
                return;
            }
            grid->cell_val_14 = cell_val;
            moved = 1;
        }
        cur_col = next_col;
        cur_row = next_row;
    }
}

/* 0x001FE800 */
void EnbTitleCursor_SelectCell(void *cursor_raw, s32 col, s32 row) {
    EnbScrollGridMapView *cursor = cursor_raw;
    s32 cell_val = cursor->table_00[row * (cursor->max_col_0C + 1) + col];

    if (cell_val != cursor->cell_val_14 && cell_val != -1) {
        cursor->cell_val_14 = cell_val;
        cursor->col_04 = col;
        cursor->row_08 = row;
    }
}
