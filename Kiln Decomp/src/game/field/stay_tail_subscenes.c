#include "field/stay_tail_subscenes.h"

#include "globals.h"
#include "render/ghost_shader_items.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* Externs matching game_protos.h and corrected swM_c2 signatures */
extern void EnbMemoryArena_FreeInSlot(EnbMemoryManager *arena, u8 slot, void *ptr);
extern void *EnbMemoryArena_AllocInSlotTagged(EnbMemoryManager *arena, u8 slot, s32 size, const char *fmt, ...);
extern EnbMemoryManager *EnbMemoryArena_Construct(EnbMemoryManager *arena);
extern void *EnbMemoryArena_Destroy(void *self_raw, s16 delete_flag);
extern EnbHeapScopeGuard *EnbHeapScopeGuard_Destroy(EnbHeapScopeGuard *guard, s16 delete_flag);
extern EnbHeapScopeGuard *EnbHeapScopeGuard_Init(EnbHeapScopeGuard *guard, s32 heap_id, s32 enter_now);
extern void EnbOwnedMemBuf_Clear(EnbOwnedMemBuf *buf);
extern void *EnbOwnedMemBuf_ReallocFormatted(EnbOwnedMemBuf *buf, s32 size, const char *fmt, ...);
extern void *EnbMemTracker_DetachScope(void *scope_obj, s16 delete_flag);
extern void *EnbMemTracker_TagPtr(void *self_raw, const char *fmt, ...);
extern const s32 *EnbMath_ClampS32Ptr(const s32 *min_value, const s32 *value, const s32 *max_value);
extern const char *EnbPathStatic_Format(char *scratch_buf, s32 flags, const char *fmt, ...);
extern s32 EnbAudio_SetSoundMasterVolume(s32 volume);
extern void EnbStreamAudioPlayer_BeginFadeOut(EnbStreamAudioPlayer *player, f32 duration);
extern void EnbEchoSoundSys_SetStreamMasterVol(void *snd_raw, f32 volume);
extern EnbRenderChainBinding *EnbRenderChainBinding_Init(EnbRenderChainBinding *binding, u32 owner_handle);
extern void *EnbMovieScene_Destroy(void *self_raw, s16 delete_flag);
extern void EnbWorld_UnloadAllScenes(void *world_raw);
extern s32 EnbDocument_IsEndingConditionMet(EnbDocument *doc);
extern void EnbGhostCamView_PushAltPreset(void *view);
extern s32 EnbSceneMgrA_ShutdownSubsystems(EnbSceneMgrA *mgr_a, s32 mode);
extern f32 EnbSceneMgrA_InitSubsystems(EnbSceneMgrA *mgr_a, EnbSceneController *scene_ctrl, s32 mode);
extern void EnbSceneSwitch_ClearSlots(void *mgr_raw);
extern void EnbSceneSwitch_BeginTransition(void *mgr_raw, void *target_scene, f32 fade_out, f32 fade_in);
extern void EnbSceneSwitch_ResetAll(void *sw_raw);
extern s32 EnbGhostCamSub_SendCmd(void *sub, s32 cmd);

/* Unlifted external callees in neighboring 0x00260470..0x00269F10 ranges */
extern void EnbMovieSeqPlayer_ClearFinished(void *player_raw);
extern void *EnbEndingSceneMgr_Construct(void *mgr_raw, u32 channel_id, void *world_raw, s32 unload_flag);
extern void EnbPssMovie_RequestStop(void);
extern s32 EnbPssMovie_GetRequiredWorkSize(s32 video_mode);
extern void EnbPssMovie_SetFrameCallback(void *cb);
extern void EnbPssMovie_SetFadeColor(s32 r, s32 g, s32 b, s32 duration);
extern s32 EnbPssMovie_InitContextFromMem(void *work_mem, s32 work_size, s32 volume, s32 video_mode, s32 width, s32 height);
extern s32 EnbPssMovie_PlayFromFile(const char *filename, void *work_mem, s32 work_size, void *frame_cb, s32 volume, s32 video_mode, s32 width, s32 height);

static void enb_ending_ensure_arena_init(void) {
    if ((s8)gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void *)(uptr)&EnbMemoryArena_Destroy, gEnbBss_Buffer_907);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_ending_alloc_slot(s32 size, const void *tag_str) {
    enb_ending_ensure_arena_init();
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, size, (const char *)tag_str);
}

static void *enb_pss_movie_sub_init(void *sub_raw, s32 movie_id, u8 stream_mode) {
    EnbPssMovieSubObj *sub = (EnbPssMovieSubObj *)sub_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)sub_raw, 0x6025U);
    sub->vtable_00 = kEnbSceneDrawSlotB_Vtable;
    sub->sub_vtable_04 = gEnbData_Table_602;
    sub->movie_id_10 = movie_id;
    sub->stream_mode_14 = stream_mode;
    sub->owned_18.vtable_00 = kEnbSceneLinkCursor_Vtable;
    sub->owned_18.buf_ptr_04 = NULL;
    sub->owned_18.size_08 = 0U;
    sub->owned_18.owned_0c = 0U;
    sub->owned_18.vtable_00 = kEnbPrintOwnedBufBase_Vtable;
    sub->owned_18.vtable_00 = kEnbPrintOwnedBufSub_Vtable;
    return sub_raw;
}

static void enb_ending_destroy_slot(EnbEndingSubSlot **slot_ptr) {
    if (*slot_ptr != NULL) {
        (*slot_ptr)->vtable_00->destroy(*slot_ptr, 1);
    }
}

static void enb_ending_cleanup_all_slots(EnbEndingSceneMgrObj *mgr) {
    enb_ending_destroy_slot(&mgr->slot_44);
    enb_ending_destroy_slot(&mgr->slot_3c);
    enb_ending_destroy_slot(&mgr->slot_30);
    enb_ending_destroy_slot(&mgr->slot_34);
    enb_ending_destroy_slot(&mgr->slot_38);
    enb_ending_destroy_slot(&mgr->slot_40);

    mgr->slot_30 = NULL;
    mgr->slot_34 = NULL;
    mgr->slot_38 = NULL;
    mgr->slot_40 = NULL;
    mgr->slot_3c = NULL;
    mgr->slot_44 = NULL;
}

/* 0x00267160 */
void EnbStayFullSub_Reset(void *sub_raw) {
    EnbStayFullSubView *sub = (EnbStayFullSubView *)sub_raw;

    EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)(void *)&sub->owned_18);
}

/* 0x00267170 */
void EnbPssMovieSub_OpenAndPlay(void *sub_raw) {
    EnbPssMovieSubObj *sub = (EnbPssMovieSubObj *)sub_raw;
    s32 buf_size = EnbPssMovie_GetRequiredWorkSize(2);
    EnbHeapScopeGuard scope_guard;
    s32 vol_raw;
    const s32 *vol_clamped;
    s32 vol_scaled;
    char path_buf[0x110];
    const char * const *movie_tbl;

    EnbHeapScopeGuard_Init(&scope_guard, 1, 1);
    EnbOwnedMemBuf_ReallocFormatted((EnbOwnedMemBuf *)(void *)&sub->owned_18, buf_size, kEnbStr_PSS_Buffer);

    gEnbBss_Buffer_903 = 0;
    gEnbBss_Buffer_904 = 0;
    gEnbBss_Buffer_905 = (s32)sub->stream_mode_14;

    vol_raw = (s32)(4095.0f * gEnbGp_State_61);
    vol_clamped = EnbMath_ClampS32Ptr(
        (const s32 *)(const void *)kEnbRoData_Table_1385,
        &vol_raw,
        (const s32 *)(const void *)kEnbRoData_Table_1386);
    vol_scaled = (s32)(0.7f * (f32)(*vol_clamped));

    EnbPssMovie_InitContextFromMem(sub->owned_18.buf_ptr_04, sub->owned_18.size_08, vol_scaled, 2, 0, 0);
    EnbPssMovie_SetFadeColor(0, 0, 0, 0x1E);
    EnbPssMovie_SetFrameCallback((void *)(uptr)EnbPssMovieSub_VideoCallbackNoop);

    movie_tbl = (const char * const *)(const void *)kEnbRoData_Table_1384;
    EnbPathStatic_Format(path_buf, 6, movie_tbl[sub->movie_id_10]);
    EnbPssMovie_PlayFromFile(
        path_buf,
        sub->owned_18.buf_ptr_04,
        sub->owned_18.size_08,
        EnbPssMovieSub_PollSkipPad,
        buf_size,
        2,
        0,
        0);

    EnbPssMovie_RequestStop();
    EnbAudio_SetSoundMasterVolume(0x3FFF);
    EnbGhostCamSub_SendCmd(sub_raw, 1);
    EnbHeapScopeGuard_Destroy(&scope_guard, -1);
}

/* 0x00267300 */
void EnbPssMovieSub_CloseAndClear(void *sub_raw) {
    EnbPssMovieSubObj *sub = (EnbPssMovieSubObj *)sub_raw;

    EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)(void *)&sub->owned_18);
}

/* 0x00267310 */
void EnbPssMovieSub_StopAudioFade(void *sub_raw) {
    u32 scope_tag;
    (void)sub_raw;

    EnbMemTracker_TagPtr(&scope_tag, (const char *)(const void *)kEnbRoData_Table_2815);
    EnbStreamAudioPlayer_BeginFadeOut((EnbStreamAudioPlayer *)((u8 *)gEnbEcho3_AppInstancePtr + 0x2650), 0.0f);
    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
    EnbMemTracker_DetachScope(&scope_tag, -1);
}

/* 0x00267370 */
void EnbStayTailHost_Cleanup(void *tail_root_raw) {
    enb_pss_movie_sub_init(tail_root_raw, 0, 0U);
}

/* 0x00267410 */
void EnbPssMovieSub_VideoCallbackNoop(void) {
}

/* 0x00267420 */
s32 EnbPssMovieSub_PollSkipPad(void) {
    u8 pad_buf[0x20];
    u32 buttons = 0U;
    u32 start_edge = 0U;

    if ((s32)scePadRead(0, 0, pad_buf) > 0) {
        buttons = (((u32)pad_buf[2] << 8) | (u32)pad_buf[3]) ^ 0xFFFFU;
    }

    if (gEnbBss_Buffer_903 == 0) {
        gEnbBss_Buffer_906 = (s32)buttons;
    }

    gEnbBss_Buffer_903++;
    if (gEnbBss_Buffer_905 != 0) {
        start_edge = (buttons & ((u32)gEnbBss_Buffer_906 ^ buttons)) & 0x800U;
    }

    gEnbBss_Buffer_906 = (s32)buttons;
    if (start_edge != 0U) {
        if (gEnbBss_Buffer_903 >= 3) {
            gEnbBss_Buffer_904 = 1;
            return 1;
        }
        return 1;
    }
    return 0;
}

/* 0x00267510 */
void *EnbPssMovieSub_DestroyThunk04(void *sub_raw, s16 delete_flag) {
    return EnbMovieScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x00267520 */
void EnbPssMovieSub_EnterIdleCmd(void *sub_raw) {
    EnbGhostCamView_PushAltPreset(sub_raw);
    EnbGhostCamSub_SendCmd(sub_raw, 0);
}

/* 0x00267550 */
void EnbPssMovieSub_EnterActiveCmd(void *sub_raw) {
    EnbGhostCamView_PushAltPreset(sub_raw);
    EnbGhostCamSub_SendCmd(sub_raw, 1);
}

/* 0x002679D0 */
void *EnbEndingSceneHost_Destroy(void *mgr_raw, s16 delete_flag) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;

    if (mgr != NULL) {
        mgr->vtable_00 = gEnbData_Table_607;
        mgr->sub_vtable_04 = gEnbData_Table_608;
        mgr->vtable_00 = kEnbSceneMgrA_BaseVtable;
        mgr->sub_vtable_04 = kEnbSceneMgrA_SubVtable;
        mgr->node_vtable_60 = kEnbStayNodeSub_Vtable;
        mgr->node_vtable_60 = kEnbStayNodeBase_Vtable;
        mgr->entry_vtable_10 = kEnbStayEntrySub_Vtable;
        mgr->entry_vtable_10 = kEnbStayEntryBase_Vtable;
        mgr->vtable_00 = kEnbSceneMgrA_Vtable;
        mgr->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)mgr, 0);

        if (delete_flag > 0) {
            enb_ending_ensure_arena_init();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, mgr);
        }
    }
    return mgr_raw;
}

/* 0x00267B20 */
void EnbEndingSceneMgr_CleanupSub(void *sub_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)sub_raw;

    enb_ending_cleanup_all_slots(mgr);
}

/* 0x00267C20 */
void EnbEndingSceneMgr_SendZeroCmd(void *mgr_raw) {
    EnbGhostCamSub_SendCmd(mgr_raw, 0);
}

/* 0x00267C30 */
void EnbEndingSceneMgr_SwitchToCreditsA(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_44, 0.5f, 0.5f);
}

/* 0x00267C50 */
void EnbEndingSceneMgr_SwitchToCreditsB(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_44, 0.5f, 0.5f);
}

/* 0x00267C70 */
void EnbEndingSceneMgr_AdvanceAfterMovie(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;
    s32 state = mgr->slot_38->state_1b0;

    if (state == 0x16) {
        EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_3c, 0.5f, 0.5f);
    } else if (state == 0x18) {
        mgr->slot_40->state_1b0 = 0x31;
        EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_40, 0.5f, 0.5f);
    } else {
        EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_44, 0.5f, 0.5f);
    }
}

/* 0x00267D10 */
void EnbEndingSceneMgr_AdvancePhaseA(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;

    if (mgr->slot_30->state_1b0 == 0x14) {
        mgr->slot_38->state_1b0 = 0x15;
    } else {
        mgr->slot_38->state_1b0 = 0x1B;
    }
    EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_38, 0.5f, 0.5f);
}

/* 0x00267D80 */
void EnbEndingSceneMgr_AdvancePhaseB(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;

    if (mgr->slot_30->state_1b0 == 0x14) {
        mgr->slot_38->state_1b0 = 0x16;
    } else {
        mgr->slot_38->state_1b0 = 0x18;
    }
    EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_38, 0.5f, 0.5f);
}

/* 0x00267DF0 */
void EnbEndingSceneMgr_AttachSubScene(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;

    EnbSceneMgrA_InitSubsystems(
        (EnbSceneMgrA *)(void *)mgr->slot_30,
        (EnbSceneController *)(void *)mgr->slot_34,
        0);
}

/* 0x00267E00 */
void EnbEndingSceneMgr_OnExitReset(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;

    EnbSceneSwitch_ResetAll(mgr_raw);
    enb_ending_cleanup_all_slots(mgr);
}

/* 0x00267F00 */
void EnbEndingSceneMgr_OnEnterInit(void *mgr_raw) {
    EnbEndingSceneMgrObj *mgr = (EnbEndingSceneMgrObj *)mgr_raw;
    void *slot_mem;

    EnbSceneSwitch_ClearSlots(mgr_raw);
    enb_ending_cleanup_all_slots(mgr);

    slot_mem = enb_ending_alloc_slot(0x1C0, kEnbRoData_Table_2833);
    if (slot_mem != NULL) {
        slot_mem = EnbEndingSceneMgr_Construct(slot_mem, 0x6112U, mgr->world_2c, 0);
    }
    mgr->slot_30 = (EnbEndingSubSlot *)slot_mem;

    slot_mem = enb_ending_alloc_slot(0x1C0, kEnbRoData_Table_2834);
    if (slot_mem != NULL) {
        slot_mem = EnbEndingSceneMgr_Construct(slot_mem, 0x6113U, mgr->world_2c, 1);
    }
    mgr->slot_38 = (EnbEndingSubSlot *)slot_mem;

    slot_mem = enb_ending_alloc_slot(0x1C0, kEnbRoData_Table_2835);
    if (slot_mem != NULL) {
        slot_mem = EnbEndingSceneMgr_Construct(slot_mem, 0x6114U, mgr->world_2c, 1);
    }
    mgr->slot_40 = (EnbEndingSubSlot *)slot_mem;

    slot_mem = enb_ending_alloc_slot(0x1BA0, kEnbRoData_Table_2836);
    if (slot_mem != NULL) {
        slot_mem = EnbGhostShaderItem_Construct(slot_mem);
    }
    mgr->slot_34 = (EnbEndingSubSlot *)slot_mem;

    slot_mem = enb_ending_alloc_slot(0x28, kEnbRoData_Table_2837);
    if (slot_mem != NULL) {
        slot_mem = enb_pss_movie_sub_init(slot_mem, 1, 0U);
    }
    mgr->slot_3c = (EnbEndingSubSlot *)slot_mem;

    slot_mem = enb_ending_alloc_slot(0x38, kEnbStr_CStaffRollScene);
    if (slot_mem != NULL) {
        EnbStaffRollSubObj *staff = (EnbStaffRollSubObj *)slot_mem;
        EnbRenderChainBinding_Init((EnbRenderChainBinding *)staff, 0x6023U);
        staff->vtable_00 = gEnbData_Table_599;
        staff->sub_vtable_04 = gEnbData_Table_600;
        staff->cursor_a_vt_14 = kEnbSceneLinkCursor_Vtable;
        staff->cursor_a_18 = 0U;
        staff->cursor_a_1c = 0U;
        staff->cursor_a_flag_20 = 0U;
        staff->cursor_b_vt_24 = kEnbSceneLinkCursor_Vtable;
        staff->cursor_b_28 = 0U;
        staff->cursor_b_2c = 0U;
        staff->cursor_b_flag_30 = 0U;
        EnbMovieSeqPlayer_ClearFinished(staff);
    }
    mgr->slot_44 = (EnbEndingSubSlot *)slot_mem;

    EnbWorld_UnloadAllScenes(mgr->world_2c);
    if (EnbDocument_IsEndingConditionMet(mgr->world_2c->doc_22f0) != 0) {
        mgr->slot_30->state_1b0 = 0x14;
    } else {
        mgr->slot_30->state_1b0 = 0x17;
    }
    EnbSceneSwitch_BeginTransition(mgr_raw, mgr->slot_30, 0.5f, 0.5f);
}
