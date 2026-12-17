#include "menu/title_sub_scene.h"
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


#define ENB_TITLE_TRANS_FLAG_MASK (1U << 31)

static void enb_title_free_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_373);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_title_ensure_rect_reset(void) {
    if ((s8)gEnbGp_State_110 == 0) {
        EnbDebugRect_Reset(gEnbGp_State_111);
        gEnbGp_State_110 = 1;
    }
}

static void *enb_title_get_widget_or_fallback(void *ptr_array_raw, s32 index) {
    void **slot = EnbPtrArray_IndexU32(ptr_array_raw, index);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(ptr_array_raw, index);
        return *slot;
    }
    return gEnbBss_Buffer_451;
}

static void enb_title_set_widget_pos_from_ro(void *widget_raw, const void *ro_words) {
    EnbTitleWidgetNode *widget = widget_raw;
    const EnbVec3f *src_vec = ro_words;

    widget->pos_48 = *src_vec;
}

static void enb_title_play_ui_sfx(s32 sfx_id) {
    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, sfx_id, 1.0f);
}

static void enb_title_teardown_stay_base(void *obj_raw) {
    u8 *bytes = obj_raw;
    const void **vtable_00 = obj_raw;
    void *sub_vtable_raw = bytes + 0x04;
    const void **vtable_04 = sub_vtable_raw;
    void *stay_node_raw = bytes + 0x60;
    const void **stay_node_vt = stay_node_raw;
    void *stay_entry_raw = bytes + 0x10;
    const void **stay_entry_vt = stay_entry_raw;

    *vtable_00 = kEnbSceneMgrA_BaseVtable;
    *vtable_04 = kEnbSceneMgrA_SubVtable;
    *stay_node_vt = kEnbStayNodeSub_Vtable;
    *stay_node_vt = kEnbStayNodeBase_Vtable;
    *stay_entry_vt = kEnbStayEntrySub_Vtable;
    *stay_entry_vt = kEnbStayEntryBase_Vtable;
    *vtable_00 = kEnbSceneMgrA_Vtable;
    *vtable_04 = kEnbSceneMgrA_ExtVtable;
    EnbSceneMgrA_ShutdownSubsystems(obj_raw, 0);
}

/* 0x001E4230 */
void *EnbTitleSubScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbTitleSubSceneView *scene = self_raw;

    if (scene != NULL) {
        u8 *base_bytes = self_raw;

        scene->vtable = gEnbData_Table_379;
        scene->sub_vtable_04 = gEnbData_Table_380;
        EnbSceneResList_Cleanup(&scene->viewport_vt);

        scene->region_arr_vt = gEnbData_Table_481;
        CRT____destroy_arr(scene->regions, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        scene->cursor_vt = gEnbData_Table_429;
        scene->cursor_vt = kEnbStaySceneSlot_Vtable;
        scene->cursor_vt = &kEnbMiBase_Vtable;

        scene->viewport_vt = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(base_bytes + 0x578, -1);
        EnbGhostRegionStream_Destroy(base_bytes + 0x460, -1);
        EnbGhostRegionEntryAList_Destroy(base_bytes + 0x224, -1);
        EnbGhostZoneNode_Destroy(&scene->viewport_vt, 0);

        enb_title_teardown_stay_base(scene);
        if (delete_flag > 0) {
            enb_title_free_slot0(scene);
        }
    }
    return scene;
}

/* 0x001E4430 */
void EnbTitleSubScene_SyncCursorWidgets(void *scene_raw) {
    EnbTitleSubSceneView *scene = scene_raw;
    void *ptr_arr = scene->ptr_array_230;
    EnbTitleWidgetNode *widget;
    s32 active_sel;
    u32 other_sel;

    active_sel = scene->selected_option;
    widget = enb_title_get_widget_or_fallback(ptr_arr, active_sel + 1);
    enb_title_set_widget_pos_from_ro(widget, kEnbRoData_Table_607);

    other_sel = (scene->selected_option == 0) ? 1U : 0U;
    widget = enb_title_get_widget_or_fallback(ptr_arr, (s32)(other_sel + 1U));
    enb_title_set_widget_pos_from_ro(widget, gEnbGp_State_41);

    {
        const void *pos_sel = kEnbRoData_Table_607;
        const void *pos_def = gEnbGp_State_41;

        widget = enb_title_get_widget_or_fallback(ptr_arr, 3);
        enb_title_set_widget_pos_from_ro(
            widget, (scene->selected_option != 0) ? pos_sel : pos_def);

        widget = enb_title_get_widget_or_fallback(ptr_arr, 4);
        enb_title_set_widget_pos_from_ro(
            widget, (scene->selected_option == 0) ? pos_sel : pos_def);
    }

    widget = enb_title_get_widget_or_fallback(ptr_arr, 6);
    EnbMenuWidget_SetTextId(widget, scene->selected_option + 0x3714);

    widget = enb_title_get_widget_or_fallback(ptr_arr, 5);
    EnbMenuWidget_SetTextId(widget, scene->selected_option + 0x3716);
}

/* 0x001E46B0 */
void EnbTitleSubScene_Draw(void *scene_raw, void *render_ctx) {
    EnbTitleSubSceneView *scene = scene_raw;

    EnbDebugQuad_DrawBox(&scene->viewport_vt, render_ctx, 0);
}

/* 0x001E46C0 */
void EnbTitleSubScene_EnqueueRender(void *scene_raw) {
    EnbTitleSubSceneView *scene = scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3, &scene->sub_vtable_04);
    EnbSceneMgr_DrawStack(scene);
}

/* 0x001E4700 */
void EnbTitleSubScene_Update(void *scene_raw, void *pad_input, f32 dt) {
    EnbTitleSubSceneView *scene = scene_raw;
    u8 *base_bytes = scene_raw;
    void *fade_slot = scene->fade_slot_578;
    u32 *fade_clear_ptr;

    EnbGhostScene_StepCam(scene, pad_input, dt);
    if (scene->pause_state > 0) {
        return;
    }

    if (scene->sub_phase == 1) {
        if (EnbMenuFade_StepTimer(fade_slot, dt) != 0) {
            enb_title_ensure_rect_reset();
            EnbTitleViewport_StepUpdate(&scene->viewport_vt, gEnbGp_State_111, dt);
            return;
        }
    } else if (scene->sub_phase == 2) {
        if (EnbMenuFade_StepTimer(fade_slot, dt) != 0) {
            enb_title_ensure_rect_reset();
            EnbTitleViewport_StepUpdate(&scene->viewport_vt, gEnbGp_State_111, dt);
            return;
        }
        EnbGhostCamSub_SendCmd(scene, 0);
    } else {
        u32 pressed;
        u32 held;
        u32 masked_pressed;
        u32 masked_held;

        EnbDebugInput_PollPad(&scene->pad_6c4, pad_input, dt);
        pressed = scene->pad_6c4.pressed_buttons;
        held = scene->pad_6c4.held_buttons;
        masked_pressed = pressed & scene->pad_6c4.active_mask;
        if ((masked_pressed & 0x2000U) != 0U) {
            enb_title_play_ui_sfx(0x12);
            scene->selected_option = 0;
            EnbGhostCamSub_SendCmd(scene, 0);
            return;
        }
        if ((masked_pressed & 0x4000U) != 0U) {
            enb_title_play_ui_sfx(0x0F);
            EnbGhostCamSub_SendCmd(scene, 1);
            return;
        }
        masked_held = held & scene->pad_6c4.active_mask;
        if ((masked_held & 0x10U) != 0U || (masked_held & 0x40U) != 0U) {
            s32 delta = ((masked_held & 0x10U) != 0U) ? -1 : 1;
            s32 next_sel = scene->selected_option + delta;

            if (next_sel < 0) {
                next_sel = 0;
            } else if (next_sel >= 2) {
                next_sel = 1;
            }
            if (next_sel != scene->selected_option) {
                enb_title_play_ui_sfx(0x11);
                scene->selected_option = next_sel;
                EnbTitleSubScene_SyncCursorWidgets(scene);
            }
        }
        EnbTitleViewport_StepUpdate(&scene->viewport_vt, pad_input, dt);
    }

    {
        void *clear_raw = base_bytes + 0x578 + 0x148;
        fade_clear_ptr = clear_raw;
        *fade_clear_ptr = 0U;
    }
}

/* 0x001E49E0 */
void EnbTitleSubScene_ClearViewport(void *scene_raw) {
    EnbTitleSubSceneView *scene = scene_raw;

    EnbSceneResList_Cleanup(&scene->viewport_vt);
}

/* 0x001E49F0 */
void EnbTitleSubScene_OnExit(void *scene_raw) {
    EnbTitleSubSceneView *scene = scene_raw;

    EnbGhostScene_ClearAndReset(scene);
    EnbSceneResList_Cleanup(&scene->viewport_vt);
}

/* 0x001E4A20 */
void EnbTitleSubScene_OnEnter(void *scene_raw) {
    EnbTitleSubSceneView *scene = scene_raw;
    s32 scope_token;
    char path_buf[0x10C];
    u8 *flag_ref;
    const char *cfg_path;
    const void *ro_path_word = kEnbRoData_Table_611;
    const u32 *path_word_ptr = ro_path_word;

    const void *ro_tag_raw = kEnbRoData_Table_2271;
    const char *tag_fmt = ro_tag_raw;

    EnbMemTracker_TagPtr(&scope_token, tag_fmt);
    EnbSceneMgrA_InitSubChannels(scene);
    flag_ref = scene->owner_flag_ref;
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)(flag_ref + 0x18));
    *flag_ref = 1U;
    cfg_path = EnbPathStatic_Format(path_buf, 1, (const char *)(uptr)(*path_word_ptr));
    EnbSceneResList_LoadFromPath(&scene->viewport_vt, cfg_path, 0);
    flag_ref = scene->owner_flag_ref;
    if (*flag_ref != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        *flag_ref = 0U;
    }
    EnbTitleSubScene_SyncCursorWidgets(scene);
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001E4AD0 */
void *EnbTitleSubScene_Construct(void *scene_raw, void *owner_flag_ref) {
    EnbTitleSubSceneView *scene = scene_raw;
    u8 *base_bytes = scene_raw;
    u32 idx;

    EnbRenderChainBinding_Init(scene_raw, 0x6024U);
    scene->vtable = kEnbSceneMgrA_Vtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    scene->vtable = kEnbSceneMgrA_BaseVtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_SubVtable;

    scene->stay_entry_vt = kEnbStayEntryBase_Vtable;
    scene->stay_entry_buf = scene->stay_inline_buf;
    scene->pause_state = 0;
    scene->stay_entry_cap = 8U;
    scene->stay_entry_vt = kEnbStayEntrySub_Vtable;
    for (idx = 0U; idx < 16U; idx++) {
        scene->stay_inline_buf[idx] = 0U;
    }

    scene->stay_node_vt = kEnbStayNodeBase_Vtable;
    {
        void *node_buf = scene->stay_node_body;
        u32 *node_words = node_buf;
        node_words[0] = (u32)(uptr)(base_bytes + 0x70);
        node_words[1] = 0U;
        node_words[2] = 0x10U;
    }
    scene->stay_node_vt = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(scene);

    scene->vtable = gEnbData_Table_379;
    scene->sub_vtable_04 = gEnbData_Table_380;
    scene->owner_flag_ref = owner_flag_ref;

    EnbGhostWorldRegionNode_Construct(&scene->viewport_vt);
    scene->viewport_vt = gEnbData_Table_147;
    {
        void *chan_raw = base_bytes + 0x1B4 + 0x70;
        void *stream_raw = base_bytes + 0x1B4 + 0x2AC;
        EnbChannelDescriptor_Init(chan_raw);
        EnbInlineByteStream_Init(stream_raw);
    }
    EnbGhostRegionTable7c_Construct(base_bytes + 0x1B4 + 0x3C4);
    EnbGhostCamAuxRect_Init(base_bytes + 0x1B4 + 0x510);
    EnbDrawViewport_Construct(&scene->viewport_vt);

    scene->cursor_vt = &kEnbMiBase_Vtable;
    scene->cursor_vt = kEnbStaySceneSlot_Vtable;
    scene->cursor_col_val = 0U;
    scene->cursor_vt = gEnbData_Table_429;
    scene->cursor_row_val = 0U;
    scene->cursor_max_val = 0U;
    scene->cursor_min_val = 0U;
    scene->cursor_active_flag = 0U;
    scene->cursor_clamp_fn = EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&scene->cursor_vt);

    scene->region_arr_vt = gEnbData_Table_381;
    scene->region_arr_vt = gEnbData_Table_481;
    CRT____construct_array(scene->regions, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);
    scene->selected_option = 0;
    return scene;
}

/* 0x001E4CB0 */
void *EnbTitleRegionSlot_ResetVtables(void *slot_raw) {
    const void **slot_vt = slot_raw;

    *slot_vt = &kEnbMiBase_Vtable;
    *slot_vt = kEnbMonitorCamSceneBase_Vtable;
    *slot_vt = kEnbMonitorCamScene_Vtable;
    return slot_raw;
}

/* 0x001E4CE0 */
s32 EnbMath_ClampS32Range(s32 min_val, s32 val, s32 max_val) {
    if (val < min_val) {
        return min_val;
    }
    if (max_val < val) {
        return max_val;
    }
    return val;
}

/* 0x001E4D10 */
void EnbTitleMenu_EnterOptionSub(void *menu_raw) {
    EnbTitleMenuObj *menu = menu_raw;

    menu->selected_action_11a4 = 4;
    menu->sub_action_11a8 = *menu->mode_ptr_11a0;
    EnbGhostScene_ClearAndReset(menu);
    EnbGhostCamSub_SendCmd(menu, 2);
}

/* 0x001E4D50 */
void EnbTitleMenu_SetupWidgets(void *menu_raw) {
    EnbTitleMenuObj *menu = menu_raw;
    void *ptr_arr = menu->panel_ptr_arr_34c;
    s32 slot_id;

    EnbGhostScene_ClearAndReset(menu);
    for (slot_id = 0xA; slot_id <= 0xE; slot_id++) {
        void *widget = enb_title_get_widget_or_fallback(ptr_arr, slot_id);
        EnbMenuWidget_ResetAppearance(widget);
    }
    EnbMenuFade_Start(menu->fade_ctrl_694, &menu->panel_vt_2d0, ENB_TITLE_TRANS_FLAG_MASK | 1U);
    EnbTitlePanel_SetSlotsActive(&menu->panel_vt_2d0, 1U);
    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
    EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, 3, 1);
}

/* 0x001E4EE0 */
void EnbTitleMenu_Draw(void *menu_raw, void *render_ctx) {
    EnbTitleMenuObj *menu = menu_raw;

    EnbDebugQuad_DrawBox(&menu->panel_vt_2d0, render_ctx, 0);
}

/* 0x001E4EF0 */
void EnbTitleMenu_EnqueueRender(void *menu_raw) {
    EnbTitleMenuObj *menu = menu_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3, &menu->sub_vtable_04);
    EnbSceneMgr_DrawStack(menu);
}

/* 0x001E4F30 */
void EnbTitleMenu_Update(void *menu_raw, void *pad_input, f32 dt) {
    EnbTitleMenuObj *menu = menu_raw;
    void *fade_slot = menu->fade_ctrl_694;
    u32 phase_val;

    EnbGhostScene_StepCam(menu, pad_input, dt);
    if (menu->pause_state > 0) {
        return;
    }

    EnbDebugInput_PollPad(&menu->pad_7e0, pad_input, dt);
    phase_val = (u32)menu->menu_phase_7dc;

    if (phase_val == 0U) {
        if (menu->idle_timer_820 > 60.0f) {
            EnbGhostCamSub_SendCmd(menu, 1);
            return;
        }
        if ((menu->pad_7e0.pressed_buttons & menu->pad_7e0.active_mask) != 0U) {
            menu->idle_timer_820 = 0.0f;
        } else {
            menu->idle_timer_820 += dt;
        }

        if (menu->panel_mode_68c == 0) {
            u32 start_hit = ((menu->pad_7e0.pressed_buttons & menu->pad_7e0.active_mask) & 0x8U);
            if (start_hit != 0U) {
                enb_title_play_ui_sfx(0x15);
                {
                    void *widget_raw = &menu->widget_vt_1d4;
                    void *list_raw = &menu->list_vt_244;
                    EnbTitleSlotHost *widget_host = widget_raw;
                    EnbTitleSlotHost *list_host = list_raw;
                    widget_host->vtable->cleanup_slot(widget_host, -1);
                    list_host->vtable->cleanup_slot(list_host, -1);
                }
                menu->enter_mode_11ac = 0U;
                EnbMenuFade_Start(fade_slot, &menu->panel_vt_2d0, ENB_TITLE_TRANS_FLAG_MASK);
                EnbTitlePanel_SetSlotsActive(&menu->panel_vt_2d0, 1U);
                return;
            }
        } else {
            u32 open_hit = ((menu->pad_7e0.pressed_buttons & menu->pad_7e0.active_mask) & 0x4008U);
            menu->auto_demo_flag_828 = 1U;
            if (open_hit != 0U) {
                enb_title_play_ui_sfx(0x0F);
                EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 1.0f);
                EnbMenuFade_Start(fade_slot, &menu->panel_vt_2d0, 2U);
                EnbTitlePanel_SetSlotsActive(&menu->panel_vt_2d0, 0U);
                return;
            }
        }
        EnbTitleViewport_StepUpdate(&menu->panel_vt_2d0, &menu->pad_7e0, dt);
        menu->menu_phase_7dc = 0;
        return;
    }

    if (phase_val == ENB_TITLE_TRANS_FLAG_MASK) {
        if (EnbMenuFade_StepTimer(fade_slot, dt) != 0) {
            enb_title_ensure_rect_reset();
            EnbTitleViewport_StepUpdate(&menu->panel_vt_2d0, gEnbGp_State_111, dt);
            return;
        }
        {
            void *widget = enb_title_get_widget_or_fallback(menu->panel_ptr_arr_34c, 0xD);
            enb_title_set_widget_pos_from_ro(widget, gEnbGp_State_41);
            EnbTitlePanel_SetMode(&menu->panel_vt_2d0, 1);
            menu->cursor_col_2b8 = *menu->mode_ptr_11a0;
            menu->cursor_row_2bc = 0;
            EnbTitleCursor_SelectCell(&menu->cursor_2b4, menu->cursor_col_2b8, menu->cursor_row_2bc);
            if (menu->selected_menu_2c8 != menu->list_cached_24c) {
                menu->list_cached_24c = menu->selected_menu_2c8;
                menu->list_dirty_258 = 1U;
            }
        }
        EnbTitleViewport_StepUpdate(&menu->panel_vt_2d0, &menu->pad_7e0, dt);
        menu->menu_phase_7dc = 0;
        return;
    }

    if (phase_val == 2U) {
        s32 sel;

        if (EnbMenuFade_StepTimer(fade_slot, dt) != 0) {
            enb_title_ensure_rect_reset();
            EnbTitleViewport_StepUpdate(&menu->panel_vt_2d0, gEnbGp_State_111, dt);
            return;
        }
        sel = menu->selected_menu_2c8;
        if (sel == 0) {
            EnbDocument_ResetState(menu->doc_ptr_924);
            *menu->mode_ptr_11a0 = sel;
            EnbGhostCamSub_SendCmd(menu, 0);
        } else if (sel == 1 || sel == 2) {
            menu->selected_action_11a4 = sel;
            *menu->mode_ptr_11a0 = sel;
            EnbGhostCamSub_SendCmd(menu, 2);
        } else if (sel == 4) {
            void *sub_raw = menu->sub_scene_928;
            *menu->mode_ptr_11a0 = sel;
            EnbSceneMgrA_InitSubsystems(menu_raw, sub_raw, 0);
        }
    }

    EnbTitleViewport_StepUpdate(&menu->panel_vt_2d0, &menu->pad_7e0, dt);
    menu->menu_phase_7dc = 0;
}

/* 0x001E5370 */
void EnbTitleMenu_OnExit(void *menu_raw) {
    EnbTitleMenuObj *menu = menu_raw;

    EnbGhostScene_ClearAndReset(menu);
    EnbSceneResList_Cleanup(&menu->panel_vt_2d0);
    if (menu->stack_vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        menu->stack_vm_pushed = 0U;
    }
    EnbFileBindHandle_Reset(menu->bind_handle_1b4);
}

/* 0x001E53C0 */
void EnbTitleMenu_OnEnter(void *menu_raw) {
    EnbTitleMenuObj *menu = menu_raw;
    s32 scope_token;
    char path_buf_30[0x110];
    char path_buf_250[0x110];
    char path_buf_140[0x110];
    const void *tag_raw = kEnbRoData_Table_2272;
    const char *tag_fmt = tag_raw;
    const void *pos_raw = gEnbGp_State_41;
    const EnbVec3f *default_pos = pos_raw;
    EnbVec3f widget_pos;
    void *panel_raw = &menu->panel_vt_2d0;
    const char *formatted;
    s32 slot_id;

    EnbMemTracker_TagPtr(&scope_token, tag_fmt);
    EnbSceneMgrA_InitSubChannels(menu);
    menu->idle_timer_820 = 0.0f;

    formatted = EnbPathStatic_Format(path_buf_30, 2, (const char *)(uptr)kEnbRoData_Table_610[0]);
    EnbFileBindHandle_LoadFromFs(menu->bind_handle_1b4, formatted);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)menu->bind_slot_1c8);
    menu->stack_vm_pushed = 1U;

    formatted = EnbPathStatic_Format(path_buf_250, 1, (const char *)(uptr)kEnbRoData_Table_608[0]);
    EnbSceneResList_LoadFromPath(panel_raw, formatted, 0);

    formatted = EnbPathStatic_Format(path_buf_140, 1, (const char *)(uptr)kEnbRoData_Table_609[0]);
    EnbDrawViewport_ProjInit(menu->fade_ctrl_694);
    EnbMenuLayout_LoadIni(menu->fade_ctrl_694, formatted);

    if (menu->stack_vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        menu->stack_vm_pushed = 0U;
    }

    widget_pos = *default_pos;
    EnbTitleWidget_BindStorage(&menu->widget_vt_1d4, menu->widget_storage_224);
    EnbStreamTransferWindow_BindTarget((void *)&menu->widget_vt_1d4, 0xDU, 1);
    EnbTitleWidget_SetPos(&menu->widget_vt_1d4, &widget_pos);
    EnbTitlePanel_BindChild(panel_raw, 0, &menu->widget_vt_1d4);
    menu->widget_clear_20c = 0U;

    EnbTitlePanel_SetupCursor(&menu->list_vt_244, 0xA, 3, kEnbRoData_Table_612, 3, 1, 0);
    EnbTitlePanel_BindChild(panel_raw, 1, &menu->list_vt_244);

    if (menu->enter_mode_11ac != 0U) {
        void *widget_raw = &menu->widget_vt_1d4;
        void *list_raw = &menu->list_vt_244;
        EnbTitleSlotHost *widget_host = widget_raw;
        EnbTitleSlotHost *list_host = list_raw;

        widget_host->vtable->cleanup_slot(widget_host, 0);
        list_host->vtable->cleanup_slot(list_host, -1);
        EnbTitlePanel_SetMode(panel_raw, 0);
        EnbMenuFade_Start(menu->fade_ctrl_694, panel_raw, 1U);
        EnbTitlePanel_SetSlotsActive(panel_raw, 1U);
    } else {
        void *widget_raw = &menu->widget_vt_1d4;
        EnbTitleSlotHost *widget_host = widget_raw;
        s32 mode_val;
        void *widget_d;

        widget_host->vtable->cleanup_slot(widget_host, -1);
        mode_val = *menu->mode_ptr_11a0;
        menu->cursor_col_2b8 = mode_val % 3;
        menu->cursor_row_2bc = mode_val / 3;
        EnbTitleCursor_SelectCell(&menu->cursor_2b4, menu->cursor_col_2b8, menu->cursor_row_2bc);
        if (menu->selected_menu_2c8 != menu->list_cached_24c) {
            menu->list_cached_24c = menu->selected_menu_2c8;
            menu->list_dirty_258 = 1U;
        }
        EnbTitlePanel_SetMode(panel_raw, 1);
        for (slot_id = 0xA; slot_id <= 0xE; slot_id++) {
            void *w = enb_title_get_widget_or_fallback(menu->panel_ptr_arr_34c, slot_id);
            EnbMenuWidget_ResetAppearance(w);
        }
        widget_d = enb_title_get_widget_or_fallback(menu->panel_ptr_arr_34c, 0xD);
        enb_title_set_widget_pos_from_ro(widget_d, gEnbGp_State_41);
        EnbMenuFade_Start(menu->fade_ctrl_694, panel_raw, ENB_TITLE_TRANS_FLAG_MASK | 2U);
        EnbTitlePanel_SetSlotsActive(panel_raw, 1U);
    }

    EnbTitleSaveSlot_InitList(&menu->region_arr_vt_824);
    EnbTitlePanel_RegisterWidget(panel_raw, 0, &menu->region_arr_vt_824);
    if (menu->enter_mode_11ac == 0U && *menu->mode_ptr_11a0 == 4) {
        void *sub_raw = menu->sub_scene_928;
        EnbSceneMgrA_InitSubsystems(menu_raw, sub_raw, 0);
    } else {
        EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
        EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, 3, 1);
    }
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001E5840 */
void *EnbTitleMenu_Construct(void *menu_raw, void *doc_ptr, void *mode_ptr) {
    EnbTitleMenuObj *menu = menu_raw;
    u8 *base_bytes = menu_raw;
    u32 idx;

    EnbRenderChainBinding_Init(menu_raw, 0x6004U);
    menu->vtable = kEnbSceneMgrA_Vtable;
    menu->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    menu->vtable = kEnbSceneMgrA_BaseVtable;
    menu->sub_vtable_04 = kEnbSceneMgrA_SubVtable;

    menu->stay_entry_vt = kEnbStayEntryBase_Vtable;
    menu->stay_entry_buf = menu->stay_inline_buf;
    menu->pause_state = 0;
    menu->stay_entry_cap = 8U;
    menu->stay_entry_vt = kEnbStayEntrySub_Vtable;
    for (idx = 0U; idx < 16U; idx++) {
        menu->stay_inline_buf[idx] = 0U;
    }

    menu->stay_node_vt = kEnbStayNodeBase_Vtable;
    menu->stay_node_buf = menu->stay_node_body;
    menu->stay_node_count = 0U;
    menu->stay_node_cap = 0x10U;
    menu->stay_node_vt = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(menu);

    menu->vtable = gEnbData_Table_382;
    menu->sub_vtable_04 = gEnbData_Table_383;
    EnbFileMgrHandle_Init(menu->bind_handle_1b4);
    {
        void *bind_raw = menu->bind_handle_1b4;
        u32 *bind_words = bind_raw;
        bind_words[1] = (u32)(uptr)kEnbSceneLinkCursor_Vtable;
        bind_words[2] = 0U;
        bind_words[3] = 0U;
        bind_words[4] = 0U;
        EnbTaggedTaskDescriptor_Init((void *)menu->bind_slot_1c8, (u32)(uptr)menu->bind_handle_1b4, 1U);
        menu->bind_handle_1b4[0x10] = 0U;
    }
    menu->stack_vm_pushed = 0U;

    menu->widget_vt_1d4 = &kEnbMiBase_Vtable;
    menu->widget_vt_1d4 = kEnbStaySceneSlot_Vtable;
    menu->widget_vt_1d4 = gEnbData_Table_429;
    menu->widget_words_1d8[0] = 0U;
    menu->widget_words_1d8[1] = 0U;
    menu->widget_words_1d8[2] = 0U;
    menu->widget_words_1d8[3] = 0U;
    menu->widget_byte_1e8 = 0U;
    menu->widget_clamp_fn = EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&menu->widget_vt_1d4);

    EnbTitleListSlot_Construct(&menu->list_vt_244);

    EnbGhostWorldRegionNode_Construct(&menu->panel_vt_2d0);
    menu->panel_vt_2d0 = gEnbData_Table_147;
    EnbChannelDescriptor_Init((void *)(base_bytes + 0x2D0 + 0x70));
    EnbInlineByteStream_Init((void *)(base_bytes + 0x2D0 + 0x2AC));
    EnbGhostRegionTable7c_Construct((void *)(base_bytes + 0x2D0 + 0x3C4));
    EnbGhostCamAuxRect_Init((void *)(base_bytes + 0x2D0 + 0x510));
    EnbDrawViewport_Construct(&menu->panel_vt_2d0);

    menu->region_arr_vt_824 = gEnbData_Table_381;
    menu->region_arr_vt_824 = gEnbData_Table_481;
    CRT____construct_array(menu->regions, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);

    EnbTitleSubScene_Construct(&menu->sub_scene_928, &menu->stack_vm_pushed);
    menu->doc_ptr_924 = doc_ptr;
    menu->mode_ptr_11a0 = mode_ptr;
    menu->idle_timer_820 = 0.0f;
    return menu;
}

/* 0x001E5A90 */
void *EnbTitleStaySlot_Destroy(void *self_raw, s16 delete_flag) {
    const void **slot_vt = self_raw;

    if (slot_vt != NULL) {
        *slot_vt = gEnbData_Table_424;
        *slot_vt = gEnbData_Table_429;
        *slot_vt = kEnbStaySceneSlot_Vtable;
        *slot_vt = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_title_free_slot0(self_raw);
        }
    }
    return self_raw;
}
