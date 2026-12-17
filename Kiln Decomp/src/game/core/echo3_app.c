/* Root Echo Night: Beyond application lifecycle, main loop, IOP boot, and debug integration. */

#include <stdarg.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "core/echo3_app.h"
#include "core/task_profiler.h"
#include "menu/debug_menu.h"
#include "field/scene_entry_cleanup.h"

static void enb_ensure_memory_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_task_hook_list_push(EnbTaskHookList *list, EnbTaskHookNode *node) {
    if (list->count < list->capacity) {
        list->items[list->count] = node;
        list->count++;
    }
}

static void enb_init_debug_toggle_item(EnbDebugPanel *menu_panel, EnbDebugPanel *parent_panel, u8 *target_byte, const char *label_fmt) {
    EnbDebugComboBox *item;

    (void)menu_panel;
    enb_ensure_memory_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox);
    if (item != NULL) {
        s32 i;

        EnbTweakerIntItem_Init(item, label_fmt, &item->selected_index, 0, 1, 1, 1);
        item->vtable = &kEnbDebugComboBox_Vtable;
        item->target_byte = target_byte;
        item->options = kEnbDebug_OnOffOptions;
        item->selected_index = -1;
        if (item->max_option_index >= 0) {
            for (i = 0; i <= item->max_option_index; ++i) {
                if ((u8)item->options[i].value == *target_byte) {
                    item->selected_index = i;
                    break;
                }
            }
        }
    }
    parent_panel->vtable->add_child(parent_panel, item, 1);
}

static void enb_reset_scene_mgr_b(EnbSceneMgrB *mgr_b) {
    const void *vt = kEnbSceneMgrB_DerivedVtable;
    mgr_b->vtable = vt;
    mgr_b->sub_vtable_14 = kEnbSceneMgrB_SubDerivedVtable;
    mgr_b->sub_vtable_14 = kEnbSceneMgrB_SubBaseVtable;
    vt = kEnbSceneMgrB_Vtable;
    mgr_b->vtable = vt;
}

/* 0x00130DD0 */
void EnbEcho3App_RequestDebugBreak(EnbEcho3App *app) {
    app->debug_break_requested = 1U;
}

/* 0x00130DE0 */
void EnbEcho3App_NoopStep(EnbEcho3App *app) {
    (void)app;
}

/* 0x00130DF0 */
void EnbEcho3App_InitDebugMenu(EnbEcho3App *app) {
    EnbDebugPanel *debug_param_panel;
    EnbDebugPanel *draw_group;

    app->debug_menu_open = 0U;
    if (app->debug_menu == NULL) {
        EnbDebugPanel *panel;

        enb_ensure_memory_arena();
        panel = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x470, kEnbStr_MainDebugMenu);
        if (panel != NULL) {
            panel = EnbDebugPanel_Construct(panel);
        }
        app->debug_menu = panel;
    }

    debug_param_panel = EnbTweakerFolder_Create(app->debug_menu, kEnbStr_DebugMenuParam);
    EnbStayData_AttachDebugMenu(&app->stay_data.loader, debug_param_panel);
    EnbDebugMenu_AddCommandLabel(app->debug_menu, app, &kEnbPtmf_RequestDebugBreak, 0U, kEnbStr_DebugMenuStep);
    draw_group = EnbTweakerFolder_Create(app->debug_menu, kEnbStr_DebugMenuDrawSystem);
    EnbDrawSystem_AttachDebugPanel(app->draw_sys, draw_group);
}

/* 0x00131350 */
void EnbEcho3App_InitHardwareAndIop(EnbEcho3App *app) {
    char base_path_buf[0x110];
    char sound_path_buf[0x110];
    u32 i;

    sceSifInitRpc(0);
    sceSifInitIopHeap();
    sceFsReset();
    EnbIop_InitChannels(app, 2);

    for (i = 0U; i < 10U; ++i) {
        const char *path = EnbPathStatic_Format(base_path_buf, 10, kEnbIop_BaseIrxModules[i]);
        EnbIop_LoadModule(path, 0, NULL);
    }
    for (i = 0U; i < 4U; ++i) {
        const char *path = EnbPathStatic_Format(sound_path_buf, 11, kEnbIop_SoundIrxModules[i]);
        EnbIop_LoadModule(path, 0, NULL);
    }

    EE_T0_MODE = 0x1C1U;
    EE_T0_COMP = 0xEA60U;
    gEnbProfile_TimerScale = 0xEA60U;
    gEnbProfile_TimerOverflowCount = 0U;
    AddIntcHandler(9, EnbProfile_TimerIntcHandler, -1);
    Sce_InternalHelper_531(9);

    SCE__sceDevVif0Reset();
    sceDevVu0Reset();
    sceGsResetPath();
    sceDmaReset(1);
    EnbGs_InitDisplayDefaults();
}

/* 0x00131490 */
s32 EnbEcho3App_FadeIn(EnbEcho3App *app, s32 frames) {
    EnbDrawSystem *draw_sys = app->draw_sys;
    u32 start_color = 0x00010101U;
    u32 target_color = ENB_FADE_DARK_RGBA;

    EnbScreenFadeParams_SetImmediate(&draw_sys->fade_ctrl, &start_color);
    EnbScreenFadeParams_Start(&draw_sys->fade_ctrl, &target_color, 0.016666668f * (f32)frames);
    return 1;
}

/* 0x00131510 */
s32 EnbEcho3App_FadeOut(EnbEcho3App *app, s32 frames) {
    EnbDrawSystem *draw_sys = app->draw_sys;
    u32 target_color = 0x00010101U;

    EnbScreenFadeParams_Start(&draw_sys->fade_ctrl, &target_color, 0.016666668f * (f32)frames);
    return 1;
}

/* 0x00131560 */
s32 EnbEcho3App_InvokeSceneCheck(EnbEcho3App *app, s32 a1, s32 a2, s32 a3, s32 a4) {
    if (app->scene_mgr_a.vtable->slot_10(&app->scene_mgr_a) != 0) {
        return 1;
    }
    return Crt_PureVirtualCallTrap(app, a1, a2, a3, a4);
}

/* 0x001315F0 */
u32 EnbEcho3App_PollDebugBreak(EnbEcho3App *app, const char *fmt, u32 button_mask) {
    u8 prev_overlay;

    app->debug_step_counter += 1;
    if (app->step_break_enabled == 0U) {
        return button_mask;
    }

    prev_overlay = app->print_sys->overlay_enabled;
    app->print_sys->overlay_enabled = 1U;
    do {
        EnbDrawCore_ResetFrame(app->draw_sys);
        EnbPadSpriteCtrl_Update(app->pad_ctrl, app->delta_time);
        EnbPrintSystem_Printf(app->print_sys, kEnbStr_ErrCnt_d, app->debug_step_counter);
        EnbPrintSystem_Printf(app->print_sys, fmt);
        EnbDrawSystem_EndFrame(app->draw_sys);
    } while ((button_mask & app->pad_ctrl->pad_input.buttons_down) == 0U);

    EnbDrawCore_ResetFrame(app->draw_sys);
    app->print_sys->overlay_enabled = prev_overlay;
    return app->pad_ctrl->pad_input.buttons_down;
}

/* 0x00131700 */
void EnbEcho3App_RunStep(EnbEcho3App *app) {
    while (app->quit_flag == 0U) {
        u32 now_ticks;
        s32 raw_steps;
        f32 dt;
        u8 scope_pad[4];
        u8 scope_mc[4];
        u8 scope_snd[4];
        u8 scope_draw[4];
        u8 scope_post[4];
        s32 i;

        app->prev_ticks = app->cur_ticks;
        now_ticks = EE_T0_COUNT + gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale;
        app->cur_ticks = now_ticks;
        raw_steps = (s32)(((u64)(now_ticks - app->prev_ticks) * 0xD1B71759ULL) >> 49) + 1;
        app->frame_steps = *EnbMath_ClampS32Ptr(&kEnbProfile_MinStepFrames, &raw_steps, &kEnbProfile_MaxStepFrames);

        dt = 0.016666668f * (f32)app->frame_steps;
        app->delta_time = dt;
        app->total_elapsed_time += dt;
        app->fps_frame_count += 1;
        app->fps_accum_time += dt;
        if (app->fps_accum_time >= 1.0f) {
            app->measured_fps = (f32)app->fps_frame_count / app->fps_accum_time;
            app->fps_frame_count = 0;
            app->fps_accum_time -= 1.0f;
        }
        app->total_frame_count += 1U;

        EnbDrawCore_ResetFrame(app->draw_sys);

        EnbProfileScope_Enter(scope_pad, 0U);
        EnbPadSpriteCtrl_Update(app->pad_ctrl, dt);
        EnbProfileScope_Exit(scope_pad, -1);

        EnbProfileScope_Enter(scope_mc, 1U);
        EnbMemCardManager_Update(app->memcard_mgr, dt);
        EnbProfileScope_Exit(scope_mc, -1);

        EnbProfileScope_Enter(scope_snd, 2U);
        EnbEchoSoundSys_Update(app->sound_sys, dt);
        EnbProfileScope_Exit(scope_snd, -1);

        app->update_tasks.locked_flag = 1U;
        for (i = 0; i < app->update_tasks.count; ++i) {
            EnbTaskHookNode *node = app->update_tasks.items[i];
            node->vtable->on_update(node);
        }
        app->update_tasks.locked_flag = 0U;

        if (app->debug_break_requested != 0U) {
            app->scene_mgr_a.vtable->slot_2c(&app->scene_mgr_a, &app->pad_ctrl->sprite_cfg, dt);
            app->scene_mgr_b.mgr.vtable->slot_0c(&app->scene_mgr_b.mgr);
        }

        app->update_tasks.locked_flag = 1U;
        for (i = 0; i < app->update_tasks.count; ++i) {
            EnbTaskHookNode *node = app->update_tasks.items[i];
            node->vtable->on_late_update(node);
        }
        app->update_tasks.locked_flag = 0U;

        EnbProfileScope_Enter(scope_draw, 5U);
        EnbDrawCore_EnqueueOrderNode(app->draw_sys, 5, &app->update_tasks);
        app->scene_mgr_c.vtable->slot_10(&app->scene_mgr_c);
        EnbProfileScope_Exit(scope_draw, -1);

        EnbProfileScope_Enter(scope_post, 4U);
        app->scene_mgr_a.vtable->slot_30(&app->scene_mgr_a);
        app->scene_mgr_b.mgr.vtable->slot_10(&app->scene_mgr_b.mgr);
        EnbProfileScope_Exit(scope_post, -1);

        app->update_tasks.locked_flag = 1U;
        for (i = 0; i < app->update_tasks.count; ++i) {
            EnbTaskHookNode *node = app->update_tasks.items[i];
            node->vtable->on_post_update(node);
        }
        app->update_tasks.locked_flag = 0U;

        EnbDrawSystem_EndFrame(app->draw_sys);
    }

    EnbEchoSoundSys_Shutdown(app->sound_sys);
    EnbDrawCore_SyncAndShutdown(app->draw_sys);
    if (app->scene_ctrl != NULL) {
        app->scene_ctrl->vtable->destroy(app->scene_ctrl, 1);
    }
    app->scene_ctrl = NULL;
}

/* 0x00131AE0 */
s32 EnbEcho3App_InitSubsystems(EnbEcho3App *app) {
    char ioprp_path[0x40];
    u8 mem_scope_stay[4];
    u8 mem_scope_app[4];
    EnbDebugPanel *debug_menu;
    EnbDebugPanel *mem_panel;
    EnbDebugGsRegPanel *gs_panel;
    EnbFileManager *file_mgr;
    EnbPadSpriteCtrl *pad_ctrl;
    void *mc_mgr;
    EnbDrawSystem *draw_sys;
    EnbDrawSystemBase *print_sys;
    EnbEchoSoundSystem *sound_sys;
    EnbSceneController *scene_ctrl;
    void *test_task;
    EnbPerfCounterTask *perf_task;
    const char *first_arg;

    app->cmdline_block.vtable->slot_0c(&app->cmdline_block);
    EnbDebugTag_Format(ioprp_path, kEnbStr_cdrom0_IOP_IOPRP270_IMG_);
    first_arg = EnbStr_AdvancePtr(app->cmdline_block.raw_args, 0);
    if (*first_arg != '\0') {
        CRT__strcpy(ioprp_path, first_arg);
    }

    EnbIop_RebootFromImg(app, ioprp_path);
    EnbBootConfig_Init(&app->boot_cfg);
    EnbBootConfig_ParseArgs(&app->boot_cfg, &app->cmdline_block);
    EnbBootConfig_Shutdown(&app->boot_cfg);
    EnbEcho3App_InitHardwareAndIop(app);

    enb_ensure_memory_arena();
    app->mem_arena = &gEnbMemoryArena;
    EnbMemoryArena_InitHeaps(app->mem_arena);

    enb_ensure_memory_arena();
    debug_menu = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x470, kEnbStr_MainDebugMenu);
    if (debug_menu != NULL) {
        debug_menu = EnbDebugPanel_Construct(debug_menu);
    }
    app->debug_menu = debug_menu;

    enb_ensure_memory_arena();
    debug_menu = app->debug_menu;
    enb_init_debug_toggle_item(debug_menu, debug_menu, &app->fade_in_debug_menu, kEnbStr_DebugMenuFadeFmt);
    enb_init_debug_toggle_item(debug_menu, debug_menu, &app->pause_in_debug_menu, kEnbStr_DebugMenuPauseFmt);

    mem_panel = EnbTweakerFolder_Create(app->debug_menu, kEnbStr_DebugMenuMemory);
    EnbMemoryArena_CreateTracker(app->mem_arena, mem_panel);
    EnbMemTracker_TagPtr(mem_scope_app, kEnbStr_Echo3App);

    app->mem_debug_panel = EnbDebugPanel_AddSubPanel(app->debug_menu, kEnbStr_DebugMenuVramViewer);

    enb_ensure_memory_arena();
    gs_panel = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x578, kEnbStr_GsRegEditot);
    if (gs_panel != NULL) {
        EnbDebugGsRegPanel_Construct(gs_panel);
        gs_panel->vtable = &kEnbDebugGsRegPanel_Vtable;
        {
            const void *list_vt = kEnbDebugGsListBase_Vtable;
            gs_panel->subpanel_list.vtable = list_vt;
            gs_panel->subpanel_list.items = gs_panel->subpanel_list.inline_items;
            gs_panel->subpanel_list.count = 0;
            gs_panel->subpanel_list.capacity = 64;
            list_vt = kEnbDebugGsListDerived_Vtable;
            gs_panel->subpanel_list.vtable = list_vt;
        }
    }
    app->gs_reg_panel = gs_panel;

    EnbDebugGsReg_CreateTestPanel(gs_panel);
    EnbDebugGsReg_CreateAlphaPanel(gs_panel);
    EnbDebugGsReg_CreateClampPanel(gs_panel);
    EnbDebugGsReg_CreateScissorPanel(gs_panel);
    app->debug_menu->vtable->attach_subpanel(app->debug_menu, app->gs_reg_panel);

    enb_ensure_memory_arena();
    file_mgr = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x20, kEnbStr_FileManager);
    if (file_mgr != NULL) {
        const void *vt_init = &kEnbMiBase_Vtable;
        const void *vt_base = kEnbFileManagerBase_Vtable;
        const void *vt_full = kEnbFileManager_Vtable;
        const void *buf_vt = kEnbSceneLinkCursor_Vtable;

        file_mgr->vtable = vt_init;
        gEnbFile_ActiveHandlePtr = &file_mgr->active_handle_slot;
        file_mgr->vtable = vt_base;
        file_mgr->vtable = vt_full;
        EnbFileMgrSub_Init();
        EnbFileMgrHandle_Init(&file_mgr->handle_state);
        file_mgr->path_buf.vtable = buf_vt;
        file_mgr->path_buf.data = NULL;
        file_mgr->path_buf.size = 0;
        file_mgr->path_buf.owned = 0U;
    }
    app->file_mgr = file_mgr;
    app->file_mgr->vtable->slot_0c(app->file_mgr);
    *(--app->stack_cursor_15d4) = app->file_mgr;

    enb_ensure_memory_arena();
    pad_ctrl = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x80, kEnbStr_PadManager);
    if (pad_ctrl != NULL) {
        EnbPadManager_Construct(&pad_ctrl->base);
        gEnbPad_SpriteCtrlPtr = pad_ctrl;
        pad_ctrl->base.vtable = &kEnbPadSpriteCtrl_Vtable;
        EnbPadSpriteCfg_Construct(&pad_ctrl->sprite_cfg);
        if (gEnbPad_DefaultSpriteCfgInit == 0U) {
            EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
            gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
            Crt_InternalHelper_103(&gEnbPad_DefaultSpriteCfg, EnbPadDefaultSprite_Destroy, &gEnbPad_DefaultSpriteAtexitNode);
            gEnbPad_DefaultSpriteCfgInit = 1U;
        }
        EnbPadSpriteCtrl_AttachSprite(&pad_ctrl->sprite_cfg, &gEnbPad_DefaultSpriteCfg, 0, 0);
        pad_ctrl->active_a = 1U;
        pad_ctrl->active_b = 1U;
        EnbPadSpriteCtrl_InitDefaults(pad_ctrl);
    }
    app->pad_ctrl = pad_ctrl;
    EnbPadSpriteCtrl_BindBootConfig(pad_ctrl, &app->boot_cfg);

    mc_mgr = EnbMemoryArena_OpNewArray(0x80U, kEnbStr_MemCardManager);
    if (mc_mgr != NULL) {
        mc_mgr = EnbMemCardManager_Construct(mc_mgr);
    }
    app->memcard_mgr = mc_mgr;
    EnbMemCardManager_Init(mc_mgr);

    enb_ensure_memory_arena();
    draw_sys = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x3F0, kEnbStr_DrawSystem);
    if (draw_sys != NULL) {
        draw_sys = EnbDrawCore_Construct(draw_sys);
    }
    app->draw_sys = draw_sys;
    EnbDrawCore_Init(draw_sys);

    enb_ensure_memory_arena();
    print_sys = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x2D8, kEnbStr_PrintSystem);
    if (print_sys != NULL) {
        const void *buf_vt = kEnbSceneLinkCursor_Vtable;
        gEnbPrint_SystemPtr = print_sys;
        print_sys->vtable = &kEnbMiBase_Vtable;
        print_sys->vtable = kEnbPrintSystem_Vtable;
        print_sys->shared_buf.vtable = buf_vt;
        print_sys->shared_buf.data = NULL;
        print_sys->shared_buf.size = 0;
        print_sys->shared_buf.owned = 0U;
        CRT____construct_array(print_sys->slots, EnbPrintSlot_Construct, EnbPrintSlot_Destroy, 0x130, 2);
        CRT____construct_array(print_sys->lines, EnbPrintLineItem_Construct, EnbPrintLineItem_Destroy, 0x20, 2);
        EnbPrintSystem_InitResources(print_sys);
    }
    app->print_sys = print_sys;
    EnbPrintSystem_OpenFont(print_sys);

    EnbMemTracker_TagPtr(mem_scope_stay, kEnbStr_DebugStayData);
    EnbSceneDataLoader_LoadStayData(&app->stay_data.loader);
    EnbMemTracker_DetachScope(mem_scope_stay, -1);

    enb_ensure_memory_arena();
    sound_sys = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x2BE0, kEnbStr_SoundSystem);
    if (sound_sys != NULL) {
        sound_sys = EnbEchoSoundSys_Construct(sound_sys);
    }
    app->sound_sys = sound_sys;
    EnbEchoSoundSys_ResetStreams(sound_sys);
    EnbDocument_ResetState(&app->doc_state.doc);
    EnbEchoSoundSys_InitDriver(app->sound_sys);
    EnbEchoSoundSys_LoadStayBanks(app->stay_data.stay.stay_res_tag);
    EnbEchoSoundSys_SetActive(app->sound_sys, 0);

    Sce_Mtap_Helper_2719(&app->doc_state.doc, app->pad_ctrl);
    Sce_Mtap_Helper_2719(&app->doc_state.doc, app->sound_sys);
    EnbPtrArray_Push(&gEnbApp_SubsystemPtrList, app->pad_ctrl);
    EnbPtrArray_Push(&gEnbApp_SubsystemPtrList, app->sound_sys);
    EnbEcho3App_InitDebugMenu(app);

    enb_ensure_memory_arena();
    scene_ctrl = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x48, kEnbStr_SceneManager);
    if (scene_ctrl != NULL) {
        scene_ctrl = EnbSceneController_Construct(scene_ctrl, &app->doc_state.doc);
    }
    app->scene_ctrl = scene_ctrl;
    EnbSceneMgrA_InitSubsystems(&app->scene_mgr_a, scene_ctrl, 0);

    enb_ensure_memory_arena();
    test_task = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x14, kEnbStr_TakataTestTask);
    if (test_task != NULL) {
        test_task = EnbTaskNode_ConstructCounterTest(test_task);
    }
    EnbSceneManifest_InsertBucket(&app->scene_mgr_b.manifest, 0, test_task);
    app->quit_flag = 1U;

    enb_ensure_memory_arena();
    perf_task = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x19C, kEnbStr_DebugCounterDisplay);
    if (perf_task != NULL) {
        EnbTaskHookNode *upd_node = &perf_task->update_hook;
        EnbTaskHookNode *drw_node = &perf_task->draw_hook;

        perf_task->update_hook_ptr = upd_node;
        perf_task->draw_hook_ptr = drw_node;
        EnbPerfTaskUpdateNode_Init(upd_node);
        EnbPerfTaskDrawNode_Init(drw_node);
        EnbProfileStack_SetActive(perf_task);
        perf_task->vtable = kEnbPerfCounterTask_Vtable;
        perf_task->update_hook.vtable = &kEnbPerfTaskUpdateNode_Vtable;
        perf_task->draw_hook.vtable = &kEnbPerfTaskDrawNode_Vtable;
        perf_task->update_hook.base_offset = (s32)((uptr)upd_node - (uptr)perf_task->update_hook_ptr);
        perf_task->draw_hook.base_offset = (s32)((uptr)drw_node - (uptr)perf_task->draw_hook_ptr);
        EnbPerfGraphState_SampleStart(&perf_task->graph_state);
        EnbPerfFrameStats_Construct(&perf_task->frame_stats);
        EnbPerfSampleBank_Construct(&perf_task->sample_bank);
        EnbPerfCounter_Init(&perf_task->total_counter);
        EnbPerfSpan_Init(&perf_task->frame_span);
        EnbPerfCounterTask_InitLabels(perf_task);
    }
    app->perf_task = perf_task;

    EnbPerfCounterTask_AttachDebugMenu(
        app->perf_task,
        EnbTweakerFolder_Create(app->debug_menu, kEnbStr_DebugCounterDisplay),
        0x20
    );
    enb_task_hook_list_push(&app->update_tasks, app->perf_task->update_hook_ptr);
    enb_task_hook_list_push(&app->draw_sys->draw_tasks, app->perf_task->draw_hook_ptr);

    EnbMemTracker_DetachScope(mem_scope_app, -1);
    return 1;
}

/* 0x00132760 */
void *EnbPerfSpanArray_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL && delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

/* 0x001327B0 */
void *EnbBootTaskArray_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL && delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

/* 0x00133720 */
char *EnbDebugTag_Format(char *dst, const char *fmt, ...) {
    va_list args;

    if (fmt != NULL) {
        va_start(args, fmt);
        SCE__vsnprintf(dst, 0x40, fmt, args);
        va_end(args);
        *EnbStr_OffsetPtr(dst, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(dst, 0) = '\0';
    }
    return dst;
}

/* 0x001337D0 */
void *EnbEcho3App_Destroy(void *self_raw, s16 delete_flag) {
    EnbEcho3App *app = self_raw;

    if (app != NULL) {
        app->vtable = kEnbEcho3App_Vtable;
        app->base_vtable = kEnbEcho3App_SubVtable04;
        app->update_tasks.vtable = kEnbEcho3App_TaskListVtable;

        if (app->pad_ctrl != NULL) {
            app->pad_ctrl->base.vtable->destroy(app->pad_ctrl, 1);
        }
        app->pad_ctrl = NULL;

        if (app->memcard_mgr != NULL) {
            gEnbMemCard_ManagerPtr = NULL;
            EnbMemoryArena_DeleteArray(app->memcard_mgr);
        }
        app->memcard_mgr = NULL;

        if (app->draw_sys != NULL) {
            app->draw_sys->vtable->destroy(app->draw_sys, 1);
        }
        app->draw_sys = NULL;

        if (app->sound_sys != NULL) {
            app->sound_sys->vtable->destroy(app->sound_sys, 1);
        }
        app->sound_sys = NULL;

        enb_reset_scene_mgr_b(&app->scene_mgr_c);
        enb_reset_scene_mgr_b(&app->scene_mgr_b.mgr);

        {
            const void *vt_mgr_base = kEnbSceneMgrA_BaseVtable;
            const void *vt_mgr_full = kEnbSceneMgrA_Vtable;

            app->scene_mgr_a.vtable = vt_mgr_base;
            app->scene_mgr_a.sub_vtable_04 = kEnbSceneMgrA_SubVtable;
            app->scene_mgr_a.sub_60 = kEnbStayNodeSub_Vtable;
            app->scene_mgr_a.sub_60 = kEnbStayNodeBase_Vtable;
            app->scene_mgr_a.sub_10 = kEnbStayEntrySub_Vtable;
            app->scene_mgr_a.sub_10 = kEnbStayEntryBase_Vtable;
            app->scene_mgr_a.vtable = vt_mgr_full;
            app->scene_mgr_a.sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        }
        EnbSceneMgrA_ShutdownSubsystems(&app->scene_mgr_a, 0);

        app->doc_state.raw.vtable = kEnbDocument_Vtable;
        EnbDocument_ResetPlayCounters(&app->doc_state.doc);
        EnbDocSpawnState_Destroy(app->doc_state.raw.spawn_bytes, -1);
        EnbDocWatcher_Destroy(app->doc_state.raw.watcher_bytes, -1);
        EnbDocCore_Destroy(app->doc_state.raw.core_bytes, -1);
        EnbDocument_DestroyBase(&app->doc_state.doc, 0);

        app->stay_data.stay.vtable = kEnbStayDataSet_Vtable;
        EnbStaySubObjC_Destroy(&app->stay_data.stay.sub_bc8, -1);
        EnbStaySubObjB_Destroy(&app->stay_data.stay.sub_bbc, -1);
        EnbStaySubObjA_Destroy(&app->stay_data.stay.sub_bb0, -1);
        EnbOwnedMemBuf_Destroy(&app->stay_data.stay.work_buf, -1);
        EnbStayDataEntry_Destroy(&app->stay_data.stay.stay_node, -1);
        EnbSceneManifestArray_Destroy(&app->stay_data.stay.manifest_entries, -1);
        EnbSceneIdArray_Destroy(&app->stay_data.stay.scene_ids, -1);
        EnbSceneResourceArray_Destroy(&app->stay_data.stay.resource_entries, -1);
        EnbOwnedMemBufArray_Destroy(&app->stay_data.stay.owned_bufs, -1);
        EnbStayDataSet_ClearEnvRoot(&app->stay_data.stay.owned_bufs, 0);
        EnbMi3Obj_BaseDestroy(&app->stay_data.stay, 0);

        {
            const void *vt_arg = kEnbStayListDerived_Vtable;
            const void *vt_node = kEnbStayDataNode_Vtable;
            const void *vt_id = kEnbStayIdArray_Vtable;
            const void *vt_mbase = kEnbStayManifestBase_Vtable;
            const void *vt_mcont = kEnbStayManifestContainer_Vtable;
            app->cmdline_block.vtable = vt_arg;
            app->cmdline_block.vtable = vt_node;
            app->update_tasks.vtable = vt_id;
            app->update_tasks.count = 0;
            app->update_tasks.reserved_08 = (u32)(uptr)vt_mbase;
            app->update_tasks.reserved_08 = (u32)(uptr)vt_mcont;
        }
        app->base_vtable = kEnbDrawBase_Vtable;
        app->stay_data.stay.vtable = kEnbStayDataFull_Vtable;
        app->vtable = kEnbBaseSceneObject_Vtable;
        app->vtable = kEnbBaseSceneObject_AltVtable;

        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(app);
        }
    }
    return app;
}

/* 0x00133BA0 */
void *EnbStayDataSet_ClearEnvRoot(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL && delete_flag > 0) {
        gEnbScene_DefaultEnvRootPtr = NULL;
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}
