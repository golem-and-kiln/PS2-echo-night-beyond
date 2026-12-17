#include "field/shortcut_voice_scene.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static EnbShortcutWidgetView *enb_shortcut_get_widget(void *ptr_arr_raw, s32 slot_idx) {
    void **slot = EnbPtrArray_IndexU32(ptr_arr_raw, slot_idx);

    if (*slot == NULL) {
        return (void *)gEnbBss_Buffer_451;
    }
    slot = EnbPtrArray_IndexU32(ptr_arr_raw, slot_idx);
    return *slot;
}

static void enb_shortcut_copy_vec3(EnbVec3f *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

/* 0x00218A70 */
void EnbShortcutMenu_DrawSubBox(void *menu_raw, void *viewport_raw) {
    EnbShortcutMenuState *menu = menu_raw;

    EnbDebugQuad_DrawBox(menu->panel_4c, viewport_raw, 1);
}

/* 0x00218A80 */
void EnbShortcutMenu_InitRes(void *menu_raw) {
    EnbShortcutMenuState *menu = menu_raw;

    EnbOverlay_DrawStatusText(gEnbDebug_OverlayDrawSysPtr, (const char *)kEnbRoData_Table_2435, 120.0, 250.0);
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &menu->vtable_04);
    EnbTitlePanel_DrawSlotDebugInfo(menu->panel_4c, 200.0f, 50.0f);
}

/* 0x00218AF0 */
void EnbShortcutMenu_ConfigureItem(void *menu_raw) {
    EnbShortcutMenuState *menu = menu_raw;
    EnbShortcutWidgetView **grid_slot_ptr = EnbTitleViewport_IndexPtrSlot(menu->slot_arr_1c8, 0);
    EnbShortcutWidgetView *grid_obj = *grid_slot_ptr;
    s32 selected_idx = grid_obj->vtable->get_selected_slot(grid_obj);
    const void *icon_res = NULL;
    EnbShortcutWidgetView *icon_widget;
    EnbShortcutWidgetView *name_widget;
    EnbShortcutWidgetView *anchor_widget;
    s32 text_size[2] = {0, 0};
    s32 pos_x;
    s32 pos_y;

    if (selected_idx < 0) {
        return;
    }

    {
        u8 item_code = 0U;
        const u32 *gp_dir = gEnbGp_State_57;

        EnbDocItemBag_GetAt(&item_code, menu->doc_item_bag_8c0, (u32)selected_idx);
        if ((s32)gp_dir[3] > 0) {
            EnbResourceDirectory_Lookup(&icon_res, (const EnbResourceDirectory *)(uintptr_t)gp_dir[2], (s32)item_code);
        }
    }

    icon_widget = enb_shortcut_get_widget(menu->ptr_arr_c8, 0xC);
    icon_widget->icon_res_70 = icon_res;
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 1);
    EnbMenuWidget_MeasureTextSize(icon_widget, text_size);

    name_widget = enb_shortcut_get_widget(menu->ptr_arr_c8, 0xE);
    pos_x = name_widget->pos_x_0c + (text_size[0] + 0xE);
    pos_y = name_widget->pos_y_10;

    anchor_widget = enb_shortcut_get_widget(menu->ptr_arr_c8, 0xF);
    anchor_widget->pos_x_0c = pos_x;
    anchor_widget->pos_y_10 = pos_y;
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
}

/* 0x00218C70 */
void EnbShortcutMenu_DrawEntries(void *menu_raw, void *pad_input, f32 dt) {
    EnbShortcutMenuState *menu = menu_raw;
    s32 fade_busy = 0;

    if (EnbMenuFade_StepTimer(menu->fade_410, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(menu->panel_4c, gEnbGp_State_111, dt);
        fade_busy = 1;
    }
    if (fade_busy != 0) {
        return;
    }

    if (menu->fade_state_558 == 1) {
        menu->fade_state_558 = 0;
    }
    if (menu->fade_state_558 == 2) {
        if (menu->selected_cmd_8c4 < 0) {
            EnbGhostCamSub_SendCmd(menu, 0xFFF);
        } else {
            u8 item_code = 0U;

            EnbDocItemBag_GetAt(&item_code, menu->doc_item_bag_8c0, (u32)menu->selected_cmd_8c4);
            EnbGhostCamSub_SendCmd(menu, (s32)item_code);
        }
    }

    EnbDebugInput_PollPad(&menu->pad_input_55c, pad_input, dt);
    if ((menu->pad_input_55c.pressed_08 & menu->pad_input_55c.mask_38 & 0x2000U) != 0U) {
        s32 sound_id = 0x12;

        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, sound_id, 1.0f);
        EnbMenuFade_Start(menu->fade_410, menu->panel_4c, 2U);
        EnbTitlePanel_SetSlotsActive(menu->panel_4c, 0U);
        menu->selected_cmd_8c4 = -1;
        return;
    }

    if ((menu->pad_input_55c.pressed_08 & menu->pad_input_55c.mask_38 & 0x4000U) != 0U) {
        s32 sound_id = 0xF;
        EnbShortcutWidgetView **grid_slot_ptr;
        EnbShortcutWidgetView *grid_obj;
        s32 picked;

        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, sound_id, 1.0f);
        grid_slot_ptr = EnbTitleViewport_IndexPtrSlot(menu->slot_arr_1c8, 0);
        grid_obj = *grid_slot_ptr;
        picked = grid_obj->vtable->get_selected_slot(grid_obj);
        if (picked >= 0) {
            EnbMenuFade_Start(menu->fade_410, menu->panel_4c, 2U);
            EnbTitlePanel_SetSlotsActive(menu->panel_4c, 0U);
            menu->selected_cmd_8c4 = picked;
        }
        return;
    }

    EnbShortcutMenu_ConfigureItem(menu);
    EnbTitleViewport_StepUpdate(menu->panel_4c, pad_input, dt);
    {
        const EnbVoiceSceneVtable *vt = menu->vtable_00;

        vt->update_cursor(menu, &menu->grid_cursor_59c);
    }
}

/* 0x00218EB0 */
void EnbShortcutMenu_CleanupRes(void *menu_raw) {
    EnbShortcutMenuState *menu = menu_raw;

    EnbSceneResList_Cleanup(menu->panel_4c);
}

/* 0x00218EC0 */
void EnbShortcutMenu_UpdateItemRes(void *menu_raw, void *grid_raw) {
    EnbShortcutMenuState *menu = menu_raw;
    EnbShortcutWidgetView *grid_obj = grid_raw;
    EnbShortcutRangeView *range_info = grid_obj->vtable->get_range_info(grid_obj);
    s32 show_prev = (range_info->cur_cursor_14 == 0) ? 1 : 0;
    s32 remaining;

    EnbTitleViewport_ApplyAttr(menu->panel_4c, show_prev, 0xA, NULL);

    range_info = grid_obj->vtable->get_range_info(grid_obj);
    remaining = range_info->max_slot_04 - range_info->scroll_10;
    if (range_info->cur_cursor_14 == remaining) {
        EnbTitleViewport_ApplyAttr(menu->panel_4c, 1, 0xB, NULL);
    } else {
        EnbTitleViewport_ApplyAttr(menu->panel_4c, 0, 0xB, NULL);
    }
}

/* 0x00218FA0 */
void EnbShortcutMenu_InitLayout(void *menu_raw, void *grid_raw, s32 dir_flag) {
    EnbShortcutMenuState *menu = menu_raw;
    EnbShortcutGridCursor *grid = grid_raw;
    EnbShortcutRangeView *range_info = grid->vtable->get_range_info(grid);
    s32 target_slot;
    s32 cell_idx = grid->slot_idx_90;
    s32 cell_x = grid->cursor_pos_x_94;
    s32 cell_y = grid->cursor_pos_y_98;
    u8 item_code = 0U;
    EnbShortcutWidgetView *w_pos;
    EnbShortcutWidgetView *w_tex;
    EnbShortcutWidgetView *w_tint;

    if (dir_flag != 0) {
        target_slot = range_info->cur_cursor_14 - 1;
    } else {
        target_slot = range_info->cur_cursor_14 + range_info->scroll_10 + 1;
    }
    (void)target_slot;

    EnbDocItemBag_GetAt(&item_code, menu->doc_item_bag_8c0, (u32)range_info->cur_cursor_14);
    w_pos = enb_shortcut_get_widget(menu->ptr_arr_c8, cell_idx);
    w_pos->pos_x_0c = cell_x;
    w_pos->pos_y_10 = cell_y;

    w_tex = enb_shortcut_get_widget(menu->ptr_arr_c8, cell_idx);
    w_tex->sub_08->tex_ptr_10 = menu->tex_slots_8c8[item_code];

    w_tint = enb_shortcut_get_widget(menu->ptr_arr_c8, cell_idx);
    enb_shortcut_copy_vec3(&w_tint->tint_48, kEnbRoData_Table_912);

    if (dir_flag != 0) {
        EnbListBox_SlidePosX(grid);
    } else {
        EnbListBox_SlideNegX(grid);
    }
}

/* 0x00219160 */
void EnbShortcutMenu_StepUpdate(void *menu_raw) {
    EnbShortcutMenuState *menu = menu_raw;
    u8 scope_tag[16];
    u8 heap_guard[24];
    char path_buf[260];
    s32 bag_count;
    s32 visible_count;
    s32 i;
    s32 y_pos;
    s32 attr_pair[2];
    EnbVec3f cursor_pos;
    s32 text_metrics[4];
    EnbShortcutWidgetView *slot_20;

    EnbMemTracker_TagPtr(scope_tag, (const char *)kEnbRoData_Table_2436);
    EnbHeapScopeGuard_Init((EnbHeapScopeGuard *)heap_guard, 2, 1);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uintptr_t)menu->task_tag_40);
    menu->vm_pushed_28 = 1U;

    {
        const char *res_fmt = (const char *)(uintptr_t)kEnbRoData_Table_915[0];
        const char *res_path = EnbPathStatic_Format(path_buf, 1, res_fmt);

        EnbSceneResList_LoadFromPath(menu->panel_4c, res_path, 100);
    }
    {
        const char *ini_fmt = (const char *)(uintptr_t)kEnbRoData_Table_916[0];
        const char *ini_path = EnbPathStatic_Format(path_buf, 1, ini_fmt);

        EnbDrawViewport_ProjInit(menu->fade_410);
        EnbMenuLayout_LoadIni(menu->fade_410, ini_path);
    }

    EnbMenuFade_Start(menu->fade_410, menu->panel_4c, 1U);
    EnbTitlePanel_SetSlotsActive(menu->panel_4c, 1U);
    EnbDebugTexBank_LoadPagedImages(menu->panel_4c, menu->tex_slots_8c8);

    if (menu->vm_pushed_28 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        menu->vm_pushed_28 = 0U;
    }

    enb_shortcut_copy_vec3(&cursor_pos, kEnbRoData_Table_917);
    EnbTitleWidget_BindStorage(&menu->grid_cursor_59c, menu->grid_cursor_59c.storage_50);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&menu->grid_cursor_59c, 0U, 7);
    EnbTitleWidget_SetPos(&menu->grid_cursor_59c, &cursor_pos);

    menu->grid_cursor_59c.owner_38 = (menu != NULL) ? &menu->vtable_10 : NULL;
    menu->grid_cursor_59c.cell_70 = 0x30;
    menu->grid_cursor_59c.cell_74 = 0x12C;
    menu->grid_cursor_59c.cell_78 = 0x40;
    menu->grid_cursor_59c.cell_7c = 0x38;
    menu->grid_cursor_59c.cell_80 = 0x10;
    menu->grid_cursor_59c.cell_84 = 0;
    menu->grid_cursor_59c.cell_88 = 0x50;
    menu->grid_cursor_59c.cell_8c = 0x38;

    EnbTitlePanel_BindChild(menu->panel_4c, 0, &menu->grid_cursor_59c);
    EnbTitlePanel_SetMode(menu->panel_4c, 0);
    menu->grid_cursor_59c.step_rate_124 = 0.03f;

    bag_count = EnbDocItemBag_GetCount(menu->doc_item_bag_8c0);
    EnbListSlot_InitCellState(&menu->grid_cursor_59c, 7, 2, bag_count);
    visible_count = (bag_count < 7) ? bag_count : 7;

    if (bag_count > 0) {
        menu->grid_cursor_59c.vtable->step_entry(&menu->grid_cursor_59c, NULL);
    }

    for (i = 0; i < 8; i++) {
        EnbRect4i uv_rect;
        EnbShortcutWidgetView *slot_widget;

        uv_rect.x0 = 0;
        uv_rect.y0 = 0;
        uv_rect.x1 = 0x40;
        uv_rect.y1 = 0x38;
        slot_widget = enb_shortcut_get_widget(menu->ptr_arr_c8, i);
        EnbMenuWidget_SetUvRect(slot_widget, &uv_rect);

        slot_widget = enb_shortcut_get_widget(menu->ptr_arr_c8, i);
        enb_shortcut_copy_vec3(&slot_widget->tint_48, gEnbGp_State_41);
    }

    y_pos = 0x30;
    for (i = 0; i < visible_count; i++) {
        EnbShortcutWidgetView *slot_widget;
        u8 item_code = 0U;

        slot_widget = enb_shortcut_get_widget(menu->ptr_arr_c8, i);
        enb_shortcut_copy_vec3(&slot_widget->tint_48, kEnbRoData_Table_912);

        EnbDocItemBag_GetAt(&item_code, menu->doc_item_bag_8c0, (u32)i);
        slot_widget = enb_shortcut_get_widget(menu->ptr_arr_c8, i);
        slot_widget->sub_08->tex_ptr_10 = menu->tex_slots_8c8[item_code];

        attr_pair[0] = y_pos;
        attr_pair[1] = 0x12C;
        EnbTitleViewport_ApplyAttr(menu->panel_4c, 3, i, attr_pair);
        y_pos += 0x50;
    }

    slot_20 = enb_shortcut_get_widget(menu->ptr_arr_c8, 0x14);
    enb_shortcut_copy_vec3(&slot_20->tint_48, gEnbGp_State_41);
    menu->widget_24 = enb_shortcut_get_widget(menu->ptr_arr_c8, 0x14);
    EnbTitlePanel_RegisterWidget(menu->panel_4c, 0, &menu->vtable_14);

    menu->grid_cursor_59c.vtable->step_entry(&menu->grid_cursor_59c, text_metrics);
    menu->scissor_start_6d0.bounds_e8.x0 = text_metrics[0];
    menu->scissor_start_6d0.bounds_e8.y0 = text_metrics[1];
    menu->scissor_start_6d0.bounds_e8.x1 = text_metrics[2];
    menu->scissor_start_6d0.bounds_e8.y1 = text_metrics[3];
    menu->scissor_start_6d0.order_1c = 0x384;
    menu->scissor_end_7c8.order_1c = 0x44C;

    EnbTitleViewport_AttachEntry(menu->panel_4c, 0x15, &menu->scissor_start_6d0);
    EnbTitleViewport_AttachEntry(menu->panel_4c, 0x16, &menu->scissor_end_7c8);

    {
        const EnbVoiceSceneVtable *vt = menu->vtable_00;

        vt->update_cursor(menu, &menu->grid_cursor_59c);
    }

    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0xE, 1.0f);
    EnbListCursor_SetSoundAndPos(&menu->grid_cursor_59c, 0x11, (const EnbVec3f *)kEnbRoData_Table_918);
    EnbShortcutMenu_ConfigureItem(menu);

    EnbHeapScopeGuard_Destroy((EnbHeapScopeGuard *)heap_guard, -1);
    EnbMemTracker_DetachScope(scope_tag, -1);
}

/* 0x002196C0 */
void EnbSceneSlotBase_Cleanup(void *slot_raw) {
    EnbShortcutMenuState *slot = slot_raw;

    if (slot->vm_pushed_28 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        slot->vm_pushed_28 = 0U;
    }
    EnbFileBindHandle_Reset(slot->file_handle_2c);
}

/* 0x00219700 */
void EnbShortcutMenu_Reset(void *menu_raw) {
    EnbShortcutMenuState *menu = menu_raw;
    char path_buf[260];
    const char *path = EnbPathStatic_Format(path_buf, 2, kEnbStr_item_s_bnd);

    EnbFileBindHandle_LoadFromFs(menu->file_handle_2c, path);
}

/* 0x00219740 */
void *EnbShortcutMenu_Construct(void *menu_raw, void *doc_item_bag) {
    EnbShortcutMenuState *menu = menu_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)menu, 0x600AU);
    menu->vtable_10 = gEnbData_Table_426;
    menu->vtable_00 = gEnbData_Table_467;
    menu->vtable_04 = gEnbData_Table_468;
    menu->vtable_10 = gEnbData_Table_469;

    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&menu->vtable_14, -1);
    menu->vtable_14 = gEnbData_Table_480;

    EnbFileMgrHandle_Init(&menu->file_handle_2c[4]);
    {
        u8 *handle_bytes = menu->file_handle_2c;
        u32 vtbl_addr = (u32)(uintptr_t)kEnbSceneLinkCursor_Vtable;

        CRT__memcpy(&handle_bytes[0x04U], &vtbl_addr, sizeof(vtbl_addr));
        CRT__memset(&handle_bytes[0x08U], 0, 9U);
    }
    EnbTaggedTaskDescriptor_Init((EnbTaggedTaskDescriptor *)menu->task_tag_40, (u32)(uintptr_t)&menu->file_handle_2c[4], 1U);
    menu->vm_pushed_28 = 0U;

    EnbGhostWorldRegionNode_Construct(menu->panel_4c);
    {
        const void *tbl_147 = gEnbData_Table_147;

        CRT__memcpy(menu->panel_4c, &tbl_147, 4U);
    }
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)&menu->panel_4c[0x70U]);
    EnbInlineByteStream_Init((EnbInlineByteStream *)menu->slot_arr_1c8);
    EnbGhostRegionTable7c_Construct(menu->fade_410);
    EnbGhostCamAuxRect_Init(&menu->pad_input_55c);
    EnbDrawViewport_Construct(menu->panel_4c);

    EnbMenuGridCursor_Construct(&menu->grid_cursor_59c);
    menu->grid_cursor_59c.vtable = (const void *)gEnbData_Table_428;
    EnbExtraGridCursor_ResetMode(&menu->grid_cursor_59c);

    EnbMenuBox_Construct(&menu->scissor_start_6d0);
    menu->scissor_start_6d0.vtable = gEnbData_Table_366;
    EnbRect4i_Construct(&menu->scissor_start_6d0.bounds_e8);
    EnbMenuBox_ResetRectBounds(&menu->scissor_start_6d0);
    EnbMenuBox_NoOp(&menu->scissor_start_6d0);
    enb_shortcut_copy_vec3(&menu->scissor_start_6d0.tint_48, kEnbRoData_Table_913);
    EnbMenuBox_SetName15(&menu->scissor_start_6d0, kEnbStr_Scissor_Start);
    EnbMenuBox_SetLabelPtr(&menu->scissor_start_6d0, kEnbRoData_Table_2303);

    EnbMenuBox_Construct(&menu->scissor_end_7c8);
    menu->scissor_end_7c8.vtable = gEnbData_Table_366;
    EnbRect4i_Construct(&menu->scissor_end_7c8.bounds_e8);
    EnbMenuBox_ResetRectBounds(&menu->scissor_end_7c8);
    EnbMenuBox_NoOp(&menu->scissor_end_7c8);
    enb_shortcut_copy_vec3(&menu->scissor_end_7c8.tint_48, kEnbRoData_Table_914);
    EnbMenuBox_SetName15(&menu->scissor_end_7c8, kEnbStr_Scissor_End);
    EnbMenuBox_SetLabelPtr(&menu->scissor_end_7c8, kEnbRoData_Table_2303);

    menu->doc_item_bag_8c0 = doc_item_bag;
    return menu;
}

/* 0x00219950 */
const void *EnbShortcutMenu_GetTypeName(void) {
    return kEnbRoData_Table_2433;
}

/* 0x00219960 */
void EnbShortcutMenu_DrawSubBoxThunk(void *menu_sub_raw, void *viewport_raw) {
    EnbShortcutMenu_DrawSubBox((u8 *)menu_sub_raw - 4, viewport_raw);
}

/* 0x00219970 */
void *EnbShortcutMenu_DestroyThunk(void *menu_sub_raw, s16 delete_flag) {
    return EnbMonitorCamScene_Destroy((u8 *)menu_sub_raw - 4, delete_flag);
}

/* 0x00219980 */
void EnbShortcutMenu_UpdateItemResThunk(void *menu_sub_raw, void *grid_raw) {
    EnbShortcutMenu_UpdateItemRes((u8 *)menu_sub_raw - 0x10, grid_raw);
}

/* 0x00219990 */
void EnbShortcutMenu_InitLayoutThunk(void *menu_sub_raw, void *grid_raw, s32 dir_flag) {
    EnbShortcutMenu_InitLayout((u8 *)menu_sub_raw - 0x10, grid_raw, dir_flag);
}

/* 0x002199A0 */
s32 EnbVoiceScene_DispatchGhostCmd(
    void *target,
    void *ptmf_a,
    void *ptmf_b,
    const void *vec3_raw,
    void *extra_arg,
    s32 sig_type,
    void *out_target) {
    EnbVec3f local_vec;

    enb_shortcut_copy_vec3(&local_vec, vec3_raw);
    if (out_target != NULL) {
        EnbVoiceDispatchTarget *out = out_target;

        out->target_00 = target;
        out->pos_04 = local_vec;
        return 1;
    }

    switch (sig_type) {
    case 1:
        CRT____ptmf_scall(target, ptmf_a, ptmf_b);
        return 1;
    case 2:
        return (u8)(uintptr_t)CRT____ptmf_scall(target, ptmf_a, ptmf_b);
    case 3:
        CRT____ptmf_scall(target, ptmf_a, ptmf_b);
        return 1;
    case 4:
        CRT____ptmf_scall(target, extra_arg, ptmf_b);
        return 1;
    case 5:
        return (u8)(uintptr_t)CRT____ptmf_scall(target, extra_arg, ptmf_b);
    default:
        if (kEnbRoData_Table_919[0] != 0U) {
            s32 suppressed = EnbDebug_AssertPrompt(kEnbStr_PS2_Afx_cpp, 0xE4, kEnbStr_UnKnwon_nSig_d_0x_08X, sig_type, sig_type);
            ((u8 *)kEnbRoData_Table_919)[0] = (u8)((suppressed & 0xFF) == 0);
        }
        return 0;
    }
}

/* 0x00219C50 */
s32 EnbGhostActor_OnSpawnOrUpdateFlag(void *actor_raw, s32 flag_mask, s32 flag_value) {
    const void *const *vtable = *(const void *const **)actor_raw;
    s32 (*slot_fn)(void *, s32, s32, s32, s32);

    CRT__memcpy(&slot_fn, &vtable[4], sizeof(slot_fn));
    return slot_fn(actor_raw, 0, (flag_mask & 0xFFFF) << 16, flag_value, 0);
}

/* 0x00219C80 */
const void *EnbGhostFormat_GetNameA(void) {
    return kEnbRoData_Table_2438;
}

/* 0x00219C90 */
const void *EnbGhostVerify_GetName(void) {
    return kEnbRoData_Table_2437;
}

/* 0x00219CA0 */
const void *EnbGhostFormat_GetNameB(void) {
    return kEnbStr_Text_34;
}

/* 0x00219CB0 */
s32 EnbVoiceScene_BeginObjVision(void *voice_raw, void *spawn_entry, void *obj_raw) {
    u8 *voice_bytes = voice_raw;
    u8 *spawn_bytes = spawn_entry;
    const u8 *obj_bytes = obj_raw;
    u8 scope_tag[16];
    s32 stage_major = 0;
    s32 stage_minor = 0;
    s32 area_code = 0;
    s32 label_count;
    s32 i;
    EnbVec4f pos4;
    const char *world_stage;
    const u8 *world_bytes = gEnbWorld_ActiveInstance;

    EnbMemTracker_TagPtr(scope_tag, (const char *)kEnbRoData_Table_2442);
    {
        const u8 *sub_ptr = NULL;

        CRT__memcpy(&sub_ptr, &world_bytes[0x2388U], sizeof(sub_ptr));
        world_stage = (const char *)&sub_ptr[0x4B68U];
    }
    if (SCE__sscanf(world_stage, kEnbStr_m_03d_02d, &stage_minor, &stage_major) == 2) {
        area_code = (stage_major % 100) + (stage_minor * 100);
    }

    voice_bytes[0x2730U] = (u8)(area_code == 0x300D);
    EnbVec4_CopyVec3UnitW((EnbVec4f *)&voice_bytes[0x2710U], (const EnbVec3f *)spawn_entry);

    label_count = EnbVoiceArray_GetCount(&spawn_bytes[0x10U]);
    EnbVoiceScene_AllocSlots(&voice_bytes[0x2720U], label_count);

    label_count = EnbVoiceArray_GetCount(&spawn_bytes[0x10U]);
    for (i = 0; i < label_count; i++) {
        char *dst_lbl = EnbVoiceLabelList_GetEntry(&voice_bytes[0x2720U], i);
        const char *src_lbl = EnbVoiceSpawnList_GetEntry(&spawn_bytes[0x10U], i);

        EnbVoiceScene_CopyLabel(dst_lbl, src_lbl);
    }

    CRT__memcpy(&pos4, &obj_bytes[0x100U], 12U);
    pos4.w = 1.0f;
    CRT__memcpy(&voice_bytes[0x2750U], &pos4, sizeof(pos4));
    EnbMemTracker_DetachScope(scope_tag, -1);
    return 1;
}

/* 0x00219E20 */
char *EnbVoiceScene_CopyLabel(char *dst, const char *src) {
    CRT__strcpy(dst, src);
    return dst;
}

/* 0x00219E50 */
void *EnbVoiceSpawnList_GetEntry(void *list_raw, s32 index) {
    EnbVoiceLabelVector *vec = list_raw;

    return vec->data_00 + (index << 7);
}

/* 0x00219E60 */
void *EnbVoiceLabelList_GetEntry(void *list_raw, s32 index) {
    EnbVoiceLabelVector *vec = list_raw;

    return vec->data_00 + (index << 7);
}

/* 0x00219E70 */
s32 EnbVoiceScene_AllocSlots(void *arr_raw, s32 count) {
    return EnbScene_AllocMonitorArray(arr_raw, count, kEnbStr_TMemory_d_25, count);
}

/* 0x00219E80 */
s32 EnbVoiceArray_GetCount(const void *arr_raw) {
    const EnbVoiceLabelVector *vec = arr_raw;

    return vec->count_04;
}

/* 0x00219E90 */
void EnbVoiceScene_FreeSlots(void *scene_raw) {
    EnbGhostCamView_PushAltPreset(scene_raw);
    EnbGhostCamSub_SendCmd(scene_raw, 0);
}
