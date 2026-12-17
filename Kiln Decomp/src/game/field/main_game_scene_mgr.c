#include "field/main_game_scene_mgr.h"
#include "field/main_game_node_dtors.h"
#include "field/main_game_types.h"
#include "field/poligeki_subgame_scenes.h"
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

extern s32 EnbVoiceScene_BeginObjVision(void *voice_raw, void *spawn_entry, void *obj_raw);
extern void EnbWorld_SetControlLock(void *world_sub, s32 lock_flag);
extern s32 EnbStayDataFullSub_LoadAll(void *sub_raw);
extern void *EnbMonitorScreenScene_Construct(void *scene_raw);
extern void *EnbEventSceneMgr_Construct(void *event_mgr_raw, void *stay_sub_raw);
extern s32 EnbEventSceneMgr_BeginEvent(void *event_mgr_raw, void *event_obj);
extern void *EnbEndingScene_Construct(void *scene_raw, void *stay_sub_raw);
extern void *EnbGameOverScene_Construct(void *scene_raw);
extern void EnbVoiceMemoryPair_ResetTail(void *pair_raw);
extern void EnbStayDataFullSub_ResetTimers(void *sub_raw);

static void *EnbMainGameSceneMgr_AllocTag(s32 size, const u32 *tag_words) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_372);
        gEnbMemoryArena_Initialized = 1;
    }
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0, size, (const char *)tag_words);
}

static void EnbMainGameSceneMgr_DestroySlot(void *slot_raw) {
    EnbMainGameDestructible *obj = slot_raw;

    if (obj != NULL) {
        obj->vtable->destroy(obj, 1);
    }
}

static void EnbMainGameSceneMgr_DestroyChildren(EnbMainGameSceneMgr *mgr) {
    EnbMainGameSceneMgr_DestroySlot(mgr->game_over_cfc);
    EnbMainGameSceneMgr_DestroySlot(mgr->ending_d00);
    EnbMainGameSceneMgr_DestroySlot(mgr->event_mgr_cf8);
    EnbMainGameSceneMgr_DestroySlot(mgr->obj_vision_cf4);
    EnbMainGameSceneMgr_DestroySlot(mgr->drama_cf0);
    EnbMainGameSceneMgr_DestroySlot(mgr->monitor_scene_ce8);
    EnbMainGameSceneMgr_DestroySlot(mgr->sub_game_cec);
    EnbMainGameSceneMgr_DestroySlot(mgr->world_30);
    EnbTitleSceneManager_Construct(&mgr->stay_sub_34, NULL);
    mgr->world_30 = NULL;
    mgr->sub_game_cec = NULL;
    mgr->monitor_scene_ce8 = NULL;
    mgr->drama_cf0 = NULL;
    mgr->obj_vision_cf4 = NULL;
    mgr->event_mgr_cf8 = NULL;
    mgr->ending_d00 = NULL;
    mgr->game_over_cfc = NULL;
    mgr->pause_flags_d04 = 4;
    mgr->step_ready_d05 = 0;
}

/* 0x001E0020 */
s32 EnbMainGameSceneMgr_OpenSaveMenu(void *mgr_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;

    mgr->sub_game_cec->transition_mode_384 = 0;
    EnbSceneSwitch_StartFadeTransition(mgr, mgr->sub_game_cec, 1, 1, 1.0f, 0.5f);
    return 1;
}

/* 0x001E0060 */
s32 EnbMainGameSceneMgr_OpenMainMenu(void *mgr_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;

    mgr->sub_game_cec->transition_mode_384 = 2;
    EnbSceneSwitch_StartFadeTransition(mgr, mgr->sub_game_cec, 0, 1, 0.5f, 0.5f);
    return 1;
}

/* 0x001E00A0 */
s32 EnbMainGameSceneMgr_BeginEvent(void *mgr_raw, void *event_obj) {
    EnbMainGameSceneMgr *mgr = mgr_raw;

    if (EnbEventSceneMgr_BeginEvent(mgr->event_mgr_cf8, event_obj) != 0) {
        EnbSceneSwitch_BeginTransition(mgr, mgr->event_mgr_cf8, 0.5f, 0.5f);
        return 1;
    }
    return 0;
}

/* 0x001E0100 */
s32 EnbMainGameSceneMgr_OpenShortcutMenu(void *mgr_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;

    mgr->sub_game_cec->transition_mode_384 = 2;
    EnbSceneSwitch_StartFadeTransition(mgr, mgr->sub_game_cec, 0, 1, 0.5f, 0.5f);
    return 1;
}

/* 0x001E0140 */
s32 EnbMainGameSceneMgr_BeginObjVision(void *mgr_raw, void *obj_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;
    u8 *assert_once;

    if (obj_raw != NULL) {
        mgr->obj_vision_cf4->target_obj_14 = obj_raw;
        EnbSceneSwitch_BeginTransition(mgr, mgr->obj_vision_cf4, 0.5f, 0.5f);
        return 1;
    }

    assert_once = (u8 *)kEnbRoData_Table_606;
    if (*assert_once != 0) {
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MainGame_cpp, 0x6DD, kEnbStr_OnMsg_BeginObjVision_pOb);
        *assert_once = ((u8)keep != 0) ? 1 : 0;
    }
    return 0;
}

/* 0x001E01C0 */
s32 EnbMainGameSceneMgr_OpenPauseMenu(void *mgr_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;

    mgr->sub_game_cec->transition_mode_384 = 2;
    EnbSceneSwitch_StartFadeTransition(mgr, mgr->sub_game_cec, 1, 1, 0.5f, 0.5f);
    return 1;
}

/* 0x001E0200 */
s32 EnbMainGameSceneMgr_OpenDramaScene(void *mgr_raw, s32 drama_id) {
    EnbMainGameSceneMgr *mgr = mgr_raw;
    u32 max_drama = (u32)gEnbGp_State_56;
    f32 fade_out;
    u8 *assert_once;

    if ((u32)drama_id < max_drama) {
        mgr->drama_cf0->drama_idx_1b8 = drama_id;
        fade_out = 0.5f;
        if (mgr->active_scene_10 == mgr->sub_game_cec && mgr->sub_game_cec->fade_timer_388 == 0.0f) {
            fade_out = 0.0f;
        }
        EnbSceneSwitch_StartFadeTransition(mgr, mgr->drama_cf0, 0, 1, fade_out, 0.5f);
        return 1;
    }

    assert_once = (u8 *)kEnbRoData_Table_605;
    if (*assert_once != 0) {
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MainGame_cpp, 0x6C0, (const char *)kEnbRoData_Table_2238);
        *assert_once = ((u8)keep != 0) ? 1 : 0;
    }
    return 0;
}

/* 0x001E02D0 */
s32 EnbMainGameSceneMgr_BeginNearestObjVision(void *mgr_raw, void *msg_obj_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;
    EnbMainGameMsgObjView *msg_obj = msg_obj_raw;
    void *spawn_pt;
    u8 *assert_once;

    spawn_pt = EnbGhostScene_FindNearestSpawnPoint(msg_obj->scene_10, &msg_obj->pos_100, 2.0f);
    if (spawn_pt != NULL) {
        EnbVoiceScene_BeginObjVision(mgr->monitor_scene_ce8, spawn_pt, msg_obj);
        EnbSceneSwitch_BeginTransition(mgr, mgr->monitor_scene_ce8, 0.5f, 0.5f);
        return 1;
    }

    assert_once = (u8 *)kEnbRoData_Table_604;
    if (*assert_once != 0) {
        const char *label = msg_obj->vtable->get_label(msg_obj);
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MainGame_cpp, 0x6A5, (const char *)kEnbRoData_Table_2239, label);
        *assert_once = ((u8)keep != 0) ? 1 : 0;
    }
    return 1;
}

/* 0x001E03B0 */
s32 EnbMainGameSceneMgr_SetWorldControlLock(void *mgr_raw, s32 lock_flag) {
    EnbMainGameSceneMgr *mgr = mgr_raw;

    if (mgr->world_30 != NULL) {
        EnbWorld_SetControlLock((u8 *)mgr->world_30 + 0x10, (lock_flag != 0) ? 1 : 0);
        return 1;
    }
    return 0;
}

/* 0x001E03F0 */
s32 EnbMainGameSceneMgr_DispatchMessage(void *mgr_raw, s32 msg_arg0, s32 msg_id, s32 msg_arg2, s32 msg_arg3) {
    EnbMainGameSceneMgr *mgr = mgr_raw;
    EnbMainGameSceneNode *doc;

    if (EnbSceneSwitch_DispatchMessage(mgr, msg_arg0, msg_id, msg_arg2, msg_arg3) != 0) {
        return 1;
    }
    doc = mgr->doc_2c;
    return doc->vtable->handle_msg(doc, msg_arg0, msg_id, msg_arg2, msg_arg3);
}

/* 0x001E0480 */
void EnbMainGameSceneMgr_StepUpdate(void *mgr_raw, void *sprite_cfg_raw, f32 dt) {
    EnbMainGameSceneMgr *mgr = mgr_raw;

    if (mgr->pause_flags_d04 != 0) {
        return;
    }
    if (mgr->step_ready_d05 != 0) {
        EnbSceneSwitch_StepFadeAndDraw(mgr, sprite_cfg_raw, dt);
        if (mgr->active_scene_10 == NULL) {
            mgr->vtable->on_slot_34(mgr);
            mgr->vtable->on_step(mgr);
            return;
        }
    }
    Sce_Mtap_Helper_2720(mgr->doc_2c, dt);
    EnbSceneSwitch_StepFadeAndDraw(mgr, sprite_cfg_raw, dt);
}

/* 0x001E0530 */
void EnbMainGameSceneMgr_ResetSubScenes(void *mgr_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;
    u32 clear_rgba = (0x80U << 24);

    EnbSceneSwitch_ResetAll(mgr);
    EnbDrawCore_SetClearColorOrFog(gEnbScene_MapEnvSystemPtr, &clear_rgba);
    EnbMainGameSceneMgr_DestroyChildren(mgr);
}

/* 0x001E06A0 */
void EnbMainGameSceneMgr_InitSubScenes(void *mgr_raw) {
    EnbMainGameSceneMgr *mgr = mgr_raw;
    u32 scope_guard = 0xFFFFFFFFU;
    void *world_mem;
    void *monitor_mem;
    void *sub_game_mem;
    void *drama_mem;
    EnbMainGameObjVisionScene *vision_mem;
    void *event_mem;
    void *ending_mem;
    void *game_over_mem;

    EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2240);
    EnbSceneSwitch_ClearSlots(mgr);
    EnbMainGameSceneMgr_DestroyChildren(mgr);
    mgr->pause_flags_d04 = 0;

    world_mem = EnbMainGameSceneMgr_AllocTag(0x23F0, kEnbRoData_Table_2241);
    if (world_mem != NULL) {
        world_mem = EnbWorld_Construct(world_mem, mgr->doc_2c);
    }
    mgr->world_30 = world_mem;
    EnbWorld_Reset(world_mem);
    EnbStayDataFullSub_LoadAll(&mgr->stay_sub_34);

    monitor_mem = EnbMainGameSceneMgr_AllocTag(0x2760, kEnbRoData_Table_2242);
    if (monitor_mem != NULL) {
        monitor_mem = EnbMonitorScreenScene_Construct(monitor_mem);
    }
    mgr->monitor_scene_ce8 = monitor_mem;

    sub_game_mem = EnbMainGameSceneMgr_AllocTag(0x38C, kEnbRoData_Table_2243);
    if (sub_game_mem != NULL) {
        sub_game_mem = EnbMainGameSubScene_Construct(sub_game_mem);
    }
    mgr->sub_game_cec = sub_game_mem;
    EnbSubGameScene_Construct(sub_game_mem, mgr->world_30, mgr->doc_2c, &mgr->stay_sub_34);

    drama_mem = EnbMainGameSceneMgr_AllocTag(0x1C0, kEnbRoData_Table_2244);
    if (drama_mem != NULL) {
        drama_mem = EnbDramaScene_Construct(drama_mem, mgr->world_30);
    }
    mgr->drama_cf0 = drama_mem;

    vision_mem = EnbMainGameSceneMgr_AllocTag(0x1C, kEnbRoData_Table_2245);
    if (vision_mem != NULL) {
        EnbRenderChainBinding_Init((void *)vision_mem, 0x610A);
        vision_mem->vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_373;
        vision_mem->sub_vtable_04 = gEnbData_Table_374;
        vision_mem->base_node_10.vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_375;
        vision_mem->world_18 = mgr->world_30;
        vision_mem->target_obj_14 = NULL;
    }
    mgr->obj_vision_cf4 = vision_mem;

    event_mem = EnbMainGameSceneMgr_AllocTag(0x1BC, kEnbRoData_Table_2246);
    if (event_mem != NULL) {
        event_mem = EnbEventSceneMgr_Construct(event_mem, &mgr->stay_sub_34);
    }
    mgr->event_mgr_cf8 = event_mem;

    ending_mem = EnbMainGameSceneMgr_AllocTag(0x48, kEnbRoData_Table_2247);
    if (ending_mem != NULL) {
        ending_mem = EnbEndingScene_Construct(ending_mem, mgr->world_30);
    }
    mgr->ending_d00 = ending_mem;

    game_over_mem = EnbMainGameSceneMgr_AllocTag(0x588, kEnbRoData_Table_2248);
    if (game_over_mem != NULL) {
        game_over_mem = EnbGameOverScene_Construct(game_over_mem);
    }
    mgr->game_over_cfc = game_over_mem;

    mgr->sub_game_cec->transition_mode_384 = 1;
    EnbSceneSwitch_BeginTransition(mgr, mgr->sub_game_cec, 0.5f, 0.5f);
    EnbMemTracker_DetachScope(&scope_guard, -1);
}

/* 0x001E0C70 */
void EnbFromLogoSub_Cleanup(void *scene_raw) {
    EnbMainGameSceneMgr *scene = scene_raw;

    EnbRenderChainBinding_Init((void *)scene, 0x6104);
    EnbSceneSwitch_ClearSlots(scene);
    scene->vtable = (const EnbMainGameSceneNodeVtable *)kEnbFromLogoScene_Vtable;
    scene->sub_vtable_04 = kEnbFromLogoScene_SubVtable;
    scene->doc_2c = NULL;
    scene->stay_sub_34.vtable = kEnbStayDataFull_SubVtable;
    scene->stay_sub_34.stream_slots = NULL;
    scene->stay_sub_34.stream_count = 0;
    scene->stay_sub_34.stream_owned = 0;
    EnbCamera_Construct(scene->stay_sub_34.camera_1c);
    CRT____construct_array(
        (u8 *)&scene->stay_sub_34.tail_c68 + 8,
        (void *)EnbVoiceMemoryItem_Construct,
        (void *)EnbVoiceMemory_Destroy,
        0x14,
        2);
    scene->stay_sub_34.tail_c68.holder_vtable_30 = kEnbAudioEmitterHolder_Vtable;
    scene->stay_sub_34.tail_c68.holder_tail_ptr_38 = (u8 *)&scene->stay_sub_34.tail_c68.holder_tail_ptr_38 + 0x10;
    scene->stay_sub_34.tail_c68.holder_flags_3c = 0;
    scene->stay_sub_34.tail_c68.holder_state_40 = 2;
    scene->stay_sub_34.tail_c68.holder_sub_vtable_34 = kEnbGhostActiveSlot_Vtable;
    EnbVoiceMemoryPair_ResetTail(&scene->stay_sub_34.tail_c68);
    EnbStayDataFullSub_ResetTimers(&scene->stay_sub_34);
    scene->world_30 = NULL;
    scene->sub_game_cec = NULL;
    scene->monitor_scene_ce8 = NULL;
    scene->drama_cf0 = NULL;
    scene->obj_vision_cf4 = NULL;
    scene->event_mgr_cf8 = NULL;
    scene->ending_d00 = NULL;
    scene->game_over_cfc = NULL;
    scene->pause_flags_d04 = 4;
    scene->step_ready_d05 = 0;
}

/* 0x001E0DD0 */
void *EnbVoiceMemoryItem_Construct(void *item_raw) {
    EnbMainGameVoiceItem *item = item_raw;

    item->vtable = kEnbVoiceMemory_Vtable;
    item->item_tag_04 = 0;
    item->item_state_08 = 0;
    item->owned_0c = 0;
    item->tail_val_10 = 0;
    return item;
}

/* 0x001E0E20 */
const void *EnbMainGameSceneMgr_GetMsgMap(void) {
    return kEnbRoData_Table_2218;
}

/* 0x001E0E30 */
s32 EnbMainGameSceneMgr_ClearGhostCmd(void *mgr_raw) {
    return EnbGhostCamSub_SendCmd(mgr_raw, 0);
}
