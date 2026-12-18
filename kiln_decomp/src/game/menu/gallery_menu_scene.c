/* Extra 3D model viewer and Gallery sub-menu scenes (CG, Sound, Movie). */

#include "menu/gallery_menu_scene.h"
#include "menu/archive_viewer_scene.h"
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
extern void EnbTitleViewport_AttachEntry(void *vp_raw, s32 slot_idx, void *entry_raw);
extern void EnbMenuBox_SetLabelPtr(void *box_raw, const void *label_ptr);
extern void *EnbMenuBox_SetName15(void *box_raw, const char *name);
extern void EnbMenuBox_NoOp(void *box_raw);
extern void EnbMenuBox_ResetRectBounds(void *box_raw);
extern void *EnbMenuBox_Construct(void *box_raw);
extern void *EnbMenuGridCursor_Construct(void *cursor_raw);
extern void *EnbMainMenuScene_Destroy(void *self_raw, s16 delete_flag);
extern void *EnbSystemMenuScene_Destroy(void *self_raw, s16 delete_flag);
extern s32 EnbMenuTween_StepDelta(void *tween_raw, f32 *cur_time_io);
extern void EnbMenuTween_Init(void *tween_raw);
extern void EnbMenu_PreviewModel_Select(void *preview_raw, s32 model_id);
extern void EnbMenu_PreviewModel_Update(void *preview_raw, void *pad_input, f32 dt);
extern s32 EnbMenu_PreviewModel_FindId(void *preview_raw);
extern void *EnbMenu_PreviewModel_LookupTex(void *preview_raw, s32 slot_idx);
extern void *EnbMenu_PreviewModel_LookupSlotTex(void *preview_raw, s32 slot_idx);
extern u8 EnbMenu_PreviewModel_LoadResources(void *preview_raw, s32 mode);
extern void EnbMenu_PreviewModel_ResetState(void *preview_raw);
extern void *EnbMenu_MoviePlayer_Construct(void *player_raw, s32 a1, s32 a2, s32 a3);

/* Cluster-local C3 sibling callees declared before their source files are merged */
extern void EnbListBox_OnMove(void *box_raw);
extern void EnbListBox_OnSelect(void *box_raw);
extern void EnbListSlot_InitCellState(void *slot_raw, s32 col, s32 row, s32 count);
extern void EnbScrollList_ResetSelection(void *panel_raw, void *box_raw);
extern void EnbCursorGrid_WrapIndex(void *range_raw, s32 index);
extern s32 EnbCursorGrid_ClampIndex(const void *range_raw);
extern s32 EnbCursorGrid_GetWrappedSlot(const void *range_raw);
extern void *EnbCursorGrid_GetCurrentSlot(void *cursor_raw);

typedef const EnbGalleryRangeState *(*EnbGalleryRangeCb)(void *cursor_raw);
typedef void (*EnbGalleryPosCb)(void *cursor_raw, s32 pos_val);
typedef void (*EnbGalleryRectCb)(void *cursor_raw, EnbRect4i *out_rect);
typedef s32 (*EnbGalleryCheckCb)(void *self_raw);
typedef void *(*EnbGalleryDestroyCb)(void *self_raw, s16 delete_flag);

static const char *enb_gallery_read_ro_str_ptr(const void *ro_word_ptr) {
    const u32 *word_ptr = ro_word_ptr;

    return (const char *)(uptr)(*word_ptr);
}

static EnbGalleryWidgetView *enb_gallery_get_widget(void *widget_array_raw, s32 idx) {
    void **slot = EnbPtrArray_IndexU32(widget_array_raw, idx);

    if (*slot != NULL) {
        return *slot;
    }
    return (EnbGalleryWidgetView *)gEnbBss_Buffer_451;
}

static EnbGalleryColorInterpView *enb_gallery_get_color_widget(void *widget_array_raw, s32 idx) {
    void **slot = EnbPtrArray_IndexU32(widget_array_raw, idx);

    if (*slot != NULL) {
        return *slot;
    }
    return (EnbGalleryColorInterpView *)gEnbBss_Buffer_451;
}

static void enb_gallery_set_widget_pos(void *widget_array_raw, s32 idx, const void *vec_raw) {
    EnbGalleryWidgetView *widget = enb_gallery_get_widget(widget_array_raw, idx);
    const EnbVec3f *pos = vec_raw;

    widget->pos_48 = *pos;
}

static void enb_gallery_update_scroll_arrows(void *widget_array_raw, EnbExtraCursorView *cursor) {
    const void *const *vt = cursor->vtable;
    EnbGalleryRangeCb get_range = (EnbGalleryRangeCb)vt[12];
    const EnbGalleryRangeState *range = get_range(cursor);
    const void *up_pos = (range->cur_offset_14 == 0) ? (const void *)gEnbGp_State_41 : kEnbRoData_Table_715;
    const void *down_pos;

    enb_gallery_set_widget_pos(widget_array_raw, 0x28, up_pos);
    range = get_range(cursor);
    down_pos = (range->cur_offset_14 == (range->visible_count_04 - range->base_idx_10))
                   ? (const void *)gEnbGp_State_41
                   : kEnbRoData_Table_715;
    enb_gallery_set_widget_pos(widget_array_raw, 0x29, down_pos);
}

static void enb_gallery_init_scissor_widget(
    EnbGalleryScissorWidgetView *slot, const char *name_str, const u32 *pos_table) {
    const void *pos_raw = pos_table;
    const EnbVec3f *pos = pos_raw;

    EnbMenuBox_Construct(slot);
    slot->vtable = gEnbData_Table_366;
    EnbRect4i_Construct(&slot->rect_E8);
    EnbMenuBox_ResetRectBounds(slot);
    EnbMenuBox_NoOp(slot);
    slot->pos_48 = *pos;
    EnbMenuBox_SetName15(slot, name_str);
    EnbMenuBox_SetLabelPtr(slot, kEnbRoData_Table_2303);
}

static void enb_gallery_ensure_arena_ready(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_443);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_extra_scene_reset_impl(EnbExtraSceneView *scene) {
    EnbSceneResList_Cleanup(&scene->panel_250);
    if (scene->vm_active_flag_14 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_active_flag_14 = 0U;
    }
    EnbFileBindHandle_Reset(&scene->file_handle_18);
    EnbGhostNodeHolder_Cleanup(&scene->preview_40);
    scene->preview_loaded_AC4 = 0;
}

static void enb_gallery_init_save_list(EnbGallerySaveListView *save_list) {
    save_list->vtable = gEnbData_Table_381;
    save_list->sub_vtable_18 = gEnbData_Table_481;
    CRT____construct_array(
        save_list->entries_08 + 0x18, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);
}

static void enb_gallery_init_panel_base(EnbGalleryPanelView *panel) {
    EnbGhostWorldRegionNode_Construct(panel);
    panel->vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)(void *)panel->channel_desc_70);
    EnbInlineByteStream_Init((EnbInlineByteStream *)(void *)panel->inline_stream_2AC);
    EnbGhostRegionTable7c_Construct((u8 *)panel + 0x3C4);
    EnbGhostCamAuxRect_Init((u8 *)panel + 0x510);
    EnbDrawViewport_Construct(panel);
}

/* 0x001FA2A0 */
void EnbExtraScene_Update(void *scene_raw, void *pad_input, f32 dt) {
    EnbExtraSceneView *scene = scene_raw;
    EnbGalleryPollPadState *pad = &scene->pad_760;

    EnbDebugInput_PollPad(pad, pad_input, dt);
    if (EnbMenuFade_StepTimer(scene->fade_614, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(&scene->panel_250, gEnbGp_State_111, dt);
        EnbMenu_PreviewModel_Update(&scene->preview_40, pad, dt);
        return;
    }

    if (scene->state_75C == 2) {
        EnbGhostCamSub_SendCmd(scene_raw, 0);
    }

    if (((pad->pressed_buttons & pad->active_mask) & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbMenuFade_Start(scene->fade_614, &scene->panel_250, 2U);
        scene->ready_flag_B28 = 0U;
        EnbTitlePanel_SetSlotsActive(&scene->panel_250, 0U);
        return;
    }

    if (scene->ready_flag_B28 == 0U) {
        return;
    }

    if (scene->color_interp_AC8.active_05 != 0U) {
        u8 writer[0x20];
        EnbGalleryWidgetView *prev_slot;
        s32 next_id;
        EnbGalleryWidgetView *next_slot;
        const void *const *interp_vt;
        EnbGalleryPosCb apply_pos;
        f32 interp_rate;
        s32 step_x = 0;

        prev_slot = EnbCursorGrid_GetCurrentSlot(&scene->cursor_7A0);
        interp_rate = prev_slot->scale_64;
        next_id = EnbCursorGrid_ClampIndex(&scene->cursor_7A0.cur_idx_9C);
        next_slot = enb_gallery_get_widget(scene->panel_250.widget_array, next_id + 10);

        EnbDebugTextWriter_Construct(writer);
        EnbDebugTextWriter_DrawFormatted(writer, kEnbStr_Prev_ID_d, 100.0f, 200.0f, next_id + 10);
        EnbDebugTextWriter_Destroy(writer, -1);

        EnbMenuTween_StepDelta(&scene->color_interp_AC8, &interp_rate);
        interp_vt = scene->color_interp_AC8.vtable;
        apply_pos = (EnbGalleryPosCb)interp_vt[4];
        apply_pos(&scene->color_interp_AC8, (s32)(uptr)&step_x);

        prev_slot->text_id_0C = scene->scroll_base_x_B20 - step_x;
        next_slot->text_id_0C = step_x + (scene->scroll_base_x_B20 - 0x10);
    }

    EnbTitleViewport_StepUpdate(&scene->panel_250, pad, dt);
    EnbMenu_PreviewModel_Update(&scene->preview_40, pad, dt);
    enb_gallery_update_scroll_arrows(scene->panel_250.widget_array, &scene->cursor_7A0);
}

/* 0x001FA6C0 */
s32 EnbGalleryCoord_ReadActive(const void *coord_raw, void *out_xy_raw) {
    const EnbGalleryCoordView *coord = coord_raw;
    EnbGalleryCoordPairOut *out_xy = out_xy_raw;

    if ((coord->active_flag_06 & 1U) != 0U) {
        out_xy->pos_x = coord->pos_x_30;
        out_xy->pos_y = coord->pos_y_34;
    }
    return (coord->active_flag_06 & 1U) != 0U ? 1 : 0;
}

/* 0x001FA6F0 */
void EnbExtraScene_CleanupResources(void *scene_raw) {
    enb_extra_scene_reset_impl(scene_raw);
}

/* 0x001FA750 */
void EnbExtraScene_SuspendResources(void *scene_raw) {
    enb_extra_scene_reset_impl(scene_raw);
}

/* 0x001FA7B0 */
void EnbExtraScene_LoadPreviewSlot(void *scene_raw) {
    EnbExtraSceneView *scene = scene_raw;
    s32 model_id;
    const void *tex_ptr;
    EnbGalleryWidgetView *preview_widget;

    enb_gallery_update_scroll_arrows(scene->panel_250.widget_array, &scene->cursor_7A0);

    model_id = scene->cursor_7A0.cur_idx_9C;
    EnbMenu_PreviewModel_Select(&scene->preview_40, model_id);
    tex_ptr = EnbMenu_PreviewModel_LookupTex(&scene->preview_40, model_id);
    preview_widget = enb_gallery_get_widget(scene->panel_250.widget_array, 3);
    preview_widget->data_ptr_70 = tex_ptr;

    scene->color_interp_AC8.cur_x_08 = 0;
    scene->color_interp_AC8.cur_y_0C = 0;
    scene->color_interp_AC8.limit_x_1C = 0x10;
    scene->color_interp_AC8.limit_y_20 = 0;
    scene->color_interp_AC8.bit_flags_06 = (u8)((scene->color_interp_AC8.bit_flags_06 & 0xFEU) | 1U);
    scene->color_interp_AC8.scroll_step_54 = 0x3CF5C28FU;
    scene->color_interp_AC8.active_05 = 1U;
}

/* 0x001FAA20 follows directly after 0x001FA7B0 (0x001FA920 is pre-existing) */

/* 0x001FAA20 */
void EnbExtraScene_SelectPreviewItem(void *scene_raw, void *box_raw, s32 select_cur) {
    EnbExtraSceneView *scene = scene_raw;
    EnbGalleryListBoxView *box = box_raw;
    EnbGalleryColorInterpView *slot_widget =
        enb_gallery_get_color_widget(scene->panel_250.widget_array, box->slot_idx_90);
    s32 val_94 = box->value_94;
    s32 val_98 = box->value_98;
    const void *const *vt = box->vtable;
    EnbGalleryRangeCb get_range = (EnbGalleryRangeCb)vt[12];
    const EnbGalleryRangeState *range = get_range(box);
    s32 tex_idx;
    const void *tex_ptr;
    EnbGalleryWidgetView *slot_view;

    if (select_cur != 0) {
        tex_idx = range->cur_offset_14 - 1;
    } else {
        tex_idx = range->cur_offset_14 + range->base_idx_10 + 1;
    }

    slot_widget->cur_y_0C = val_94;
    slot_widget->limit_x_1C = val_98;
    slot_view = enb_gallery_get_widget(scene->panel_250.widget_array, box->slot_idx_90);
    slot_view->pos_48 = *(const EnbVec3f *)(const void *)kEnbRoData_Table_715;
    tex_ptr = EnbMenu_PreviewModel_LookupSlotTex(&scene->preview_40, tex_idx);
    slot_view->data_ptr_70 = tex_ptr;

    if (select_cur != 0) {
        EnbListBox_OnSelect(box_raw);
    } else {
        EnbListBox_OnMove(box_raw);
    }
}

/* 0x001FAB50 */
void EnbExtraScene_RefreshThumbnails(void *scene_raw) {
    EnbExtraSceneView *scene = scene_raw;
    const EnbGalleryRangeState *range;
    s32 base_mod;
    s32 stop_slot;
    s32 cur_slot;
    s32 pass_idx;
    s32 pos_y;
    const s32 *min_bound = (const s32 *)kEnbRoData_Table_722;
    s32 cur_total = scene->preview_40.slot_count_34;
    s32 clear_slot;
    s32 slot_idx;
    EnbGalleryWidgetView *clear_w;
    EnbGalleryWidgetView *sel_w;
    const void *tex_ptr;
    EnbGalleryColorInterpView *sel_interp;
    const void *const *vt = scene->cursor_7A0.vtable;
    EnbGalleryRangeCb get_range = (EnbGalleryRangeCb)vt[12];
    EnbGalleryPosCb post_cb = (EnbGalleryPosCb)vt[7];
    s32 cur_id;
    s32 next_id;
    s32 next_next_id;

    base_mod = scene->cursor_7A0.row_idx_B0 % (scene->cursor_7A0.col_idx_AC + 2);
    stop_slot = base_mod - 1;
    if (stop_slot < 0) {
        stop_slot = scene->cursor_7A0.col_idx_AC + 1;
    }

    cur_id = scene->cursor_7A0.cur_idx_9C;
    cur_slot = base_mod;
    pass_idx = 0;
    pos_y = 0x5A;
    while (cur_slot != stop_slot) {
        EnbGalleryWidgetView *row_w = enb_gallery_get_widget(scene->panel_250.widget_array, cur_slot + 10);
        row_w->text_id_0C = 0x19A;
        row_w->text_arg_10 = pos_y;
        row_w->data_ptr_70 = EnbMenu_PreviewModel_LookupSlotTex(&scene->preview_40, scene->cursor_7A0.row_idx_B0 + pass_idx);
        pos_y += 0x1E;
        cur_slot = (cur_slot + 1) % 11;
        pass_idx++;
    }

    clear_slot = *EnbMath_MinS32Ptr(min_bound, &cur_total) + 10;
    while (clear_slot < 0x14) {
        enb_gallery_set_widget_pos(scene->panel_250.widget_array, clear_slot, gEnbGp_State_41);
        clear_slot++;
    }

    enb_gallery_set_widget_pos(scene->panel_250.widget_array, stop_slot + 10, gEnbGp_State_41);
    EnbMenu_PreviewModel_Select(&scene->preview_40, scene->cursor_7A0.cur_idx_9C);
    tex_ptr = EnbMenu_PreviewModel_LookupTex(&scene->preview_40, cur_id);
    clear_w = enb_gallery_get_widget(scene->panel_250.widget_array, 3);
    clear_w->data_ptr_70 = tex_ptr;

    range = get_range(&scene->cursor_7A0);
    next_id = EnbCursorGrid_GetWrappedSlot(range);
    sel_w = enb_gallery_get_widget(scene->panel_250.widget_array, next_id + 10);
    sel_w->text_id_0C -= 0x10;

    range = get_range(&scene->cursor_7A0);
    next_next_id = EnbCursorGrid_GetWrappedSlot(range);
    sel_interp = enb_gallery_get_color_widget(scene->panel_250.widget_array, next_next_id + 10);
    (void)sel_interp;
    slot_idx = next_id + 10;
    (void)slot_idx;

    post_cb(&scene->cursor_7A0, next_next_id);
}

/* 0x001FAE30 */
void EnbExtraScene_Enter(void *scene_raw) {
    EnbExtraSceneView *scene = scene_raw;
    u32 scope_token = 0U;
    char path_a[256];
    char path_b[256];
    char path_c[256];
    const char *loaded_path;
    EnbRect4i rect_copy;
    const void *const *cursor_vt;
    EnbGalleryRectCb get_rect;
    EnbGalleryPosCb cursor_refresh;
    EnbGalleryRangeCb get_range;
    const EnbGalleryRangeState *range;
    EnbGalleryWidgetView *slot_10;
    s32 i;

    EnbMemTracker_TagPtr(&scope_token, (const char *)kEnbRoData_Table_2325);

    loaded_path = EnbPathStatic_Format(path_a, 2, enb_gallery_read_ro_str_ptr(kEnbRoData_Table_720));
    EnbFileBindHandle_LoadFromFs(&scene->file_handle_18, loaded_path);

    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->file_handle_18.vm_word_14);
    scene->vm_active_flag_14 = 1U;

    loaded_path = EnbPathStatic_Format(path_b, 1, enb_gallery_read_ro_str_ptr(kEnbRoData_Table_718));
    EnbSceneResList_LoadFromPath(&scene->panel_250, loaded_path, 0);

    loaded_path = EnbPathStatic_Format(path_c, 1, enb_gallery_read_ro_str_ptr(kEnbRoData_Table_719));
    EnbDrawViewport_ProjInit(scene->fade_614);
    EnbMenuLayout_LoadIni(scene->fade_614, loaded_path);

    if (scene->vm_active_flag_14 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_active_flag_14 = 0U;
    }

    EnbMenuFade_Start(scene->fade_614, &scene->panel_250, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->panel_250, 1U);
    scene->ready_flag_B28 = EnbMenu_PreviewModel_LoadResources(&scene->preview_40, 0);

    {
        const EnbVec3f *cursor_pos = (const void *)kEnbRoData_Table_721;
        EnbTitleWidget_BindStorage(&scene->cursor_7A0, &scene->cursor_7A0.scroll_rate_124 - 0x20);
        EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&scene->cursor_7A0, 0x0AU, 10);
        EnbTitleWidget_SetPos(&scene->cursor_7A0, cursor_pos);
        scene->cursor_7A0.owner_38 = (scene_raw != NULL) ? (void *)&scene->sub_vtable_10 : NULL;
        scene->cursor_7A0.grid_70 = 0x19A;
        scene->cursor_7A0.grid_74 = 0x5A;
        scene->cursor_7A0.grid_78 = 0xC9;
        scene->cursor_7A0.grid_7C = 0x1B;
        scene->cursor_7A0.grid_80 = 0;
        scene->cursor_7A0.grid_84 = 3;
        scene->cursor_7A0.grid_88 = 0xC9;
        scene->cursor_7A0.grid_8C = 0x1E;
        scene->cursor_7A0.scroll_rate_124 = 0x3CF5C28FU;
    }

    EnbListSlot_InitCellState(
        &scene->cursor_7A0,
        10,
        0,
        (scene->ready_flag_B28 != 0U) ? scene->preview_40.slot_count_34 : 0);
    EnbTitlePanel_BindChild(&scene->panel_250, 0, &scene->cursor_7A0);
    cursor_vt = scene->cursor_7A0.vtable;
    cursor_refresh = (EnbGalleryPosCb)cursor_vt[7];
    cursor_refresh(&scene->cursor_7A0, 0);
    EnbTitlePanel_SetMode(&scene->panel_250, 0);
    EnbTitleSaveSlot_InitList(&scene->save_slots_150);
    EnbTitlePanel_RegisterWidget(&scene->panel_250, 0, &scene->save_slots_150);

    slot_10 = enb_gallery_get_widget(scene->panel_250.widget_array, 10);
    scene->scroll_base_x_B20 = slot_10->text_id_0C;
    scene->scroll_base_y_B24 = slot_10->text_arg_10;

    if (scene->ready_flag_B28 != 0U) {
        EnbCursorGrid_WrapIndex(&scene->cursor_7A0.cur_idx_9C, EnbMenu_PreviewModel_FindId(&scene->preview_40));
        EnbExtraScene_RefreshThumbnails(scene_raw);

        get_rect = (EnbGalleryRectCb)cursor_vt[11];
        get_rect(&scene->cursor_7A0, &rect_copy);
        rect_copy.x0 -= 0x14;
        scene->scissor_start_8D4.rect_E8 = rect_copy;
        scene->scissor_start_8D4.sub_04->child_priority_1C = 0x6A4;
        scene->scissor_end_9CC.sub_04->child_priority_1C = 0x76C;

        EnbTitleViewport_AttachEntry(&scene->panel_250, 0x3C, &scene->scissor_start_8D4);
        EnbTitleViewport_AttachEntry(&scene->panel_250, 0x3D, &scene->scissor_end_9CC);

        for (i = 10; i < 0x15; i++) {
            EnbGalleryWidgetView *slot_w = enb_gallery_get_widget(scene->panel_250.widget_array, i);
            EnbGalleryWidgetView *sub_w = slot_w->sub_04;
            sub_w->child_priority_1C = 0x708;
        }

        scene->color_interp_AC8.active_05 = 0U;
        get_range = (EnbGalleryRangeCb)cursor_vt[12];
        range = get_range(&scene->cursor_7A0);
        if (range->cur_offset_14 == 0) {
            enb_gallery_set_widget_pos(scene->panel_250.widget_array, 0x28, gEnbGp_State_41);
        } else {
            enb_gallery_set_widget_pos(scene->panel_250.widget_array, 0x28, kEnbRoData_Table_715);
        }

        range = get_range(&scene->cursor_7A0);
        if (range->cur_offset_14 == (range->visible_count_04 - range->base_idx_10)) {
            enb_gallery_set_widget_pos(scene->panel_250.widget_array, 0x29, gEnbGp_State_41);
        } else {
            enb_gallery_set_widget_pos(scene->panel_250.widget_array, 0x29, kEnbRoData_Table_715);
        }
    }

    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001FB330 */
void *EnbExtraScene_Construct(void *scene_raw) {
    EnbExtraSceneView *scene = scene_raw;

    EnbRenderChainBinding_Init(scene_raw, 0x6018U);
    scene->sub_vtable_10 = gEnbData_Table_426;
    scene->vtable = gEnbData_Table_418;
    scene->sub_vtable_04 = gEnbData_Table_419;
    scene->sub_vtable_10 = gEnbData_Table_420;

    EnbFileMgrHandle_Init(&scene->file_handle_18.vtable_04);
    {
        u8 *fh = (u8 *)&scene->file_handle_18;
        const void **fh_vt = (const void **)(void *)(fh + 8);
        *fh_vt = kEnbSceneLinkCursor_Vtable;
        scene->file_handle_18.buf_vtable = 0U;
        scene->file_handle_18.buf_data = 0U;
        scene->file_handle_18.active_10 = 0U;
        EnbTaggedTaskDescriptor_Init((EnbTaggedTaskDescriptor *)(void *)(fh + 0x18), (u32)(uptr)(fh + 4), 1U);
        scene->file_handle_18.vm_pushed = 0U;
    }

    EnbGalleryLinkNode_Construct(scene->preview_40.link_node_04);
    EnbGalleryFileSlot_Construct(&scene->preview_40.file_slot_vt_2C);
    EnbVec4_InitWOne((EnbVec4f *)(void *)scene->preview_40.vec_50);
    EnbVec4_InitWOne((EnbVec4f *)(void *)scene->preview_40.vec_60);
    EnbVec4_InitWOne((EnbVec4f *)(void *)scene->preview_40.vec_70);
    EnbBootCfg_InitStr128(scene->preview_40.str_80);
    EnbMenu_PreviewModel_ResetState(&scene->preview_40);

    enb_gallery_init_save_list(&scene->save_slots_150);
    enb_gallery_init_panel_base((EnbGalleryPanelView *)(void *)&scene->panel_250);

    EnbMenuGridCursor_Construct(&scene->cursor_7A0);
    scene->cursor_7A0.vtable = gEnbData_Table_428;
    EnbExtraGridCursor_ResetMode(&scene->cursor_7A0);

    enb_gallery_init_scissor_widget(&scene->scissor_start_8D4, kEnbStr_Scissor_Start, kEnbRoData_Table_716);
    enb_gallery_init_scissor_widget(&scene->scissor_end_9CC, kEnbStr_Scissor_End, kEnbRoData_Table_717);

    scene->color_interp_AC8.vtable = &kEnbMiBase_Vtable;
    scene->color_interp_AC8.vtable = kEnbGhostRegionNode_Vtable;
    EnbMenuTween_Init(&scene->color_interp_AC8);
    scene->preview_loaded_AC4 = 0;

    return scene_raw;
}

/* 0x001FB5C0 */
void EnbExtraGridCursor_ResetMode(void *cursor_raw) {
    EnbExtraCursorView *cursor = cursor_raw;

    cursor->mode_12C = 0;
}

/* 0x001FB5D0 */
void *EnbGalleryFileSlot_Construct(void *slot_raw) {
    EnbGalleryFileSlotView *slot = slot_raw;

    slot->vtable = gEnbData_Table_362;
    slot->bounds_ptr = 0U;
    slot->target_count = 0U;
    slot->target_capacity = 0U;
    slot->vtable = gEnbData_Table_363;
    slot->entries_data = 0U;
    slot->entries_count = 0U;
    slot->entries_owned = 0U;
    return slot_raw;
}

/* 0x001FB610 */
void *EnbGalleryLinkNode_Construct(void *node_raw) {
    EnbGalleryLinkNodeView *node = node_raw;

    node->vtable = kEnbSceneLinkCursor_Vtable;
    node->buf_data = 0U;
    node->buf_size = 0U;
    node->buf_owned = 0U;
    node->count_ptr = 0U;
    node->entries_ptr = 0U;
    node->area_ids_ptr = 0U;
    return node_raw;
}

/* 0x001FB640 */
const void *EnbExtraScene_GetDebugName(void *scene_raw) {
    (void)scene_raw;
    return kEnbRoData_Table_2322;
}

/* 0x001FB650 */
void EnbExtraScene_SubDrawOverlayThunk(void *sub_raw, void *render_ctx) {
    EnbArchivePreview_DrawOverlay((u8 *)sub_raw - 4, render_ctx);
}

/* 0x001FB660 */
void *EnbExtraScene_SubDestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbSystemMenuScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x001FB670 */
void EnbExtraScene_SubLoadSlotThunk(void *sub_raw) {
    EnbExtraScene_LoadPreviewSlot((u8 *)sub_raw - 0x10);
}

/* 0x001FB680 */
void EnbExtraScene_SubSelectItemThunk(void *sub_raw, void *box_raw, s32 select_cur) {
    EnbExtraScene_SelectPreviewItem((u8 *)sub_raw - 0x10, box_raw, select_cur);
}

/* 0x001FB690 */
void EnbGallerySub_OnItemSelected(void *scene_raw, void *box_raw) {
    EnbGallerySubSceneView *scene = scene_raw;
    const EnbGalleryBoxArg *arg = box_raw;

    if (arg->active_14 != 0U) {
        EnbGalleryPanelSubView *panel = &scene->panel_2E8;
        s32 base_val = arg->sub_04->base_10;

        scene->fade_slots_6C8->slot_58->cell_val_68 = base_val + arg->idx_08;
        scene->fade_slots_6C8->slot_D0->cell_val_68 = base_val + arg->alt_idx_0C;
        EnbMenuFade_Start(scene->fade_head_6AC, panel, (1U << 31));
        EnbTitlePanel_SetSlotsActive(panel, 1U);
    }
    EnbScrollList_ResetSelection(&scene->sub_vtable_1B0, box_raw);
}

/* 0x001FB730 */
void EnbGallerySub_ResetPresetA(void *scene_raw) {
    EnbGhostCamView_PushAltPreset(scene_raw);
    EnbGhostCamSub_SendCmd(scene_raw, 2);
}

/* 0x001FB760 */
void EnbGallerySub_ResetPresetB(void *scene_raw) {
    EnbGhostCamView_PushAltPreset(scene_raw);
    EnbGhostCamSub_SendCmd(scene_raw, 1);
}

/* 0x001FB790 */
void EnbGallerySub_PushPreset(void *scene_raw) {
    EnbGhostCamView_PushAltPreset(scene_raw);
}

/* 0x001FB7A0 */
void EnbGallerySub_DrawOverlay(void *scene_raw, void *render_ctx) {
    EnbDebugQuad_DrawBox((u8 *)scene_raw + 0x2E8, render_ctx, 0);
}

/* 0x001FB7B0 */
void EnbGallerySub_CleanupResources(void *scene_raw) {
    EnbGallerySubSceneView *scene = scene_raw;
    s32 i;

    for (i = 0; i < 3; i++) {
        void **slot = EnbPtrSlot_Index(scene->sub_modes_1B4, i);
        if (*slot != NULL) {
            const void *const *vt = *(const void *const **)slot;
            EnbGalleryDestroyCb dtor = (EnbGalleryDestroyCb)vt[2];
            dtor(*slot, 1);
            *slot = NULL;
        }
    }
    CRT__memset(scene->sub_modes_1B4, 0, 0x0C);
    EnbSceneResList_Cleanup(&scene->panel_2E8);
    if (scene->file_handle_1C4.vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->file_handle_1C4.vm_pushed = 0U;
    }
    EnbFileBindHandle_Reset(&scene->file_handle_1C4.vtable_04);
}

/* 0x001FB880 */
void EnbGallerySub_ResetAndCleanup(void *scene_raw) {
    EnbGhostScene_ClearAndReset(scene_raw);
    EnbGallerySub_CleanupResources(scene_raw);
}

/* 0x001FB950 */
void EnbGallerySub_EnqueueRender(void *scene_raw) {
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (u8 *)scene_raw + 4);
    EnbSceneMgr_DrawStack(scene_raw);
}

/* 0x001FB990 */
void EnbGallerySub_Update(void *scene_raw, void *pad_input, f32 dt) {
    EnbGallerySubSceneView *scene = scene_raw;
    EnbGalleryPollPadState *pad = &scene->pad_7F8;
    u32 pressed;

    EnbGhostScene_StepCam(scene_raw, pad_input, dt);
    if (scene->slot_array_a_10.count_08 > 0) {
        return;
    }

    if (EnbMenuFade_StepTimer(scene->fade_head_6AC, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(&scene->panel_2E8, gEnbGp_State_111, dt);
        return;
    }

    if (scene->state_7F4 == 2) {
        EnbGhostCamSub_SendCmd(scene_raw, 0);
        scene->cursor_838.dirty_14 = 0U;
        return;
    }

    EnbDebugInput_PollPad(pad, pad_input, dt);
    pressed = pad->pressed_buttons & pad->active_mask;
    if ((pressed & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbMenuFade_Start(scene->fade_head_6AC, &scene->panel_2E8, 2U);
        EnbTitlePanel_SetSlotsActive(&scene->panel_2E8, 0U);
        return;
    }

    if ((pressed & 0x4000U) != 0U) {
        void **sub_slot;
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x0F, 1.0f);
        sub_slot = EnbPtrSlot_Index(scene->sub_modes_1B4, scene->cursor_838.row_idx_08);
        EnbSceneMgrA_InitSubsystems(scene_raw, *sub_slot, 0);
        return;
    }

    EnbTitleViewport_StepUpdate(&scene->panel_2E8, pad, dt);
    scene->cursor_838.dirty_14 = 0U;
}

/* 0x001FBB80 */
void EnbGallerySub_Enter(void *scene_raw) {
    EnbGallerySubSceneView *scene = scene_raw;
    u32 scope_token = 0U;
    char path_a[256];
    char path_b[256];
    char path_c[256];
    const char *loaded_path;
    void **sub_slot;
    void *alloc_mem;
    EnbGalleryWidgetView *w_info;
    const void *const *cursor_vt;
    EnbGalleryPosCb cursor_refresh;

    EnbMemTracker_TagPtr(&scope_token, (const char *)kEnbRoData_Table_2333);
    EnbSceneMgrA_InitSubChannels(scene_raw);

    loaded_path = EnbPathStatic_Format(path_a, 2, enb_gallery_read_ro_str_ptr(kEnbStr_H));
    EnbFileBindHandle_LoadFromFs(&scene->file_handle_1C4.vtable_04, loaded_path);

    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->file_handle_1C4.vm_word_14);
    scene->file_handle_1C4.vm_pushed = 1U;

    sub_slot = EnbPtrSlot_Index(scene->sub_modes_1B4, 0);
    enb_gallery_ensure_arena_ready();
    alloc_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x8AC, (const char *)kEnbRoData_Table_2334);
    if (alloc_mem != NULL) {
        alloc_mem = EnbOptionScene_Construct(alloc_mem, scene->owner_arg_1C0, (s32)(uptr)&scene->file_handle_1C4);
    }
    *sub_slot = alloc_mem;

    sub_slot = EnbPtrSlot_Index(scene->sub_modes_1B4, 1);
    enb_gallery_ensure_arena_ready();
    alloc_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x12B8, (const char *)kEnbRoData_Table_2335);
    if (alloc_mem != NULL) {
        alloc_mem = EnbSlotScene_Construct(alloc_mem, scene->owner_arg_1C0, 0);
    }
    *sub_slot = alloc_mem;

    sub_slot = EnbPtrSlot_Index(scene->sub_modes_1B4, 2);
    enb_gallery_ensure_arena_ready();
    alloc_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x7FC, (const char *)kEnbRoData_Table_2336);
    if (alloc_mem != NULL) {
        alloc_mem = EnbMenu_MoviePlayer_Construct(alloc_mem, 1, -1, -1);
    }
    *sub_slot = alloc_mem;

    loaded_path = EnbPathStatic_Format(path_b, 1, enb_gallery_read_ro_str_ptr(kEnbRoData_Table_728));
    EnbSceneResList_LoadFromPath(&scene->panel_2E8, loaded_path, 0);

    loaded_path = EnbPathStatic_Format(path_c, 1, enb_gallery_read_ro_str_ptr(kEnbStr_S_0_2));
    EnbDrawViewport_ProjInit(scene->fade_head_6AC);
    EnbMenuLayout_LoadIni(scene->fade_head_6AC, loaded_path);

    if (scene->file_handle_1C4.vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->file_handle_1C4.vm_pushed = 0U;
    }

    {
        const EnbVec3f *cursor_pos = (const void *)kEnbRoData_Table_729;
        void *owner_ptr = (scene_raw != NULL) ? (void *)&scene->sub_vtable_1B0 : NULL;

        EnbTitleWidget_BindStorage(&scene->cursor_838, scene->cursor_838.storage_50);
        EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&scene->cursor_838, 3U, 3);
        EnbTitleWidget_SetPos(&scene->cursor_838, cursor_pos);
        scene->cursor_838.owner_38 = owner_ptr;
    }

    cursor_vt = scene->cursor_838.vtable;
    cursor_refresh = (EnbGalleryPosCb)cursor_vt[7];
    cursor_refresh(&scene->cursor_838, 0);
    EnbTitlePanel_SetMode(&scene->panel_2E8, 0);
    EnbTitleSaveSlot_InitList(&scene->save_slots_1E8);
    EnbTitlePanel_RegisterWidget(&scene->panel_2E8, 0, &scene->save_slots_1E8);

    w_info = enb_gallery_get_widget(scene->panel_2E8.widget_array, 3);
    w_info->text_id_0C += 0x10;
    EnbMenuFade_Start(scene->fade_head_6AC, &scene->panel_2E8, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->panel_2E8, 1U);
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001FBF30 */
void *EnbGallerySub_Construct(void *scene_raw, void *owner_arg) {
    EnbGallerySubSceneView *scene = scene_raw;
    s32 i;

    EnbRenderChainBinding_Init(scene_raw, 0x601AU);
    scene->vtable = kEnbSceneMgrA_Vtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    scene->vtable = kEnbSceneMgrA_BaseVtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_SubVtable;

    scene->slot_array_a_10.vtable = kEnbStayEntryBase_Vtable;
    scene->slot_array_a_10.data_04 = scene->slot_array_a_10.inline_data_10;
    scene->slot_array_a_10.count_08 = 0;
    scene->slot_array_a_10.cap_0C = 8;
    scene->slot_array_a_10.vtable = kEnbStayEntrySub_Vtable;
    for (i = 0; i < 8; i++) {
        scene->slot_array_a_10.inline_data_10[i * 2] = 0U;
        scene->slot_array_a_10.inline_data_10[i * 2 + 1] = 0U;
    }

    scene->slot_array_b_60.vtable = kEnbStayNodeBase_Vtable;
    scene->slot_array_b_60.data_04 = scene->slot_array_b_60.inline_data_10;
    scene->slot_array_b_60.count_08 = 0;
    scene->slot_array_b_60.cap_0C = 0x10;
    scene->slot_array_b_60.vtable = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(scene_raw);

    scene->sub_vtable_1B0 = gEnbData_Table_426;
    scene->vtable = gEnbData_Table_421;
    scene->sub_vtable_04 = gEnbData_Table_422;
    scene->sub_vtable_1B0 = gEnbData_Table_423;
    scene->owner_arg_1C0 = owner_arg;

    EnbFileMgrHandle_Init(&scene->file_handle_1C4.vtable_04);
    scene->file_handle_1C4.buf_vtable = (u32)(uptr)kEnbSceneLinkCursor_Vtable;
    scene->file_handle_1C4.buf_data = 0U;
    scene->file_handle_1C4.active_10 = 0U;
    EnbTaggedTaskDescriptor_Init(
        (EnbTaggedTaskDescriptor *)(void *)scene->pad_1DC, (u32)(uptr)&scene->file_handle_1C4.vtable_04, 1U);
    scene->file_handle_1C4.vm_pushed = 0U;

    enb_gallery_init_save_list(&scene->save_slots_1E8);
    enb_gallery_init_panel_base((EnbGalleryPanelView *)(void *)&scene->panel_2E8);

    scene->cursor_838.vtable = &kEnbMiBase_Vtable;
    scene->cursor_838.vtable = kEnbStaySceneSlot_Vtable;
    scene->cursor_838.col_idx_04 = 0;
    scene->cursor_838.vtable = gEnbData_Table_429;
    scene->cursor_838.row_idx_08 = 0;
    scene->cursor_838.max_idx_10 = 0;
    scene->cursor_838.min_idx_0C = 0;
    scene->cursor_838.dirty_14 = 0U;
    scene->cursor_838.clamp_fn_18 = (u32)(uptr)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&scene->cursor_838);

    CRT__memset(scene->sub_modes_1B4, 0, 0x0C);
    return scene_raw;
}

/* 0x001FC180 */
const void *EnbGallerySub_GetDebugName(void *scene_raw) {
    (void)scene_raw;
    return kEnbRoData_Table_2326;
}

/* 0x001FC190 */
void EnbGallerySub_SubDrawOverlayThunk(void *sub_raw, void *render_ctx) {
    EnbGallerySub_DrawOverlay((u8 *)sub_raw - 4, render_ctx);
}

/* 0x001FC1A0 */
void *EnbGallerySub_SubDestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbMainMenuScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x001FC1B0 */
void EnbGallerySub_SubItemSelectedThunk(void *sub_raw, void *box_raw) {
    EnbGallerySub_OnItemSelected((u8 *)sub_raw - 0x1B0, box_raw);
}

/* 0x001FC1C0 */
s32 EnbGalleryListBase_HasChanged(const void *box_raw) {
    const EnbGalleryListBaseView *box = box_raw;

    return (box->prev_idx_88 != box->cur_idx_84) ? 1 : 0;
}

/* 0x001FC1E0 */
void EnbGalleryListBase_PlayMoveSe(void *box_raw) {
    EnbGalleryListBaseView *box = box_raw;
    const void *const *vt = box->vtable;
    EnbGalleryCheckCb check_changed = (EnbGalleryCheckCb)vt[6];

    if (check_changed(box_raw) != 0 && box->se_id_48 != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, box->se_id_48, 1.0f);
    }
}
