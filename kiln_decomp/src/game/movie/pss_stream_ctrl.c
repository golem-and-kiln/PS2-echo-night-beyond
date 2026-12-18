#include "movie/pss_stream_ctrl.h"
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

extern void EnbMemCardManager_UnregisterListener(void *mc_mgr_raw, void *listener_raw);
extern void EnbMemCardManager_RegisterListener(void *mc_mgr_raw, void *listener_raw);
extern void *EnbMemCardManager_GetSlotInfo(void *mc_mgr_raw, s32 port);
extern s32 EnbMemCardManager_StartLoad(void *mc_mgr_raw, s32 port, s32 slot_idx, void *doc_raw);
extern s32 EnbMemCardManager_StartSave(void *mc_mgr_raw, s32 port, s32 slot_idx, void *doc_raw, void *slot_list_raw);

static EnbPssSlotWidget *enb_pss_get_widget(void *ptr_array_raw, s32 slot_idx) {
    void **slot = EnbPtrArray_IndexU32(ptr_array_raw, slot_idx);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(ptr_array_raw, slot_idx);
        return *slot;
    }
    return (EnbPssSlotWidget *)gEnbBss_Buffer_451;
}

static const char *enb_pss_read_rodata_str_ptr(const void *slot_raw) {
    u32 raw_addr = 0U;

    CRT__memcpy(&raw_addr, slot_raw, sizeof(raw_addr));
    return (const char *)(uintptr_t)raw_addr;
}

static void enb_pss_copy_ptmf(EnbPtmf *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

static void enb_pss_copy_vec3(EnbVec3f *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

static f32 enb_pss_bits_to_f32(u32 bits) {
    f32 val = 0.0f;

    CRT__memcpy(&val, &bits, sizeof(val));
    return val;
}

static void enb_pss_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_764);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_pss_update_slot_label(EnbPssStreamCtrlState *ctrl, s32 slot_idx, const EnbDocSaveSlotEntry *entry) {
    EnbPssSlotWidget *widget = enb_pss_get_widget(ctrl->viewport.ptr_array, 0xA + slot_idx);

    if (entry->status == 1U) {
        const void *area_name = NULL;

        if ((s32)gEnbScene_ActiveDataLoader->loader_buf_970.size > 0) {
            EnbResourceDirectory_Lookup(
                &area_name,
                (const EnbResourceDirectory *)gEnbScene_ActiveDataLoader->loader_buf_970.data,
                entry->map_id);
        }
        widget->text_or_str = (void *)(uintptr_t)area_name;
    } else {
        EnbMenuWidget_SetTextId(widget, 0x36BA);
    }
}

/* 0x00254E60 */
void *EnbPssStreamCtrl_DestroyBase(void *ctrl_raw, s16 delete_flag) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl != NULL) {
        ctrl->vtable = (const EnbPssStreamVtable *)(const void *)gEnbData_Table_574;
        ctrl->sub_vtable = gEnbData_Table_575;
        ctrl->vtable = (const EnbPssStreamVtable *)(const void *)gEnbData_Table_578;
        ctrl->sub_vtable = gEnbData_Table_579;

        EnbPssStreamCtrl_ReleaseResources(ctrl);
        EnbArchiveFileHandle_Destroy(&ctrl->area_buf_vtable, -1);
        EnbStaySceneSlotList_Destroy(&ctrl->save_slot_vtable, -1);
        EnbTitleSceneMgr_DestroyMain(ctrl->title_mgr, -1);
        EnbSceneVmdGroup_Destroy(&ctrl->cursor, -1);
        EnbGhostWorldRegionNode_Destroy(&ctrl->viewport, -1);
        EnbSceneMgrA_Destroy(ctrl, 0);

        if (delete_flag > 0) {
            enb_pss_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ctrl);
        }
    }
    return ctrl;
}

/* 0x00254F80 */
s32 EnbPssStreamCtrl_GetMaxSlotCount(void *ctrl_raw) {
    (void)ctrl_raw;
    return 8;
}

/* 0x00254F90 */
void *EnbPssStreamCtrl_GetSlotEntry(void *ctrl_raw, s32 slot_idx) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    return EnbDocSaveWork60_At(ctrl->slot_list_buf + 0x24, slot_idx);
}

/* 0x00254FA0 */
void *EnbPssStreamCtrl_InvokeDrawSlot(void *ctrl_raw, s32 slot_idx) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    return ctrl->vtable->get_slot_entry(ctrl, slot_idx);
}

/* 0x00254FB0 */
void EnbPssStreamCtrl_Noop(void *ctrl_raw) {
    (void)ctrl_raw;
}

/* 0x00254FC0 */
void EnbPssStreamCtrl_RequestExitIfModeA(void *ctrl_raw, s32 mode) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl->operation_mode == mode) {
        ctrl->leave_requested = 1U;
        ctrl->next_scene_mode = 1;
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1242);
    }
}

/* 0x00255000 */
void EnbPssStreamCtrl_RequestExitIfModeB(void *ctrl_raw, s32 mode) {
    EnbPssStreamCtrl_RequestExitIfModeA(ctrl_raw, mode);
}

/* 0x00255040 */
void EnbPssStreamCtrl_BeginFadeOut(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl->scene_state <= 0) {
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1320);
        EnbMenuFade_Start(ctrl->viewport.fade_ctrl, &ctrl->viewport, 2U);
        EnbTitlePanel_SetSlotsActive(&ctrl->viewport, 0U);
    }
}

/* 0x002550B0 */
void EnbPssStreamCtrl_ReleaseResources(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    EnbSceneResList_Cleanup(&ctrl->viewport);
    EnbSceneResHeader_ResetBuf(&ctrl->area_buf_vtable);
    EnbMemCardManager_UnregisterListener(gEnbGp_State_69, ctrl->title_mgr);
    EnbMemCardManager_UnregisterListener(gEnbGp_State_69, ctrl);
}

/* 0x00255100 */
void EnbPssStreamCtrl_DrawViewport(void *ctrl_raw, void *render_ctx) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    EnbDebugQuad_DrawBox(&ctrl->viewport, render_ctx, 0);
}

/* 0x00255110 */
void EnbPssStreamCtrl_EnqueueRender(void *ctrl_raw) {
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (u8 *)ctrl_raw + 4);
    EnbSceneMgr_DrawStack(ctrl_raw);
}

/* 0x00255150 */
void EnbPssStreamCtrl_OnExit(void *ctrl_raw) {
    EnbGhostScene_ClearAndReset(ctrl_raw);
    EnbPssStreamCtrl_ReleaseResources(ctrl_raw);
}

/* 0x002551B0 */
void EnbPssStreamCtrl_EnterReturnMode(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    EnbGhostCamView_PushAltPreset(ctrl);
    ctrl->leave_requested = 1U;
    ctrl->next_scene_mode = 0xD;
    enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1242);
}

/* 0x00255210 */
void EnbPssStreamCtrl_RefreshOrSelectSlot(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    s32 slot_count;
    s32 i;

    EnbGhostCamView_PushAltPreset(ctrl);
    if (ctrl->pending_refresh != 0U) {
        ctrl->leave_requested = 1U;
        ctrl->next_scene_mode = 1;
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1242);
        ctrl->pending_refresh = 0U;
        return;
    }

    ctrl->leave_requested = 0U;
    ctrl->next_scene_mode = 0x10;
    enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1241);

    slot_count = ctrl->vtable->get_slot_count(ctrl);
    for (i = 0; i < slot_count; i++) {
        const EnbDocSaveSlotEntry *entry = ctrl->vtable->get_slot_entry(ctrl, i);

        enb_pss_update_slot_label(ctrl, i, entry);
    }
    EnbPssStreamCtrl_UpdateSlotPreview(ctrl);
}

/* 0x002553E0 */
const void *EnbPssStreamCtrl_GetDefaultSlotEntry(void *ctrl_raw) {
    static EnbDocSaveSlotEntry default_entry;

    (void)ctrl_raw;
    default_entry.play_time = 0.0f;
    CRT__strncpy(default_entry.label.text, kEnbStr_Empty, 0x1F);
    *((u8 *)Crt_InternalHelper_091(default_entry.label.text, 0x1F)) = 0U;
    EnbDocSaveSlotEntry_Reset(&default_entry);
    return &default_entry;
}

/* 0x00255450 */
s32 EnbPssStreamCtrl_GetInvalidIndex(void *ctrl_raw) {
    (void)ctrl_raw;
    return -1;
}

/* 0x00255460 */
void EnbPssStreamCtrl_StepConfirmAction(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl->scene_state > 0) {
        return;
    }
    if (ctrl->leave_requested != 0U) {
        EnbGhostCamSub_SendCmd(ctrl, 5);
        return;
    }
    enb_pss_copy_vec3(&enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2B)->tint_or_mode, kEnbRoData_Table_1239);
    enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1319);
}

/* 0x00255530 */
void EnbPssStreamCtrl_StepTransition(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl->scene_state <= 0) {
        EnbTitleSceneMgr_OpenChapterSelect(ctrl->title_mgr, ctrl->next_scene_mode, ctrl->operation_mode);
        EnbTitleSceneMgr_StartSceneTransition(ctrl->title_mgr);
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1318);
    }
}

/* 0x00255590 */
void EnbPssStreamCtrl_EnterOverwriteConfirm(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    EnbGhostCamView_PushAltPreset(ctrl);
    ctrl->leave_requested = 1U;
    ctrl->next_scene_mode = 5;
    enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1242);
}

/* 0x002555F0 */
void EnbPssStreamCtrl_CancelToParent(void *ctrl_raw) {
    EnbGhostCamView_PushAltPreset(ctrl_raw);
    EnbGhostCamSub_SendCmd(ctrl_raw, 8);
}

/* 0x00255620 */
void EnbPssStreamCtrl_StepSaveWait(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl->scene_state > 0) {
        const EnbPssMemcardStatus *mc = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, ctrl->operation_mode);

        if (mc->status_code != 2) {
            ctrl->pending_refresh = 1U;
        }
    } else {
        enb_pss_copy_vec3(&enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2B)->tint_or_mode, kEnbRoData_Table_1239);
    }
}

/* 0x002556F0 */
void EnbPssStreamCtrl_StartSaveWrite(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (EnbMemCardManager_StartSave(
            gEnbGp_State_69,
            ctrl->operation_mode,
            ctrl->cursor.selected_slot,
            ctrl->slot_mgr,
            ctrl->slot_list_buf) != 0U) {
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1317);
    }
}

/* 0x00255760 */
void EnbPssStreamCtrl_StepLoadWait(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl->scene_state > 0) {
        const EnbPssMemcardStatus *mc = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, ctrl->operation_mode);

        if (mc->status_code != 2) {
            ctrl->pending_refresh = 1U;
        }
    }
}

/* 0x002557E0 */
void EnbPssStreamCtrl_StartSlotLoad(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    s32 occupied = 0;
    s32 target_idx = -1;
    s32 i;

    for (i = 0; i < 8; i++) {
        const EnbDocSaveSlotEntry *entry = EnbDocSaveWork60_At(ctrl->slot_list_buf + 0x24, i);

        if (entry->status == 1U || entry->status == 2U) {
            if (ctrl->cursor.selected_slot == occupied) {
                target_idx = i;
                break;
            }
            occupied++;
        }
    }

    if (EnbMemCardManager_StartLoad(gEnbGp_State_69, ctrl->operation_mode, target_idx, ctrl->slot_mgr) != 0U) {
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1316);
    }
}

/* 0x002558E0 */
void EnbPssStreamCtrl_OnConfirmSave(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    const EnbPssMemcardStatus *mc = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, ctrl->operation_mode);

    if (mc->status_code == 2) {
        EnbTitleSceneMgr_OpenChapterSelect(ctrl->title_mgr, 0xC, ctrl->operation_mode);
        EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)ctrl, (EnbSceneController *)ctrl->title_mgr, 0);
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1315);
    } else {
        EnbTitleSceneMgr_OpenChapterSelect(ctrl->title_mgr, 1, ctrl->operation_mode);
        EnbTitleSceneMgr_StartSceneTransition(ctrl->title_mgr);
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1314);
    }
}

/* 0x002559C0 */
void EnbPssStreamCtrl_OnConfirmLoad(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    const EnbPssMemcardStatus *mc = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, ctrl->operation_mode);

    if (mc->status_code == 2) {
        EnbTitleSceneMgr_OpenChapterSelect(ctrl->title_mgr, 3, ctrl->operation_mode);
        EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)ctrl, (EnbSceneController *)ctrl->title_mgr, 0);
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1313);
    } else {
        EnbTitleSceneMgr_OpenChapterSelect(ctrl->title_mgr, 1, ctrl->operation_mode);
        EnbTitleSceneMgr_StartSceneTransition(ctrl->title_mgr);
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1312);
    }
}

/* 0x00255AA0 */
void EnbPssStreamCtrl_OnSelectSaveSlot(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    const EnbPssMemcardStatus *mc = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, ctrl->operation_mode);
    const EnbDocSaveSlotEntry *selected = EnbDocSaveWork60_At(ctrl->slot_list_buf + 0x24, ctrl->cursor.selected_slot);
    s32 chapter_id = 0;

    if (selected->status == 2U || selected->status == 1U) {
        chapter_id = 8;
    } else if (selected->status == 0U) {
        const EnbDocSaveSlotEntry *slots = (const EnbDocSaveSlotEntry *)(const void *)(ctrl->slot_list_buf + 0x24);
        s32 used_count = 0;
        s32 i;

        for (i = 0; i < 8; i++) {
            if (slots[i].status == 1U || slots[i].status == 2U) {
                used_count++;
            }
        }
        if (used_count != 0) {
            chapter_id = 6;
        } else if (mc->block_count < 0xA) {
            chapter_id = 7;
        } else {
            ctrl->leave_requested = 0U;
            ctrl->next_scene_mode = 0xF;
            enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1241);
            return;
        }
    }

    EnbTitleSceneMgr_OpenChapterSelect(ctrl->title_mgr, chapter_id, ctrl->operation_mode);
    EnbTitleSceneMgr_StartSceneTransition(ctrl->title_mgr);
    enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1311);
}

/* 0x00255C00 */
void EnbPssStreamCtrl_OnSelectLoadSlot(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    const EnbDocSaveSlotEntry *slots = (const EnbDocSaveSlotEntry *)(const void *)(ctrl->slot_list_buf + 0x24);
    const EnbDocSaveSlotEntry *matched = &slots[8];
    s32 occupied = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (slots[i].status == 1U || slots[i].status == 2U) {
            if (ctrl->cursor.selected_slot == occupied) {
                matched = &slots[i];
                break;
            }
            occupied++;
        }
    }

    if (matched->status == 2U) {
        ctrl->leave_requested = 0U;
        ctrl->next_scene_mode = 0x11;
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1241);
    } else {
        EnbTitleSceneMgr_OpenChapterSelect(ctrl->title_mgr, 0, ctrl->operation_mode);
        EnbTitleSceneMgr_StartSceneTransition(ctrl->title_mgr);
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1310);
    }
}

/* 0x00255D00 */
void EnbPssStreamCtrl_OnEnterSaveMenu(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    s32 first_slot;
    const EnbDocSaveSlotEntry *entry;

    EnbPssStreamCtrl_InitSlotMenu(ctrl);
    EnbMenuWidget_SetTextId(enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2B), 0x36B8);

    first_slot = *((const s32 *)(const void *)ctrl->slot_list_buf);
    entry = EnbDocSaveWork60_At(ctrl->slot_list_buf + 0x24, first_slot);
    if (entry->status != 0U) {
        ctrl->cursor.vtable->set_selected(&ctrl->cursor, first_slot);
    }
}

/* 0x00255DB0 */
void EnbPssStreamCtrl_OnEnterLoadMenu(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    const EnbDocSaveSlotEntry *slots;
    s32 total_slots;
    s32 active_in_list = 0;
    s32 active_via_get = 0;
    s32 i;

    EnbPssStreamCtrl_InitSlotMenu(ctrl);
    EnbMenuWidget_SetTextId(enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2B), 0x36B7);

    slots = (const EnbDocSaveSlotEntry *)(const void *)(ctrl->slot_list_buf + 0x24);
    total_slots = *((const s32 *)(const void *)ctrl->slot_list_buf);
    for (i = 0; i < 8; i++) {
        if (slots[i].status == 1U || slots[i].status == 2U) {
            active_in_list++;
        }
    }

    for (i = 0; i < total_slots; i++) {
        const EnbDocSaveSlotEntry *entry = EnbDocSaveWork60_At(ctrl->slot_list_buf + 0x24, i);

        if (entry->status == 1U || entry->status == 2U) {
            active_via_get++;
        }
    }

    if (active_via_get < active_in_list) {
        ctrl->cursor.vtable->set_selected(&ctrl->cursor, active_via_get);
    }
}

/* 0x00255F10 */
void EnbPssStreamCtrl_StepFadeReturn(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    s32 choice_val;

    if (ctrl->scene_state > 0) {
        return;
    }
    choice_val = *((const s32 *)(const void *)(ctrl->title_mgr + 0x7D0));
    if (choice_val == 1) {
        ctrl->vtable->on_confirm(ctrl);
    } else if (choice_val == 0) {
        enb_pss_copy_vec3(&enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2B)->tint_or_mode, kEnbRoData_Table_1239);
        enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1309);
    }
}

/* 0x00255FF0 */
void EnbPssStreamCtrl_OnIdleA(void *ctrl_raw) {
    (void)ctrl_raw;
}

/* 0x00256000 */
void EnbPssStreamCtrl_StepInputAndFade(void *ctrl_raw, void *pad_input_raw, f32 dt) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    const EnbPssPadInput *pad = pad_input_raw;
    s32 cancel_pressed;
    s32 confirm_pressed;

    if (ctrl->scene_state > 0) {
        return;
    }

    if (EnbMenuFade_StepTimer(ctrl->viewport.fade_ctrl, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(&ctrl->viewport, gEnbGp_State_111, dt);
        return;
    }

    if (*((const s32 *)(const void *)(ctrl->viewport.fade_ctrl + 0x148)) == 2) {
        EnbGhostCamSub_SendCmd(ctrl, 0);
        return;
    }

    cancel_pressed = ((pad->held_buttons & pad->button_mask) & 0x2000U) != 0U ? 1 : 0;
    if (cancel_pressed != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbMenuFade_Start(ctrl->viewport.fade_ctrl, &ctrl->viewport, 2U);
        EnbTitlePanel_SetSlotsActive(&ctrl->viewport, 0U);
        return;
    }

    confirm_pressed = ((pad->held_buttons & pad->button_mask) & 0x4000U) != 0U ? 1 : 0;
    if (confirm_pressed != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0xF, 1.0f);
        ctrl->vtable->on_confirm(ctrl);
        enb_pss_copy_vec3(&enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2B)->tint_or_mode, gEnbGp_State_41);
        return;
    }

    EnbTitleViewport_StepUpdate(&ctrl->viewport, pad_input_raw, dt);
}

/* 0x002561F0 */
void EnbPssStreamCtrl_OnIdleB(void *ctrl_raw) {
    (void)ctrl_raw;
}

/* 0x00256200 */
void EnbPssStreamCtrl_StepUpdate(void *ctrl_raw, void *pad_input, f32 dt) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    EnbGhostScene_StepCam(ctrl, pad_input, dt);
    EnbDebugInput_PollPad(&ctrl->viewport.pad_input, pad_input, dt);
    CRT____ptmf_scall(ctrl, &ctrl->viewport.pad_input, dt, &ctrl->step_callback);
    EnbPssStreamCtrl_UpdateSlotPreview(ctrl);
}

/* 0x00256270 */
void EnbPssStreamCtrl_UpdateSlotPreview(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    const EnbDocSaveSlotEntry *entry = ctrl->vtable->get_slot_entry(ctrl, ctrl->cursor.selected_slot);
    u16 year = 0U;
    f32 play_sec;
    f32 inv_60;
    f32 inv_3600;
    s32 total_mins;
    s32 mins;
    s32 hours;
    s32 secs;
    s32 map_id;
    s32 area_flag;
    char tex_name[128];
    void *found_tex;

    CRT__memcpy(&year, &entry->timestamp[6], sizeof(year));
    Sce_InternalHelper_960(
        ctrl->date_buf,
        ctrl->date_fmt,
        (u32)year,
        (u32)entry->timestamp[5],
        (u32)entry->timestamp[4],
        (u32)entry->timestamp[3],
        (u32)entry->timestamp[2],
        (u32)entry->timestamp[1]);
    enb_pss_get_widget(ctrl->viewport.ptr_array, 0x29)->text_or_str = ctrl->date_buf;

    play_sec = entry->play_time;
    inv_60 = enb_pss_bits_to_f32(0x3C888889U);
    inv_3600 = enb_pss_bits_to_f32(0x3991A2B4U);
    total_mins = (s32)(play_sec * inv_60);
    mins = total_mins % 60;
    hours = (s32)(((f32)((s32)play_sec)) * inv_3600);
    secs = ((s32)play_sec) % 60;
    Sce_InternalHelper_960(ctrl->time_buf, ctrl->time_fmt, hours, mins, secs);
    enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2A)->text_or_str = ctrl->time_buf;

    if (kEnbStr_EmptyName128[0] != '\0') {
        CRT__strncpy(tex_name, kEnbStr_EmptyName128, 0x7F);
        *EnbStr_Advance128(tex_name, 0x7F) = '\0';
    } else {
        *EnbStr_Advance128(tex_name, 0) = '\0';
    }

    map_id = entry->map_id;
    area_flag = (entry->area_id == 0) ? 1 : 0;
    Sce_InternalHelper_960(tex_name, kEnbStr_m_03d_02d_02d_tm2, map_id / 100, map_id % 100, area_flag);

    found_tex = EnbSceneResList_FindTexByStem(&ctrl->viewport, tex_name);
    if (found_tex != NULL) {
        EnbPssSlotWidget *preview = enb_pss_get_widget(ctrl->viewport.ptr_array, 0x19);

        enb_pss_copy_vec3(&preview->tint_or_mode, kEnbRoData_Table_1239);
        preview->tex_ptr = found_tex;
    } else {
        enb_pss_copy_vec3(
            &enb_pss_get_widget(ctrl->viewport.ptr_array, 0x19)->tint_or_mode,
            gEnbGp_State_41);
    }
}

/* 0x00256550 */
void EnbPssStreamCtrl_InitSlotMenu(void *ctrl_raw) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;
    char res_path[0x110];
    char ini_path[0x110];
    char area_list_path[0x110];
    char tex_path[0x110];
    char tex_stem[0x80];
    u32 tracker_scope = 0U;
    s32 slot_count;
    s32 i;
    s32 j;
    EnbVec3f cursor_pos;

    EnbMemTracker_TagPtr(&tracker_scope, (const char *)kEnbRoData_Table_2756);
    EnbSceneMgrA_InitSubChannels(ctrl);

    EnbSceneResList_LoadFromPath(
        &ctrl->viewport,
        EnbPathStatic_Format(res_path, 1, enb_pss_read_rodata_str_ptr(kEnbStr_g_2)),
        0x28);

    EnbPathStatic_Format(ini_path, 1, enb_pss_read_rodata_str_ptr(kEnbStr_g_3));
    EnbDrawViewport_ProjInit(ctrl->viewport.fade_ctrl);
    EnbMenuLayout_LoadIni(ctrl->viewport.fade_ctrl, ini_path);

    EnbMenuFade_Start(ctrl->viewport.fade_ctrl, &ctrl->viewport, 1U);
    EnbTitlePanel_SetSlotsActive(&ctrl->viewport, 1U);

    EnbSceneResList_LoadPackedBuf(
        &ctrl->area_buf_vtable,
        EnbPathStatic_Format(area_list_path, 1, enb_pss_read_rodata_str_ptr(kEnbRoData_Table_1245)));

    if (kEnbStr_EmptyName128[0] != '\0') {
        CRT__strncpy(tex_stem, kEnbStr_EmptyName128, 0x7F);
        *EnbStr_Advance128(tex_stem, 0x7F) = '\0';
    } else {
        *EnbStr_Advance128(tex_stem, 0) = '\0';
    }

    for (i = 0; i < ctrl->area_entry_count; i++) {
        for (j = 0; j < 2; j++) {
            const char *stem_str = EnbSceneResList_GetSubVecItem(&ctrl->area_buf_vtable, i);

            Sce_InternalHelper_960(tex_stem, kEnbStr_menu_areaimage_s_02d_tm2_2, stem_str, j);
            EnbSceneResList_RegisterTexFile(&ctrl->viewport, EnbPathStatic_Format(tex_path, 1, tex_stem));
        }
    }

    slot_count = ctrl->vtable->get_slot_count(ctrl);
    enb_pss_copy_vec3(&cursor_pos, kEnbRoData_Table_1306);
    EnbTitleWidget_BindStorage(&ctrl->cursor, ctrl->cursor.storage_buf);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&ctrl->cursor, 0xAU, slot_count);
    EnbTitleWidget_SetPos(&ctrl->cursor, &cursor_pos);
    ctrl->cursor.item_stride_reset = 0;

    for (i = 0xA; i < 0x12; i++) {
        enb_pss_copy_vec3(
            &enb_pss_get_widget(ctrl->viewport.ptr_array, i)->tint_or_mode,
            gEnbGp_State_41);
    }

    EnbTitlePanel_BindChild(&ctrl->viewport, 0, &ctrl->cursor);
    ctrl->cursor.vtable->set_selected(&ctrl->cursor, 0);
    EnbTitlePanel_SetMode(&ctrl->viewport, 0);
    EnbTitleSaveSlot_InitList(&ctrl->save_slot_vtable);
    EnbTitlePanel_RegisterWidget(&ctrl->viewport, 0, &ctrl->save_slot_vtable);

    if (*((const u8 *)(const void *)kEnbRoData_Table_1307) != 0U) {
        EnbPssTweakerFolder *folder = EnbTweakerFolder_Create(
            gEnbMenu_VmdDebugRootPtr,
            (const char *)kEnbRoData_Table_2754);
        void *item;

        enb_pss_ensure_arena();
        item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
        if (item != NULL) {
            EnbTweakerIntItem_Init(
                item,
                (const char *)kEnbRoData_Table_2755,
                (s32 *)(void *)gEnbBss_Buffer_763,
                0,
                0x13,
                1,
                1);
        }
        folder->vtable->add_child(folder, item, 1);
        *((u8 *)(void *)kEnbRoData_Table_1307) = 0U;
    }

    ctrl->time_fmt = enb_pss_get_widget(ctrl->viewport.ptr_array, 0x2A)->text_or_str;
    ctrl->date_fmt = enb_pss_get_widget(ctrl->viewport.ptr_array, 0x29)->text_or_str;

    slot_count = ctrl->vtable->get_slot_count(ctrl);
    for (i = 0; i < slot_count; i++) {
        const EnbDocSaveSlotEntry *entry = ctrl->vtable->get_slot_entry(ctrl, i);

        enb_pss_update_slot_label(ctrl, i, entry);
    }

    EnbPssStreamCtrl_UpdateSlotPreview(ctrl);
    enb_pss_copy_ptmf(&ctrl->step_callback, kEnbRoData_Table_1308);
    EnbMemCardManager_RegisterListener(gEnbGp_State_69, ctrl);
    EnbMemCardManager_RegisterListener(gEnbGp_State_69, ctrl->title_mgr);
    ctrl->pending_refresh = 0U;
    EnbMemTracker_DetachScope(&tracker_scope, -1);
}

/* 0x00256AB0 */
void *EnbPssStreamCtrl_Construct(void *ctrl_raw, void *slot_mgr_raw, u32 owner_handle) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    EnbRenderChainBinding_Init(ctrl_raw, owner_handle);
    ctrl->vtable = (const EnbPssStreamVtable *)(const void *)kEnbSceneMgrA_Vtable;
    ctrl->sub_vtable = kEnbSceneMgrA_ExtVtable;
    ctrl->vtable = (const EnbPssStreamVtable *)(const void *)kEnbSceneMgrA_BaseVtable;
    ctrl->sub_vtable = kEnbSceneMgrA_SubVtable;

    ctrl->stay_entry_vtable = kEnbStayEntryBase_Vtable;
    ctrl->stay_entry_data = ctrl->stay_entry_body;
    ctrl->scene_state = 0;
    ctrl->stay_entry_limit = 8;
    ctrl->stay_entry_vtable = kEnbStayEntrySub_Vtable;
    CRT__memset(ctrl->stay_entry_body, 0, sizeof(ctrl->stay_entry_body));

    ctrl->stay_node_vtable = kEnbStayNodeBase_Vtable;
    ctrl->stay_node_data = ctrl->stay_channels;
    ctrl->stay_node_word = 0;
    ctrl->stay_node_limit = 0x10;
    EnbSceneMgrA_InitSubChannels(ctrl);
    ctrl->stay_node_vtable = kEnbStayNodeSub_Vtable;

    ctrl->vtable = (const EnbPssStreamVtable *)(const void *)gEnbData_Table_578;
    ctrl->sub_vtable = gEnbData_Table_579;
    ctrl->slot_mgr = slot_mgr_raw;

    EnbGhostWorldRegionNode_Construct(&ctrl->viewport);
    ctrl->viewport.vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)ctrl->viewport.channel_desc);
    EnbInlineByteStream_Init((EnbInlineByteStream *)ctrl->viewport.byte_stream);
    EnbGhostRegionTable7c_Construct(ctrl->viewport.fade_ctrl);
    EnbGhostCamAuxRect_Init(&ctrl->viewport.pad_input);
    EnbDrawViewport_Construct(&ctrl->viewport);

    ctrl->cursor.vtable = (const EnbPssCursorVtable *)(const void *)&kEnbMiBase_Vtable;
    ctrl->cursor.vtable = (const EnbPssCursorVtable *)(const void *)gEnbData_Table_429;
    ctrl->cursor.selected_slot = 0;
    ctrl->cursor.clamp_min = 0;
    ctrl->cursor.clamp_max = 0;
    ctrl->cursor.cursor_active = 0U;
    ctrl->cursor.clamp_fn = EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&ctrl->cursor);

    EnbTitleSceneMgr_ConstructDefault(ctrl->title_mgr);

    ctrl->save_slot_vtable = gEnbData_Table_381;
    ctrl->save_slot_vtable = gEnbData_Table_481;
    CRT____construct_array(
        ctrl->save_slot_entries,
        EnbTitleRegionSlot_ResetVtables,
        EnbGhostRegionEntryA_Destroy,
        0x78,
        2);

    if (kEnbStr_EmptyName128[0] != '\0') {
        CRT__strncpy(ctrl->time_buf, kEnbStr_EmptyName128, 0x7F);
        *EnbStr_Advance128(ctrl->time_buf, 0x7F) = '\0';
        CRT__strncpy(ctrl->date_buf, kEnbStr_EmptyName128, 0x7F);
        *EnbStr_Advance128(ctrl->date_buf, 0x7F) = '\0';
    } else {
        *EnbStr_Advance128(ctrl->time_buf, 0) = '\0';
        *EnbStr_Advance128(ctrl->date_buf, 0) = '\0';
    }

    ctrl->area_buf_vtable = kEnbSceneLinkCursor_Vtable;
    ctrl->area_buf_ptr = 0U;
    ctrl->area_buf_cap = 0U;
    ctrl->area_buf_owned = 0U;
    ctrl->area_buf_tag = 0U;
    ctrl->area_entry_count = 0;
    return ctrl;
}

/* 0x00256D40 */
const char *EnbPssStreamCtrl_GetSaveTypeName(void) {
    return (const char *)kEnbRoData_Table_2749;
}

/* 0x00256D50 */
const char *EnbPssStreamCtrl_GetLoadTypeName(void) {
    return (const char *)kEnbRoData_Table_2744;
}

/* 0x002573B0 */
void *EnbPssStreamCtrl_Destroy(void *ctrl_raw, s16 delete_flag) {
    EnbPssStreamCtrlState *ctrl = ctrl_raw;

    if (ctrl != NULL) {
        ctrl->vtable = (const EnbPssStreamVtable *)(const void *)gEnbData_Table_578;
        ctrl->sub_vtable = gEnbData_Table_579;

        EnbSceneResList_Cleanup(&ctrl->viewport);
        EnbSceneResHeader_ResetBuf(&ctrl->area_buf_vtable);
        EnbMemCardManager_UnregisterListener(gEnbGp_State_69, ctrl->title_mgr);
        EnbMemCardManager_UnregisterListener(gEnbGp_State_69, ctrl);

        EnbSceneResHeader_ResetBuf(&ctrl->area_buf_vtable);
        ctrl->area_buf_vtable = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)&ctrl->area_buf_vtable);

        ctrl->save_slot_vtable = gEnbData_Table_481;
        CRT____destroy_arr(ctrl->save_slot_entries, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        {
            const void *vt_title_mgr = kEnbTitleSceneMgr_Vtable;
            const void *vt_title_sub = kEnbTitleSceneMgr_SubVtable;

            CRT__memcpy(ctrl->title_mgr, &vt_title_mgr, sizeof(vt_title_mgr));
            CRT__memcpy(ctrl->title_mgr + sizeof(void *), &vt_title_sub, sizeof(vt_title_sub));
        }
        EnbTitleSub_Cleanup(ctrl->title_mgr);
        EnbSceneVmdGroup_Destroy(ctrl->title_mgr + 0x660, -1);
        EnbTitleRegionSlot_ResetVtables(ctrl->title_mgr + 0x110);
        EnbStaySceneSlotList_Destroy(ctrl->title_mgr + 0x10, -1);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)ctrl->title_mgr, 0);

        ctrl->cursor.vtable = (const EnbPssCursorVtable *)(const void *)gEnbData_Table_429;
        ctrl->cursor.vtable = (const EnbPssCursorVtable *)(const void *)kEnbStaySceneSlot_Vtable;
        ctrl->cursor.vtable = (const EnbPssCursorVtable *)(const void *)&kEnbMiBase_Vtable;

        ctrl->viewport.vtable = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(ctrl->viewport.fade_ctrl, -1);
        EnbGhostRegionStream_Destroy(ctrl->viewport.byte_stream, -1);
        EnbGhostRegionEntryAList_Destroy(ctrl->viewport.channel_desc, -1);
        EnbGhostZoneNode_Destroy(&ctrl->viewport, 0);

        ctrl->vtable = (const EnbPssStreamVtable *)(const void *)kEnbSceneMgrA_BaseVtable;
        ctrl->sub_vtable = kEnbSceneMgrA_SubVtable;
        ctrl->stay_node_vtable = kEnbStayNodeSub_Vtable;
        ctrl->stay_node_vtable = kEnbStayNodeBase_Vtable;
        ctrl->stay_entry_vtable = kEnbStayEntrySub_Vtable;
        ctrl->stay_entry_vtable = kEnbStayEntryBase_Vtable;
        ctrl->vtable = (const EnbPssStreamVtable *)(const void *)kEnbSceneMgrA_Vtable;
        ctrl->sub_vtable = kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)ctrl, 0);

        if (delete_flag > 0) {
            enb_pss_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ctrl);
        }
    }
    return ctrl;
}
