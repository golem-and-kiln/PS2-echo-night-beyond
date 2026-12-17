#include "field/poligeki_subgame_scenes.h"
#include "field/main_game_types.h"
#include "field/obj_vision_player_ctrl.h"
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


static void *EnbSubGame_AllocTag(s32 size, const u32 *tag_words) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_372);
        gEnbMemoryArena_Initialized = 1;
    }
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0, size, (const char *)tag_words);
}

static void EnbSubGame_DestroyNode(void *node_raw) {
    EnbMainGameDestructible *node = node_raw;

    if (node != NULL) {
        node->vtable->destroy(node, 1);
    }
}

static void EnbSubGame_InitListAndLinks(EnbMainGameSceneList *list, EnbMainGameLinkList *links) {
    u32 i;

    list->vtable = kEnbStayEntrySub_Vtable;
    list->entries = list->inline_entries;
    list->count = 0;
    list->capacity = 8;
    for (i = 0; i < 8; i++) {
        list->inline_entries[i].scene_ptr = NULL;
        list->inline_entries[i].tag_word = 0;
    }
    links->vtable = kEnbStayNodeSub_Vtable;
    links->items = links->inline_storage;
    links->count = 0;
    links->capacity = 16;
}

static void EnbSubGame_TriggerTitleFade(EnbMainGameSubScene *scene) {
    EnbMainGameEnvView *env = (void *)gEnbScene_DefaultEnvRootPtr->env_view;
    u32 fade_rgba = 0x00010101U;

    EnbEchoSoundSys_SetAllEmittersMute(gEnbEcho3_AppInstancePtr, 0);
    EnbGhostCamView_PushAltPreset(scene);
    EnbScreenFadeParams_Start(&scene->player_ctrl_1b8->fade_28, &fade_rgba, (f32)env->fade_cfg_74->fade_frames * 0.016666668f);
    EnbGhostActor_OnSpawnOrUpdateFlag((u8 *)scene->world_1b0 + 0x16A0, 0x530, 1);
    scene->player_ctrl_1b8->wait_frames_44 = 0;
}

static void EnbSubGame_FadeOutToChild(EnbMainGameSubScene *scene, EnbMainGameSceneNode *child_node, s32 wait_flag) {
    EnbMainGameEnvView *env = (void *)gEnbScene_DefaultEnvRootPtr->env_view;
    u32 alpha_byte = (u8)(u32)(128.0f * env->fade_cfg_74->fade_alpha);
    u32 fade_rgba = (alpha_byte << 24) | 0x00010101U;

    if (child_node != scene->shortcut_menu_378) {
        EnbEchoSoundSys_SetAllEmittersMute(gEnbEcho3_AppInstancePtr, 1);
        EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 1.5f);
    }
    scene->active_menu_370 = child_node;
    EnbSceneMgrA_InitSubsystems((void *)scene, (void *)((u8 *)scene + 0x1BC), 1);
    EnbScreenFadeParams_Start(&scene->player_ctrl_1b8->fade_28, &fade_rgba, 0.0f);
    scene->player_ctrl_1b8->wait_frames_44 = wait_flag;
}

/* 0x001E0E40 */
void EnbDramaScene_Reset(void *scene_raw) {
    EnbMainGameDramaScene *scene = scene_raw;

    EnbGhostScene_ClearAndReset(scene);
    EnbTitleSceneMgr_CleanupSub(scene->view_1bc);
}

/* 0x001E0E70 */
void EnbDramaScene_StepEnter(void *scene_raw) {
    EnbMainGameDramaScene *scene = scene_raw;
    const u8 *const *table_ptr;
    const u8 *entry;
    void *loaded_scene;

    if (scene->view_1bc == NULL) {
        return;
    }
    table_ptr = (const u8 *const *)gEnbGp_State_55;
    entry = *table_ptr + (u32)scene->drama_idx_1b8 * 0x34U;
    loaded_scene = EnbWorld_SwitchScene(scene->world_1b0, (const char *)(entry + 2));
    EnbWorld_TrimOldestScene(scene->world_1b0);
    if (loaded_scene != NULL) {
        if (EnbDramaView_LoadCutscene(scene->view_1bc, entry, (s32)(sptr)loaded_scene, 8) != 0) {
            EnbSceneMgrA_InitSubsystems((void *)scene, (void *)scene->view_1bc, 0);
        }
    }
}

/* 0x001E0F20 */
void *EnbDramaScene_Construct(void *scene_raw, void *world_raw) {
    EnbMainGameDramaScene *scene = scene_raw;
    u32 i;
    void *view_mem;

    EnbRenderChainBinding_Init((void *)scene, 0x4D2);
    EnbSubGame_InitListAndLinks(&scene->list_10, &scene->links_60);
    for (i = 0; i < 8; i++) {
        scene->list_10.inline_entries[i].scene_ptr = NULL;
    }
    EnbSceneMgrA_InitSubChannels(scene);
    scene->vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_367;
    scene->sub_vtable_04 = gEnbData_Table_368;
    scene->world_1b0 = world_raw;
    scene->drama_idx_1b8 = 0;
    scene->view_1bc = NULL;
    view_mem = EnbSubGame_AllocTag(0x2710, kEnbRoData_Table_2244);
    if (view_mem != NULL) {
        view_mem = EnbDramaView_Construct(view_mem);
    }
    scene->view_1bc = view_mem;
    return scene;
}

/* 0x001E10B0 */
const void *EnbDramaScene_GetMsgMap(void) {
    return kEnbRoData_Table_2215;
}

/* 0x001E10C0 */
void EnbSubGameScene_OnGameOverMsg(void *scene_raw, void *msg_param) {
    EnbMainGameSubScene *scene = scene_raw;
    s32 item_val = (s32)(sptr)msg_param;
    u32 packed_msg;
    s32 handled = 0;

    EnbSubGame_TriggerTitleFade(scene);
    if (scene->world_1b0 == NULL) {
        return;
    }
    packed_msg = 0x004E0000U | (((u32)item_val + 0x100U) & 0xFFFFU);
    {
        EnbMainGameSceneNode *reverb_node = (void *)((u8 *)scene->world_1b0 + 0x10);
        if (reverb_node->vtable->handle_msg(reverb_node, 0x63, (s32)packed_msg, 0, 0) != 0) {
            handled = 1;
        }
    }
    {
        EnbMainGameWorldView *world = scene->world_1b0;
        if (world->event_target_2140 != NULL) {
            if (world->event_target_2140->vtable->handle_msg(world->event_target_2140, 0x63, (s32)packed_msg, 0, 0) != 0) {
                u8 key_byte = ((u32)item_val < 0x64U) ? (u8)(u32)item_val : 0;
                const EnbPaletteSlotEntry *slot = EnbPaletteLookupBank_GetByByteKey((const void *)gEnbScene_ActiveDataLoader, &key_byte);
                const u32 *slot_word = (const void *)slot;

                if ((u32)item_val < 0x64U) {
                    handled = 1;
                }
                if (*slot_word != 0) {
                    u8 rm_byte = ((u32)item_val < 0x64U) ? (u8)(u32)item_val : 0;
                    EnbDocument_RemoveItemByte(scene->doc_1b4, &rm_byte);
                }
            }
        }
    }
    if (handled != 0) {
        scene->player_ctrl_1b8->wait_frames_44 = 3;
    } else {
        EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x51C, 1);
    }
}

/* 0x001E1280 */
s32 EnbSubGameScene_OnEndingMsg(void *scene_raw) {
    EnbGhostCamSub_SendCmd(scene_raw, 0);
    return 1;
}

/* 0x001E12A0 */
void EnbSubGameScene_OnToTitleMsg(void *scene_raw, void *msg_param) {
    EnbMainGameSubScene *scene = scene_raw;

    (void)msg_param;
    EnbSubGame_TriggerTitleFade(scene);
}

/* 0x001E1340 */
s32 EnbSubGameScene_OnReturnTitleMsg(void *scene_raw) {
    EnbGhostCamSub_SendCmd(scene_raw, 1);
    return 1;
}

/* 0x001E1360 */
s32 EnbSubGameScene_OnEnterMainMsg(void *scene_raw) {
    EnbMainGameSubScene *scene = scene_raw;
    EnbMainGameSceneNode *top_scene;

    if (scene->list_10.count != 1) {
        return 0;
    }
    top_scene = scene->list_10.entries[scene->list_10.count - 1].scene_ptr;
    if ((void *)top_scene != (void *)scene->player_ctrl_1b8) {
        return 0;
    }
    EnbSubGame_FadeOutToChild(scene, scene->pause_menu_380, 1);
    return 1;
}

/* 0x001E14C0 */
s32 EnbSubGameScene_OnMapChangeMsg(void *scene_raw, void *param_raw) {
    EnbMainGameSubScene *scene = scene_raw;
    EnbMainGameMapChangeParam *param = param_raw;
    EnbMainGameVisorUnitView *world = scene->world_1b0;
    u8 *assert_once;
    u8 str_a[16];
    u8 str_b[16];

    if (param == NULL) {
        assert_once = (u8 *)kEnbRoData_Table_583;
        if (*assert_once != 0) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MainGame_cpp, 0x464, kEnbStr_OnMsg_MapChange_pParam_0);
            *assert_once = ((u8)keep != 0) ? 1 : 0;
        }
        return 0;
    }
    if ((world->flags_15fc & 0x02U) == 0) {
        assert_once = (u8 *)kEnbRoData_Table_584;
        if (*assert_once != 0) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MainGame_cpp, 0x469, (const char *)kEnbRoData_Table_2249);
            *assert_once = ((u8)keep != 0) ? 1 : 0;
        }
        return 0;
    }
    EnbString_InitEmpty(str_a);
    EnbString_Format(str_a, kEnbStr_m_03d_02d_2, param->map_id / 100, param->map_id % 100);
    EnbString_AssignCStr(str_b, EnbString_CStr(str_a));
    EnbDocument_SetCurrentMapTag(scene->doc_1b4, (const char *)str_b, (s32)(sptr)param->entry_name);
    EnbGhostCamSub_SendCmd(scene, 2);
    return 1;
}

/* 0x001E1620 */
s32 EnbSubGameScene_OnDoorChangeMsg(void *scene_raw, void *msg_obj_raw) {
    EnbMainGameSubScene *scene = scene_raw;
    EnbMainGameMsgObjView *msg_obj = msg_obj_raw;
    EnbMainGameSceneNode *top_scene;
    EnbMainGameVisorUnitView *world;
    EnbMainGameSpawnEntryView *spawn;
    u8 *assert_once;

    top_scene = (scene->list_10.count == 0) ? NULL : scene->list_10.entries[scene->list_10.count - 1].scene_ptr;
    if ((void *)top_scene != (void *)scene->player_ctrl_1b8) {
        assert_once = (u8 *)kEnbRoData_Table_581;
        if (*assert_once != 0) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MainGame_cpp, 0x43B, (const char *)kEnbRoData_Table_2250);
            *assert_once = ((u8)keep != 0) ? 1 : 0;
        }
        return 0;
    }
    world = scene->world_1b0;
    if ((world->flags_15fc & 0x02U) == 0) {
        assert_once = (u8 *)kEnbRoData_Table_582;
        if (*assert_once != 0) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MainGame_cpp, 0x440, (const char *)kEnbRoData_Table_2251);
            *assert_once = ((u8)keep != 0) ? 1 : 0;
        }
        return 0;
    }
    spawn = EnbGhostScene_FindNearestSpawnEntry(msg_obj->scene_10, &msg_obj->pos_100, 1.0f);
    if (spawn != NULL) {
        EnbDocument_SetCurrentMapTag(scene->doc_1b4, spawn->map_name_38, spawn->spawn_idx_48);
        EnbGhostActor_OnSpawnOrUpdateFlag(scene->player_ctrl_1b8, 0x51D, (s32)(sptr)msg_obj);
        EnbGhostActor_OnSpawnOrUpdateFlag(msg_obj, 0x517, 0);
        EnbGhostCamSub_SendCmd(scene, 2);
    } else {
        EnbGhostActor_OnSpawnOrUpdateFlag(msg_obj, 0x518, 0);
    }
    return 1;
}

/* 0x001E17A0 */
void EnbSubGameScene_EnterPauseMenu(void *scene_raw) {
    EnbMainGameSubScene *scene = scene_raw;

    EnbSubGame_FadeOutToChild(scene, scene->save_menu_37c, 1);
}

/* 0x001E18B0 */
void EnbSubGameScene_EnterMainMenu(void *scene_raw) {
    EnbMainGameSubScene *scene = scene_raw;
    EnbMainGameEnvView *env = (void *)gEnbScene_DefaultEnvRootPtr->env_view;
    u32 alpha_byte = (u8)(u32)(128.0f * env->fade_cfg_74->fade_alpha);
    u32 fade_rgba = (alpha_byte << 24) | 0x00010101U;

    scene->active_menu_370 = scene->shortcut_menu_378;
    EnbSceneMgrA_InitSubsystems((void *)scene, (void *)((u8 *)scene + 0x1BC), 1);
    EnbScreenFadeParams_Start(&scene->player_ctrl_1b8->fade_28, &fade_rgba, 0.0f);
    scene->player_ctrl_1b8->wait_frames_44 = 1;
    EnbGhostActor_OnSpawnOrUpdateFlag((u8 *)scene->world_1b0 + 0x16A0, 0x530, 0);
}

/* 0x001E1990 */
void EnbSubGameScene_EnterSaveMenu(void *scene_raw) {
    EnbMainGameSubScene *scene = scene_raw;

    EnbSubGame_FadeOutToChild(scene, scene->main_menu_374, 1);
}

/* 0x001E1AA0 */
void EnbDramaStage_Exit(void *scene_raw) {
    EnbMainGameSubScene *scene = scene_raw;
    EnbMainGameWorldView *world;

    EnbGhostScene_ClearAndReset(scene);
    world = scene->world_1b0;
    if (world != NULL && world->active_ghost_scene_20 != NULL) {
        EnbGhostScene_SetActive(world->active_ghost_scene_20, 0);
    }
}

/* 0x001E1AF0 */
void EnbDramaStage_Step(void *scene_raw, void *input_raw, f32 dt) {
    EnbMainGameSubScene *scene = scene_raw;

    EnbGhostScene_StepCam(scene, input_raw, dt);
    scene->fade_timer_388 += dt;
}

/* 0x001E1B30 */
void EnbDramaStage_Enter(void *scene_raw) {
    EnbMainGameSubScene *scene = scene_raw;
    EnbMainGameWorldView *world = scene->world_1b0;
    EnbDocument *doc_cache;
    u8 tag_buf[16];

    EnbSceneMgrA_InitSubChannels(scene);
    scene->fade_timer_388 = 0.0f;
    doc_cache = world->doc_cache_22f0;
    if (scene->transition_mode_384 == 2) {
        EnbDocument_FormatCurrentMapTag(tag_buf, doc_cache);
        EnbWorld_EnterScene(scene->world_1b0, (const char *)tag_buf);
    } else if (scene->transition_mode_384 == 1) {
        EnbWorld_DeactivateCurrentScene(scene->world_1b0);
        EnbWorld_UnloadAllScenes(scene->world_1b0);
        EnbDocument_FormatCurrentMapTag(tag_buf, doc_cache);
        EnbWorld_TransitionToScene(scene->world_1b0, (const char *)tag_buf, EnbDocument_GetGlobalFlag99High(doc_cache));
    } else {
        EnbWorld_DeactivateCurrentScene(scene->world_1b0);
        EnbWorld_UnloadAllScenes(scene->world_1b0);
        EnbDocument_FormatCurrentMapTag(tag_buf, doc_cache);
        EnbWorld_TransitionToEntry(scene->world_1b0, (const char *)tag_buf, EnbDocument_GetGlobalFlag99High(doc_cache));
    }
    EnbSceneMgrA_InitSubsystems((void *)scene, (void *)scene->player_ctrl_1b8, 0);
    if (scene->world_1b0 != NULL) {
        EnbMainGameWorldView *w = scene->world_1b0;
        if (w->active_ghost_scene_20 != NULL) {
            EnbGhostScene_SetActive(w->active_ghost_scene_20, 1);
        }
    }
}

/* 0x001E1C50 */
void *EnbSubGameScene_Construct(void *scene_raw, void *world_raw, void *doc_raw, void *stay_sub_raw) {
    EnbMainGameSubScene *scene = scene_raw;
    u32 scope_guard = 0xFFFFFFFFU;
    void *ctrl_mem;
    EnbMainGamePlayerCtrlScene *ctrl;
    void *filter_mem;
    void *main_menu_mem;
    void *shortcut_mem;
    void *save_mem;
    void *pause_mem;

    EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2243);
    EnbSceneMgrA_InitSubChannels(scene);
    EnbSubGame_DestroyNode(scene->pause_menu_380);
    EnbSubGame_DestroyNode(scene->save_menu_37c);
    EnbSubGame_DestroyNode(scene->main_menu_374);
    EnbSubGame_DestroyNode(scene->shortcut_menu_378);
    EnbSubGame_DestroyNode(scene->player_ctrl_1b8);

    scene->world_1b0 = world_raw;
    scene->doc_1b4 = doc_raw;
    scene->player_ctrl_1b8 = NULL;
    scene->main_menu_374 = NULL;
    scene->shortcut_menu_378 = NULL;
    scene->save_menu_37c = NULL;
    scene->pause_menu_380 = NULL;
    scene->transition_mode_384 = 1;
    scene->fade_timer_388 = 0.0f;

    ctrl_mem = EnbSubGame_AllocTag(0x78, kEnbRoData_Table_2252);
    if (ctrl_mem != NULL) {
        ctrl_mem = EnbPlayerCtrlScene_Construct(ctrl_mem, scene->world_1b0, stay_sub_raw);
    }
    scene->player_ctrl_1b8 = ctrl_mem;
    ctrl = scene->player_ctrl_1b8;
    EnbSubGame_DestroyNode(ctrl->field_filter_3c);
    ctrl->mode_14 = 0;
    ctrl->sub_mode_18 = 0;
    ctrl->sub_word_1c = 0;
    ctrl->field_filter_3c = NULL;
    ctrl->sub_70 = NULL;
    ctrl->stop_caller_74 = NULL;
    ctrl->time_stopped_20 = 0;
    ctrl->wait_frames_44 = 0;
    ctrl->step_phase_48 = 0;

    filter_mem = EnbSubGame_AllocTag(0x08, (const u32 *)kEnbStr_FieldFilter);
    if (filter_mem != NULL) {
        filter_mem = EnbFlickerFilter5_Construct(filter_mem);
    }
    ctrl->field_filter_3c = filter_mem;

    main_menu_mem = EnbSubGame_AllocTag(0x8D0, kEnbRoData_Table_2253);
    if (main_menu_mem != NULL) {
        main_menu_mem = EnbMainMenuScene_Construct(main_menu_mem, doc_raw);
    }
    scene->main_menu_374 = main_menu_mem;

    shortcut_mem = EnbSubGame_AllocTag(0xA58, kEnbRoData_Table_2254);
    if (shortcut_mem != NULL) {
        shortcut_mem = EnbShortcutMenu_Construct(shortcut_mem, (u8 *)doc_raw + 0x914);
    }
    scene->shortcut_menu_378 = shortcut_mem;
    EnbShortcutMenu_Reset(shortcut_mem);

    save_mem = EnbSubGame_AllocTag(0x9D4, kEnbRoData_Table_2255);
    if (save_mem != NULL) {
        save_mem = EnbSaveScene_Construct(save_mem);
    }
    scene->save_menu_37c = save_mem;

    pause_mem = EnbSubGame_AllocTag(0x14, kEnbRoData_Table_2256);
    if (pause_mem != NULL) {
        pause_mem = EnbPauseScene_Construct(pause_mem);
    }
    scene->pause_menu_380 = pause_mem;

    EnbMemTracker_DetachScope(&scope_guard, -1);
    return (void *)(sptr)1;
}

/* 0x001E20B0 */
void *EnbMainGameSubScene_Construct(void *scene_raw) {
    EnbMainGameSubScene *scene = scene_raw;

    EnbRenderChainBinding_Init((void *)scene, 0x6105);
    EnbSubGame_InitListAndLinks(&scene->list_10, &scene->links_60);
    EnbSceneMgrA_InitSubChannels(scene);
    scene->vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_369;
    scene->sub_vtable_04 = gEnbData_Table_370;
    EnbDramaView_Construct((u8 *)scene + 0x1BC);
    scene->world_1b0 = NULL;
    scene->doc_1b4 = NULL;
    scene->player_ctrl_1b8 = NULL;
    scene->main_menu_374 = NULL;
    scene->shortcut_menu_378 = NULL;
    scene->save_menu_37c = NULL;
    scene->pause_menu_380 = NULL;
    scene->transition_mode_384 = 1;
    scene->fade_timer_388 = 0.0f;
    return scene;
}

/* 0x001E21E0 */
void *EnbMainGameSubScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainGameSubScene *scene = self_raw;

    if (scene != NULL) {
        scene->vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_371;
        scene->sub_vtable_04 = gEnbData_Table_372;
        scene->links_60.vtable = kEnbStayNodeBase_Vtable;
        scene->list_10.vtable = kEnbStayEntryBase_Vtable;
        scene->vtable = (const EnbMainGameSceneNodeVtable *)kEnbSceneMgrA_Vtable;
        scene->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems((void *)scene, 0);
        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_372);
                gEnbMemoryArena_Initialized = 1;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0, scene);
        }
    }
    return scene;
}

/* 0x001E2330 */
const void *EnbSubGameScene_GetMsgMap(void) {
    return kEnbRoData_Table_2199;
}

/* 0x001E2340 */
void EnbDramaView_Reset(void *view_raw) {
    EnbMainGameDramaView *view = view_raw;

    EnbGhostScene_ClearAndReset(view);
    view->state_1b0 = 0;
    view->sub_1b4 = NULL;
}

/* 0x001E2370 */
void EnbDramaView_OnDraw(void *view_raw) {
    EnbMainGameDramaView *view = view_raw;

    if (view->state_1b0 == 3) {
        return;
    }
}

/* 0x001E23E0 */
void EnbDramaView_Step(void *view_raw, void *input_raw, f32 dt) {
    EnbMainGameDramaView *view = view_raw;
    s32 st = view->state_1b0;

    if (st == 0) {
        view->state_1b0 = 1;
    } else if (st == 1) {
        view->state_1b0 = 2;
    } else if (st == 2) {
        if (view->sub_1b4 != NULL) {
            EnbSceneMgrA_InitSubsystems((void *)view, view->sub_1b4, 1);
        }
        view->state_1b0 = 3;
        EnbGhostScene_StepCam(view, input_raw, dt);
    } else if (st == 3) {
        EnbGhostScene_StepCam(view, input_raw, dt);
    }
}

/* 0x001E2490 */
void EnbDramaView_Enter(void *view_raw) {
    EnbMainGameDramaView *view = view_raw;

    EnbSceneMgrA_InitSubChannels(view);
    view->state_1b0 = 0;
}

/* 0x001E24C0 */
void *EnbDramaView_Construct(void *view_raw) {
    EnbMainGameDramaView *view = view_raw;

    EnbRenderChainBinding_Init((void *)view, 0x6116);
    EnbSubGame_InitListAndLinks(&view->list_10, &view->links_60);
    EnbSceneMgrA_InitSubChannels(view);
    view->vtable = (const EnbMainGameSceneNodeVtable *)gEnbData_Table_371;
    view->sub_vtable_04 = gEnbData_Table_372;
    view->state_1b0 = 0;
    view->sub_1b4 = NULL;
    return view;
}
