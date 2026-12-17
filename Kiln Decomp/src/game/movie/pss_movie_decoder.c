#include "movie/pss_movie_decoder.h"
#include "hw/ee_regs.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"

extern s32 EnbMpegViBuf_ConsumeTimeStamp(void *vibuf_raw, const void *ts_raw);
extern void EnbMpegDec_ResetAndRestart(void *mpeg_state_raw);
extern s32 EnbMpegDec_IsStreamFinished(void *mpeg_state_raw);
extern s32 EnbMpegDec_WriteSeqEndCode(void *mpeg_state_raw);
extern s32 EnbMpegDec_PushTimeStamp(void *mpeg_state_raw, s64 pts, s64 dts, s32 pos, s32 len);
extern s32 EnbMpegDec_GetState(const void *mpeg_state_raw);
extern void EnbMpegDec_RequestStop(void *mpeg_state_raw);
extern s32 EnbMpegDec_Destroy(void *mpeg_state_raw);
extern void EnbMpegDec_AdvanceWriteBytes(void *mpeg_state_raw, s32 delta_bytes);
extern void EnbMpegDec_GetWriteRegion(void *mpeg_state_raw, u8 **buf0_out, s32 *len0_out, u8 **buf1_out, s32 *len1_out);
extern s32 EnbMpegDec_AddStreamCallback(void *mpeg_state_raw, s32 stream_type, s32 ch, void *cb_fn, void *cb_ctx);
extern s32 EnbMpegDec_Create(void *mpeg_state_raw, void *work_buf, s32 work_size, void *vi_data, void *vi_tags, s32 vi_tag_count, void *ts_ring, s32 ts_count);
extern void EnbMpegVoBuf_DecCount(void *vobuf_raw);
extern void *EnbMpegVoBuf_GetReadyFrame(void *vobuf_raw);
extern s32 EnbMpegVoBuf_IsFull(const void *vobuf_raw);
extern void EnbMpegVoBuf_Delete(void *vobuf_raw);
extern void EnbMpegVoBuf_Create(void *vobuf_raw, void *data_buf, void *tag_buf, s32 max_frames);
extern void EnbMpegTimer_ResetT1Count(void);
extern void EnbMpegTimer_ResetFrameSync(void);

static EnbGifTag128 enb_pss_load_giftag128(const u32 *table) {
    EnbGifTag128 tag;
    tag.lo = ((u64)table[1] << 32) | (u64)table[0];
    tag.hi = ((u64)table[3] << 32) | (u64)table[2];
    return tag;
}

static void enb_pss_write_clear_rgba(EnbPssMovieCtx *ctx) {
    s32 i;
    for (i = 0; i < 4; i++) {
        *ctx->clear_rgba_ptrs[i] = ctx->fade_rgba;
    }
}

static void enb_pss_copy_ring_spans(u8 *dst0, s32 dst_cap0, u8 *dst1, const u8 *src0, s32 src_len0,
                                    const u8 *src1, s32 src_len1) {
    if (src_len0 >= dst_cap0) {
        CRT__memcpy(dst0, src0, dst_cap0);
        CRT__memcpy(dst1, src0 + dst_cap0, src_len0 - dst_cap0);
        CRT__memcpy(dst1 + (src_len0 - dst_cap0), src1, src_len1);
        return;
    }

    s32 tail0 = dst_cap0 - src_len0;
    if (tail0 <= src_len1) {
        CRT__memcpy(dst0, src0, src_len0);
        CRT__memcpy(dst0 + src_len0, src1, tail0);
        CRT__memcpy(dst1, src1 + tail0, src_len1 - tail0);
        return;
    }

    CRT__memcpy(dst0, src0, src_len0);
    CRT__memcpy(dst0 + src_len0, src1, src_len1);
}

static u64 enb_pss_scale_gs_display_coords(u64 display_reg, s32 disp_x, s32 disp_y) {
    u32 magh_p1 = (u32)((display_reg >> 23) & 0xFU);
    u32 low_x = (u32)(display_reg & 0xFFFU);
    u32 new_x = (low_x + (u32)(disp_x * (s32)magh_p1)) & 0xFFFU;
    u32 low_y = (u32)((display_reg >> 12) & 0x7FFU);
    u32 new_y = (low_y + (u32)disp_y) & 0x7FFU;
    u64 cleared = display_reg & ~(((u64)0x7FFU << 12) | (u64)0xFFFU);
    return cleared | ((u64)new_y << 12) | (u64)new_x;
}

static s32 enb_pss_calc_macroblock_tag_qwc(s32 movie_w, s32 movie_h) {
    s32 mb_w = movie_w / 16;
    s32 mb_blocks = (mb_w * movie_h) / 16;
    s32 qwc = (mb_blocks * 6 + 0x6E) * 4 + 0x3F;
    return qwc & ~0x3F;
}

/* 0x002695E0 */
void EnbPssMovie_IdleThreadEntry(void) {
    for (;;) {
        EnbPssMovie_YieldMainThread();
    }
}

/* 0x00269600 */
void EnbPssMovie_EndFrameLoop(void) {
    gEnbGp_State_4 = 0;
    gEnbGp_State_9 = 0;
}

/* 0x00269610 */
void EnbPssMovie_BeginFrameLoop(s32 vsync_mode) {
    while (sceGsSyncV(0) == vsync_mode) {
    }
    gEnbGp_State_9 = 0;
    gEnbGp_State_4 = 1;
    gEnbGp_State_5 = 0;
}

/* 0x00269660 */
s32 EnbPssMovie_VifDmaHandler(void) {
    if (gEnbGp_State_6 != 0) {
        EnbMpegVoBuf_DecCount(EnbPssMovie_GetVideoOut());
        gEnbGp_State_6 = 0;
        iSignalSema(EnbPssMovie_GetVsyncSemaId());
    }
    return 0;
}

/* 0x002696B0 */
s32 EnbPssMovie_VBlankHandler(void) {
    void *dma_ch = (void *)(sptr)sceDmaGetChan(2);
    gEnbGp_State_7 = (s32)((GS_PRIV_CSR >> 13) & 1U);

    if (gEnbGp_State_4 == 0) {
        return 0;
    }

    gEnbGp_State_5 += 1;
    gEnbGp_State_8 = (s32)SCE__sceGsSyncPath(1, 0);
    if (gEnbGp_State_8 != 0) {
        return 0;
    }

    s32 *frame_pkt = (s32 *)EnbMpegVoBuf_GetReadyFrame(EnbPssMovie_GetVideoOut());
    if (frame_pkt == NULL) {
        gEnbGp_State_9 += 1;
        return 0;
    }

    if (gEnbGp_State_7 != 0 || *frame_pkt != 2) {
        return 0;
    }

    sceGsSwapDBuff(EnbPssMovie_GetDBuff(), gEnbGp_State_5 >> 1);
    EnbMpegTimer_ResetFrameSync();
    EnbMpegTimer_ResetT1Count();
    SCE__sceGsSyncPath(0, 0);

    s32 qwc_bytes = enb_pss_calc_macroblock_tag_qwc(gEnbGp_State_16, gEnbGp_State_15);
    s32 odd_half = (((gEnbGp_State_5 >> 1) & 1) == 0) ? 1 : 0;
    s32 pkt_off = (odd_half * qwc_bytes) * 4 + 0x40;
    u8 *pkt_bytes = (u8 *)frame_pkt;
    SCE__sceDmaSend(dma_ch, pkt_bytes + pkt_off);
    *frame_pkt = 0;
    gEnbGp_State_6 = 1;
    return 0;
}

/* 0x00269860 */
void EnbPssMovie_BuildClearPacket(void *tag_buf, void *data_buf, s32 dbp_idx, s32 w, s32 h, void *out_rgba_ptr) {
    EnbGifPkState pkt;
    EnbGifTag128 tag_ad_cnt = enb_pss_load_giftag128(kEnbRoData_Table_1398);
    EnbGifTag128 tag_ad_prim = enb_pss_load_giftag128(kEnbRoData_Table_1399);

    Sce_InternalHelper_169(&pkt, enb_ee_uncached_ptr(tag_buf));
    Sce_InternalHelper_170(&pkt);

    s32 aligned_w = (gEnbGp_State_16 + 0x3F) & ~0x3F;
    s32 aligned_h = (gEnbGp_State_15 + 0x1F) & ~0x1F;
    s32 total_vram_blocks = (aligned_w * aligned_h) >> 6;
    s32 dbp = dbp_idx * total_vram_blocks;

    Sce_InternalHelper_172(&pkt, 0, 0, 0);
    Sce_InternalHelper_176(&pkt, tag_ad_cnt);

    u64 bitblt_val = (((u64)(u32)(aligned_w >> 6)) << 48) | (((u64)(u32)dbp) << 32);
    SCE__sceGifPkAddGsAD(&pkt, 0x50, bitblt_val);
    SCE__sceGifPkAddGsAD(&pkt, 0x52, (((u64)0x10U) << 32) | 0x10ULL);
    SCE__sceGifPkCloseGifTag(&pkt);

    s32 mb_cols = w >> 4;
    s32 mb_rows = h >> 4;
    u32 tex_off = (u32)(uptr)data_buf & 0x0FFFFFFFU;
    s32 mb_x = 0;
    s32 col;
    for (col = 0; col < mb_cols; col++) {
        s32 mb_y = 0;
        s32 row;
        for (row = 0; row < mb_rows; row++) {
            Sce_InternalHelper_172(&pkt, 0, 0, 0);
            Sce_InternalHelper_176(&pkt, tag_ad_cnt);
            SCE__sceGifPkAddGsAD(&pkt, 0x51, (((u64)(u32)mb_y) << 48) | (((u64)(u32)mb_x) << 32));
            SCE__sceGifPkAddGsAD(&pkt, 0x53, 0);
            SCE__sceGifPkCloseGifTag(&pkt);

            u64 *qword_ptr = (u64 *)(sptr)Sce_InternalHelper_175(&pkt, 4);
            qword_ptr[0] = ((u64)0x08000000U << 32) | 0x40ULL;
            qword_ptr[1] = 0ULL;
            Sce_InternalHelper_173(&pkt, (u64)tex_off, 0, 0, 0);

            tex_off += 0x400U;
            mb_y += 0x10;
        }
        mb_x += 0x10;
    }

    s32 x0 = (0x800 - (gEnbGp_State_14 / 2)) << 4;
    s32 y0 = (0x800 - (gEnbGp_State_13 / 2)) << 4;
    s32 x1 = x0 + (gEnbGp_State_14 << 4);
    s32 y1 = y0 + (gEnbGp_State_13 << 4);

    Sce_InternalHelper_174(&pkt, 0, 0, 0);
    Sce_InternalHelper_176(&pkt, tag_ad_prim);
    SCE__sceGifPkAddGsAD(&pkt, 0x3F, 0);
    SCE__sceGifPkAddGsAD(&pkt, 0x42, 0x44);
    SCE__sceGifPkAddGsAD(&pkt, 0x00, 0x146);
    if (out_rgba_ptr != NULL) {
        u32 *out_rgba = (u32 *)out_rgba_ptr;
        *out_rgba = (u32)(uptr)pkt.current & 0x0FFFFFFFU;
    }
    SCE__sceGifPkAddGsAD(&pkt, 0x01, 1ULL << 32);
    SCE__sceGifPkAddGsAD(&pkt, 0x05, (((u64)(u32)y0) << 16) | (u64)(u32)x0);
    SCE__sceGifPkAddGsAD(&pkt, 0x05, (((u64)(u32)y1) << 16) | (u64)(u32)x1);
    SCE__sceGifPkCloseGifTag(&pkt);
    sceVif1PkTerminate(&pkt);
}

/* 0x00269BC0 */
void EnbPssMovie_InitGsAndClear(s32 x, s32 y, s32 w, s32 h, s32 dither_unused) {
    EnbGifPkState pkt;
    EnbGifTag128 clear_tag = enb_pss_load_giftag128(kEnbRoData_Table_1397);
    (void)dither_unused;

    void *tmp_buf = Sce_InternalHelper_917(0x10, 0x60);
    void *dma_ch = (void *)(sptr)sceDmaGetChan(2);
    EnbGsDBuffReg *dbuff = (EnbGsDBuffReg *)EnbPssMovie_GetDBuff();

    dbuff->giftag[0] = 0ULL;
    dbuff->giftag[1] = 0ULL;
    dbuff->giftag[0] = ((dbuff->giftag[0] & ~(u64)0x7FFFU) | 8ULL);
    dbuff->giftag[0] = (dbuff->giftag[0] & ~((u64)1U << 15)) | ((u64)1U << 15);
    dbuff->giftag[0] = (dbuff->giftag[0] & ~((u64)0xFU << 60)) | ((u64)1U << 60);
    dbuff->giftag[1] = (dbuff->giftag[1] & ~(u64)0xFU) | 0xEULL;

    s32 fbw_units = ((h / 2 + 0x1F) & ~0x1F) + ((h + 0x1F) & ~0x1F);
    sceGsSetDefDrawEnv(&dbuff->draw0, 0, (s16)w, (fbw_units * 2), 0, 0);
    dbuff->draw0.xyoffset_reg = 0ULL;

    FlushCache(0);
    SCE__sceGsSyncPath(0, 0);
    dbuff = (EnbGsDBuffReg *)EnbPssMovie_GetDBuff();
    sceGsPutDrawEnv(&dbuff->giftag[0]);

    Sce_InternalHelper_169(&pkt, tmp_buf);
    Sce_InternalHelper_170(&pkt);
    Sce_InternalHelper_174(&pkt, 0, 0, 0);
    Sce_InternalHelper_176(&pkt, clear_tag);
    SCE__sceGifPkAddGsAD(&pkt, 0x00, 6ULL);
    SCE__sceGifPkAddGsAD(&pkt, 0x01, (((u64)(u32)w) << 16) | (((u64)(u32)y) << 8) | (u64)(u32)x);
    SCE__sceGifPkAddGsAD(&pkt, 0x05, 0ULL);
    SCE__sceGifPkAddGsAD(&pkt, 0x05, (((u64)(u32)(gEnbGp_State_15 * 5)) << 20) | ((u64)(u32)gEnbGp_State_16 << 4));
    SCE__sceGifPkCloseGifTag(&pkt);
    sceVif1PkTerminate(&pkt);

    FlushCache(0);
    SCE__sceGsSyncPath(0, 0);
    SCE__sceDmaSend(dma_ch, pkt.base);
    SCE__sceGsSyncPath(0, 0);
    CRT__free(tmp_buf);
}

/* 0x00269E70 */
void EnbPssMovie_RequestStop(void) {
    gEnbGp_State_11 = 0;
}

/* 0x00269E80 */
s32 EnbPssMovie_GetRequiredWorkSize(s32 video_mode) {
    return EnbPssMovie_CalcWorkSizeByMode(video_mode);
}

/* 0x00269E90 */
void EnbPssMovie_SetFrameCallback(void *cb) {
    gEnbGp_State_12 = (s32)(sptr)cb;
}

/* 0x00269EA0 */
void EnbPssMovie_SetFadeColor(s32 r, s32 g, s32 b, s32 duration) {
    u32 rgba = ((u32)(b & 0xFF) << 16) | ((u32)(g & 0xFF) << 8) | (u32)(r & 0xFF);
    s32 clamped_dur = (duration < 0) ? 0 : duration;
    if (gEnbGp_State_11 != 0) {
        EnbPssMovieCtx *ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
        ctx->fade_duration = clamped_dur;
        ctx->fade_rgba = (u64)rgba;
    }
}

/* 0x00269ED0 */
s32 EnbPssMovie_InitContextFromMem(void *work_mem, s32 work_size, s32 volume, s32 video_mode, s32 width, s32 height) {
    s32 ok = EnbPssMovie_InitContext(work_mem, work_size, video_mode, 0ULL, volume, width, height);
    return (ok != 0) ? 1 : 0;
}

/* 0x00269F10 */
s32 EnbPssMovie_PlayFromFile(const char *filename, void *work_mem, s32 work_size, void *frame_cb,
                             s32 volume, s32 video_mode, s32 width, s32 height) {
    if (filename == NULL) {
        return 0;
    }

    s32 retries = 0;
    while (EnbCdStream_Open(gEnbBss_Buffer_908, filename) == 0) {
        if (retries >= 11) {
            return 0;
        }
        retries += 1;
    }

    if (EnbPssMovie_InitContext(work_mem, work_size, video_mode, 0ULL, volume, width, height) == 0) {
        EnbCdStream_Close(gEnbBss_Buffer_908);
        return 0;
    }

    s32 result = EnbPssMovie_RunLoop(gEnbBss_Buffer_909, EnbPssMovie_CdStreamReadCallback, (void (*)(void))frame_cb);
    EnbCdStream_Close(gEnbBss_Buffer_908);
    return result;
}

/* 0x0026A040 */
s32 EnbPssMovie_CdStreamReadCallback(void *dst_buf, s32 byte_count) {
    CRT__memset(dst_buf, 0, byte_count);
    return EnbCdStream_Read(gEnbBss_Buffer_908, dst_buf, byte_count);
}

/* 0x0026A090 */
void EnbPssMovie_StartThreadsAndHandlers(void) {
    u8 sema_param[0x18];
    EnbEeThreadParam thread_param;
    EnbPssMovieCtx *ctx;

    EE_D_CTRL |= 3U;
    EE_D_STAT = 4U;

    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    EnbPssReadRing_Reset(ctx->read_ring_28);
    SCE__sceMpegInit();

    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    s32 demux_size = (gEnbGp_State_16 * gEnbGp_State_15 * 9) / 2 + 0x2800;
    EnbMpegDec_Create(&ctx->header_38, ctx->mpeg_demux_24, demux_size, ctx->csc_buf_18,
                             ctx->csc_tag_1c, 0x100, ctx->tag_mem_34, 0x200);

    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    ctx->audio_stream.init_volume = ctx->master_vol;
    EnbIopStream_Init(&ctx->audio_stream, ctx->audio_ring_20, 0xC000, 0x6000);

    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    EnbMpegDec_AddStreamCallback(&ctx->header_38, 0, 0, (void *)(sptr)EnbPssMpeg_VideoStreamCallback, ctx->read_ring_28);
    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    if (ctx->has_audio != 0) {
        EnbMpegDec_AddStreamCallback(&ctx->header_38, 2, 0, (void *)(sptr)EnbPssMpeg_AudioStreamCallback, ctx->read_ring_28);
    }

    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    EnbMpegVoBuf_Create(&ctx->video_out, enb_ee_uncached_ptr(ctx->mpeg_work_10), ctx->mpeg_work_14, 2);

    CRT__memset(sema_param, 0, sizeof(sema_param));
    ((s32 *)sema_param)[1] = 1;
    ((s32 *)sema_param)[2] = 0;
    gEnbData_Table_614 = (s32)CreateSema(sema_param);

    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    thread_param.func = (void *)(sptr)EnbPssMovie_IdleThreadEntry;
    thread_param.stack = ctx->idle_stack_30;
    thread_param.stack_size = 0x2000;
    thread_param.gp_reg = gEnbGp_State_42;
    thread_param.initial_priority = ctx->thread_prio;
    thread_param.option = 0;
    ctx->idle_thread_id = (s32)CreateThread(&thread_param);
    StartThread(ctx->idle_thread_id, NULL);

    ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    thread_param.func = (void *)(sptr)EnbMpegDec_ResetAndRestart;
    thread_param.stack = ctx->main_stack_2c;
    thread_param.stack_size = 0x4000;
    thread_param.gp_reg = gEnbGp_State_42;
    thread_param.initial_priority = ctx->thread_prio;
    thread_param.option = 0;
    ctx->main_thread_id = (s32)CreateThread(&thread_param);
    StartThread(ctx->main_thread_id, &ctx->header_38);

    s32 intc_id = (s32)AddIntcHandler(2, EnbPssMovie_VBlankHandler, 0);
    ((EnbPssMovieCtx *)gEnbGp_State_10)->intc_handler_id = intc_id;
    Sce_InternalHelper_531(2);

    s32 dmac_id = (s32)AddDmacHandler(2, EnbPssMovie_VifDmaHandler, 0);
    ((EnbPssMovieCtx *)gEnbGp_State_10)->dmac_handler_id = dmac_id;
    Sce_InternalHelper_533(2);
}

/* 0x0026A310 */
s32 EnbPssMovie_GetVsyncSemaId(void) {
    return gEnbData_Table_614;
}

/* 0x0026A320 */
void EnbPssMovie_YieldMainThread(void) {
    EnbPssMovieCtx *ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    RotateThreadReadyQueue(ctx->thread_prio);
}

/* 0x0026A330 */
s32 EnbPssMovie_RunLoop(s32 total_size, s32 (*read_cb)(void *, s32), void (*frame_cb)(void)) {
    s32 remaining_read = total_size;
    s32 remaining_demux = total_size;
    s32 audio_started = 0;
    s32 fade_end_sent = 0;
    u8 *read_ptr = NULL;
    u8 *demux_ptr = NULL;

    if (gEnbGp_State_11 == 0 || read_cb == NULL) {
        EnbPssMovieCtx *ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
        EnbPssReadRing_CloseNoop(ctx->read_ring_28);
        EnbMpegVoBuf_Delete(&ctx->video_out);
        TerminateThread(ctx->main_thread_id);
        DeleteThread(ctx->main_thread_id);
        TerminateThread(ctx->idle_thread_id);
        DeleteThread(ctx->idle_thread_id);
        DeleteSema(gEnbData_Table_614);
        Sce_InternalHelper_532(2);
        RemoveDmacHandler(2, ctx->dmac_handler_id);
        Sce_InternalHelper_530(2);
        RemoveIntcHandler(2, ctx->intc_handler_id);
        EnbMpegDec_Destroy(&ctx->header_38);
        EnbIopStream_Shutdown(&ctx->audio_stream);
        return 0;
    }

    EnbPssMovie_StartThreadsAndHandlers();
    EnbPssMovieCtx *ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    EnbPssReadRingBuf *ring = ctx->read_ring_28;
    void *mpeg_obj = &ctx->header_38;

    while (remaining_demux >= 5 && EnbMpegDec_GetState(mpeg_obj) != 3) {
        if (frame_cb != NULL) {
            EnbPssMovieCtx *cur = (EnbPssMovieCtx *)gEnbGp_State_10;
            if (cur->clear_rgba_ptrs[0] != NULL && cur->clear_rgba_ptrs[2] != NULL) {
                frame_cb();
                if (cur->fade_active == 0) {
                    cur->fade_active = 1;
                    cur->fade_start_frame = cur->frame_counter_40;
                }
            }
        }

        EnbPssMovieCtx *cur = (EnbPssMovieCtx *)gEnbGp_State_10;
        if (cur->fade_active != 0) {
            if ((cur->fade_start_frame + cur->fade_duration) < cur->frame_counter_40 && fade_end_sent == 0) {
                EnbMpegDec_RequestStop(&cur->header_38);
                fade_end_sent = 1;
            }
        }

        EnbPssMovie_UpdateFadeOut();

        s32 free_bytes = EnbPssReadRing_GetWritePtr(ring, &read_ptr);
        if (remaining_read > 0 && free_bytes >= 0x10000) {
            s32 nread = read_cb(read_ptr, free_bytes);
            EnbPssReadRing_CommitWrite(ring, nread);
            remaining_read -= nread;
        }

        RotateThreadReadyQueue(ctx->thread_prio);

        s32 avail = EnbPssReadRing_GetReadSpan(ring, &demux_ptr);
        if (avail > 0) {
            s32 consumed = (s32)SCE__sceMpegDemuxPssRing(mpeg_obj, demux_ptr, avail, ring, ring->capacity);
            EnbPssReadRing_Consume(ring, consumed);
            remaining_demux -= consumed;
        }

        EnbIopStream_StepFeed(&ctx->audio_stream);

        if (audio_started == 0 && EnbMpegVoBuf_IsFull(&ctx->video_out) != 0) {
            s32 prebuf_ok = (ctx->has_audio != 0) ? EnbIopStream_IsPrebuffered(&ctx->audio_stream) : 1;
            if (prebuf_ok != 0) {
                EnbPssMovie_BeginFrameLoop(1);
                if (ctx->has_audio != 0) {
                    EnbIopStream_Start(&ctx->audio_stream);
                }
                audio_started = 1;
            }
        }
    }

    while (EnbMpegDec_WriteSeqEndCode(mpeg_obj) == 0) {
        RotateThreadReadyQueue(ctx->thread_prio);
    }

    while (EnbMpegDec_IsStreamFinished(mpeg_obj) == 0 && EnbMpegDec_GetState(mpeg_obj) != 3) {
        RotateThreadReadyQueue(ctx->thread_prio);
    }

    EnbPssMovie_EndFrameLoop();
    if (ctx->has_audio != 0) {
        EnbIopStream_Stop(&ctx->audio_stream);
    }
    EnbPssReadRing_CloseNoop(ctx->read_ring_28);
    EnbMpegVoBuf_Delete(&ctx->video_out);
    TerminateThread(ctx->main_thread_id);
    DeleteThread(ctx->main_thread_id);
    TerminateThread(ctx->idle_thread_id);
    DeleteThread(ctx->idle_thread_id);
    DeleteSema(gEnbData_Table_614);
    Sce_InternalHelper_532(2);
    RemoveDmacHandler(2, ctx->dmac_handler_id);
    Sce_InternalHelper_530(2);
    RemoveIntcHandler(2, ctx->intc_handler_id);
    EnbMpegDec_Destroy(mpeg_obj);
    EnbIopStream_Shutdown(&ctx->audio_stream);
    return 1;
}

/* 0x0026A770 (includes 0x0026A840 mid-function split) */
s32 EnbPssMovie_InitContext(void *work_mem, s32 work_size, s32 video_mode, u64 fade_rgba,
                            s32 volume, s32 width, s32 height) {
    if (gEnbGp_State_11 != 0) {
        return 1;
    }

    u32 mode = (u32)(video_mode & 0xFFFF);
    if (mode == 3) {
        gEnbGp_State_16 = 0x280;
        gEnbGp_State_14 = 0x280;
        gEnbGp_State_15 = 0x220;
        gEnbGp_State_13 = 0x220;
    } else if (mode == 2) {
        gEnbGp_State_16 = 0x280;
        gEnbGp_State_14 = 0x280;
        gEnbGp_State_15 = 0x1C0;
        gEnbGp_State_13 = 0x1C0;
    } else {
        return 0;
    }

    if (work_mem == NULL) {
        return 0;
    }

    if (work_size < EnbPssMovie_CalcWorkSizeByMode(video_mode)) {
        return 0;
    }

    u8 *base = (u8 *)(((uptr)work_mem + 0x3FU) & ~(uptr)0x3FU);
    EnbPssMovieCtx *ctx = (EnbPssMovieCtx *)base;
    gEnbGp_State_10 = ctx;

    u8 *p = base + 0x1C0;
    ctx->mpeg_work_10 = p;

    s32 work14_sz = ((gEnbGp_State_16 * gEnbGp_State_15) * 8 + 0x3F) & ~0x3F;
    p += work14_sz;
    ctx->mpeg_work_14 = p;

    s32 tag_qwc = enb_pss_calc_macroblock_tag_qwc(gEnbGp_State_16, gEnbGp_State_15);
    s32 csc_off = (((tag_qwc * 8 + 0x40) * 2) + 0x3F) & ~0x3F;
    u8 *csc_buf = p + csc_off;
    ctx->csc_buf_18 = csc_buf;
    ctx->csc_tag_1c = csc_buf + 0x80000;
    ctx->audio_ring_20 = csc_buf + 0x81040;
    u8 *demux_buf = csc_buf + 0x8D040;
    ctx->mpeg_demux_24 = demux_buf;

    s32 demux_sz = (((gEnbGp_State_16 * gEnbGp_State_15 * 9) / 2) + 0x283F) & ~0x3F;
    u8 *ring_base = demux_buf + demux_sz;
    ctx->read_ring_28 = (EnbPssReadRingBuf *)ring_base;

    ctx->main_stack_2c = ring_base + 0x50040;
    ctx->idle_stack_30 = ring_base + 0x54040;
    ctx->tag_mem_34 = ring_base + 0x56040;
    ctx->dbuff = (EnbGsDBuffReg *)(ring_base + 0x59040);
    ctx->finish_dma_pkt = (u64 *)(ring_base + 0x59270);

    ctx->thread_prio = 0x20;
    ctx->main_thread_id = 0x20;
    ctx->idle_thread_id = 0x20;
    ctx->video_mode = (s16)video_mode;
    ctx->fade_start_frame = 0;
    ctx->fade_duration = 0;
    ctx->fade_active = 0;
    ctx->fade_rgba = (u64)(u32)fade_rgba;
    ctx->master_vol = ((u32)volume < 0x4000U) ? volume : 0x3FFF;
    ctx->disp_width = width;
    ctx->disp_height = height;
    ctx->has_audio = 1;
    gEnbGp_State_11 = 1;

    sceGsResetPath();
    sceDmaReset(1);
    sceGsSyncV(0);
    SCE__sceGsResetGraph(0, 1, (s32)ctx->video_mode, 0);
    EnbPssMovie_InitGsAndClear(0, 0, gEnbGp_State_14, gEnbGp_State_13, 0);
    sceGsSetDefDBuff(ctx->dbuff, 0, (s16)gEnbGp_State_14, (s16)gEnbGp_State_13, 0, 0, 0);

    EnbGsDBuffReg *dbuff = ctx->dbuff;
    s32 fbp_w = (gEnbGp_State_16 + 0x3F) & ~0x3F;
    s32 fbp_h = (gEnbGp_State_15 + 0x1F) & ~0x1F;
    u32 fbp_val = (u32)((fbp_w * fbp_h) >> 11) & 0x1FFU;

    dbuff->disp[1].dispfb = (dbuff->disp[1].dispfb & ~(u64)0x1FFU) | (u64)fbp_val;
    dbuff->disp[0].display = enb_pss_scale_gs_display_coords(dbuff->disp[0].display, ctx->disp_width, ctx->disp_height);
    dbuff->disp[1].display = enb_pss_scale_gs_display_coords(dbuff->disp[1].display, ctx->disp_width, ctx->disp_height);
    dbuff->draw0.frame_reg = (dbuff->draw0.frame_reg & ~(u64)0x1FFU) | (u64)fbp_val;
    dbuff->draw0.zbuf_reg |= ((u64)1U << 32);
    dbuff->draw1.zbuf_reg |= ((u64)1U << 32);

    ctx->finish_dma_pkt[0] = ((u64)0x10000000U << 32) | 0x8008ULL;
    ctx->finish_dma_pkt[1] = 0xEULL;
    FlushCache(0);
    return 1;
}

/* 0x0026ACC0 */
s32 EnbPssMovie_CalcWorkSizeByMode(s32 video_mode) {
    u32 mode = (u32)(video_mode & 0xFFFF);
    if (mode == 2) {
        return 0x4BE9C0;
    }
    if (mode == 3) {
        return 0x5909C0;
    }
    return 0;
}

/* 0x0026AD30 */
void EnbPssMovie_UpdateFadeOut(void) {
    EnbPssMovieCtx *ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    if (ctx->fade_active == 0) {
        return;
    }

    if (ctx->fade_duration == 0) {
        ctx->fade_rgba = (ctx->fade_rgba & ~((u64)0xFFU << 24)) | ((u64)0x80U << 24);
        enb_pss_write_clear_rgba(ctx);
        EnbIopStream_SetMasterVolume(0);
        return;
    }

    s32 elapsed = ctx->frame_counter_40 - ctx->fade_start_frame;
    if (elapsed < 0) {
        elapsed = 0;
    }
    s32 alpha = (elapsed << 7) / ctx->fade_duration;
    ctx->fade_rgba = (ctx->fade_rgba & ~((u64)0xFFU << 24)) | ((u64)(alpha & 0xFF) << 24);
    enb_pss_write_clear_rgba(ctx);

    s32 remaining = ctx->fade_duration - elapsed;
    s32 scaled_vol = (ctx->master_vol * remaining) / ctx->fade_duration;
    EnbIopStream_SetMasterVolume(scaled_vol);
}

/* 0x0026AE40 */
void *EnbPssMovie_GetVideoOut(void) {
    if (gEnbGp_State_11 == 0) {
        return NULL;
    }
    return &((EnbPssMovieCtx *)gEnbGp_State_10)->video_out;
}

/* 0x0026AE60 */
void *EnbPssMovie_GetDBuff(void) {
    if (gEnbGp_State_11 == 0) {
        return NULL;
    }
    return ((EnbPssMovieCtx *)gEnbGp_State_10)->dbuff;
}

/* 0x0026AE80 */
void *EnbPssMovie_GetAudioStream(void) {
    if (gEnbGp_State_11 == 0) {
        return NULL;
    }
    return &((EnbPssMovieCtx *)gEnbGp_State_10)->audio_stream;
}

/* 0x0026AEA0 */
void *EnbPssMovie_GetMpegObj(void) {
    if (gEnbGp_State_11 == 0) {
        return NULL;
    }
    return &((EnbPssMovieCtx *)gEnbGp_State_10)->header_38;
}

/* 0x0026AEC0 */
void *EnbPssMovie_GetClearVertexSlot(s32 idx, s32 sub) {
    if (gEnbGp_State_11 == 0) {
        return NULL;
    }
    EnbPssMovieCtx *ctx = (EnbPssMovieCtx *)gEnbGp_State_10;
    return &ctx->clear_rgba_ptrs[idx * 2 + sub];
}

/* 0x0026AF00 */
void EnbPssMovie_InvokeFrameCallback(void) {
    void (*cb)(void) = (void (*)(void))(sptr)gEnbGp_State_12;
    if (cb != NULL) {
        cb();
    }
}

/* 0x0026AF30 */
s32 EnbPssMpeg_AudioStreamCallback(void *mpeg_raw, void *packet_raw, u8 *ring_base) {
    (void)mpeg_raw;
    EnbPssReadRingBuf *ring = (EnbPssReadRingBuf *)ring_base;
    EnbPssMpegPacket *pkt = (EnbPssMpegPacket *)packet_raw;

    s32 cap = ring->capacity;
    const u8 *src0 = ring->data + pkt->data_offset + 4;
    if ((u32)(pkt->data_offset + 4) >= (u32)(cap)) {
        /* Wrap past end of ring_base into ring_base + pkt_off + 4 - cap when pointer arithmetic wraps. */
        src0 = ring_base + (pkt->data_offset + 4 - cap);
    }

    s32 avail0 = (s32)((ring_base + cap) - src0);
    s32 total_payload = pkt->data_size - 4;
    s32 len0 = (avail0 < total_payload) ? avail0 : total_payload;
    s32 len1 = total_payload - len0;

    u8 *dst0 = NULL;
    u8 *dst1 = NULL;
    s32 dst_cap0 = 0;
    s32 dst_cap1 = 0;
    void *audio_stream = EnbPssMovie_GetAudioStream();
    EnbIopStream_GetRingWriteSpans(audio_stream, &dst0, &dst_cap0, &dst1, &dst_cap1);

    s32 total_write = len0 + len1;
    if ((dst_cap0 + dst_cap1) < total_write) {
        total_write = 0;
    } else {
        enb_pss_copy_ring_spans(dst0, dst_cap0, dst1, src0, len0, ring_base, len1);
    }

    EnbIopStream_AdvanceRingWrite(EnbPssMovie_GetAudioStream(), total_write);
    return (total_write > 0) ? 1 : 0;
}

/* 0x0026B0F0 */
s32 EnbPssMpeg_VideoStreamCallback(void *mpeg_raw, void *packet_raw, u8 *ring_base) {
    (void)mpeg_raw;
    EnbPssReadRingBuf *ring = (EnbPssReadRingBuf *)ring_base;
    EnbPssMpegPacket *pkt = (EnbPssMpegPacket *)packet_raw;

    s32 cap = ring->capacity;
    const u8 *src0 = ring_base + pkt->data_offset;
    s32 avail0 = (s32)((ring_base + cap) - src0);
    s32 len0 = ((u32)avail0 < (u32)pkt->data_size) ? avail0 : pkt->data_size;
    s32 len1 = pkt->data_size - len0;

    u8 *dst0_raw = NULL;
    u8 *dst1_raw = NULL;
    s32 dst_cap0 = 0;
    s32 dst_cap1 = 0;
    EnbMpegDec_GetWriteRegion(EnbPssMovie_GetMpegObj(), &dst0_raw, &dst_cap0, &dst1_raw, &dst_cap1);

    u8 *dst0 = (u8 *)enb_ee_uncached_ptr(dst0_raw);
    u8 *dst1 = (u8 *)enb_ee_uncached_ptr(dst1_raw);

    s32 total_write = len0 + len1;
    if ((dst_cap0 + dst_cap1) < total_write) {
        total_write = 0;
    } else {
        enb_pss_copy_ring_spans(dst0, dst_cap0, dst1, src0, len0, ring_base, len1);
    }

    if (total_write > 0) {
        EnbMpegDec_PushTimeStamp(EnbPssMovie_GetMpegObj(), pkt->pts, pkt->dts,
                               (u32)(uptr)dst0_raw, total_write);
    }

    EnbMpegDec_AdvanceWriteBytes(EnbPssMovie_GetMpegObj(), total_write);
    return (total_write > 0) ? 1 : 0;
}

/* 0x0026B2E0 */
void EnbPssReadRing_Consume(void *ring_raw, s32 byte_count) {
    EnbPssReadRingBuf *ring = (EnbPssReadRingBuf *)ring_raw;
    s32 used = (ring->data_size < byte_count) ? ring->data_size : byte_count;
    ring->data_size -= used;
}

/* 0x0026B330 */
s32 EnbPssReadRing_GetReadSpan(void *ring_raw, u8 **out_ptr) {
    EnbPssReadRingBuf *ring = (EnbPssReadRingBuf *)ring_raw;
    if (ring->data_size != 0) {
        s32 cap = ring->capacity;
        s32 start_off = ((ring->read_pos - ring->data_size) + cap) % cap;
        *out_ptr = ring->data + start_off;
    }
    return ring->data_size;
}

/* 0x0026B390 */
void EnbPssReadRing_CommitWrite(void *ring_raw, s32 byte_count) {
    EnbPssReadRingBuf *ring = (EnbPssReadRingBuf *)ring_raw;
    s32 cap = ring->capacity;
    s32 free_bytes = cap - ring->data_size;
    s32 add = (free_bytes < byte_count) ? free_bytes : byte_count;
    ring->read_pos = (ring->read_pos + add) % cap;
    ring->data_size += add;
}

/* 0x0026B410 */
s32 EnbPssReadRing_GetWritePtr(void *ring_raw, u8 **out_ptr) {
    EnbPssReadRingBuf *ring = (EnbPssReadRingBuf *)ring_raw;
    s32 free_bytes = ring->capacity - ring->data_size;
    if (free_bytes != 0) {
        *out_ptr = ring->data + ring->read_pos;
    }
    return free_bytes;
}

/* 0x0026B450 */
void EnbPssReadRing_CloseNoop(void *ring_raw) {
    (void)ring_raw;
}

/* 0x0026B460 */
void EnbPssReadRing_Reset(void *ring_raw) {
    EnbPssReadRingBuf *ring = (EnbPssReadRingBuf *)ring_raw;
    ring->data_size = 0;
    ring->read_pos = 0;
    ring->capacity = 0x50000;
}

/* 0x0026B8F0 */
s32 EnbPssVideoDec_ConsumeFrameTag(void *dec_raw, void *tag_out_raw) {
    EnbPssVideoDecQueue *dec = (EnbPssVideoDecQueue *)dec_raw;
    EnbPssFrameTag *tag_out = (EnbPssFrameTag *)tag_out_raw;

    u32 madr = EE_D4_MADR;
    u32 bp = EE_IPU_BP;
    WaitSema(dec->sema_id);

    u32 ipu_ifc_fp = (((bp >> 16) & 3U) + ((bp >> 8) & 0xFU)) * 16U;
    s32 ipu_fb_bytes = ((s32)(dec->ipu_bp_val & 0x7FU)) >> 3;
    s32 ring_bytes = dec->sector_count << 11;
    u32 cur_ptr = (madr - ipu_ifc_fp) + (u32)ipu_fb_bytes + (u32)ring_bytes;
    u32 stream_pos = (((u32)(cur_ptr - dec->ring_start)) % (u32)ring_bytes) + (u32)ring_bytes;

    tag_out->pts = -1;
    tag_out->dts = -1;

    s32 matched = 0;
    s32 i;
    for (i = 0; i < dec->sector_count && matched == 0; i++) {
        s32 idx = (dec->frame_tag_write_idx + (dec->frame_tag_cap - dec->frame_tag_count) + i) % dec->frame_tag_cap;
        EnbPssFrameTag *entry = &dec->frame_tags[idx];
        s32 diff = ((s32)(stream_pos - entry->offset)) % ring_bytes;
        if (diff < entry->size) {
            tag_out->pts = entry->pts;
            tag_out->dts = entry->dts;
            entry->pts = -1;
            entry->dts = -1;

            s32 dec_step = (dec->frame_tag_count < 2) ? 1 : matched;
            matched = 1;
            (void)dec_step;
            dec->frame_tag_count -= (dec->frame_tag_count < 2) ? 1 : 0;
        }
    }

    SignalSema(dec->sema_id);
    return 1;
}

/* 0x0026BAA0 */
s32 EnbPssVideoDec_PollAndPushTag(void *dec_raw, void *tag_tmp_raw) {
    EnbPssVideoDecQueue *dec = (EnbPssVideoDecQueue *)dec_raw;
    EnbPssFrameTag *tag_tmp = (EnbPssFrameTag *)tag_tmp_raw;
    s32 pushed = 0;

    WaitSema(dec->sema_id);
    if (dec->frame_tag_count < dec->frame_tag_cap) {
        EnbMpegViBuf_ConsumeTimeStamp(dec, tag_tmp);
        if (tag_tmp->pts >= 0 || tag_tmp->dts >= 0) {
            EnbPssFrameTag *dst = &dec->frame_tags[dec->frame_tag_write_idx];
            dst->pts = tag_tmp->pts;
            dst->dts = tag_tmp->dts;
            dst->offset = tag_tmp->offset;
            dst->size = tag_tmp->size;
            dec->frame_tag_count += 1;
            dec->frame_tag_write_idx = (dec->frame_tag_write_idx + 1) % dec->frame_tag_cap;
        }
        pushed = 1;
    }
    SignalSema(dec->sema_id);
    return pushed;
}

/* 0x0026BBE0 */
void EnbPssVideoDec_AlignBitCursor(void *dec_raw) {
    EnbPssVideoDecQueue *dec = (EnbPssVideoDecQueue *)dec_raw;
    WaitSema(dec->sema_id);
    dec->bit_cursor = (dec->bit_cursor + 0x7FF) & ~0x7FF;
    SignalSema(dec->sema_id);
}

/* 0x0026BC30 */
s32 EnbPssVideoDec_GetQueuedBitPos(void *dec_raw) {
    EnbPssVideoDecQueue *dec = (EnbPssVideoDecQueue *)dec_raw;
    WaitSema(dec->sema_id);
    s32 total = dec->bit_cursor + (dec->pending_tags << 11);
    SignalSema(dec->sema_id);
    return total;
}

/* 0x0026BC80 */
s32 EnbPssVideoDec_StopDmaAndDeleteSema(void *dec_raw) {
    EnbPssVideoDecQueue *dec = (EnbPssVideoDecQueue *)dec_raw;
    DIntr();
    u32 en = EE_D_ENABLER;
    EE_D_ENABLEW = en | 0x10000U;
    EE_D4_CHCR = 5U;
    en = EE_D_ENABLER;
    EE_D_ENABLEW = en & 0xFFFEFFFFU;
    EIntr();

    EE_D4_QWC = 0U;
    EE_D4_MADR = 0U;
    EE_D4_TADR = 0U;
    DeleteSema(dec->sema_id);
    return 1;
}

/* 0x0026BD10 */
s32 EnbPssVideoDec_SuspendDmaState(void *dec_raw) {
    EnbPssVideoDecQueue *dec = (EnbPssVideoDecQueue *)dec_raw;
    WaitSema(dec->sema_id);

    u32 d3_madr = dec->d3_madr;
    u32 d3_qwc = dec->d3_qwc;
    u32 ipu_bp = dec->ipu_bp_val;
    u32 d4_tadr = dec->d4_tadr;
    u32 d4_qwc = dec->d4_qwc;
    u32 d4_madr = dec->d4_madr;
    u32 ring_start = dec->ring_start;
    u32 bit_off = dec->bit_offset_24;

    u32 bp_fc_fp = ((ipu_bp >> 16) & 3U) + ((ipu_bp >> 8) & 0xFU);
    s32 ipu_fb_bits = (s32)(ipu_bp & 0x7FU);
    u32 adjusted_qwc = d4_qwc + bp_fc_fp;
    u32 adjusted_madr = d4_madr - (bp_fc_fp << 4);
    u32 chcr_restart = (d4_tadr & 0x0FFFFFFFU) | 0x100U;
    u32 new_tadr = d4_tadr;
    u32 new_madr = adjusted_madr;
    u32 new_qwc = adjusted_qwc;

    if (adjusted_madr < ring_start) {
        s32 sector_count = dec->sector_count;
        s32 ring_bytes = sector_count << 11;
        adjusted_qwc = (ring_start - adjusted_madr) >> 4;
        adjusted_madr += (u32)ring_bytes;
        new_madr = adjusted_madr;
        new_qwc = adjusted_qwc;

        u32 id_bits = (d4_madr == ring_start || d4_madr == (ring_start + (u32)ring_bytes)) ? 0U : 3U;
        chcr_restart = (d4_tadr & 0x0FFFFFFFU) | (id_bits << 28) | 0x100U;

        s32 idx = (sector_count - dec->tag_read_idx) % sector_count;
        if (idx < 0 || idx >= dec->pending_tags) {
            dec->tag_read_idx = sector_count - 1;
            dec->pending_tags += 1;
        }
    } else {
        s32 sector_count = dec->sector_count;
        u32 tags_base = dec->dmatag_base;
        u32 end_tag_addr = (tags_base + (u32)((sector_count + 1) << 4)) & 0x0FFFFFFFU;
        s32 s_new = (adjusted_madr != end_tag_addr) ? (s32)((adjusted_madr - ring_start) >> 11) : 0;
        s32 s_old = (d4_madr != end_tag_addr) ? (s32)((d4_madr - ring_start) >> 11) : 0;
        if (s_new != s_old) {
            new_tadr = (tags_base + (u32)(s_new << 4)) & 0x0FFFFFFFU;
            u32 sect_start = ring_start + (u32)(s_new << 11);
            new_qwc = (sect_start - adjusted_madr) >> 4;
            new_madr = adjusted_madr;

            s32 prev_tag_idx = (dec->tag_read_idx + dec->pending_tags) % sector_count;
            s32 ring_bytes = sector_count << 11;
            u32 rem_mod = ((u32)(adjusted_madr - ring_start)) % (u32)ring_bytes;
            u32 prev_addr = ring_start + ((u32)(prev_tag_idx << 11));
            u32 id_bits = (rem_mod != (prev_addr - ring_start)) ? 3U : 0U;
            chcr_restart = (d4_tadr & 0x0FFFFFFFU) | (id_bits << 28) | 0x100U;

            s32 rem_tags = ((s_new + sector_count) - dec->tag_read_idx) % sector_count;
            if (rem_tags < 0 || rem_tags >= dec->pending_tags) {
                dec->tag_read_idx = s_new;
                dec->pending_tags += 1;
            }
        }
    }

    if (d3_madr != 0U && d3_qwc != 0U) {
        EE_D3_MADR = d3_madr;
        EE_D3_QWC = d3_qwc;
        u32 d3_start = dec->d3_chcr | 0x100U;
        DIntr();
        u32 en = EE_D_ENABLER;
        EE_D_ENABLEW = en | 0x10000U;
        EE_D3_CHCR = d3_start;
        en = EE_D_ENABLER;
        EE_D_ENABLEW = en & 0xFFFEFFFFU;
        EIntr();
    }

    if (dec->pending_tags != 0) {
        while ((s32)EE_IPU_CTRL < 0) {
        }
        EE_IPU_CMD = (u64)ipu_fb_bits;
        while ((s32)EE_IPU_CTRL < 0) {
        }
    }

    EE_D4_MADR = new_madr;
    EE_D4_TADR = new_tadr;
    EE_D4_QWC = new_qwc;
    (void)bit_off;

    if (dec->pending_tags != 0) {
        DIntr();
        u32 en = EE_D_ENABLER;
        EE_D_ENABLEW = en | 0x10000U;
        EE_D4_CHCR = chcr_restart;
        en = EE_D_ENABLER;
        EE_D_ENABLEW = en & 0xFFFEFFFFU;
        EIntr();
    }

    EE_IPU_CTRL = dec->ipu_ctrl_val;
    dec->ready_flag = 1;
    SignalSema(dec->sema_id);
    return 1;
}
