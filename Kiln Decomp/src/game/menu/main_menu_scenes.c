#include "menu/main_menu_scenes.h"
#include "menu/menu_subscene_dtors.h"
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

#define ENB_MAIN_MENU_ENTER_SUB_FLAG  ((1U << 31) | 1U)
#define ENB_MAIN_MENU_RETURN_TAB_FLAG ((1U << 31) | 2U)
#define ENB_MAIN_MENU_INV_60          (1.0f / 60.0f)
#define ENB_MAIN_MENU_INV_3600        (1.0f / 3600.0f)

/* External callees not yet declared in game_protos.h */
extern void *EnbArchiveScene_Construct(void *scene_raw);
extern void *EnbExtraScene_Construct(void *scene_raw);
extern void *EnbGallerySub_Construct(void *scene_raw, void *owner_arg);
extern void EnbMenuWidget_SetPtmf48Mode(void *widget_raw, s32 mode);
extern void EnbFmgTextBank_Construct(void *bank_raw);

/* Cluster-local sibling callee implemented in item_menu_list.c */
extern void *EnbMenuSlotList_GetAt(void *list_raw, s32 index);

typedef void (*EnbMainMenuCursorInitCb)(void *cursor_raw, s32 arg);

static void enb_main_menu_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_441);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_main_menu_alloc_arena(s32 size, const void *tag_raw) {
    enb_main_menu_ensure_arena();
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, size, tag_raw);
}

static EnbMainMenuWidgetView *enb_main_menu_get_widget(EnbMainMenuSceneView *menu, s32 index) {
    void **slot = EnbPtrArray_IndexU32(menu->panel_slots_378, index);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(menu->panel_slots_378, index);
        return *slot;
    }
    return (void *)gEnbBss_Buffer_451;
}

static const char *enb_main_menu_read_ro_cstr_ptr(const char *str_word_bytes) {
    const void *raw = str_word_bytes;
    const u32 *word_ptr = raw;

    return (const char *)(uptr)(*word_ptr);
}

static void enb_main_menu_init_bounded_str(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0xFFU);
        *EnbStr_OffsetPtr256(dst, 0xFF) = '\0';
    } else {
        *EnbStr_OffsetPtr256(dst, 0) = '\0';
    }
}

/* 0x001F6070 */
void EnbMainMenuScene_RequestExitToTitle(void *menu_raw) {
    EnbGhostCamView_PushAltPreset(menu_raw);
    EnbGhostCamSub_SendCmd(menu_raw, 0x66);
}

/* 0x001F60A0 */
void EnbMainMenuScene_RequestResumeGame(void *menu_raw) {
    EnbGhostCamView_PushAltPreset(menu_raw);
    EnbGhostCamSub_SendCmd(menu_raw, 0x65);
}

/* 0x001F60D0 */
void EnbMainMenuScene_ReturnFromSubScene(void *menu_raw) {
    EnbMainMenuSceneView *menu = menu_raw;
    EnbMainMenuWidgetView *slot;
    s32 idx;

    EnbGhostCamView_PushAltPreset(menu);
    for (idx = 0xA; idx < 0xE; idx++) {
        slot = enb_main_menu_get_widget(menu, idx);
        slot->clip_x_0C = slot->geom_04->width_20;
        slot->clip_y_10 = slot->geom_04->height_24;
        slot = enb_main_menu_get_widget(menu, idx);
        EnbMenuWidget_SetPtmf48Mode(slot, 2);
    }

    idx = (s32)menu->cursor_84C.val_08 + 0xA;
    slot = enb_main_menu_get_widget(menu, idx);
    slot->clip_x_0C += 0x10;
    slot->clip_y_10 = slot->clip_y_10;

    EnbMenuFade_Start(menu->fade_6C0, menu->panel_2FC, ENB_MAIN_MENU_RETURN_TAB_FLAG);
    EnbTitlePanel_SetSlotsActive(menu->panel_2FC, 1U);
}

/* 0x001F6210 */
void EnbMainMenuScene_ReturnFromItemMenu(void *menu_raw) {
    EnbMainMenuSceneView *menu = menu_raw;

    EnbGhostCamView_PushAltPreset(menu);
    menu->sub_active_idx_8BC = (s32)menu->subscenes_1B8[0]->exit_flag_3EE0;
    EnbMenuFade_Start(menu->fade_6C0, menu->panel_2FC, 2U);
    EnbTitlePanel_SetSlotsActive(menu->panel_2FC, 0U);
}

/* 0x001F6260 */
void EnbMainMenuScene_Draw(void *menu_raw, void *render_ctx_raw) {
    EnbMainMenuSceneView *menu = menu_raw;
    EnbMainMenuWorldAccess *active_world = gEnbWorld_ActiveInstance;
    EnbMainMenuWidgetView *area_slot;
    EnbMainMenuWidgetView *time_slot;
    const void *area_name;
    char area_buf[256];
    char time_buf[256];
    s32 area_major = 0;
    s32 area_minor = 0;
    s32 area_key;
    f32 play_sec;
    s32 total_mins;
    s32 total_secs;
    s32 hours;
    s32 mins;
    s32 secs;

    enb_main_menu_init_bounded_str(area_buf, kEnbStr_EmptyTweakerFmt);
    enb_main_menu_init_bounded_str(time_buf, kEnbStr_EmptyTweakerFmt);

    if (SCE__sscanf(active_world->save_holder_2388->area_name_4B68, kEnbStr_m_03d_02d, &area_major, &area_minor) == 2) {
        area_key = (area_minor % 100) + (area_major * 100);
    } else {
        area_key = 0;
    }

    if ((s32)gEnbScene_ActiveDataLoader->loader_buf_9d8.size > 0) {
        EnbResourceDirectory_Lookup(&area_name, gEnbScene_ActiveDataLoader->loader_buf_9d8.data, area_key);
    } else {
        area_name = NULL;
    }
    Sce_InternalHelper_960(area_buf, menu->area_fmt_8C0, area_name);

    play_sec = menu->world_1B4->play_time_sec_964;
    total_mins = (s32)(ENB_MAIN_MENU_INV_60 * play_sec);
    total_secs = (s32)play_sec;
    hours = (s32)(ENB_MAIN_MENU_INV_3600 * (f32)total_secs);
    mins = total_mins % 60;
    secs = total_secs % 60;
    Sce_InternalHelper_960(time_buf, menu->time_fmt_8C4, hours, mins, secs);

    area_slot = enb_main_menu_get_widget(menu, 0x14);
    area_slot->label_70 = area_buf;
    time_slot = enb_main_menu_get_widget(menu, 0x15);
    time_slot->label_70 = time_buf;

    EnbDebugQuad_DrawBox(menu->panel_2FC, render_ctx_raw, 1);
}

/* 0x001F64B0 */
void EnbMainMenuScene_Cleanup(void *menu_raw) {
    EnbMainMenuSceneView *menu = menu_raw;

    EnbGhostScene_ClearAndReset(menu);
    if (menu->vm_pushed_1D8 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        menu->vm_pushed_1D8 = 0U;
    }
    EnbMainMenuScene_CleanupSubScenes(menu);
    EnbHeapScopeGuard_Leave((void *)menu->heap_guard_8C8);
}

/* 0x001F6500 */
void EnbMainMenuScene_EnqueueRender(void *menu_raw) {
    EnbMainMenuSceneView *menu = menu_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &menu->sub_vtable_04);
    EnbSceneMgr_DrawStack(menu);
}

/* 0x001F6540 */
void EnbMainMenuScene_Update(void *menu_raw, void *pad_ctrl_raw, f32 dt) {
    EnbMainMenuSceneView *menu = menu_raw;
    s32 is_open_wait;
    u32 cmd;

    EnbGhostScene_StepCam(menu, pad_ctrl_raw, dt);
    if ((s32)menu->res_list_10.count_08 > 0) {
        return;
    }

    if (EnbMenuFade_StepTimer(menu->fade_6C0, dt) != 0) {
        if ((s8)gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(menu->panel_2FC, gEnbGp_State_111, dt);
        is_open_wait = 1;
    } else {
        is_open_wait = 0;
    }
    if (is_open_wait != 0) {
        return;
    }

    cmd = menu->cursor_cmd_808;
    if (cmd == 0U) {
        u32 trig;

        EnbDebugInput_PollPad(&menu->pad_input_80C, pad_ctrl_raw, dt);
        trig = menu->pad_input_80C.edge_08 & menu->pad_input_80C.mask_38;
        if ((trig & 0x2000U) != 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
            menu->sub_active_idx_8BC = 0x64;
            EnbMenuFade_Start(menu->fade_6C0, menu->panel_2FC, 2U);
            EnbTitlePanel_SetSlotsActive(menu->panel_2FC, 0U);
            return;
        }
        if ((trig & 0x4000U) != 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0xF, 1.0f);
            EnbMenuFade_Start(menu->fade_6C0, menu->panel_2FC, ENB_MAIN_MENU_ENTER_SUB_FLAG);
            EnbTitlePanel_SetSlotsActive(menu->panel_2FC, 1U);
            return;
        }
        EnbTitleViewport_StepUpdate(menu->panel_2FC, pad_ctrl_raw, dt);
        menu->cursor_cmd_808 = 0U;
        return;
    }

    if (cmd == ENB_MAIN_MENU_ENTER_SUB_FLAG) {
        void **sub_slot = EnbMenuSlotList_GetAt(menu->slot_list_1C8, (s32)menu->cursor_84C.val_08);

        EnbSceneMgrA_InitSubsystems(menu_raw, *sub_slot, 0);
    } else if (cmd == 2U) {
        EnbGhostCamSub_SendCmd(menu, menu->sub_active_idx_8BC);
    }
    menu->cursor_cmd_808 = 0U;
}

/* 0x001F6780 */
void EnbMainMenuScene_Open(void *menu_raw) {
    EnbMainMenuSceneView *menu = menu_raw;
    EnbMainMenuWidgetView *slot;
    void *mem;
    char bnd_path[288];
    char lyt_path[272];
    char mnu_path[280];
    EnbVec3f cursor_pos;
    u32 scope_token = 0U;
    const void *src_pos = kEnbRoData_Table_704;
    const EnbVec3f *pos_ptr = src_pos;
    const void **cursor_vt = &menu->cursor_84C.vtable;
    const EnbMainMenuCursorInitCb *cursor_fns;
    s32 i;

    EnbMemTracker_TagPtr(&scope_token, (const void *)kEnbRoData_Table_2313);
    EnbHeapScopeGuard_Enter((void *)menu->heap_guard_8C8);
    EnbSceneMgrA_InitSubChannels(menu);

    mem = enb_main_menu_alloc_arena(0x4080, kEnbRoData_Table_2314);
    if (mem != NULL) {
        mem = EnbItemMenuScene_Construct(mem, menu->world_1B4->item_bag_914);
    }
    menu->subscenes_1B8[0] = mem;

    mem = enb_main_menu_alloc_arena(0xB30, kEnbRoData_Table_2315);
    if (mem != NULL) {
        mem = EnbExtraScene_Construct(mem);
    }
    menu->subscenes_1B8[1] = mem;

    mem = enb_main_menu_alloc_arena(0xEEC, kEnbRoData_Table_2316);
    if (mem != NULL) {
        mem = EnbArchiveScene_Construct(mem);
    }
    menu->subscenes_1B8[2] = mem;

    mem = enb_main_menu_alloc_arena(0x8AC, kEnbRoData_Table_2317);
    if (mem != NULL) {
        mem = EnbGallerySub_Construct(mem, menu->world_1B4);
    }
    menu->subscenes_1B8[3] = mem;

    for (i = 0; i < 4; i++) {
        void **slot_ptr = EnbMenuSlotList_GetAt(menu->slot_list_1C8, i);
        *slot_ptr = menu->subscenes_1B8[i];
    }

    {
        const char *bnd_fmt = enb_main_menu_read_ro_cstr_ptr(kEnbStr_h);
        const char *mnu_fmt = enb_main_menu_read_ro_cstr_ptr(kEnbStr_S_0);
        const char *lyt_fmt = enb_main_menu_read_ro_cstr_ptr(kEnbStr_P);
        const char *resolved;

        resolved = EnbPathStatic_Format(bnd_path, 2, bnd_fmt);
        EnbFileBindHandle_LoadFromFs(menu->file_bind_1DC, resolved);
        EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)menu->task_arr_1F0);
        menu->vm_pushed_1D8 = 1U;

        resolved = EnbPathStatic_Format(mnu_path, 1, mnu_fmt);
        EnbSceneResList_LoadFromPath(menu->panel_2FC, resolved, 0);

        EnbPathStatic_Format(lyt_path, 1, lyt_fmt);
        EnbDrawViewport_ProjInit(menu->fade_6C0);
        EnbMenuLayout_LoadIni(menu->fade_6C0, lyt_path);
    }

    cursor_pos = *pos_ptr;
    EnbTitleWidget_BindStorage(&menu->cursor_84C, menu->cursor_84C.storage_50);
    EnbStreamTransferWindow_BindTarget((void *)&menu->cursor_84C, 10U, 4);
    EnbTitleWidget_SetPos(&menu->cursor_84C, &cursor_pos);
    EnbTitlePanel_BindChild(menu->panel_2FC, 0, &menu->cursor_84C);
    menu->cursor_84C.owner_sub_38 = (menu != NULL) ? &menu->sub_vtable_1B0 : NULL;

    cursor_fns = *cursor_vt;
    cursor_fns[7](&menu->cursor_84C, 0);
    EnbTitlePanel_SetMode(menu->panel_2FC, 0);
    EnbTitleSaveSlot_InitList(&menu->save_list_vtable_1FC);
    EnbTitlePanel_RegisterWidget(menu->panel_2FC, 0, &menu->save_list_vtable_1FC);

    slot = enb_main_menu_get_widget(menu, 0xA);
    slot->clip_x_0C += 0x10;
    slot->clip_y_10 = slot->clip_y_10;

    EnbMenuFade_Start(menu->fade_6C0, menu->panel_2FC, 1U);
    EnbTitlePanel_SetSlotsActive(menu->panel_2FC, 1U);

    slot = enb_main_menu_get_widget(menu, 0x14);
    menu->area_fmt_8C0 = slot->label_70;
    slot = enb_main_menu_get_widget(menu, 0x15);
    menu->time_fmt_8C4 = slot->label_70;

    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x18, 1.0f);
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001F6C30 */
void *EnbMainMenuScene_Construct(void *menu_raw, void *world_raw) {
    EnbMainMenuSceneView *menu = menu_raw;
    void *bind_raw = menu_raw;
    void *vp_raw = menu->panel_2FC;
    void *fm_raw = menu->file_bind_1DC;
    void *task_raw = menu->task_arr_1F0;
    u32 i;

    EnbRenderChainBinding_Init(bind_raw, 0x6016U);
    menu->vtable = kEnbSceneMgrA_Vtable;
    menu->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    menu->vtable = kEnbSceneMgrA_BaseVtable;
    menu->sub_vtable_04 = kEnbSceneMgrA_SubVtable;
    menu->res_list_10.vtable = kEnbStayEntryBase_Vtable;
    menu->res_list_10.buf_ptr_04 = menu->res_words_20;
    menu->res_list_10.count_08 = 0U;
    menu->res_list_10.capacity_0C = 8U;
    menu->res_list_10.vtable = kEnbStayEntrySub_Vtable;
    for (i = 0U; i < 16U; i++) {
        menu->res_words_20[i] = 0U;
    }

    menu->node_list_60.vtable = kEnbStayNodeBase_Vtable;
    menu->node_list_60.buf_ptr_04 = menu->node_words_70;
    menu->node_list_60.count_08 = 0U;
    menu->node_list_60.capacity_0C = 0x10U;
    menu->node_list_60.vtable = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(menu);

    menu->sub_vtable_1B0 = kEnbSceneMgrA_ExtVtable;
    menu->vtable = gEnbData_Table_421;
    menu->sub_vtable_04 = gEnbData_Table_422;
    menu->sub_vtable_1B0 = gEnbData_Table_423;

    {
        u32 *fm_words = fm_raw;
        const void **fm_vt = (void *)(fm_words + 1);

        menu->world_1B4 = world_raw;
        EnbFileMgrHandle_Init(fm_raw);
        *fm_vt = kEnbSceneLinkCursor_Vtable;
        fm_words[2] = 0U;
        fm_words[3] = 0U;
        menu->pad_1EC[0] = 0U;
        EnbTaggedTaskDescriptor_Init(task_raw, (u32)(uptr)fm_words, 1U);
    }

    menu->vm_pushed_1D8 = 0U;
    menu->save_list_vtable_1FC = gEnbData_Table_381;
    CRT____construct_array(menu->save_list_arr_204, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);
    menu->save_list_vtable_1FC = gEnbData_Table_481;

    EnbGhostWorldRegionNode_Construct(vp_raw);
    {
        const void **reg_vt = vp_raw;
        *reg_vt = gEnbData_Table_147;
    }
    EnbChannelDescriptor_Init((void *)menu->ch_desc_36C);
    EnbInlineByteStream_Init((void *)menu->byte_stream_5A8);
    EnbGhostRegionTable7c_Construct(menu->fade_6C0);
    EnbGhostCamAuxRect_Init(&menu->pad_input_80C);
    EnbDrawViewport_Construct(vp_raw);

    menu->cursor_84C.vtable = &kEnbMiBase_Vtable;
    menu->cursor_84C.vtable = kEnbStaySceneSlot_Vtable;
    menu->cursor_84C.val_04 = 0U;
    menu->cursor_84C.vtable = kEnbMonitorCamSceneBase_Vtable;
    menu->cursor_84C.val_08 = 0U;
    menu->cursor_84C.val_10 = 0U;
    menu->cursor_84C.val_0C = 0U;
    menu->cursor_84C.dirty = 0U;
    menu->cursor_84C.clamp_fn_18 = (const void *)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&menu->cursor_84C);

    EnbHeapScopeGuard_Init((void *)menu->heap_guard_8C8, 2, 0U);
    for (i = 0U; i < 4U; i++) {
        menu->subscenes_1B8[i] = NULL;
        menu->slot_list_1C8[i] = NULL;
    }
    return menu_raw;
}

/* 0x001F6EA0 */
const void *EnbMainMenuScene_GetTypeInfo(void *self_raw) {
    (void)self_raw;
    return kEnbRoData_Table_2304;
}

/* 0x001F6EB0 */
void *EnbMainMenuOption_Destroy(void *self_raw, s16 delete_flag) {
    const void **vtable_ptr = self_raw;

    if (vtable_ptr != NULL) {
        *vtable_ptr = gEnbData_Table_411;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}

/* 0x001F6F00 */
void *EnbMainMenuTextPair_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainMenuTextPairView *pair = self_raw;

    if (pair != NULL) {
        pair->vtable = gEnbData_Table_413;
        EnbFmgTextBank_Construct(pair->text_bank_a_04);
        EnbFmgTextBank_Construct(pair->text_bank_b_34);
        EnbOwnedMemBuf_Clear((void *)pair->text_bank_b_34);
        EnbOwnedMemBuf_Clear((void *)pair->text_bank_a_04);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}
