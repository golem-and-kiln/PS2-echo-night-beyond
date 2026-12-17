#include "menu/title_scene_mgr_sub.h"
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
extern s32 EnbMemCardManager_StartCheck(void *mc_mgr_raw, s32 port);
extern s32 EnbMemCardManager_StartScan(void *mc_mgr_raw, s32 port, void *slot_list_raw);
extern void EnbMemCardManager_UnlockPort(void *mc_mgr_raw);
extern void EnbMemCardManager_LockPort(void *mc_mgr_raw, s32 port);

static EnbTitleSubWidget *enb_title_sub_get_widget(void *ptr_array_raw, s32 slot_idx) {
    void **slot = EnbPtrArray_IndexU32(ptr_array_raw, slot_idx);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(ptr_array_raw, slot_idx);
        return *slot;
    }
    return (EnbTitleSubWidget *)gEnbBss_Buffer_451;
}

static void enb_title_sub_copy_ptmf(EnbPtmf *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

static f32 enb_title_sub_bits_to_f32(u32 bits) {
    f32 val = 0.0f;

    CRT__memcpy(&val, &bits, sizeof(val));
    return val;
}

static void enb_title_sub_write_widget_colors(EnbTitleSubWidget *widget, u32 color_bits) {
    f32 color_val = enb_title_sub_bits_to_f32(color_bits);

    widget->pos_x_or_tint = color_val;
    widget->pos_y_or_alpha = color_val;
}

static void enb_title_sub_open_slot_selector(EnbTitleSceneMgrSubState *mgr) {
    EnbPssStreamCtrlState *pss = mgr->pss_ctrl;
    s32 widget_slot;
    EnbTitleSubWidget *widget;

    pss->operation_mode = mgr->target_slot;
    pss->slot_list_buf = mgr->slot_list;

    widget_slot = (mgr->target_slot == 0) ? 3 : 2;
    widget = enb_title_sub_get_widget(mgr->viewport.ptr_array, widget_slot);
    enb_title_sub_write_widget_colors(widget, ((u32)0x80U << 24) | 0x00404040U);
    EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)mgr, (EnbSceneController *)pss, 0);
}

/* 0x00256D60 */
void EnbTitleSceneMgrSub_CheckSlotReady(void *mgr_raw, s32 expected_slot) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;
    s32 cur_slot = mgr->cursor.selected_slot;

    if (mgr->action_id == 1 && CRT____ptmf_cmpr(&mgr->step_callback, kEnbRoData_Table_1298) == 0) {
        return;
    }
    if (cur_slot == expected_slot && CRT____ptmf_cmpr(&mgr->step_callback, kEnbRoData_Table_1299) != 0) {
        mgr->action_id = 1;
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
    }
}

/* 0x00256E00 */
void EnbTitleSceneMgrSub_OnConfirmChoice(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    EnbGhostCamView_PushAltPreset(mgr);
    if (CRT____ptmf_cmpr(&mgr->step_callback, kEnbRoData_Table_1297) == 0) {
        mgr->action_id = 0xB;
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
    } else {
        mgr->action_id = 5;
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
    }
}

/* 0x00256E90 */
void EnbTitleSceneMgrSub_OpenSlotSelector(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    EnbGhostCamView_PushAltPreset(mgr);
    if (CRT____ptmf_cmpr(&mgr->step_callback, kEnbRoData_Table_1296) == 0) {
        EnbDocSaveSlotList_Reset((EnbDocSaveSlotList *)mgr->slot_list);
    }
    enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1294);
    enb_title_sub_open_slot_selector(mgr);
}

/* 0x00256FA0 */
void EnbTitleSceneMgrSub_ShowPrompt(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;
    s32 widget_slot;
    EnbTitleSubWidget *widget;

    EnbGhostCamView_PushAltPreset(mgr);
    EnbMemCardManager_UnlockPort(gEnbGp_State_69);

    widget_slot = (mgr->target_slot == 0) ? 3 : 2;
    widget = enb_title_sub_get_widget(mgr->viewport.ptr_array, widget_slot);
    enb_title_sub_write_widget_colors(widget, ((u32)0x80U << 24) | 0x00808080U);
    enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1295);
}

/* 0x00257070 */
void EnbTitleSceneMgrSub_CancelToParent(void *mgr_raw) {
    EnbGhostCamView_PushAltPreset(mgr_raw);
    EnbMemCardManager_UnlockPort(gEnbGp_State_69);
    EnbGhostCamSub_SendCmd(mgr_raw, 1);
}

/* 0x002570B0 */
void EnbTitleSceneMgrSub_DrawDebugOverlay(void *mgr_raw, void *render_ctx) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;
    const EnbTitleSubMemcardInfo *mc_slot;
    EnbDebugTextWriterStorage writer;

    EnbDebugQuad_DrawBox(&mgr->viewport, render_ctx, 0);

    mc_slot = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, 0);
    EnbDebugTextWriter_Construct(&writer);
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2757,
        100.0f,
        100.0f,
        1,
        (const char *)(mc_slot->status_code != 0 ? kEnbRoData_Table_2758 : kEnbRoData_Table_2759));
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2760,
        100.0f,
        120.0f,
        (const char *)(mc_slot->check_state != 0 ? kEnbRoData_Table_2761 : kEnbRoData_Table_2759));
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2762,
        100.0f,
        140.0f,
        mc_slot->free_blocks);
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2763,
        100.0f,
        160.0f,
        (const char *)(mc_slot->status_code == 2 ? kEnbRoData_Table_2764 : kEnbRoData_Table_2765));
    EnbDebugTextWriter_Destroy(&writer, -1);

    mc_slot = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, 1);
    EnbDebugTextWriter_Construct(&writer);
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2757,
        300.0f,
        100.0f,
        2,
        (const char *)(mc_slot->status_code != 0 ? kEnbRoData_Table_2758 : kEnbRoData_Table_2759));
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2760,
        300.0f,
        120.0f,
        (const char *)(mc_slot->check_state != 0 ? kEnbRoData_Table_2761 : kEnbRoData_Table_2759));
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2762,
        300.0f,
        140.0f,
        mc_slot->free_blocks);
    EnbDebugTextWriter_DrawFormatted(
        &writer,
        (const char *)kEnbRoData_Table_2763,
        300.0f,
        160.0f,
        (const char *)(mc_slot->status_code == 2 ? kEnbRoData_Table_2764 : kEnbRoData_Table_2765));
    EnbDebugTextWriter_Destroy(&writer, -1);
}

/* 0x002572F0 */
void EnbTitleSceneMgrSub_EnqueueRender(void *mgr_raw) {
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (u8 *)mgr_raw + 4);
    EnbSceneMgr_DrawStack(mgr_raw);
}

/* 0x00257330 */
void EnbTitleSceneMgrSub_Cleanup(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    EnbSceneResList_Cleanup(&mgr->viewport);
    if (mgr->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        mgr->vm_pushed = 0U;
    }
    EnbFileBindHandle_Reset(mgr->file_handle);
    if (mgr->pss_ctrl != NULL) {
        EnbTitleSubDestroyHost *pss = mgr->pss_ctrl;

        pss->vtable->destroy(pss, 1);
        mgr->pss_ctrl = NULL;
    }
}

/* 0x00257660 */
void EnbTitleSceneMgrSub_OnExit(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    EnbGhostScene_ClearAndReset(mgr);
    EnbMemCardManager_UnregisterListener(gEnbGp_State_69, mgr);
    EnbMemCardManager_UnregisterListener(gEnbGp_State_69, mgr->title_mgr);

    if (mgr->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        mgr->vm_pushed = 0U;
    }
    EnbSceneResList_Cleanup(&mgr->viewport);
    if (mgr->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        mgr->vm_pushed = 0U;
    }
    EnbFileBindHandle_Reset(mgr->file_handle);
    if (mgr->pss_ctrl != NULL) {
        EnbTitleSubDestroyHost *pss = mgr->pss_ctrl;

        pss->vtable->destroy(pss, 1);
        mgr->pss_ctrl = NULL;
    }
}

/* 0x00257720 */
void EnbTitleSceneMgrSub_Noop(void *mgr_raw) {
    (void)mgr_raw;
}

/* 0x00257730 */
void EnbTitleSceneMgrSub_StepPollStatus(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    if (EnbMemCardManager_StartCheck(gEnbGp_State_69, mgr->target_slot) != 0U) {
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1292);
    }
}

/* 0x00257790 */
void EnbTitleSceneMgrSub_StepConfirm(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    if (mgr->scene_state > 0) {
        return;
    }

    if (mgr->active_mode == 1) {
        s32 sel_slot = mgr->cursor.selected_slot;
        const EnbTitleSubMemcardInfo *mc_slot = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, sel_slot);

        if (mc_slot->status_code == 2) {
            const EnbTitleSubMemcardInfo *mc_target = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, mgr->target_slot);

            if (mc_target->check_state != 0) {
                mgr->action_id = 0xB;
                enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
                return;
            }
            EnbTitleSceneMgr_OpenChapterSelect(mgr->title_mgr, 0xA, sel_slot);
            EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)mgr, (EnbSceneController *)mgr->title_mgr, 0);
            enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1289);
        } else {
            EnbTitleSceneMgr_OpenChapterSelect(mgr->title_mgr, 1, sel_slot);
            EnbTitleSceneMgr_StartSceneTransition(mgr->title_mgr);
        }
        return;
    }

    if (mgr->active_mode == 0) {
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1290);
    } else {
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1291);
    }
}

/* 0x00257920 */
void EnbTitleSceneMgrSub_StepTransition(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    if (mgr->scene_state <= 0) {
        EnbTitleSceneMgr_OpenChapterSelect(mgr->title_mgr, mgr->action_id, mgr->cursor.selected_slot);
        EnbTitleSceneMgr_StartSceneTransition(mgr->title_mgr);
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1288);
        EnbMemCardManager_UnlockPort(gEnbGp_State_69);
    }
}

/* 0x00257990 */
void EnbTitleSceneMgrSub_StepMenuInput(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;
    const EnbDocSaveSlotEntry *slots;
    s32 active_count = 0;
    s32 i;

    if (mgr->active_mode == 0) {
        mgr->action_id = 5;
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
        return;
    }

    if (mgr->active_mode != 1) {
        return;
    }

    slots = (const EnbDocSaveSlotEntry *)(const void *)mgr->slot_list;
    for (i = 0; i < 8; i++) {
        if (slots[i].status == 1U || slots[i].status == 2U) {
            active_count++;
        }
    }

    if (mgr->confirm_mode == 0U) {
        if (active_count == 0) {
            mgr->action_id = 4;
            enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
            return;
        }
    } else {
        const EnbTitleSubMemcardInfo *mc_info = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, mgr->target_slot);

        if (mc_info->status_code != 2) {
            mgr->action_id = 1;
            enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
            return;
        }
        if (active_count == 0 && mc_info->free_blocks < 0x50) {
            mgr->action_id = 0xE;
            enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
            return;
        }
    }

    enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1287);
    enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1294);
    enb_title_sub_open_slot_selector(mgr);
}

/* 0x00257C10 */
void EnbTitleSceneMgrSub_StepSaveOp(void *mgr_raw) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;

    if (EnbMemCardManager_StartScan(gEnbGp_State_69, mgr->target_slot, mgr->slot_list) != 0U) {
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1286);
        EnbTitleSceneMgr_OpenChapterSelect(mgr->title_mgr, 2, mgr->target_slot);
        EnbTitleSceneMgr_StartSceneTransition(mgr->title_mgr);
    }
}

/* 0x00257C90 */
void EnbTitleSceneMgrSub_StepFadeAndInput(void *mgr_raw, void *pad_input_raw, f32 dt) {
    EnbTitleSceneMgrSubState *mgr = mgr_raw;
    const EnbTitleSubPadInput *pad = pad_input_raw;
    u32 held_masked;

    if (mgr->scene_state > 0) {
        return;
    }

    enb_title_sub_write_widget_colors(
        enb_title_sub_get_widget(mgr->viewport.ptr_array, 6),
        0x80808080U);

    if (EnbMenuFade_StepTimer(mgr->viewport.fade_ctrl, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(&mgr->viewport, gEnbGp_State_111, dt);
        return;
    }

    if (mgr->viewport.step_state == 2) {
        EnbGhostCamSub_SendCmd(mgr, 0);
        return;
    }

    held_masked = pad->held_buttons & pad->button_mask;
    if ((held_masked & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbMenuFade_Start(mgr->viewport.fade_ctrl, &mgr->viewport, 2U);
        EnbTitlePanel_SetSlotsActive(&mgr->viewport, 0U);
        return;
    }

    if ((held_masked & 0x4000U) != 0U) {
        const EnbTitleSubMemcardInfo *mc_slot;

        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0xF, 1.0f);
        enb_title_sub_write_widget_colors(
            enb_title_sub_get_widget(mgr->viewport.ptr_array, 6),
            *((const u32 *)(const void *)gEnbGp_State_41));

        mgr->target_slot = mgr->cursor.selected_slot;
        EnbMemCardManager_LockPort(gEnbGp_State_69, mgr->target_slot);
        mc_slot = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, mgr->cursor.selected_slot);
        if (mc_slot->status_code == 2) {
            mc_slot = EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, mgr->target_slot);
            if (mc_slot->check_state == 0) {
                s32 chapter_id = (mgr->confirm_mode == 1U) ? 9 : 4;

                EnbTitleSceneMgr_OpenChapterSelect(mgr->title_mgr, chapter_id, mgr->target_slot);
                EnbTitleSceneMgr_StartSceneTransition(mgr->title_mgr);
                if (mgr->confirm_mode == 1U) {
                    enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1293);
                }
                enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1285);
                mgr->pending_flag = 0U;
                return;
            }
        } else {
            EnbTitleSceneMgr_OpenChapterSelect(mgr->title_mgr, 1, mgr->cursor.selected_slot);
            EnbTitleSceneMgr_StartSceneTransition(mgr->title_mgr);
            enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1240);
            return;
        }
        enb_title_sub_copy_ptmf(&mgr->step_callback, kEnbRoData_Table_1285);
        mgr->pending_flag = 0U;
        return;
    }

    EnbTitleViewport_StepUpdate(&mgr->viewport, pad_input_raw, dt);
}
