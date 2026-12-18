#include "field/monitor_screen_scene.h"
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

extern void *EnbMonitorCamViewer_Construct(void *viewer_raw);
extern void EnbPreviewScene_SetViewTarget(void *sub_raw, void *target_pos, const void *vec3_raw, u8 active_flag);

static EnbMonitorScreenWidgetView *enb_monitor_get_widget(void *ptr_arr_raw, s32 slot_idx) {
    void **slot = EnbPtrArray_IndexU32(ptr_arr_raw, slot_idx);

    if (*slot == NULL) {
        return (void *)gEnbBss_Buffer_451;
    }
    slot = EnbPtrArray_IndexU32(ptr_arr_raw, slot_idx);
    return *slot;
}

static void enb_monitor_copy_vec3(EnbVec3f *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

static const char *enb_monitor_read_rodata_str_ptr(const void *slot_raw) {
    u32 str_addr = 0U;

    CRT__memcpy(&str_addr, slot_raw, sizeof(str_addr));
    return (const char *)(uintptr_t)str_addr;
}

static void enb_monitor_write_u32_at(void *base_raw, u32 offset, u32 value) {
    u8 *bytes = base_raw;

    CRT__memcpy(&bytes[offset], &value, sizeof(value));
}

static u32 enb_monitor_read_u32_at(const void *base_raw, u32 offset) {
    const u8 *bytes = base_raw;
    u32 value = 0U;

    CRT__memcpy(&value, &bytes[offset], sizeof(value));
    return value;
}

/* 0x00219EC0 */
void EnbMonitorScreenScene_DrawDebugBox(void *scene_raw, void *viewport_raw) {
    EnbMonitorScreenSceneState *scene = scene_raw;

    EnbDebugQuad_DrawBox(scene->panel_e24, viewport_raw, 1);
}

/* 0x00219ED0 */
void EnbMonitorScreenScene_ResetAndInit(void *scene_raw) {
    EnbMonitorScreenSceneState *scene = scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &scene->vtable_04);
    EnbSceneMgr_DrawStack(scene);
}

/* 0x00219F10 */
void EnbMonitorScreenScene_Draw(void *scene_raw, void *pad_input, f32 dt) {
    EnbMonitorScreenSceneState *scene = scene_raw;

    if (scene->sfx_pending_273c != 0U) {
        scene->sfx_timer_2734 -= dt;
        if (scene->sfx_timer_2734 <= 0.0f) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, scene->sfx_id_2738, 1.0f);
            scene->sfx_id_2738 = 0;
            scene->sfx_timer_2734 = 0.0f;
            scene->sfx_pending_273c = 0U;
        }
    }

    EnbGhostScene_StepCam(scene, pad_input, dt);
    if (scene->state_18 > 0) {
        return;
    }

    if (scene->ready_9f4 != 0U) {
        if (scene->step_1d8 == 0) {
            EnbMenuWidget_AttachCamera(enb_monitor_get_widget(scene->ptr_arr_ea0, 0x14), NULL);
            EnbCamera_ActivateFade(scene->cam_1dc);
            EnbMenuWidget_AttachCamera(enb_monitor_get_widget(scene->ptr_arr_ea0, 0x15), scene->cam_1dc);
            EnbMenuWidget_SetPtmf48Mode(enb_monitor_get_widget(scene->ptr_arr_ea0, 0x15), 1);
        } else if (scene->step_1d8 == 1) {
            EnbMenuWidget_AttachCamera(enb_monitor_get_widget(scene->ptr_arr_ea0, 0x15), NULL);
            EnbCamera_ActivateFade(scene->cam_1dc);
            enb_monitor_copy_vec3(&enb_monitor_get_widget(scene->ptr_arr_ea0, 0x1E)->tint_48, kEnbRoData_Table_920);
            EnbMenuFade_Start(scene->fade_11e8, scene->panel_e24, (1U << 31));
            EnbTitlePanel_SetSlotsActive(scene->panel_e24, 1U);
        }
        scene->step_1d8 += 1;
    }

    if (scene->step_1d8 >= 2) {
        s32 fade_busy = 0;

        scene->elapsed_1d4 += dt;
        if (EnbMenuFade_StepTimer(scene->fade_11e8, dt) != 0) {
            if (gEnbGp_State_110 == 0) {
                EnbDebugRect_Reset(gEnbGp_State_111);
                gEnbGp_State_110 = 1;
            }
            EnbTitleViewport_StepUpdate(scene->panel_e24, gEnbGp_State_111, dt);
            fade_busy = 1;
        }
        if (fade_busy != 0) {
            return;
        }

        enb_monitor_copy_vec3(&enb_monitor_get_widget(scene->ptr_arr_ea0, 0x14)->tint_48, gEnbGp_State_41);
        enb_monitor_copy_vec3(&enb_monitor_get_widget(scene->ptr_arr_ea0, 0x15)->tint_48, gEnbGp_State_41);
        enb_monitor_copy_vec3(&enb_monitor_get_widget(scene->ptr_arr_ea0, 0x1E)->tint_48, gEnbGp_State_41);
        EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)scene, (EnbSceneController *)scene->sub_1380, 0);
        return;
    }

    EnbDebugInput_PollPad(scene->pad_input_1334, pad_input, dt);
    EnbTitleViewport_StepUpdate(scene->panel_e24, scene->pad_input_1334, dt);
}

/* 0x0021A330 */
void EnbGameSceneMain_CleanupSub(void *scene_raw) {
    EnbMonitorScreenSceneState *scene = scene_raw;

    EnbSceneResList_Cleanup(scene->panel_e24);
    if (scene->vm_pushed_1b0 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_pushed_1b0 = 0U;
    }
    EnbFileBindHandle_Reset(scene->file_handle_1b4);
    if (scene->alloc_owned_2728 != 0U) {
        if (scene->alloc_buf_2720 != NULL) {
            EnbMemoryArena_Delete(scene->alloc_buf_2720 - 0x10);
        }
        scene->alloc_owned_2728 = 0U;
    }
    scene->alloc_buf_2720 = NULL;
    scene->alloc_word_2724 = 0U;
    EnbHeapScopeGuard_Leave((EnbHeapScopeGuard *)scene->heap_guard_2740);
    scene->step_1d8 = 0;
    scene->elapsed_1d4 = 0.0f;
    scene->target_pos_2750.x = 0.0f;
    scene->target_pos_2750.y = 0.0f;
    scene->target_pos_2750.z = 0.0f;
}

/* 0x0021A3D0 */
void EnbMonitorScreenScene_Cleanup(void *scene_raw) {
    EnbMonitorScreenSceneState *scene = scene_raw;

    EnbGhostScene_ClearAndReset(scene);
    if (scene->vm_pushed_1b0 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_pushed_1b0 = 0U;
    }
    EnbSceneResList_Cleanup(scene->panel_e24);
    if (scene->vm_pushed_1b0 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_pushed_1b0 = 0U;
    }
    EnbFileBindHandle_Reset(scene->file_handle_1b4);
    if (scene->alloc_owned_2728 != 0U) {
        if (scene->alloc_buf_2720 != NULL) {
            EnbMemoryArena_Delete(scene->alloc_buf_2720 - 0x10);
        }
        scene->alloc_owned_2728 = 0U;
    }
    scene->alloc_buf_2720 = NULL;
    scene->alloc_word_2724 = 0U;
    EnbHeapScopeGuard_Leave((EnbHeapScopeGuard *)scene->heap_guard_2740);
    scene->step_1d8 = 0;
    scene->elapsed_1d4 = 0.0f;
    scene->target_pos_2750.x = 0.0f;
    scene->target_pos_2750.y = 0.0f;
    scene->target_pos_2750.z = 0.0f;
}

/* 0x0021A490 */
void EnbMonitorScreenScene_StepUpdate(void *scene_raw) {
    EnbMonitorScreenSceneState *scene = scene_raw;
    u8 scope_tag[16];
    char path_buf[800];
    const char *fmt;
    const char *path;
    f32 sfx_delay = 0.0f;

    EnbMemTracker_TagPtr(scope_tag, (const char *)kEnbRoData_Table_2443);
    EnbHeapScopeGuard_Enter((EnbHeapScopeGuard *)scene->heap_guard_2740);
    EnbSceneMgrA_InitSubChannels(scene);
    EnbPreviewScene_SetViewTarget(scene->sub_1380, &scene->pos_2710, &scene->target_pos_2750, scene->view_target_active);
    {
        u32 val_9ec = 0x41C80000U;
        u8 *scene_bytes = scene_raw;

        CRT__memcpy(&scene_bytes[0x9ECU], &val_9ec, sizeof(val_9ec));
    }

    fmt = enb_monitor_read_rodata_str_ptr((scene->view_target_active != 0U) ? kEnbStr_P_2 : kEnbStr_Text_8);
    path = EnbPathStatic_Format(path_buf, 2, fmt);
    EnbFileBindHandle_LoadFromFs(scene->file_handle_1b4, path);

    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uintptr_t)scene->task_tag_1c8);
    scene->vm_pushed_1b0 = 1U;

    fmt = enb_monitor_read_rodata_str_ptr((scene->view_target_active != 0U) ? kEnbRoData_Table_922 : kEnbRoData_Table_921);
    path = EnbPathStatic_Format(&path_buf[0x220U], 1, fmt);
    EnbSceneResList_LoadFromPath(scene->panel_e24, path, 0);

    fmt = enb_monitor_read_rodata_str_ptr(kEnbStr_Text_7);
    path = EnbPathStatic_Format(&path_buf[0x110U], 1, fmt);
    EnbDrawViewport_ProjInit(scene->fade_11e8);
    EnbMenuLayout_LoadIni(scene->fade_11e8, path);

    EnbMenuWidget_AttachCamera(enb_monitor_get_widget(scene->ptr_arr_ea0, 0x14), scene->cam_1dc);
    EnbMenuWidget_SetPtmf48Mode(enb_monitor_get_widget(scene->ptr_arr_ea0, 0x15), 0);
    enb_monitor_copy_vec3(&enb_monitor_get_widget(scene->ptr_arr_ea0, 0x1E)->tint_48, gEnbGp_State_41);

    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 1);
    {
        EnbMonitorScreenWidgetView *w_15 = enb_monitor_get_widget(scene->ptr_arr_ea0, 0x15);
        EnbMonitorScreenWidgetView *w_1e = enb_monitor_get_widget(scene->ptr_arr_ea0, 0x1E);
        s32 text_size[2] = {0, 0};

        EnbMenuWidget_MeasureTextSize(w_15, text_size);
        w_1e->pos_x_0c = w_15->pos_x_0c + text_size[0];
        w_1e->pos_y_10 = w_15->pos_y_10;
    }
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);

    EnbMenuFade_Start(scene->fade_11e8, scene->panel_e24, 1U);
    EnbTitlePanel_SetSlotsActive(scene->panel_e24, 1U);

    {
        u8 *once_flag = (void *)kEnbRoData_Table_925;

        if (*once_flag != 0U) {
            const void *const *folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, (const char *)kEnbRoData_Table_2444);
            void *item;
            void (*add_item_fn)(const void *const *, void *, s32);

            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_540);
                gEnbMemoryArena_Initialized = 1U;
            }
            item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
            if (item != NULL) {
                EnbTweakerFloatItem_Init(item, (const char *)kEnbRoData_Table_2445, (f32 *)kEnbRoData_Table_924, 0, 0.0f, 10.0f, 0.01f);
            }
            CRT__memcpy(&add_item_fn, &folder[0x0AU], sizeof(add_item_fn));
            add_item_fn(folder, item, 1);
            *once_flag = 0U;
        }
    }

    CRT__memcpy(&sfx_delay, kEnbRoData_Table_924, sizeof(sfx_delay));
    scene->sfx_id_2738 = 0x69;
    scene->sfx_timer_2734 = sfx_delay;
    scene->sfx_pending_273c = 1U;
    EnbMemTracker_DetachScope(scope_tag, -1);
}

/* 0x0021A870 */
void *EnbMonitorScreenScene_Construct(void *scene_raw) {
    EnbMonitorScreenSceneState *scene = scene_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene, 0x600EU);
    scene->vtable_00 = kEnbSceneMgrA_Vtable;
    scene->vtable_04 = kEnbSceneMgrA_ExtVtable;
    scene->vtable_00 = kEnbSceneMgrA_BaseVtable;
    scene->vtable_04 = kEnbSceneMgrA_SubVtable;

    enb_monitor_write_u32_at(scene, 0x10U, (u32)(uintptr_t)kEnbStayEntryBase_Vtable);
    enb_monitor_write_u32_at(scene, 0x14U, (u32)(uintptr_t)((u8 *)scene + 0x20U));
    enb_monitor_write_u32_at(scene, 0x18U, 0U);
    enb_monitor_write_u32_at(scene, 0x1CU, 8U);
    enb_monitor_write_u32_at(scene, 0x10U, (u32)(uintptr_t)kEnbStayEntrySub_Vtable);
    CRT__memset((u8 *)scene + 0x20U, 0, 0x40U);

    scene->vtable_60 = kEnbStayNodeBase_Vtable;
    scene->node_list_items = (u8 *)scene + 0x70U;
    scene->node_list_count = 0;
    scene->node_list_capacity = 0x10;
    scene->vtable_60 = kEnbStayNodeSub_Vtable;

    EnbSceneMgrA_InitSubChannels(scene);
    scene->vtable_00 = gEnbData_Table_471;
    scene->vtable_04 = gEnbData_Table_472;

    EnbFileMgrHandle_Init(&scene->file_handle_1b4[4]);
    enb_monitor_write_u32_at(scene->file_handle_1b4, 0x04U, (u32)(uintptr_t)kEnbSceneLinkCursor_Vtable);
    CRT__memset(&scene->file_handle_1b4[0x08U], 0, 9U);
    EnbTaggedTaskDescriptor_Init((EnbTaggedTaskDescriptor *)scene->task_tag_1c8, (u32)(uintptr_t)&scene->file_handle_1b4[4], 1U);
    scene->vm_pushed_1b0 = 0U;

    EnbCamera_Construct(scene->cam_1dc);
    EnbGhostWorldRegionNode_Construct(scene->panel_e24);
    enb_monitor_write_u32_at(scene->panel_e24, 0x00U, (u32)(uintptr_t)gEnbData_Table_147);
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)&scene->panel_e24[0x70U]);
    EnbInlineByteStream_Init((EnbInlineByteStream *)scene->ptr_arr_ea0);
    EnbGhostRegionTable7c_Construct(scene->fade_11e8);
    EnbGhostCamAuxRect_Init(scene->pad_input_1334);
    EnbDrawViewport_Construct(scene->panel_e24);

    EnbMonitorCamViewer_Construct(scene->sub_1380);
    scene->scale_271c = 1.0f;
    scene->alloc_buf_2720 = NULL;
    scene->alloc_word_2724 = 0U;
    scene->alloc_owned_2728 = 0U;
    scene->sfx_id_2738 = 0;
    scene->sfx_timer_2734 = 0.0f;
    EnbHeapScopeGuard_Init((EnbHeapScopeGuard *)scene->heap_guard_2740, 2, 0);
    scene->sfx_pending_273c = 0U;
    scene->target_pos_2750.w = 1.0f;
    scene->step_1d8 = 0;
    scene->elapsed_1d4 = 0.0f;
    scene->target_pos_2750.x = 0.0f;
    scene->target_pos_2750.y = 0.0f;
    scene->target_pos_2750.z = 0.0f;
    return scene;
}

/* 0x0021AA60 */
void *EnbMonitorScreenScene_Destroy(void *scene_raw, s16 delete_flag) {
    u8 *scene = scene_raw;

    if (scene != NULL) {
        enb_monitor_write_u32_at(scene, 0x00U, (u32)(uintptr_t)gEnbData_Table_482);
        enb_monitor_write_u32_at(scene, 0x04U, (u32)(uintptr_t)gEnbData_Table_483);
        enb_monitor_write_u32_at(scene, 0x1B0U, (u32)(uintptr_t)gEnbData_Table_484);
        EnbGameSubSys_Cleanup(scene);

        {
            u32 arr_ptr = enb_monitor_read_u32_at(scene, 0x1378U);

            if (scene[0x1380U] != 0U) {
                if (arr_ptr != 0U) {
                    CRT____destroy_new_array3((void *)(uintptr_t)arr_ptr, EnbMapEnvGroup_Destroy, EnbMi3Obj_DeleteThunk, 0);
                }
                scene[0x1380U] = 0U;
            }
            enb_monitor_write_u32_at(scene, 0x1378U, 0U);
            enb_monitor_write_u32_at(scene, 0x137CU, 0U);
        }

        enb_monitor_write_u32_at(scene, 0x1308U, (u32)(uintptr_t)gEnbData_Table_429);
        enb_monitor_write_u32_at(scene, 0x1308U, (u32)(uintptr_t)kEnbStaySceneSlot_Vtable);
        enb_monitor_write_u32_at(scene, 0x1308U, (u32)(uintptr_t)&kEnbMiBase_Vtable);

        enb_monitor_write_u32_at(scene, 0x944U, (u32)(uintptr_t)gEnbData_Table_485);
        enb_monitor_write_u32_at(scene, 0x948U, (u32)(uintptr_t)gEnbData_Table_486);
        EnbGhostTriggerGroup_Cleanup(scene + 0x944U);
        EnbMonitorSceneMgr_BaseDestroy(scene + 0x1044U, -1);
        EnbMainGameDerivedNode_Destroy(scene + 0xF24U, -1);
        EnbSceneVmdGroup_Destroy(scene + 0xEB4U, -1);
        EnbGhostWorldRegionNode_Destroy(scene + 0x964U, -1);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)(scene + 0x944U), 0);

        enb_monitor_write_u32_at(scene, 0x3D0U, (u32)(uintptr_t)gEnbData_Table_147);
        EnbGhostRegionTable7c_Destroy(scene + 0x794U, -1);
        EnbGhostRegionStream_Destroy(scene + 0x67CU, -1);
        EnbGhostRegionEntryAList_Destroy(scene + 0x440U, -1);
        EnbGhostZoneNode_Destroy(scene + 0x3D0U, 0);

        enb_monitor_write_u32_at(scene, 0x2D0U, (u32)(uintptr_t)gEnbData_Table_481);
        CRT____destroy_arr(scene + 0x2D8U, EnbGhostRegionEntryA_Destroy, 0x78U, 2U);

        EnbGhostNodeHolder_Cleanup(scene + 0x1C0U);
        EnbMainGameOwnedBufNode_Destroy(scene + 0x1ECU, -1);
        EnbMenuSaveTextSlot_Destroy(scene + 0x1C4U, -1);

        enb_monitor_write_u32_at(scene, 0x00U, (u32)(uintptr_t)kEnbSceneMgrA_BaseVtable);
        enb_monitor_write_u32_at(scene, 0x04U, (u32)(uintptr_t)kEnbSceneMgrA_SubVtable);
        enb_monitor_write_u32_at(scene, 0x60U, (u32)(uintptr_t)kEnbStayNodeSub_Vtable);
        enb_monitor_write_u32_at(scene, 0x60U, (u32)(uintptr_t)kEnbStayNodeBase_Vtable);
        enb_monitor_write_u32_at(scene, 0x10U, (u32)(uintptr_t)kEnbStayEntrySub_Vtable);
        enb_monitor_write_u32_at(scene, 0x10U, (u32)(uintptr_t)kEnbStayEntryBase_Vtable);

        enb_monitor_write_u32_at(scene, 0x00U, (u32)(uintptr_t)kEnbSceneMgrA_Vtable);
        enb_monitor_write_u32_at(scene, 0x04U, (u32)(uintptr_t)kEnbSceneMgrA_ExtVtable);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)scene, 0);

        if (delete_flag > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_540);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, scene);
        }
    }
    return scene;
}

/* 0x0021AD40 */
const void *EnbMonitorScreenScene_GetTypeName(void) {
    return kEnbRoData_Table_2439;
}

/* 0x0021AD50 */
void EnbMonitorScreenScene_DrawDebugBoxThunk(void *scene_sub_raw, void *viewport_raw) {
    EnbMonitorScreenScene_DrawDebugBox((u8 *)scene_sub_raw - 4, viewport_raw);
}

/* 0x0021AD60 */
void *EnbMonitorScreenScene_DestroyThunk(void *scene_sub_raw, s16 delete_flag) {
    return EnbMainGameSceneMgr_Destroy((u8 *)scene_sub_raw - 4, delete_flag);
}

/* 0x0021B850 */
void EnbFmgTextBank_Construct(void *bank_raw) {
    EnbOwnedMemBuf_Clear(bank_raw);
}

/* 0x0021B860 */
s32 EnbFmgTextBank_Load(void *res_dir_or_bank, const char *path, void *aux) {
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    const EnbFileSystemExVtable *vt = (const void *)fs->vtable;

    return vt->load_file(fs, res_dir_or_bank, path, (s32)(uintptr_t)aux);
}

/* 0x0021B890 */
void EnbGhostSound_QueryKeyframes(EnbGhostSoundEvalCursor *out_cursor, EnbGhostSoundSlot *slot, u8 mode, f32 dt_frames) {
    const EnbMonitorGhostKeyNodeHeader *node = (const void *)(uintptr_t)slot->pad_08;
    const EnbMonitorGhostKeyNodeHeader *start_node = NULL;
    const EnbMonitorGhostKeyNodeHeader *end_node = NULL;
    u8 changed = 0U;
    f32 start_time = slot->timer;
    f32 end_time = start_time + dt_frames;

    if (node != NULL) {
        if (mode != 0xFFU) {
            while (node->mode_01 < mode) {
                node = (const void *)((const u8 *)node + node->stride_02);
            }
            if (node->mode_01 != mode) {
                changed = 1U;
            }
        } else {
            while (node->mode_01 < 0xFFU) {
                node = (const void *)((const u8 *)node + node->stride_02);
            }
            if (node->mode_01 != 0xFFU) {
                changed = 1U;
            }
        }

        if (changed == 0U) {
            while (node->mode_01 == mode && node->timestamp_08 < start_time) {
                node = (const void *)((const u8 *)node + node->stride_02);
            }
            if (node->mode_01 != mode) {
                changed = 1U;
            } else if (node->timestamp_08 <= end_time) {
                start_node = node;
                while (node->mode_01 == mode && node->timestamp_08 < end_time) {
                    node = (const void *)((const u8 *)node + node->stride_02);
                }
                end_node = node;
            }
        }
    }

    {
        void *s_ptr = NULL;
        void *e_ptr = NULL;

        CRT__memcpy(&s_ptr, &start_node, sizeof(s_ptr));
        CRT__memcpy(&e_ptr, &end_node, sizeof(e_ptr));
        out_cursor->cur_node = s_ptr;
        out_cursor->end_node = e_ptr;
        out_cursor->changed_flag = changed;
    }
}

/* 0x0021FF20 */
void EnbGameSubSys_Cleanup(void *sub_raw) {
    u8 *sub = sub_raw;

    if (sub[0x1380U] != 0U) {
        void *arr_ptr = (void *)(uintptr_t)enb_monitor_read_u32_at(sub, 0x1378U);

        CRT____destroy_new_array3(arr_ptr, EnbMapEnvGroup_Destroy, EnbMi3Obj_DeleteThunk, 0);
        sub[0x1380U] = 0U;
    }
    enb_monitor_write_u32_at(sub, 0x1378U, 0U);
    enb_monitor_write_u32_at(sub, 0x137CU, 0U);
    EnbSceneResList_Cleanup(sub + 0x3D0U);
    EnbGhostNodeHolder_Cleanup(sub + 0x1C0U);
    enb_monitor_write_u32_at(sub, 0x1384U, 0U);
    sub[0x1388U] = 0U;
    enb_monitor_write_u32_at(sub, 0x920U, 0U);
}

/* 0x0021FF90 */
void EnbPreviewSceneDebug_DrawBoxThunk(void *scene_raw) {
    EnbGhostScene_ClearAndReset(scene_raw);
    EnbGameSubSys_Cleanup(scene_raw);
}

/* 0x0021FFC0 */
void EnbPreviewSceneMain_Destroy(void *scene_raw, void *arg_b) {
    u8 *scene = scene_raw;
    EnbMonitorPreviewArgB *arg = arg_b;

    if (arg->vtable->is_ready(arg) != 0) {
        EnbMonitorPreviewSubTarget *sub = (void *)(uintptr_t)enb_monitor_read_u32_at(scene, 0x7B0U);
        u32 base_val = enb_monitor_read_u32_at(arg->preview_data, 0x10U);
        u32 word_3e4 = enb_monitor_read_u32_at(scene, 0x3E4U);
        u32 off_3e4_0c = enb_monitor_read_u32_at((const void *)(uintptr_t)word_3e4, 0x0CU);
        EnbMonitorScreenWidgetView *slot_15;

        enb_monitor_write_u32_at(sub->primary_widget, 0x68U, base_val + (u32)arg->primary_offset);
        enb_monitor_write_u32_at(sub->secondary_widget, 0x68U, base_val + (u32)arg->secondary_offset);
        EnbMenuFade_Start(scene + 0x794U, scene + 0x3D0U, (1U << 31));
        EnbTitlePanel_SetSlotsActive(scene + 0x3D0U, 1U);

        slot_15 = enb_monitor_get_widget(scene + 0x44CU, 0x15);
        enb_monitor_write_u32_at(slot_15->sub_08, 0x10U, (u32)arg->primary_offset + off_3e4_0c);
    }
    EnbScrollList_ResetSelection(scene + 0x1B0U, arg_b);
}
