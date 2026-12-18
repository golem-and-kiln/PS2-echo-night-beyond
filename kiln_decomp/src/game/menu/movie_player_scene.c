#include "menu/movie_player_scene.h"
#include "render/polyg_trail_exec.h"
#include "render/polyg_noise_math.h"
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

extern void EnbTitleSceneWork_StepA(void *obj);
extern void EnbTitleSceneWork_StepB(void *obj, void *pad_input, void *draw_ctx);

static void enb_movie_ensure_arena(void *atexit_node) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, atexit_node);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_movie_get_widget(void *array_base, s32 index) {
    void **slot = EnbPtrArray_IndexU32(array_base, index);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(array_base, index);
        return *slot;
    }
    return gEnbBss_Buffer_451;
}

static void enb_title_mgr_copy_ptmf(u8 *mgr_bytes, const void *src_raw) {
    const f32 *src_f = src_raw;
    f32 *dst_f = (void *)(mgr_bytes + 0x7E8);

    dst_f[0] = src_f[0];
    dst_f[1] = src_f[1];
    dst_f[2] = src_f[2];
}

static void enb_title_mgr_reset_fields(u8 *mgr_bytes) {
    mgr_bytes[0x7E4] = 0U;
    enb_title_mgr_copy_ptmf(mgr_bytes, gEnbGp_State_41);
    mgr_bytes[0x7E5] = 0U;
    *((u32 *)(mgr_bytes + 0x7F4)) = 0xFU;
}

static void enb_title_mgr_set_choice_ptmf(void *mgr_raw, s32 choice_val) {
    u8 *bytes = mgr_raw;

    *((s32 *)(bytes + 0x7D0)) = choice_val;
    enb_title_mgr_copy_ptmf(bytes, kEnbRoData_Table_951);
}

static void enb_title_mgr_setup_cursor(u8 *mgr_bytes, const void *vec_raw, s32 item_count, s32 selected_idx) {
    const f32 *pos_src = vec_raw;
    EnbVec3f cur_pos;
    u8 *cursor_obj = mgr_bytes + 0x660;
    EnbTitleSubSceneCursorHost *cursor_host = (void *)cursor_obj;

    cur_pos.x = pos_src[0];
    cur_pos.y = pos_src[1];
    cur_pos.z = pos_src[2];

    EnbTitleWidget_BindStorage(cursor_obj, mgr_bytes + 0x6B0);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)cursor_obj, 2U, item_count);
    EnbTitleWidget_SetPos(cursor_obj, &cur_pos);
    EnbTitlePanel_BindChild(mgr_bytes + 0x110, 0, cursor_obj);
    *((u32 *)(mgr_bytes + 0x698)) = 0U;
    cursor_host->vtable->set_selected(cursor_obj, selected_idx);
    EnbTitlePanel_SetMode(mgr_bytes + 0x110, 0);
    EnbTitleSaveSlot_InitList(mgr_bytes + 0x10);
    EnbTitlePanel_RegisterWidget(mgr_bytes + 0x110, 0, mgr_bytes + 0x10);
}

static void enb_title_mgr_construct_core(u8 *bytes) {
    const void **vt0 = (void *)bytes;
    const void **vt4 = (void *)(bytes + 0x4);
    const void **reg_vt = (void *)(bytes + 0x10);
    u8 *res_list = bytes + 0x110;
    const void **res_vt = (void *)res_list;
    const void **cur_vt = (void *)(bytes + 0x660);
    char *str_buf = (char *)(bytes + 0x6D0);
    char *nul_slot;

    EnbRenderChainBinding_Init((void *)bytes, 0x600BU);
    *vt0 = kEnbTitleSceneMgr_Vtable;
    *vt4 = kEnbTitleSceneMgr_SubVtable;

    *reg_vt = gEnbData_Table_381;
    *reg_vt = gEnbData_Table_481;
    CRT____construct_array(bytes + 0x18, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);

    EnbGhostWorldRegionNode_Construct(res_list);
    *res_vt = gEnbData_Table_147;
    EnbChannelDescriptor_Init((void *)(res_list + 0x70));
    EnbInlineByteStream_Init((void *)(res_list + 0x2AC));
    EnbGhostRegionTable7c_Construct(res_list + 0x3C4);
    EnbGhostCamAuxRect_Init(res_list + 0x510);
    EnbDrawViewport_Construct(res_list);

    *cur_vt = &kEnbMiBase_Vtable;
    *cur_vt = kEnbStaySceneSlot_Vtable;
    *cur_vt = gEnbData_Table_429;
    *((u32 *)(bytes + 0x664)) = 0U;
    *((u32 *)(bytes + 0x668)) = 0U;
    *((u32 *)(bytes + 0x670)) = 0U;
    *((u32 *)(bytes + 0x66C)) = 0U;
    bytes[0x674] = 0U;
    *((void **)(bytes + 0x678)) = (void *)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(bytes + 0x660);

    if (kEnbStr_EmptyTweakerFmt[0] != '\0') {
        CRT__strncpy(str_buf, kEnbStr_EmptyTweakerFmt, 0xFF);
        nul_slot = EnbStr_OffsetPtr256(str_buf, 0xFF);
    } else {
        nul_slot = EnbStr_OffsetPtr256(str_buf, 0);
    }
    *nul_slot = '\0';

    enb_title_mgr_reset_fields(bytes);
}

/* 0x002265F0 */
s32 EnbMoviePlayer_LoadTrack(void *player_raw, const void *track_desc_raw) {
    u8 *bytes = player_raw;
    const u32 *desc = track_desc_raw;
    s32 res;
    s32 node_cnt;
    s32 idx;
    EnbPolygTrailEmitterHost **host_slot = (void *)(bytes + 0x1208);

    EnbPolygTrail_SetBlendWeight(bytes + 0x4, 16.683332f);
    *((u32 *)(bytes + 0x1200)) = desc[1];
    *((u32 *)(bytes + 0x1204)) = desc[2];
    res = EnbPolygTrail_ResetSliceAndBuild(bytes + 0x4, (s32)desc[1], (s32)desc[2]);
    if ((res & 0xFF) == 1) {
        return 0;
    }

    *((u32 *)(bytes + 0x11FC)) = 0U;
    bytes[0x11F8] = 0U;
    bytes[0x11F9] = 0U;
    *((u32 *)(bytes + 0x120C)) = 0U;

    node_cnt = *((const s32 *)(bytes + 0x1194));
    for (idx = 0; idx < node_cnt; idx++) {
        const u32 *tbl_a = *((const u32 *const *)(bytes + 0x11D8));
        const u32 *tbl_b = *((const u32 *const *)(bytes + 0x11D4));
        const u8 *entry_a = (const u8 *)(sptr)tbl_a[idx];
        s32 arg_a = (entry_a != NULL) ? *((const s32 *)(entry_a + 0x34)) : 0;
        void *arg_b = (void *)(sptr)tbl_b[idx];
        EnbPolygTrailEmitterHost *host = *host_slot;
        ((void (*)(void *, s32, void *))host->vtable->slot_02)(host, arg_a, arg_b);
    }

    {
        EnbPolygTrailEmitterHost *host = *host_slot;
        host->vtable->submit_batches(
            host,
            *((const s32 *)(bytes + 0x1198)),
            *((const s32 *)(bytes + 0x1184)),
            *((void **)(bytes + 0x11E0)));
    }
    return 1;
}

/* 0x00226740 */
s32 EnbMoviePlayer_OpenTrack(void *player_raw, const void *track_desc_raw, void *emitter_host_raw) {
    u8 *bytes = player_raw;
    const u32 *desc = track_desc_raw;

    if ((EnbPolygTrail_InitState(bytes + 0x4) & 0xFF) == 1) {
        return 0;
    }
    *((void **)(bytes + 0x1208)) = emitter_host_raw;
    return ((EnbPolygTrail_ConfigureSliceRange(bytes + 0x4, (s32)desc[1], (s32)desc[2]) & 0xFF) == 0) ? 1 : 0;
}

/* 0x002267C0 */
void *EnbTitleSubEntry_Destroy(void *self_raw, s16 delete_flag) {
    u8 *bytes = self_raw;

    if (bytes != NULL) {
        const void **vt0 = (void *)bytes;
        *vt0 = gEnbData_Table_489;
        EnbPolygTrail_ClearTrackKeys(bytes + 0x4);
        *vt0 = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_movie_ensure_arena(gEnbBss_Buffer_584);
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, bytes);
        }
    }
    return bytes;
}

/* 0x00226880 */
void *EnbMoviePlayer_InitVtable(void *player_raw) {
    u8 *bytes = player_raw;
    const void **vt0 = (void *)bytes;

    *vt0 = &kEnbMiBase_Vtable;
    *vt0 = gEnbData_Table_489;
    *((u32 *)(bytes + 0x1208)) = 0U;
    return bytes;
}

/* 0x002268B0 */
void *EnbTitleRenderSlot_Destroy(void *self_raw, s16 delete_flag) {
    u8 *bytes = self_raw;

    if (bytes != NULL) {
        const void **vt0 = (void *)bytes;
        *vt0 = gEnbData_Table_490;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(bytes);
        }
    }
    return bytes;
}

/* 0x00226900 */
void *EnbTitleRenderSlot_Construct(void *slot_raw) {
    u8 *bytes = slot_raw;
    const void **vt0 = (void *)bytes;

    *vt0 = gEnbData_Table_490;
    bytes[0x4] = 0U;
    *((u32 *)(bytes + 0x8)) = 0x13U;
    return bytes;
}

/* 0x00226920 */
void EnbTitleSceneMgr_SubmitSubOverlayThunk(void *sub_raw) {
    u8 *bytes = sub_raw;
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, bytes + 0x4);
}

/* 0x00226940 */
void *EnbTitleSceneMgr_DestroyMain(void *mgr_raw, s16 delete_flag) {
    u8 *bytes = mgr_raw;

    if (bytes != NULL) {
        const void **vt0 = (void *)bytes;
        const void **vt4 = (void *)(bytes + 0x4);
        const void **cur_vt = (void *)(bytes + 0x660);
        const void **res_vt = (void *)(bytes + 0x110);
        const void **reg_vt = (void *)(bytes + 0x10);

        *vt0 = kEnbTitleSceneMgr_Vtable;
        *vt4 = kEnbTitleSceneMgr_SubVtable;
        EnbSceneResList_Cleanup(bytes + 0x110);
        enb_title_mgr_reset_fields(bytes);

        *cur_vt = gEnbData_Table_429;
        *cur_vt = kEnbStaySceneSlot_Vtable;
        *cur_vt = &kEnbMiBase_Vtable;

        *res_vt = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(bytes + 0x4D4, -1);
        EnbGhostRegionStream_Destroy(bytes + 0x3BC, -1);
        EnbGhostRegionEntryAList_Destroy(bytes + 0x180, -1);
        EnbGhostZoneNode_Destroy(bytes + 0x110, 0);

        *reg_vt = gEnbData_Table_481;
        CRT____destroy_arr(bytes + 0x18, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)bytes, 0);
        if (delete_flag > 0) {
            enb_movie_ensure_arena(gEnbBss_Buffer_585);
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, bytes);
        }
    }
    return bytes;
}

/* 0x00226AE0 */
void EnbTitleSceneMgr_OpenChapterSelect(void *mgr_raw, s32 chapter_idx, s32 mode) {
    u8 *bytes = mgr_raw;
    u32 scope_guard = 0U;
    u32 tbl[15 * 3];
    u32 btn_tbl[4];
    const u32 *tbl_src = kEnbRoData_Table_971;
    const u32 *btn_src = kEnbRoData_Table_972;
    const u32 *entry;
    u8 *w1;
    s32 text_w;
    u8 *w0;
    s32 size2[2];
    s32 pos2[2];
    s32 base_x;
    u8 *w2;
    u8 *w3;
    s32 *w_val;
    s32 *w_txt;
    s32 idx;

    EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2500);
    for (idx = 0; idx < 15 * 3; idx++) {
        tbl[idx] = tbl_src[idx];
    }
    for (idx = 0; idx < 4; idx++) {
        btn_tbl[idx] = btn_src[idx];
    }

    entry = &tbl[chapter_idx * 3];
    EnbTitleSceneMgr_OpenPrompt(mgr_raw, 2, (s32)entry[0], (s32)entry[1]);

    w1 = enb_movie_get_widget(bytes + 0x18C, 1);
    text_w = EnbPrintSystem_MeasureTextWidth(gEnbDebug_OverlayDrawSysPtr, *((const char *const *)(w1 + 0x70)));

    w0 = enb_movie_get_widget(bytes + 0x18C, 0);
    size2[0] = *((const s32 *)(w0 + 0x40));
    size2[1] = (s32)(10.0f + (f32)((text_w + (s32)btn_tbl[entry[1]]) * 30));
    EnbMenuWidget_SetSize(w0, size2);

    pos2[0] = 0x140;
    pos2[1] = 0xE0;
    EnbMenuWidget_SetPosCentered(w0, pos2);

    base_x = (s32)(10.0f + (f32)(*((const s32 *)(w0 + 0x10))));
    w1 = enb_movie_get_widget(bytes + 0x18C, 1);
    w_val = (void *)(w1 + 0xC);
    w_txt = (void *)(w1 + 0x10);
    *w_val = *w_val;
    *w_txt = base_x;

    w2 = enb_movie_get_widget(bytes + 0x18C, 2);
    w_val = (void *)(w2 + 0xC);
    w_txt = (void *)(w2 + 0x10);
    *w_val = *w_val;
    *w_txt = base_x + (text_w * 30);

    w3 = enb_movie_get_widget(bytes + 0x18C, 3);
    w_val = (void *)(w3 + 0xC);
    w_txt = (void *)(w3 + 0x10);
    *w_val = *w_val;
    *w_txt = base_x + ((text_w + 1) * 30);

    if (((const u8 *)entry)[8] != 0U) {
        const u32 *hint_src = (const void *)kEnbStr_G;
        Sce_InternalHelper_960((char *)(bytes + 0x6D0), *((const char *const *)(w1 + 0x70)), hint_src[mode]);
        *((const char **)(w1 + 0x70)) = (const char *)(bytes + 0x6D0);
    }

    if (entry[1] == 3U) {
        const f32 *ptmf_src = (const void *)kEnbRoData_Table_973;
        enb_title_mgr_copy_ptmf(bytes, ptmf_src);
    }

    *((s32 *)(bytes + 0x7D4)) = mode;
    bytes[0x7F8] = ((const u8 *)entry)[9];
    EnbMemTracker_DetachScope(&scope_guard, -1);
}

/* 0x00226EA0 */
void EnbTitleSceneMgr_OpenPrompt(void *mgr_raw, s32 prompt_idx, s32 msg_id, s32 btn_mode) {
    u8 *bytes = mgr_raw;
    const u32 *res_tbl = kEnbRoData_Table_952;
    const u32 *btn_tbl = kEnbRoData_Table_968;
    const u32 *choice_tbl = kEnbRoData_Table_967;
    s32 choice_count;
    char res_buf[0x110];
    char ini_buf[0x110];
    const char *res_path;
    const char *ini_path;
    u8 *w1;
    u8 *w2;
    u8 *w3;

    if (msg_id == -1) {
        EnbTitleSceneMgr_OpenConfirmPrompt(mgr_raw, prompt_idx);
        return;
    }

    choice_count = (s32)choice_tbl[btn_mode];
    res_path = EnbPathStatic_Format(res_buf, 1, (const char *)(sptr)res_tbl[prompt_idx]);
    EnbSceneResList_LoadFromPath(bytes + 0x110, res_path, 0);

    ini_path = EnbPathStatic_Format(ini_buf, 1, (const char *)kEnbRoData_Table_953);
    EnbDrawViewport_ProjInit(bytes + 0x4D4);
    EnbMenuLayout_LoadIni(bytes + 0x4D4, ini_path);

    EnbMenuFade_Start(bytes + 0x4D4, bytes + 0x110, 1U);
    EnbTitlePanel_SetSlotsActive(bytes + 0x110, 1U);

    if (choice_count != 0) {
        enb_title_mgr_setup_cursor(bytes, kEnbRoData_Table_969, choice_count, choice_count - 1);
    }

    w1 = enb_movie_get_widget(bytes + 0x18C, 1);
    EnbMenuWidget_SetTextId(w1, msg_id);
    w2 = enb_movie_get_widget(bytes + 0x18C, 2);
    EnbMenuWidget_SetTextId(w2, (s32)btn_tbl[btn_mode * 2]);
    w3 = enb_movie_get_widget(bytes + 0x18C, 3);
    EnbMenuWidget_SetTextId(w3, (s32)btn_tbl[(btn_mode * 2) + 1]);

    *((s32 *)(bytes + 0x7D8)) = prompt_idx;
    *((s32 *)(bytes + 0x7DC)) = msg_id;
    *((s32 *)(bytes + 0x7E0)) = btn_mode;
    bytes[0x7E4] = 1U;
    enb_title_mgr_copy_ptmf(bytes, kEnbRoData_Table_970);
}

/* 0x00227150 */
void EnbTitleSceneMgr_OpenConfirmPrompt(void *mgr_raw, s32 prompt_idx) {
    u8 *bytes = mgr_raw;
    u32 scope_guard = 0U;
    const u32 *res_tbl = kEnbRoData_Table_952;
    char res_buf[0x110];
    char ini_buf[0x110];
    const char *res_path;
    const char *ini_path;

    EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2500);

    res_path = EnbPathStatic_Format(res_buf, 1, (const char *)(sptr)res_tbl[prompt_idx]);
    EnbSceneResList_LoadFromPath(bytes + 0x110, res_path, 0);

    ini_path = EnbPathStatic_Format(ini_buf, 1, (const char *)kEnbRoData_Table_953);
    EnbDrawViewport_ProjInit(bytes + 0x4D4);
    EnbMenuLayout_LoadIni(bytes + 0x4D4, ini_path);

    EnbMenuFade_Start(bytes + 0x4D4, bytes + 0x110, 1U);
    EnbTitlePanel_SetSlotsActive(bytes + 0x110, 1U);

    enb_title_mgr_setup_cursor(bytes, kEnbRoData_Table_965, 2, (prompt_idx != 5) ? 1 : 0);

    *((s32 *)(bytes + 0x7D8)) = prompt_idx;
    *((s32 *)(bytes + 0x7DC)) = -1;
    *((s32 *)(bytes + 0x7E0)) = -1;
    bytes[0x7E4] = 1U;
    enb_title_mgr_copy_ptmf(bytes, kEnbRoData_Table_966);
    EnbMemTracker_DetachScope(&scope_guard, -1);
}

/* 0x002272E0 */
void EnbTitleSceneMgr_StartSceneTransition(void *mgr_raw) {
    u8 *bytes = mgr_raw;

    EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)gEnbGp_State_73, (EnbSceneController *)bytes, 0);
    bytes[0x7E5] = 1U;
}

/* 0x00227320 */
void EnbTitleSceneMgr_ResetFadeState(void *mgr_raw) {
    enb_title_mgr_reset_fields(mgr_raw);
}

/* 0x00227360 */
void EnbTitleSceneMgr_DrawMain(void *mgr_raw, void *viewport_raw) {
    u8 *bytes = mgr_raw;

    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 1);
    EnbPrintSystem_SetFontSpacing(gEnbDebug_OverlayDrawSysPtr, 0.0f, 10.0f);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);

    EnbDebugQuad_DrawBox(bytes + 0x110, viewport_raw, 1);

    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 1);
    EnbPrintSystem_SetFontSpacing(gEnbDebug_OverlayDrawSysPtr, 0.0f, 0.0f);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
}

/* 0x00227410 */
void EnbTitleSceneMgr_StepViewportThunk(void *mgr_raw, void *pad_input, f32 dt) {
    u8 *bytes = mgr_raw;
    EnbTitleViewport_StepUpdate(bytes + 0x110, pad_input, dt);
}

/* 0x00227420 */
void EnbTitleSceneMgr_BeginFadeOut(void *mgr_raw, void *pad_input, f32 dt) {
    u8 *bytes = mgr_raw;

    EnbMenuFade_Start(bytes + 0x4D4, bytes + 0x110, 2U);
    EnbTitlePanel_SetSlotsActive(bytes + 0x110, 0U);
    EnbTitleViewport_StepUpdate(bytes + 0x110, pad_input, dt);
    enb_title_mgr_copy_ptmf(bytes, kEnbRoData_Table_964);
}

/* 0x002274B0 */
void EnbTitleSceneMgr_HandleConfirm(void *mgr_raw, void *pad_input, f32 dt) {
    u8 *bytes = mgr_raw;
    const u8 *pad_bytes = pad_input;
    u32 pressed = *((const u32 *)(pad_bytes + 0x8)) & *((const u32 *)(pad_bytes + 0x38));

    if ((pressed & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        if (*((const s32 *)(bytes + 0x7D8)) != 5) {
            EnbMenuFade_Start(bytes + 0x4D4, bytes + 0x110, 2U);
            EnbTitlePanel_SetSlotsActive(bytes + 0x110, 0U);
            *((u32 *)(bytes + 0x7D0)) = 0U;
            return;
        }
    }

    if ((pressed & 0x4000U) != 0U) {
        s32 snd_id = *((const s32 *)(bytes + 0x7F4));
        if (snd_id != 0) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, snd_id, 1.0f);
        }
        EnbMenuFade_Start(bytes + 0x4D4, bytes + 0x110, 2U);
        EnbTitlePanel_SetSlotsActive(bytes + 0x110, 0U);
        *((u32 *)(bytes + 0x7D0)) = (*((const s32 *)(bytes + 0x668)) == 1) ? 0U : 1U;
        return;
    }

    EnbTitleViewport_StepUpdate(bytes + 0x110, pad_input, dt);
}

/* 0x00227600 */
void EnbTitleSceneMgr_StepState(void *mgr_raw, f32 dt) {
    u8 *bytes = mgr_raw;
    u8 *pad_out = bytes + 0x620;
    s32 fade_active;

    EnbDebugInput_PollPad(pad_out, NULL, dt);
    fade_active = EnbMenuFade_StepTimer(bytes + 0x4D4, dt);

    if (fade_active != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(bytes + 0x110, gEnbGp_State_111, dt);
        return;
    }

    if (*((const s32 *)(bytes + 0x61C)) == 2) {
        if (bytes[0x7E5] != 0U) {
            EnbTitleSubSceneMgrObj *mgr = mgr_raw;
            mgr->vtable->on_exit_scene(mgr_raw);
            EnbGhostCamView_PushAltPreset(gEnbGp_State_73);
        } else {
            EnbGhostCamSub_SendCmd(mgr_raw, *((const s32 *)(bytes + 0x7D0)));
        }
        return;
    }

    CRT____ptmf_scall(mgr_raw, pad_out, dt, bytes + 0x7E8);
}

/* 0x00227720 */
void EnbTitleSub_Cleanup(void *mgr_raw) {
    u8 *bytes = mgr_raw;

    EnbSceneResList_Cleanup(bytes + 0x110);
    enb_title_mgr_reset_fields(bytes);
}

/* 0x00227780 */
void EnbTitleSceneMgr_CleanupSlot05(void *mgr_raw) {
    u8 *bytes = mgr_raw;

    EnbSceneResList_Cleanup(bytes + 0x110);
    enb_title_mgr_reset_fields(bytes);
}

/* 0x002277E0 */
void EnbTitleSceneMgr_EnterScene(void *mgr_raw) {
    u8 *bytes = mgr_raw;
    u32 scope_guard = 0U;

    EnbMemTracker_TagPtr(&scope_guard, (const char *)kEnbRoData_Table_2500);
    *((s32 *)(bytes + 0x7D0)) = -1;
    if (bytes[0x7E4] == 0U) {
        enb_title_mgr_copy_ptmf(bytes, kEnbRoData_Table_963);
        EnbTitleSceneMgr_OpenPrompt(
            mgr_raw,
            *((const s32 *)(bytes + 0x7D8)),
            *((const s32 *)(bytes + 0x7DC)),
            *((const s32 *)(bytes + 0x7E0)));
    }
    EnbMemTracker_DetachScope(&scope_guard, -1);
}

/* 0x00227870 */
void *EnbMenu_MoviePlayer_Construct(void *player_raw, s32 a1, s32 a2, s32 a3) {
    u8 *bytes = player_raw;

    enb_title_mgr_construct_core(bytes);
    *((s32 *)(bytes + 0x7D8)) = a1;
    *((s32 *)(bytes + 0x7DC)) = a2;
    *((s32 *)(bytes + 0x7E0)) = a3;
    return bytes;
}

/* 0x00227A20 */
void *EnbTitleSceneMgr_ConstructDefault(void *mgr_raw) {
    u8 *bytes = mgr_raw;

    enb_title_mgr_construct_core(bytes);
    return bytes;
}

/* 0x00227BA0 */
void EnbTitleSceneMgr_OnChoiceTimeout(void *mgr_raw, s32 expected_id) {
    u8 *bytes = mgr_raw;

    if (*((const s32 *)(bytes + 0x7D4)) == expected_id && bytes[0x7F8] == 0U) {
        enb_title_mgr_set_choice_ptmf(mgr_raw, 2);
    }
}

/* 0x00227BF0 */
void EnbTitleSceneMgr_SetChoiceZeroSlotA(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 0);
}

/* 0x00227C20 */
void EnbTitleSceneMgr_SetChoiceOneSlotA(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 1);
}

/* 0x00227C50 */
void EnbTitleSceneMgr_SetChoiceZeroSlotB(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 0);
}

/* 0x00227C80 */
void EnbTitleSceneMgr_SetChoiceOneSlotB(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 1);
}

/* 0x00227CB0 */
void EnbTitleSceneMgr_SetChoiceZeroSlotC(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 0);
}

/* 0x00227CE0 */
void EnbTitleSceneMgr_SetChoiceOneSlotC(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 1);
}

/* 0x00227D10 */
void EnbTitleSceneMgr_SetChoiceZeroSlotD(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 0);
}

/* 0x00227D40 */
void EnbTitleSceneMgr_SetChoiceOneSlotD(void *mgr_raw) {
    enb_title_mgr_set_choice_ptmf(mgr_raw, 1);
}

/* 0x00227D70 */
const char *EnbTitleSceneMgr_GetTypeTag(void *mgr_raw) {
    (void)mgr_raw;
    return (const char *)kEnbRoData_Table_2489;
}

/* 0x00227D80 */
void EnbTitleSceneMgr_DrawSubThunk(void *sub_raw, void *viewport_raw) {
    u8 *bytes = sub_raw;
    EnbTitleSceneMgr_DrawMain(bytes - 0x4, viewport_raw);
}

/* 0x00227D90 */
void *EnbTitleSceneMgr_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    u8 *bytes = sub_raw;
    return EnbTitleSceneMgr_DestroyMain(bytes - 0x4, delete_flag);
}

/* 0x00227DA0 */
s32 EnbVisionPolygScene_CanActivate(void *scene_raw) {
    (void)scene_raw;
    return 1;
}

/* 0x00227DB0 */
s32 EnbVisionPolygScene_CheckTrigger(void *scene_raw) {
    (void)scene_raw;
    return 0;
}

/* 0x00227DC0 */
s32 EnbVisionPolygScene_IsReady(void *scene_raw) {
    (void)scene_raw;
    return 1;
}

/* 0x00227DD0 */
s32 EnbVisionPolygScene_GetModeFlag(void *scene_raw) {
    (void)scene_raw;
    return 0;
}

/* 0x00227DE0 */
s32 EnbVisionPolygScene_HasPendingEvent(void *scene_raw) {
    (void)scene_raw;
    return 0;
}

/* 0x00227DF0 */
void EnbVisionPolygScene_StartFade(void *scene_raw, const void *duration_ptr) {
    u8 *bytes = scene_raw;
    void **fade_slot = (void *)(bytes + 0x2634);
    void *fade_raw = *fade_slot;
    const f32 *dur_f = duration_ptr;

    if (fade_raw != NULL && dur_f != NULL) {
        u8 *fade_bytes = fade_raw;
        f32 duration = *dur_f;
        u32 color_rgba = 0x00010101U;

        EnbScreenFadeParams_Start(fade_raw, &color_rgba, duration);
        EnbScalarTimer_Reset((void *)(fade_bytes + 0x14), duration);
    }
}

/* 0x00227E60 */
void EnbVisionPolygScene_SetWorldMatrix(void *scene_raw, const void *cam_mat_raw) {
    u8 *bytes = scene_raw;
    void **sub_slot = (void *)(bytes + 0x20);
    u8 *sub_bytes = *sub_slot;
    u8 *slot = sub_bytes + 0x4320;

    sceVu0CopyMatrix(slot + 0x7C0, cam_mat_raw);
    slot[0x7B2] = 1U;
}

/* 0x00227EA0 */
void EnbVisionPolygScene_UpdateFrustum(void *scene_raw, const void *cam_mat_raw) {
    u8 *bytes = scene_raw;
    void **sub_slot = (void *)(bytes + 0x20);
    u8 *sub_bytes = *sub_slot;
    u8 *frustum = sub_bytes + 0x4900;

    EnbVisionFrustum_BuildFromMatrix((EnbSpanFrustumState *)frustum, cam_mat_raw, 0, 1);
    frustum[0x1BC] = 0U;
}

/* 0x00227EE0 */
void EnbVisionPolygScene_StopAudioAndReset(void *scene_raw) {
    u8 *bytes = scene_raw;
    u32 zero_rgba = 0U;

    EnbTitleSceneWork_StepA(bytes + 0xDEC);
    EnbWorldSoundCore_StopAll(bytes + 0xD20, 0.0f);
    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.5f);
    EnbColorLerp_SetImmediate(gEnbWorld_StepTimerState, &zero_rgba);
}

/* 0x00227F40 */
void EnbVisionPolygScene_ApplyAspectScale(void *scene_raw, const void *cam_cfg_raw) {
    u8 *bytes = scene_raw;
    const u8 *cfg_bytes = cam_cfg_raw;

    if (cam_cfg_raw != NULL) {
        const f32 *fov_ptr = (const void *)(cfg_bytes + 0x40);
        const s32 *mode_ptr = (const void *)gEnbBss_Buffer_578;
        f32 aspect = 2.0f * (*fov_ptr);
        s32 aspect_mode = *mode_ptr;
        f32 *cam_scale_ptr = (void *)(bytes + 0x30);

        if (aspect_mode == 0) {
            aspect *= 0.875f;
        } else if (aspect_mode == 1) {
            aspect *= 1.1428572f;
        }

        *cam_scale_ptr = aspect;
        sceVu0CopyMatrix(bytes + 0x50, cam_cfg_raw);
        EnbDrawCamera_BuildMatrix(bytes + 0x30);
    }
}

/* 0x00227FE0 */
void EnbVisionPolygScene_StepOverlay(void *scene_raw, void *pad_input, void *draw_ctx) {
    u8 *bytes = scene_raw;
    u8 *ctx_bytes = draw_ctx;
    const u32 *ctx_active = (const void *)(ctx_bytes + 0x4);

    if (*ctx_active != 0U) {
        const u32 *skip_assert = (const void *)(ctx_bytes + 0xC);
        u8 *assert_enabled = (void *)kEnbRoData_Table_997;

        if (*skip_assert == 0U && *assert_enabled != 0U) {
            const f32 *elapsed_ptr = (const void *)(bytes + 0x25F4);
            s32 frames = (s32)(60.0f * (*elapsed_ptr));
            s32 prompt_res = EnbDebug_AssertPrompt(
                kEnbStr_EN3_PolygScene_cpp,
                0x511,
                (const char *)kEnbRoData_Table_2505,
                frames);
            *assert_enabled = ((prompt_res & 0xFF) == 1) ? 0U : 1U;
        }
        EnbTitleSceneWork_StepB(bytes + 0xDEC, pad_input, draw_ctx);
    }
}
