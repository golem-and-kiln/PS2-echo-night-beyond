#ifndef ENB_BOOT_CD_HOST_FS_CORE_H
#define ENB_BOOT_CD_HOST_FS_CORE_H

#include "common.h"

/*
 * PS2 EE MPEG2 / IPU bitstream ring buffer (ViBuf), decoded frame output ring
 * buffer (VoBuf), and stream callback / frame timer primitives (0x0026C0C0..0x0026D880).
 */

typedef struct EnbMpegSemaParam {
    s32 current_count;          /* 0x00 */
    s32 max_count;              /* 0x04 */
    s32 init_count;             /* 0x08 */
    s32 num_wait_threads;       /* 0x0C */
    u32 attr;                   /* 0x10 */
    u32 option;                 /* 0x14 */
} EnbMpegSemaParam; /* sizeof == 0x18 */

typedef struct EnbMpegTimeStamp {
    s64 pts;
    s64 dts;
    s32 pos;
    s32 len;
} EnbMpegTimeStamp; /* sizeof == 0x18 */

typedef struct EnbMpegDmaTagSlot {
    u64 tag;
    u64 reserved_08;
} EnbMpegDmaTagSlot; /* sizeof == 0x10 */

typedef struct EnbMpegViBuf {
    u8 *data;                   /* 0x00 */
    EnbMpegDmaTagSlot *env_tag; /* 0x04 */
    s32 n;                      /* 0x08 */
    s32 read_idx;               /* 0x0C */
    s32 active_cnt;             /* 0x10 */
    s32 read_bytes;             /* 0x14 */
    s32 buf_size;               /* 0x18 */
    u32 d4_madr_snap;           /* 0x1C */
    u32 d4_tadr_snap;           /* 0x20 */
    u32 d4_qwc_snap;            /* 0x24 */
    u32 d4_chcr_snap;           /* 0x28 */
    u32 d3_madr_snap;           /* 0x2C */
    u32 d3_qwc_snap;            /* 0x30 */
    u32 d3_chcr_snap;           /* 0x34 */
    u32 ipu_bp_snap;            /* 0x38 */
    u32 ipu_ctrl_snap;          /* 0x3C */
    s32 sema;                   /* 0x40 */
    s32 is_active;              /* 0x44 */
    s64 total_bytes;            /* 0x48 */
    EnbMpegTimeStamp *ts;       /* 0x50 */
    s32 ts_size;                /* 0x54 */
    s32 ts_count;               /* 0x58 */
    s32 ts_write_idx;           /* 0x5C */
} EnbMpegViBuf; /* sizeof == 0x60 */

typedef struct EnbMpegCbData {
    u8 reserved_00[0x08];       /* 0x00 */
    s64 pts;                    /* 0x08 */
    s64 dts;                    /* 0x10 */
} EnbMpegCbData; /* sizeof == 0x18 */

typedef struct EnbMpegDecodeWork {
    s32 frame_count;            /* 0x00 */
    s32 mpeg_err;               /* 0x04 */
    void *data_ptr;             /* 0x08 */
    u8 reserved_0c[0x04];       /* 0x0C */
    s32 field_count;            /* 0x10 */
} EnbMpegDecodeWork;

typedef struct EnbMpegDecState {
    s32 width;                  /* 0x00 */
    s32 height;                 /* 0x04 */
    s32 frame_cnt;              /* 0x08 */
    u8 mpeg_hdr_reserved[0x3C]; /* 0x0C */
    EnbMpegViBuf vi_buf;        /* 0x48 */
    s32 state;                  /* 0xA8 */
} EnbMpegDecState; /* sizeof == 0xAC */

typedef struct EnbMpegVoBuf {
    u8 *data;                   /* 0x00 */
    u8 *tag;                    /* 0x04 */
    s32 write;                  /* 0x08 */
    s32 count;                  /* 0x0C */
    s32 size;                   /* 0x10 */
} EnbMpegVoBuf; /* sizeof == 0x14 */

s32 EnbMpegViBuf_FlushDmaAndSnapshot(void *vibuf_raw);
s32 EnbMpegViBuf_RestartDma(void *vibuf_raw);
void EnbMpegViBuf_AdvanceWriteBytes(void *vibuf_raw, s32 delta_bytes);
void EnbMpegViBuf_GetWriteRegion(void *vibuf_raw, u8 **buf0_out, s32 *len0_out, u8 **buf1_out, s32 *len1_out);
s32 EnbMpegViBuf_ResetState(void *vibuf_raw);
s32 EnbMpegViBuf_Create(void *vibuf_raw, void *data, void *env_tags, s32 tag_count, void *ts_ring, s32 ts_count);
s32 EnbMpegViBuf_ConsumeTimeStamp(void *vibuf_raw, const void *ts_raw);
s32 EnbMpegStr_OnVideoDataCb(void *mpeg_raw, void *cb_data_raw, void *param);
s32 EnbMpegStr_OnDmaRestartCb(void *mpeg_raw, void *cb_data_raw, void *param);
s32 EnbMpegStr_OnDmaStopCb(void *mpeg_raw, void *cb_data_raw, void *param);
s32 EnbMpegStr_OnDmaWaitCb(void *mpeg_raw, void *cb_data_raw, void *param);
s32 EnbMpegStr_OnNopCb(void *mpeg_raw, void *cb_data_raw, void *param);
s32 EnbMpegDec_DecodeLoop(void *mpeg_state_raw);
void EnbMpegDec_ResetAndRestart(void *mpeg_state_raw);
s32 EnbMpegDec_IsStreamFinished(void *mpeg_state_raw);
s32 EnbMpegDec_WriteSeqEndCode(void *mpeg_state_raw);
s32 EnbMpegDec_PushTimeStamp(void *mpeg_state_raw, s64 pts, s64 dts, s32 pos, s32 len);
s32 EnbMpegDec_GetState(const void *mpeg_state_raw);
void EnbMpegDec_RequestStop(void *mpeg_state_raw);
s32 EnbMpegDec_Destroy(void *mpeg_state_raw);
void EnbMpegDec_AdvanceWriteBytes(void *mpeg_state_raw, s32 delta_bytes);
void EnbMpegDec_GetWriteRegion(void *mpeg_state_raw, u8 **buf0_out, s32 *len0_out, u8 **buf1_out, s32 *len1_out);
s32 EnbMpegDec_AddStreamCallback(void *mpeg_state_raw, s32 stream_type, s32 ch, void *cb_fn, void *cb_ctx);
s32 EnbMpegDec_Create(void *mpeg_state_raw, void *work_buf, s32 work_size, void *vi_data, void *vi_tags, s32 vi_tag_count, void *ts_ring, s32 ts_count);
void EnbMpegVoBuf_DecCount(void *vobuf_raw);
void *EnbMpegVoBuf_GetReadyFrame(void *vobuf_raw);
void *EnbMpegVoBuf_GetFreeBuf(void *vobuf_raw);
void EnbMpegVoBuf_EnqueueFrame(void *vobuf_raw);
s32 EnbMpegVoBuf_IsFull(const void *vobuf_raw);
void EnbMpegVoBuf_ResetIndices(void *vobuf_raw);
void EnbMpegVoBuf_Delete(void *vobuf_raw);
void EnbMpegVoBuf_Create(void *vobuf_raw, void *data_buf, void *tag_buf, s32 max_frames);
void EnbMpegTimer_ResetT1Count(void);
void EnbMpegTimer_ResetFrameSync(void);

#endif
