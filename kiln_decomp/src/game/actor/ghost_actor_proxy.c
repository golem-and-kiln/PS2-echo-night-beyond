#include "actor/ghost_actor_proxy.h"
#include "actor/ghost_res_and_filter.h"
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

extern void EnbHudTrail_SetCount(u32 count);
extern s32 EnbHudAnim_StepAll(void);
extern s32 EnbHudAnim_Open(const void *anim_raw, void *work_buf_raw);
extern s32 EnbHudAnim_GetHeaderAllocSize(const void *hdr_raw);

/* 0x00260160 */
const void *EnbGhostActorProxy_GetTypeInfo(void) {
    return kEnbRoData_Table_2801;
}

/* 0x00260170 */
void EnbShaderBScene_RenderThunk(void *sub_raw, void *viewport_raw) {
    u8 *sub_bytes = (u8 *)sub_raw;
    EnbShaderBScene_Render(sub_bytes - 4, viewport_raw);
}

/* 0x00260180 */
void *EnbStayShaderBScene_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *sub_bytes = (u8 *)sub_raw;
    return EnbStayShaderBScene_Destroy(sub_bytes - 4, delete_flag);
}

/* 0x00260190 */
s32 EnbGhostActorProxy_ApplyFilter(void *proxy_raw, void *target_raw) {
    EnbGhostActorProxy *proxy = (EnbGhostActorProxy *)proxy_raw;
    EnbGhostFilterSlotView filter_slot;
    EnbGhostActorProxy local_proxy;
    void *node;

    filter_slot.cur_word_04 = 0U;
    filter_slot.table_word_08 = 0U;
    filter_slot.stream_ptr_0c = NULL;
    filter_slot.buf_begin_10 = NULL;
    filter_slot.buf_end_14 = NULL;
    filter_slot.buf_cur_18 = NULL;
    EnbGhostFilterSlot_Release(&filter_slot);

    node = proxy->node_08;
    EnbAudioChannelAdapter_Init(&local_proxy.adapter, (u32)(uptr)node);
    local_proxy.adapter.vtable_address = gEnbData_Table_598;
    local_proxy.node_08 = node;

    EnbGhostFilterSlot_Reset(&filter_slot);
    EnbGhostFilterSlot_SetTarget(&filter_slot, target_raw);
    EnbGhostFilterSlot_Apply(&filter_slot, &local_proxy, 1.0f / 60.0f);

    local_proxy.adapter.vtable_address = gEnbData_Table_293;
    EnbGhostFilterSlot_Release(&filter_slot);
    return 2;
}

/* 0x00260250 */
void EnbGhostActorProxy_DispatchCmd(void *proxy_raw, const u32 *cmd_word_ptr) {
    u32 cmd_word = *cmd_word_ptr;
    u16 cmd_hi = (u16)(cmd_word >> 16);
    u16 cmd_lo = (u16)(cmd_word & 0xFFFFU);

    if (cmd_hi == 4U && cmd_lo < 8U) {
        (void)CRT____ptmf_scall(proxy_raw, cmd_word_ptr, &gEnbBss_Buffer_802[(u32)cmd_lo * 12U]);
    } else {
        EnbSceneObjCtrl_InvokeCmdTable(proxy_raw, cmd_word_ptr);
    }
}

/* 0x002602C0 */
void *EnbGhostActorProxy_Construct(void *proxy_raw, void *node_raw) {
    EnbGhostActorProxy *proxy = (EnbGhostActorProxy *)proxy_raw;

    EnbAudioChannelAdapter_Init(&proxy->adapter, (u32)(uptr)node_raw);
    proxy->adapter.vtable_address = gEnbData_Table_598;
    proxy->node_08 = node_raw;
    return proxy_raw;
}

/* 0x00260310 */
void EnbMovieSeqPlayer_EnqueueDraw(void *player_raw) {
    EnbMovieSeqPlayer *player = (EnbMovieSeqPlayer *)player_raw;
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (void *)&player->draw_vtable_04);
}

/* 0x00260330 */
void *EnbMovieSeqPlayer_Destroy(void *player_raw, s16 delete_flag) {
    EnbMovieSeqPlayer *player = (EnbMovieSeqPlayer *)player_raw;

    if (player == NULL) {
        return NULL;
    }

    player->vtable = gEnbData_Table_599;
    player->draw_vtable_04 = gEnbData_Table_600;
    EnbOwnedMemBuf_Clear(&player->file_buf_14);
    EnbOwnedMemBuf_Clear(&player->stream_buf_24);
    player->finished_10 = 0U;

    player->stream_buf_24.vtable = (const EnbOwnedMemBufVtable *)(const void *)kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf_Clear(&player->stream_buf_24);
    player->file_buf_14.vtable = (const EnbOwnedMemBufVtable *)(const void *)kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf_Clear(&player->file_buf_14);

    EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)player, 0);

    if (delete_flag > 0) {
        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_810);
            gEnbMemoryArena_Initialized = 1U;
        }
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, player);
    }

    return player;
}

/* 0x00260430 */
void EnbMovieSeqPlayer_ReleaseBuffers(void *player_raw) {
    EnbMovieSeqPlayer *player = (EnbMovieSeqPlayer *)player_raw;

    EnbOwnedMemBuf_Clear(&player->file_buf_14);
    EnbOwnedMemBuf_Clear(&player->stream_buf_24);
    player->finished_10 = 0U;
}

/* 0x00260470 */
void EnbMovieSeqPlayer_ClearFinished(void *player_raw) {
    EnbMovieSeqPlayer *player = (EnbMovieSeqPlayer *)player_raw;
    player->finished_10 = 0U;
}

/* 0x00260480 */
void EnbMovieSeqPlayer_RenderFrame(void *player_raw, void *viewport_raw) {
    EnbMovieSeqPlayer *player = (EnbMovieSeqPlayer *)player_raw;
    (void)viewport_raw;

    SCE__sceGsSyncPath(0, 0);
    if (player->finished_10 == 0U) {
        if (EnbHudAnim_StepAll() != 0) {
            player->finished_10 = 1U;
        }
    }
}

/* 0x002604D0 */
void EnbMovieSeqPlayer_StepFrame(void *player_raw) {
    EnbMovieSeqPlayer *player = (EnbMovieSeqPlayer *)player_raw;
    u32 frame_idx = player->frame_count_34;

    if (frame_idx >= 0x22BU && frame_idx < 0xC6CU) {
        EnbHudTrail_SetCount(2);
    } else {
        EnbHudTrail_SetCount(0);
    }

    player->frame_count_34 += 1U;
    if (player->finished_10 != 0U) {
        EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
        EnbGhostCamSub_SendCmd(player, 0);
    }
}

/* 0x00260550 */
void EnbMovieSeqPlayer_StartStream(void *player_raw) {
    EnbMovieSeqPlayer *player = (EnbMovieSeqPlayer *)player_raw;
    void *tracker_scope = NULL;
    char path_buf[0x100];
    EnbFileSystemObj *fs;
    const char *fmt;
    const char *path;
    u8 loaded;

    EnbMemTracker_TagPtr(&tracker_scope, (const char *)kEnbRoData_Table_2813);
    fs = *gEnbFileSystem_ActivePtr;
    fmt = *(const char * const *)(const void *)kEnbRoData_Table_1381;
    path = EnbPathStatic_Format(path_buf, 1, fmt);
    loaded = (u8)fs->vtable->load_file(fs, &player->file_buf_14, path, 1);

    if (loaded == 0U) {
        player->finished_10 = 1U;
        EnbMemTracker_DetachScope(&tracker_scope, -1);
        return;
    }

    {
        const void *seq_data = player->file_buf_14.data;
        u32 work_size = EnbHudAnim_GetHeaderAllocSize(seq_data);
        EnbOwnedMemBuf_Realloc(&player->stream_buf_24, (s32)work_size);
        EnbHudAnim_Open(seq_data, player->stream_buf_24.data);
    }

    EnbHudTrail_SetCount(0);
    player->frame_count_34 = 0U;
    EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, 0x15, 0);
    EnbMemTracker_DetachScope(&tracker_scope, -1);
}

/* 0x00260640 */
const void *EnbMovieSeqPlayer_GetTypeInfo(void) {
    return kEnbRoData_Table_2812;
}

/* 0x00260650 */
void EnbMovieSeqPlayer_RenderFrameThunk(void *sub_raw, void *viewport_raw) {
    u8 *sub_bytes = (u8 *)sub_raw;
    EnbMovieSeqPlayer_RenderFrame(sub_bytes - 4, viewport_raw);
}

/* 0x00260660 */
void *EnbMovieSeqPlayer_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *sub_bytes = (u8 *)sub_raw;
    return EnbMovieSeqPlayer_Destroy(sub_bytes - 4, delete_flag);
}
