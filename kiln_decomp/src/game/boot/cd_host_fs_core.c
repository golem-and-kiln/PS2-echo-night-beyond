/* MPEG2 / IPU ViBuf/VoBuf ring buffers, stream callbacks, and frame timers (0x0026C0C0..0x0026D880). */

#include <string.h>

#include "boot/cd_host_fs_core.h"
#include "globals.h"
#include "hw/ee_regs.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbPssMovie_BuildClearPacket(void *tag_buf, void *data_buf, s32 dbp_idx, s32 w, s32 h, void *out_rgba_ptr);
extern void EnbPssMovie_YieldMainThread(void);
extern void *EnbPssMovie_GetVideoOut(void);
extern void *EnbPssMovie_GetMpegObj(void);
extern void *EnbPssMovie_GetClearVertexSlot(s32 idx, s32 sub);
extern void EnbPssMovie_InvokeFrameCallback(void);
extern s32 EnbPssVideoDec_ConsumeFrameTag(void *dec_raw, void *tag_out_raw);
extern s32 EnbPssVideoDec_PollAndPushTag(void *dec_raw, void *tag_tmp_raw);
extern void EnbPssVideoDec_AlignBitCursor(void *dec_raw);
extern s32 EnbPssVideoDec_GetQueuedBitPos(void *dec_raw);
extern s32 EnbPssVideoDec_StopDmaAndDeleteSema(void *dec_raw);
extern s32 EnbPssVideoDec_SuspendDmaState(void *dec_raw);

#define ENB_DMA_PHYS_MASK        0x0FFFFFFFU
#define ENB_DMA_ENABLE_TO_IPU    0x00010000U
#define ENB_DMA_TAG_REF_2048     0x30000080ULL
#define ENB_DMA_TAG_NEXT_ZERO    0x20000000ULL
#define ENB_DMA_TAG_REFE_2048    0x00000080ULL
#define ENB_IPU_PACKET_BYTES     2048

static u32 enb_mpeg_phys_addr(const void *ptr) {
    return ((u32)(uptr)ptr) & ENB_DMA_PHYS_MASK;
}

static void enb_mpeg_halt_dma4(void) {
    DIntr();
    EE_D_ENABLEW = EE_D_ENABLER | ENB_DMA_ENABLE_TO_IPU;
    EE_D4_CHCR = 5U;
    EE_D_ENABLEW = EE_D_ENABLER & ~ENB_DMA_ENABLE_TO_IPU;
    EIntr();
}

static void enb_mpeg_start_dma4(u32 chcr_val) {
    DIntr();
    EE_D_ENABLEW = EE_D_ENABLER | ENB_DMA_ENABLE_TO_IPU;
    EE_D4_CHCR = chcr_val;
    EE_D_ENABLEW = EE_D_ENABLER & ~ENB_DMA_ENABLE_TO_IPU;
    EIntr();
}

static void enb_mpeg_halt_dma3(void) {
    DIntr();
    EE_D_ENABLEW = EE_D_ENABLER | ENB_DMA_ENABLE_TO_IPU;
    EE_D3_CHCR = 0U;
    EE_D_ENABLEW = EE_D_ENABLER & ~ENB_DMA_ENABLE_TO_IPU;
    EIntr();
}

static s32 enb_mpeg_vobuf_tag_stride(void) {
    s32 w_mb = gEnbGp_State_16 / 16;
    s32 mb_count = (w_mb * gEnbGp_State_15) / 16;
    s32 aligned_qwc = (((mb_count * 6) + 0x6E) * 4 + 0x3F) & -0x40;
    return (aligned_qwc * 8) + 0x40;
}

static s32 enb_mpeg_vobuf_field_offset(void) {
    s32 w_mb = gEnbGp_State_16 / 16;
    s32 mb_count = (w_mb * gEnbGp_State_15) / 16;
    s32 aligned_qwc = (((mb_count * 6) + 0x6E) * 4 + 0x3F) & -0x40;
    return aligned_qwc * 4;
}

/* 0x0026C0C0 */
s32 EnbMpegViBuf_FlushDmaAndSnapshot(void *vibuf_raw) {
    EnbMpegViBuf *vibuf = (EnbMpegViBuf *)vibuf_raw;

    WaitSema(vibuf->sema);
    vibuf->is_active = 0;

    enb_mpeg_halt_dma4();
    vibuf->d4_madr_snap = EE_D4_MADR;
    vibuf->d4_tadr_snap = EE_D4_TADR;
    vibuf->d4_qwc_snap = EE_D4_QWC;
    vibuf->d4_chcr_snap = EE_D4_CHCR;

    while ((EE_IPU_CTRL & 0xF0U) != 0U) {
    }

    enb_mpeg_halt_dma3();
    vibuf->d3_madr_snap = EE_D3_MADR;
    vibuf->d3_qwc_snap = EE_D3_QWC;
    vibuf->d3_chcr_snap = EE_D3_CHCR;
    vibuf->ipu_bp_snap = EE_IPU_BP;
    vibuf->ipu_ctrl_snap = EE_IPU_CTRL;

    SignalSema(vibuf->sema);
    return 1;
}

/* 0x0026C220 */
s32 EnbMpegViBuf_RestartDma(void *vibuf_raw) {
    EnbMpegViBuf *vibuf = (EnbMpegViBuf *)vibuf_raw;
    s32 has_chain = 0;
    u32 saved_d4_chcr;
    u32 d4_madr;
    u32 end_tag_phys;
    s32 d4_pkt;
    s32 delta;
    s32 write_idx;
    s32 add_pkts;
    s32 rem_bytes;
    s32 i;

    WaitSema(vibuf->sema);
    if (vibuf->is_active == 0) {
        SignalSema(vibuf->sema);
        return 0;
    }

    enb_mpeg_halt_dma4();
    saved_d4_chcr = EE_D4_CHCR;
    d4_madr = EE_D4_MADR;
    end_tag_phys = enb_mpeg_phys_addr(&vibuf->env_tag[vibuf->n + 1]);

    if (d4_madr == end_tag_phys) {
        d4_pkt = 0;
    } else {
        d4_pkt = (s32)((d4_madr - (u32)(uptr)vibuf->data) >> 11);
    }

    delta = ((d4_pkt + vibuf->n) - vibuf->read_idx) % vibuf->n;
    vibuf->read_idx = (vibuf->read_idx + delta) % vibuf->n;
    vibuf->active_cnt -= delta;

    write_idx = (vibuf->read_idx + vibuf->active_cnt) % vibuf->n;
    add_pkts = vibuf->read_bytes / ENB_IPU_PACKET_BYTES;
    rem_bytes = vibuf->read_bytes & (ENB_IPU_PACKET_BYTES - 1);
    if ((vibuf->read_bytes < 0) && (rem_bytes != 0)) {
        rem_bytes -= ENB_IPU_PACKET_BYTES;
    }
    vibuf->read_bytes = rem_bytes;

    if (add_pkts > 0) {
        s32 prev_idx = ((vibuf->n + vibuf->read_idx + vibuf->active_cnt) - 1) % vibuf->n;
        u32 prev_addr = (u32)(uptr)(vibuf->data + (prev_idx * ENB_IPU_PACKET_BYTES));
        has_chain = 1;
        vibuf->env_tag[prev_idx].tag = ((u64)prev_addr << 32) | ENB_DMA_TAG_REF_2048;
    }

    for (i = 0; i < add_pkts; i++) {
        u32 pkt_addr = (u32)(uptr)(vibuf->data + (write_idx * ENB_IPU_PACKET_BYTES));
        u64 tag_id = (i == (add_pkts - 1)) ? 0ULL : (3ULL << 28);
        vibuf->env_tag[write_idx].tag = ((u64)pkt_addr << 32) | tag_id | ENB_DMA_TAG_REFE_2048;
        write_idx = (write_idx + 1) % vibuf->n;
    }

    vibuf->active_cnt += add_pkts;
    if (vibuf->active_cnt != 0) {
        if (has_chain != 0) {
            saved_d4_chcr = (saved_d4_chcr & ENB_DMA_PHYS_MASK) | 0x30000000U;
        }
        enb_mpeg_start_dma4(saved_d4_chcr | 0x100U);
    }

    SignalSema(vibuf->sema);
    return 1;
}

/* 0x0026C520 */
void EnbMpegViBuf_AdvanceWriteBytes(void *vibuf_raw, s32 delta_bytes) {
    EnbMpegViBuf *vibuf = (EnbMpegViBuf *)vibuf_raw;

    WaitSema(vibuf->sema);
    vibuf->read_bytes += delta_bytes;
    vibuf->total_bytes += (s64)delta_bytes;
    SignalSema(vibuf->sema);
}

/* 0x0026C580 */
void EnbMpegViBuf_GetWriteRegion(void *vibuf_raw, u8 **buf0_out, s32 *len0_out, u8 **buf1_out, s32 *len1_out) {
    EnbMpegViBuf *vibuf = (EnbMpegViBuf *)vibuf_raw;
    s32 write_offset;
    s32 free_bytes;

    WaitSema(vibuf->sema);
    write_offset = (((vibuf->read_idx + vibuf->active_cnt) * ENB_IPU_PACKET_BYTES) + vibuf->read_bytes) % vibuf->buf_size;
    free_bytes = (((vibuf->n - 2) - vibuf->active_cnt) * ENB_IPU_PACKET_BYTES) - vibuf->read_bytes;

    if ((vibuf->buf_size - write_offset) >= free_bytes) {
        *buf0_out = vibuf->data + write_offset;
        *len0_out = free_bytes;
        *buf1_out = NULL;
        *len1_out = 0;
    } else {
        s32 first_len = vibuf->buf_size - write_offset;
        *buf0_out = vibuf->data + write_offset;
        *len0_out = first_len;
        *buf1_out = vibuf->data;
        *len1_out = free_bytes - first_len;
    }

    SignalSema(vibuf->sema);
}

/* 0x0026C680 */
s32 EnbMpegViBuf_ResetState(void *vibuf_raw) {
    EnbMpegViBuf *vibuf = (EnbMpegViBuf *)vibuf_raw;
    s32 i;

    vibuf->read_idx = 0;
    vibuf->active_cnt = 0;
    vibuf->read_bytes = 0;
    vibuf->is_active = 1;
    vibuf->ts_count = 0;
    vibuf->ts_write_idx = 0;

    for (i = 0; i < vibuf->ts_size; i++) {
        vibuf->ts[i].pts = -1;
        vibuf->ts[i].dts = -1;
        vibuf->ts[i].pos = 0;
        vibuf->ts[i].len = 0;
    }

    for (i = 0; i < vibuf->n; i++) {
        u32 pkt_addr = enb_mpeg_phys_addr(vibuf->data + (i * ENB_IPU_PACKET_BYTES));
        vibuf->env_tag[i].tag = ((u64)pkt_addr << 32) | ENB_DMA_TAG_REF_2048;
    }

    {
        u32 head_addr = enb_mpeg_phys_addr(vibuf->env_tag);
        vibuf->env_tag[i].tag = ((u64)head_addr << 32) | ENB_DMA_TAG_NEXT_ZERO;
    }

    EE_D4_QWC = 0U;
    EE_D4_MADR = enb_mpeg_phys_addr(vibuf->data);
    EE_D4_TADR = enb_mpeg_phys_addr(vibuf->env_tag);
    enb_mpeg_start_dma4(5U);
    return 1;
}

/* 0x0026C820 */
s32 EnbMpegViBuf_Create(void *vibuf_raw, void *data, void *env_tags, s32 tag_count, void *ts_ring, s32 ts_count) {
    EnbMpegViBuf *vibuf = (EnbMpegViBuf *)vibuf_raw;
    EnbMpegSemaParam sema_param;

    memset(&sema_param, 0, sizeof(sema_param));
    vibuf->data = (u8 *)data;
    vibuf->env_tag = (EnbMpegDmaTagSlot *)enb_ee_uncached_ptr((void *)(uptr)enb_mpeg_phys_addr(env_tags));
    vibuf->n = tag_count;
    vibuf->buf_size = tag_count * ENB_IPU_PACKET_BYTES;
    vibuf->ts = (EnbMpegTimeStamp *)ts_ring;
    vibuf->ts_size = ts_count;

    sema_param.max_count = 1;
    sema_param.init_count = 1;
    vibuf->sema = (s32)CreateSema(&sema_param);

    EnbMpegViBuf_ResetState(vibuf);
    vibuf->total_bytes = 0;
    return 1;
}

/* 0x0026C8A0 */
s32 EnbMpegViBuf_ConsumeTimeStamp(void *vibuf_raw, const void *ts_raw) {
    EnbMpegViBuf *vibuf = (EnbMpegViBuf *)vibuf_raw;
    const EnbMpegTimeStamp *query_ts = (const EnbMpegTimeStamp *)ts_raw;
    s32 buf_size = vibuf->n * ENB_IPU_PACKET_BYTES;
    s32 ts_read_idx = ((vibuf->ts_write_idx - vibuf->ts_count) + vibuf->ts_size) % vibuf->ts_size;
    s32 keep_going = 1;

    while ((vibuf->ts_count > 0) && (keep_going != 0)) {
        EnbMpegTimeStamp *entry = &vibuf->ts[ts_read_idx];
        s32 entry_len = entry->len;
        s32 query_len = query_ts->len;
        s32 rel_pos;

        if ((entry_len == 0) || (query_len == 0)) {
            break;
        }

        rel_pos = ((entry->pos + buf_size) - query_ts->pos) % buf_size;
        if (rel_pos < query_len) {
            s32 overlap = (query_ts->pos + query_len) - entry->pos;
            s32 consume = (overlap < entry_len) ? overlap : entry_len;
            entry->pos = (entry->pos + consume) % buf_size;
            entry->len -= consume;

            if (entry->len == 0) {
                if (entry->pts >= 0) {
                    entry->pts = -1;
                    entry->dts = -1;
                    entry->pos = 0;
                    entry->len = 0;
                }
                vibuf->ts_count--;
                if (vibuf->ts_count < 0) {
                    vibuf->ts_count = 0;
                }
            }
        } else {
            keep_going = 0;
        }

        ts_read_idx = (ts_read_idx + 1) % vibuf->ts_size;
    }

    return 0;
}

/* 0x0026C9F0 */
s32 EnbMpegStr_OnVideoDataCb(void *mpeg_raw, void *cb_data_raw, void *param) {
    EnbMpegCbData *cb_data = (EnbMpegCbData *)cb_data_raw;
    EnbMpegDecState *dec = (EnbMpegDecState *)EnbPssMovie_GetMpegObj();
    EnbMpegTimeStamp ts;

    (void)mpeg_raw;
    (void)param;
    EnbPssVideoDec_ConsumeFrameTag(&dec->vi_buf, &ts);
    cb_data->pts = ts.pts;
    cb_data->dts = ts.dts;
    return 1;
}

/* 0x0026CA40 */
s32 EnbMpegStr_OnDmaRestartCb(void *mpeg_raw, void *cb_data_raw, void *param) {
    EnbMpegDecState *dec = (EnbMpegDecState *)EnbPssMovie_GetMpegObj();

    (void)mpeg_raw;
    (void)cb_data_raw;
    (void)param;
    EnbPssVideoDec_SuspendDmaState(&dec->vi_buf);
    return 1;
}

/* 0x0026CA70 */
s32 EnbMpegStr_OnDmaStopCb(void *mpeg_raw, void *cb_data_raw, void *param) {
    EnbMpegDecState *dec = (EnbMpegDecState *)EnbPssMovie_GetMpegObj();

    (void)mpeg_raw;
    (void)cb_data_raw;
    (void)param;
    EnbMpegViBuf_FlushDmaAndSnapshot(&dec->vi_buf);
    return 1;
}

/* 0x0026CAA0 */
s32 EnbMpegStr_OnDmaWaitCb(void *mpeg_raw, void *cb_data_raw, void *param) {
    EnbMpegDecState *dec = (EnbMpegDecState *)EnbPssMovie_GetMpegObj();

    (void)mpeg_raw;
    (void)cb_data_raw;
    (void)param;
    EnbPssMovie_YieldMainThread();
    EnbMpegViBuf_RestartDma(&dec->vi_buf);
    return 1;
}

/* 0x0026CAE0 */
s32 EnbMpegStr_OnNopCb(void *mpeg_raw, void *cb_data_raw, void *param) {
    (void)mpeg_raw;
    (void)cb_data_raw;
    (void)param;
    return 1;
}

/* 0x0026CAF0 */
s32 EnbMpegDec_DecodeLoop(void *mpeg_state_raw) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    s32 result = 1;

    while (Sce_InternalHelper_314(dec) == 0) {
        void *free_buf;
        s32 width;
        s32 height;

        if (dec->state == 1) {
            result = -1;
            break;
        }

        while (1) {
            EnbMpegVoBuf *vobuf = (EnbMpegVoBuf *)EnbPssMovie_GetVideoOut();
            free_buf = EnbMpegVoBuf_GetFreeBuf(vobuf);
            if (free_buf != NULL) {
                break;
            }
            EnbPssMovie_YieldMainThread();
        }

        width = gEnbGp_State_16 / 16;
        height = (width * gEnbGp_State_15) / 16;
        sceMpegGetPicture(dec, free_buf, height);

        if (dec->frame_cnt == 0) {
            s32 dec_w = dec->width;
            s32 dec_h = dec->height;
            EnbMpegDecodeWork *work = (EnbMpegDecodeWork *)EnbPssMovie_GetVideoOut();
            s32 i;

            for (i = 0; i < work->field_count; i++) {
                s32 stride = enb_mpeg_vobuf_tag_stride();
                s32 foff = enb_mpeg_vobuf_field_offset();
                u8 *tag_base = (u8 *)((EnbMpegVoBuf *)EnbPssMovie_GetVideoOut())->tag;
                u8 *img_base = (u8 *)((EnbMpegDecodeWork *)EnbPssMovie_GetVideoOut())->data_ptr;
                s32 img_stride = (gEnbGp_State_16 * gEnbGp_State_15) * 4;

                EnbPssMovie_BuildClearPacket(
                    tag_base + (i * stride) + 0x40,
                    img_base + (i * img_stride),
                    0,
                    dec_w,
                    dec_h,
                    EnbPssMovie_GetClearVertexSlot(i, 0)
                );

                tag_base = (u8 *)((EnbMpegVoBuf *)EnbPssMovie_GetVideoOut())->tag;
                img_base = (u8 *)((EnbMpegDecodeWork *)EnbPssMovie_GetVideoOut())->data_ptr;
                EnbPssMovie_BuildClearPacket(
                    tag_base + (i * stride) + foff + 0x40,
                    img_base + (i * img_stride),
                    1,
                    dec_w,
                    dec_h,
                    EnbPssMovie_GetClearVertexSlot(i, 1)
                );
            }
        }

        EnbMpegVoBuf_EnqueueFrame(EnbPssMovie_GetVideoOut());
        EnbPssMovie_InvokeFrameCallback();
        EnbPssMovie_YieldMainThread();
    }

    SCE__sceMpegReset(dec);
    return result;
}

/* 0x0026CE00 */
void EnbMpegDec_ResetAndRestart(void *mpeg_state_raw) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    volatile EnbMpegVoBuf *vobuf;

    EnbMpegViBuf_ResetState(&dec->vi_buf);
    EnbMpegVoBuf_ResetIndices(EnbPssMovie_GetVideoOut());
    EnbMpegDec_DecodeLoop(dec);

    vobuf = (volatile EnbMpegVoBuf *)EnbPssMovie_GetVideoOut();
    while (vobuf->count != 0) {
    }

    dec->state = 3;
}

/* 0x0026CE70 */
s32 EnbMpegDec_IsStreamFinished(void *mpeg_state_raw) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    s32 finished = 0;

    if (EnbPssVideoDec_GetQueuedBitPos(&dec->vi_buf) == 0) {
        if (Sce_InternalHelper_315(dec) != 0) {
            finished = 1;
        }
    }

    return finished;
}

/* 0x0026CED0 */
s32 EnbMpegDec_WriteSeqEndCode(void *mpeg_state_raw) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    u8 *buf0 = NULL;
    u8 *buf1 = NULL;
    s32 len0 = 0;
    s32 len1 = 0;
    u8 seq_end[4];
    u8 *p0;
    u8 *p1;

    memcpy(seq_end, &gEnbData_Table_615, sizeof(seq_end));
    EnbMpegViBuf_GetWriteRegion(&dec->vi_buf, &buf0, &len0, &buf1, &len1);
    if ((len0 + len1) < 4) {
        return 0;
    }

    p0 = (u8 *)enb_ee_uncached_ptr((void *)(uptr)enb_mpeg_phys_addr(buf0));
    p1 = (u8 *)enb_ee_uncached_ptr((void *)(uptr)enb_mpeg_phys_addr(buf1));

    if (len0 <= 4) {
        CRT__memcpy(p0, seq_end, (size_t)len0);
        CRT__memcpy(p1, seq_end + len0, (size_t)(4 - len0));
    } else {
        CRT__memcpy(p0, seq_end, 4U);
    }

    {
        EnbMpegDecState *cur_dec = (EnbMpegDecState *)EnbPssMovie_GetMpegObj();
        EnbMpegViBuf_AdvanceWriteBytes(&cur_dec->vi_buf, 4);
    }
    EnbPssVideoDec_AlignBitCursor(&dec->vi_buf);

    if (dec->state == 0) {
        dec->state = 2;
    }
    return 1;
}

/* 0x0026D090 */
s32 EnbMpegDec_PushTimeStamp(void *mpeg_state_raw, s64 pts, s64 dts, s32 pos, s32 len) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    EnbMpegDecState *cur_dec;
    EnbMpegTimeStamp ts;

    ts.pts = pts;
    ts.dts = dts;
    ts.pos = pos - (s32)(uptr)dec->vi_buf.data;
    ts.len = len;

    cur_dec = (EnbMpegDecState *)EnbPssMovie_GetMpegObj();
    return EnbPssVideoDec_PollAndPushTag(&cur_dec->vi_buf, &ts);
}

/* 0x0026D0D0 */
s32 EnbMpegDec_GetState(const void *mpeg_state_raw) {
    const EnbMpegDecState *dec = (const EnbMpegDecState *)mpeg_state_raw;
    return dec->state;
}

/* 0x0026D0E0 */
void EnbMpegDec_RequestStop(void *mpeg_state_raw) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    dec->state = 1;
}

/* 0x0026D0F0 */
s32 EnbMpegDec_Destroy(void *mpeg_state_raw) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;

    EnbPssVideoDec_StopDmaAndDeleteSema(&dec->vi_buf);
    Sce_InternalHelper_306(dec);
    return 1;
}

/* 0x0026D130 */
void EnbMpegDec_AdvanceWriteBytes(void *mpeg_state_raw, s32 delta_bytes) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    EnbMpegViBuf_AdvanceWriteBytes(&dec->vi_buf, delta_bytes);
}

/* 0x0026D140 */
void EnbMpegDec_GetWriteRegion(void *mpeg_state_raw, u8 **buf0_out, s32 *len0_out, u8 **buf1_out, s32 *len1_out) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;
    EnbMpegViBuf_GetWriteRegion(&dec->vi_buf, buf0_out, len0_out, buf1_out, len1_out);
}

/* 0x0026D150 */
s32 EnbMpegDec_AddStreamCallback(void *mpeg_state_raw, s32 stream_type, s32 ch, void *cb_fn, void *cb_ctx) {
    sceMpegAddStrCallback(mpeg_state_raw, (u32)(u8)stream_type, ch, cb_fn, cb_ctx);
    return 1;
}

/* 0x0026D170 */
s32 EnbMpegDec_Create(void *mpeg_state_raw, void *work_buf, s32 work_size, void *vi_data, void *vi_tags, s32 vi_tag_count, void *ts_ring, s32 ts_count) {
    EnbMpegDecState *dec = (EnbMpegDecState *)mpeg_state_raw;

    SCE__sceMpegCreate(dec, work_buf, work_size);
    sceMpegAddCallback(dec, 0, (void *)(uptr)EnbMpegStr_OnNopCb, NULL);
    sceMpegAddCallback(dec, 1, (void *)(uptr)EnbMpegStr_OnDmaWaitCb, NULL);
    sceMpegAddCallback(dec, 2, (void *)(uptr)EnbMpegStr_OnDmaStopCb, NULL);
    sceMpegAddCallback(dec, 3, (void *)(uptr)EnbMpegStr_OnDmaRestartCb, NULL);
    sceMpegAddCallback(dec, 5, (void *)(uptr)EnbMpegStr_OnVideoDataCb, NULL);
    EnbMpegViBuf_Create(&dec->vi_buf, vi_data, vi_tags, vi_tag_count, ts_ring, ts_count);
    dec->state = 0;
    return 1;
}

/* 0x0026D270 */
void EnbMpegVoBuf_DecCount(void *vobuf_raw) {
    EnbMpegVoBuf *vobuf = (EnbMpegVoBuf *)vobuf_raw;

    if (vobuf->count > 0) {
        vobuf->count--;
    }
}

/* 0x0026D290 */
void *EnbMpegVoBuf_GetReadyFrame(void *vobuf_raw) {
    EnbMpegVoBuf *vobuf = (EnbMpegVoBuf *)vobuf_raw;
    s32 stride;
    s32 read_idx;

    if (vobuf->count == 0) {
        return NULL;
    }

    stride = enb_mpeg_vobuf_tag_stride();
    read_idx = ((vobuf->write + vobuf->size) - vobuf->count) % vobuf->size;
    return vobuf->tag + (read_idx * stride);
}

/* 0x0026D340 */
void *EnbMpegVoBuf_GetFreeBuf(void *vobuf_raw) {
    EnbMpegVoBuf *vobuf = (EnbMpegVoBuf *)vobuf_raw;
    s32 frame_bytes;

    if (vobuf->count == vobuf->size) {
        return NULL;
    }

    frame_bytes = (gEnbGp_State_16 * gEnbGp_State_15) * 4;
    return vobuf->data + (vobuf->write * frame_bytes);
}

/* 0x0026D390 */
void EnbMpegVoBuf_EnqueueFrame(void *vobuf_raw) {
    EnbMpegVoBuf *vobuf = (EnbMpegVoBuf *)vobuf_raw;
    s32 stride;
    s32 status_val = 2;

    DIntr();
    stride = enb_mpeg_vobuf_tag_stride();
    memcpy(vobuf->tag + (vobuf->write * stride), &status_val, sizeof(status_val));
    vobuf->count++;
    vobuf->write = (vobuf->write + 1) % vobuf->size;
    EIntr();
}

/* 0x0026D450 */
s32 EnbMpegVoBuf_IsFull(const void *vobuf_raw) {
    const EnbMpegVoBuf *vobuf = (const EnbMpegVoBuf *)vobuf_raw;
    return (vobuf->count == vobuf->size) ? 1 : 0;
}

/* 0x0026D470 */
void EnbMpegVoBuf_ResetIndices(void *vobuf_raw) {
    EnbMpegVoBuf *vobuf = (EnbMpegVoBuf *)vobuf_raw;
    vobuf->write = 0;
    vobuf->count = 0;
}

/* 0x0026D480 */
void EnbMpegVoBuf_Delete(void *vobuf_raw) {
    (void)vobuf_raw;
}

/* 0x0026D490 */
void EnbMpegVoBuf_Create(void *vobuf_raw, void *data_buf, void *tag_buf, s32 max_frames) {
    EnbMpegVoBuf *vobuf = (EnbMpegVoBuf *)vobuf_raw;
    s32 i;
    s32 zero_val = 0;

    vobuf->data = (u8 *)data_buf;
    vobuf->tag = (u8 *)tag_buf;
    vobuf->size = max_frames;
    vobuf->count = 0;
    vobuf->write = 0;

    for (i = 0; i < max_frames; i++) {
        s32 stride = enb_mpeg_vobuf_tag_stride();
        memcpy(vobuf->tag + (i * stride), &zero_val, sizeof(zero_val));
    }
}

/* 0x0026D870 */
void EnbMpegTimer_ResetT1Count(void) {
    EE_T1_COUNT = 0U;
}

/* 0x0026D880 */
void EnbMpegTimer_ResetFrameSync(void) {
    gEnbGp_State_18 = 0;
    EE_T0_COUNT = 0U;
}
