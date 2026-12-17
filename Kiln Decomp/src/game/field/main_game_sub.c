#include "field/main_game_sub.h"
#include "movie/pss_sync_memcard.h"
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

extern void *EnbPastVisionSaveSlots_ResetAll(void *slots_raw);

static void enb_main_game_sub_copy_ptmf(EnbPtmf *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

static s32 enb_main_game_sub_query_free(s32 port) {
    const EnbMainGameSubSlotInfo *info = (const EnbMainGameSubSlotInfo *)EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, port);

    if (info->card_type == 0 || info->card_type != 2) {
        return -1;
    }
    if (info->formatted == 0) {
        return 0x10002000;
    }
    return info->free_clusters;
}

static s32 enb_main_game_sub_is_card_valid(s32 free_val) {
    return (free_val != -1 && ((u32)free_val & 0x10000000U) == 0U) ? 1 : 0;
}

static s32 enb_main_game_sub_count_used_slots(const EnbMainGameSubPortList *port_list) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        u8 status = port_list->slots[i].status;

        if (status == 1U || status == 2U) {
            count++;
        }
    }
    return count;
}

/* 0x00258670 */
void EnbMainGameSub_SetDoneCallback(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;

    enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1274);
}

/* 0x002586A0 */
void EnbMainGameSub_StartScanPort1(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;
    s32 free_val = enb_main_game_sub_query_free(1);

    if (!enb_main_game_sub_is_card_valid(free_val)) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1271);
    } else if ((u8)EnbMemCardManager_StartScan(gEnbGp_State_69, 1, &scene->port_slots_9bc[1]) != 0U) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1272);
    }
}

/* 0x002587A0 */
void EnbMainGameSub_StartScanPort0(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;
    s32 free_val = enb_main_game_sub_query_free(0);

    if (!enb_main_game_sub_is_card_valid(free_val)) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1269);
    } else if ((u8)EnbMemCardManager_StartScan(gEnbGp_State_69, 0, &scene->port_slots_9bc[0]) != 0U) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1270);
    }
}

/* 0x002588A0 */
void EnbMainGameSub_StepPromptOrFinish(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;

    if (scene->child_count_18 > 0) {
        return;
    }
    if (scene->prompt_result_990 == 1) {
        EnbGhostCamSub_SendCmd(scene, 0);
    } else if (scene->prompt_result_990 == 0) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1268);
    }
}

/* 0x00258910 */
void EnbMainGameSub_EvalCheckCards(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;
    s32 card0_free;
    s32 card1_free;
    s32 used0;
    s32 used1;
    s32 choice;

    EnbOverlay_DrawStatusText(gEnbDebug_OverlayDrawSysPtr, (const char *)kEnbRoData_Table_2769, 100.0, 100.0);
    card0_free = enb_main_game_sub_query_free(0);
    card1_free = enb_main_game_sub_query_free(1);

    if (card0_free == -1 && card1_free == -1) {
        EnbTitleSceneMgr_OpenChapterSelect(scene->title_mgr_1c0, 0x12, 2);
        EnbTitleSceneMgr_StartSceneTransition(scene->title_mgr_1c0);
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1266);
        return;
    }

    used0 = enb_main_game_sub_count_used_slots(&scene->port_slots_9bc[0]);
    used1 = enb_main_game_sub_count_used_slots(&scene->port_slots_9bc[1]);
    if (used0 > 0 || used1 > 0) {
        scene->has_existing_save_1b0 = 1U;
    }

    if (scene->has_existing_save_1b0 == 0U && card0_free < 0x50 && card1_free < 0x50) {
        if (card0_free != -1 && card1_free != -1) {
            choice = 2;
        } else if (card0_free != -1) {
            choice = 0;
        } else {
            choice = 1;
        }
        EnbTitleSceneMgr_OpenChapterSelect(scene->title_mgr_1c0, 0x13, choice);
        EnbTitleSceneMgr_StartSceneTransition(scene->title_mgr_1c0);
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1267);
    } else {
        EnbGhostCamSub_SendCmd(scene, 0);
    }
}

/* 0x00258BD0 */
void EnbMainGameSub_PromptInsertCard(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;
    s32 card0_free = enb_main_game_sub_query_free(0);
    s32 card1_free = enb_main_game_sub_query_free(1);

    if (card0_free == -1 && card1_free == -1) {
        EnbTitleSceneMgr_OpenChapterSelect(scene->title_mgr_1c0, 0x12, 2);
        EnbTitleSceneMgr_StartSceneTransition(scene->title_mgr_1c0);
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1264);
    } else {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1265);
    }
}

/* 0x00258D30 */
void EnbMainGameSub_StepBootDelay(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;

    (void)EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, 0);
    (void)EnbMemCardManager_GetSlotInfo(gEnbGp_State_69, 1);
    scene->boot_delay_frames_dcc++;
    if (scene->boot_delay_frames_dcc >= 4) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1264);
    }
}

/* 0x00258DB0 */
void EnbMainGameSub_Step(void *scene_raw, void *input_raw, f32 dt) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;

    EnbGhostScene_StepCam(scene, input_raw, dt);
    (void)CRT____ptmf_scall(scene, dt, &scene->step_cb_1b4);
    EnbMemCardManager_Update(gEnbGp_State_69, dt);
}

/* 0x00258E00 */
void EnbMainGameSub_OnExit(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;

    EnbGhostScene_ClearAndReset(scene);
    EnbMemCardManager_UnregisterListener(gEnbGp_State_69, scene);
}

/* 0x00258E40 */
void EnbMainGameSub_OnEnter(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;
    u32 tracker_token = 0U;

    EnbMemTracker_TagPtr(&tracker_token, (const char *)kEnbRoData_Table_2770);
    scene->boot_delay_frames_dcc = 0;
    EnbSceneMgrA_InitSubChannels(scene);
    scene->has_existing_save_1b0 = 0U;
    EnbMemCardManager_RegisterListener(gEnbGp_State_69, scene);
    enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1263);
    EnbMemTracker_DetachScope(&tracker_token, -1);
}

/* 0x00258EC0 */
void EnbMainGameSub_Cleanup(void *mgr_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)mgr_raw;
    u32 *list_words = (u32 *)scene->list_10;
    u32 *links_words = (u32 *)scene->links_60;
    s32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene, 0x6022U);
    scene->vtable = kEnbMainGameSceneMgr_Vtable;
    scene->sub_vtable_04 = kEnbMainGameSceneMgr_SubVtable;

    list_words[0] = (u32)(uptr)kEnbStayEntrySub_Vtable;
    list_words[1] = (u32)(uptr)(list_words + 4);
    list_words[2] = 0U;
    list_words[3] = 8U;
    for (i = 0; i < 8; i++) {
        list_words[4 + (i * 2)] = 0U;
        list_words[5 + (i * 2)] = 0U;
    }

    links_words[0] = (u32)(uptr)kEnbStayNodeSub_Vtable;
    links_words[1] = (u32)(uptr)(links_words + 4);
    links_words[2] = 0U;
    links_words[3] = 0x10U;

    EnbSceneMgrA_InitSubChannels(scene);
    scene->vtable = kEnbMainGameSceneMgr_Vtable;
    scene->sub_vtable_04 = kEnbMainGameSceneMgr_SubVtable;

    EnbTitleSceneMgr_ConstructDefault(scene->title_mgr_1c0);
    for (i = 0; i < 2; i++) {
        EnbSceneRenderTint_InitDefaults(&scene->port_slots_9bc[i].state_08.tint);
        EnbPastVisionSaveSlots_ResetAll(scene->port_slots_9bc[i].slots);
    }
    scene->boot_delay_frames_dcc = 0;
    scene->has_existing_save_1b0 = 0U;
}

/* 0x00259000 */
void EnbMainGameSub_PollCardsState(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;
    s32 card0_free = enb_main_game_sub_query_free(0);
    s32 card1_free = enb_main_game_sub_query_free(1);

    if (card0_free == -1 || card1_free == -1) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1262);
    } else if (CRT____ptmf_cmpr(&scene->step_cb_1b4, kEnbRoData_Table_1258) == 0) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1259);
    } else if (CRT____ptmf_cmpr(&scene->step_cb_1b4, kEnbRoData_Table_1260) == 0) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1261);
    }
}

/* 0x00259190 */
void EnbMainGameSub_DrawCheckOverlay(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;

    EnbOverlay_DrawStatusText(gEnbDebug_OverlayDrawSysPtr, (const char *)kEnbRoData_Table_2773, 100.0, 100.0);
    if (CRT____ptmf_cmpr(&scene->step_cb_1b4, kEnbRoData_Table_1254) == 0) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1255);
    } else if (CRT____ptmf_cmpr(&scene->step_cb_1b4, kEnbRoData_Table_1256) == 0) {
        enb_main_game_sub_copy_ptmf(&scene->step_cb_1b4, kEnbRoData_Table_1257);
    }
}

/* 0x00259240 */
void EnbMainGameSub_DrawSavingOverlay(void *unused_raw) {
    (void)unused_raw;
    EnbOverlay_DrawStatusText(gEnbDebug_OverlayDrawSysPtr, (const char *)kEnbRoData_Table_2775, 100.0, 100.0);
}

/* 0x00259260 */
void EnbMainGameSub_DrawCompleteOverlay(void *unused_raw) {
    (void)unused_raw;
    EnbOverlay_DrawStatusText(gEnbDebug_OverlayDrawSysPtr, (const char *)kEnbRoData_Table_2774, 100.0, 100.0);
}

/* 0x00259280 */
const void *EnbMainGameSub_GetTypeId(void *scene_raw) {
    (void)scene_raw;
    return kEnbRoData_Table_2729;
}

/* 0x00259290 */
void EnbMainGameSub_BeginPrompt(void *scene_raw) {
    EnbMainGameSub *scene = (EnbMainGameSub *)scene_raw;
    void *prompt_ctrl = scene->port_slots_9bc[0].state_08.prompt_view.prompt_ctrl_14;

    EnbGhostCamView_PushAltPreset(scene);
    EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)scene, (EnbSceneController *)prompt_ctrl, 0);
}

/* 0x002592D0 */
void EnbMainGameSub_Finish(void *scene_raw) {
    EnbGhostCamView_PushAltPreset(scene_raw);
    EnbGhostCamSub_SendCmd(scene_raw, 0);
}

/* 0x00259A20 */
void *EnbMainGameSub_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbStartCheckScene_Destroy((u8 *)sub_self_raw - 4, delete_flag);
}
