#ifndef ENB_MOVIE_PSS_MOVIE_DECODER_H
#define ENB_MOVIE_PSS_MOVIE_DECODER_H

#include "common.h"
#include "types/all_types.h"
#include "types/render.h"
#include "audio/iop_stream_driver.h"

typedef struct EnbGifTag128 {
    u64 lo;
    u64 hi;
} EnbGifTag128;

typedef struct EnbGifPkState {
    u32 *current;    /* +0x00 */
    u32 *base;       /* +0x04 */
    u32 *giftag_ptr; /* +0x08 */
    u32 pad_0c;      /* +0x0C */
} EnbGifPkState;

typedef struct EnbPssReadRingBuf {
    u8 data[0x50000]; /* +0x00000 */
    s32 read_pos;     /* +0x50000 */
    s32 data_size;    /* +0x50004 */
    s32 capacity;     /* +0x50008 */
} EnbPssReadRingBuf;

typedef struct EnbPssFrameTag {
    s64 pts;    /* +0x00 */
    s64 dts;    /* +0x08 */
    u32 offset; /* +0x10 */
    s32 size;   /* +0x14 */
} EnbPssFrameTag;

STATIC_ASSERT(sizeof(EnbPssFrameTag) == 0x18, "EnbPssFrameTag size");

typedef struct EnbPssVideoDecQueue {
    u32 ring_start;             /* +0x00 */
    u32 dmatag_base;            /* +0x04 */
    s32 sector_count;           /* +0x08 */
    s32 tag_read_idx;           /* +0x0C */
    s32 pending_tags;           /* +0x10 */
    s32 bit_cursor;             /* +0x14 */
    u32 pad_18;                 /* +0x18 */
    u32 d4_madr;                /* +0x1C */
    u32 d4_qwc;                 /* +0x20 */
    u32 bit_offset_24;          /* +0x24 */
    u32 d4_tadr;                /* +0x28 */
    u32 d3_madr;                /* +0x2C */
    u32 d3_qwc;                 /* +0x30 */
    u32 d3_chcr;                /* +0x34 */
    u32 ipu_bp_val;             /* +0x38 */
    u32 ipu_ctrl_val;           /* +0x3C */
    s32 sema_id;                /* +0x40 */
    s32 ready_flag;             /* +0x44 */
    u8 pad_48[0x08];            /* +0x48 */
    EnbPssFrameTag *frame_tags; /* +0x50 */
    s32 frame_tag_cap;          /* +0x54 */
    s32 frame_tag_count;        /* +0x58 */
    s32 frame_tag_write_idx;    /* +0x5C */
} EnbPssVideoDecQueue;

typedef struct EnbPssMpegObj {
    u8 header_00[0x08];            /* +0x00 */
    s32 frame_counter;             /* +0x08 (+0x40 in ctx) */
    u8 body_0c[0x3C];              /* +0x0C */
    EnbPssVideoDecQueue video_dec; /* +0x48 (+0x80 in ctx) */
    s32 dmac_handler_id;           /* +0xA8 (+0xE8 in ctx? wait +0xB0 in mpeg_obj) */
    s32 intc_handler_id;           /* +0xAC */
    u8 pad_b0[0x08];               /* +0xB0 */
} EnbPssMpegObj;

typedef struct EnbPssVideoOut {
    u8 state_00[0x14]; /* +0x00 */
} EnbPssVideoOut;

typedef struct EnbPssMovieCtx {
    s32 thread_prio;               /* +0x000 */
    s32 disp_width;                /* +0x004 */
    s32 disp_height;               /* +0x008 */
    s16 video_mode;                /* +0x00C */
    s16 pad_0e;                    /* +0x00E */
    void *mpeg_work_10;            /* +0x010 */
    void *mpeg_work_14;            /* +0x014 */
    void *csc_buf_18;              /* +0x018 */
    void *csc_tag_1c;              /* +0x01C */
    u8 *audio_ring_20;             /* +0x020 */
    void *mpeg_demux_24;           /* +0x024 */
    EnbPssReadRingBuf *read_ring_28;/* +0x028 */
    void *main_stack_2c;           /* +0x02C */
    void *idle_stack_30;           /* +0x030 */
    void *tag_mem_34;              /* +0x034 */
    u8 header_38[0x08];            /* +0x038 */
    s32 frame_counter_40;          /* +0x040 */
    u8 body_44[0x3C];              /* +0x044 */
    EnbPssVideoDecQueue video_dec; /* +0x080 */
    u8 pad_e0[0x08];               /* +0x0E0 */
    s32 dmac_handler_id;           /* +0x0E8 */
    s32 intc_handler_id;           /* +0x0EC */
    EnbIopAudioStream audio_stream;/* +0x0F0 */
    EnbPssVideoOut video_out;      /* +0x150 */
    s32 main_thread_id;            /* +0x164 */
    s32 idle_thread_id;            /* +0x168 */
    u32 pad_16c;                   /* +0x16C */
    s32 has_audio;                 /* +0x170 */
    EnbGsDBuffReg *dbuff;          /* +0x174 */
    u64 *clear_rgba_ptrs[4];       /* +0x178 */
    u64 fade_rgba;                 /* +0x188 */
    u64 pad_190;                   /* +0x190 */
    s32 fade_start_frame;          /* +0x198 */
    s32 fade_duration;             /* +0x19C */
    s32 fade_active;               /* +0x1A0 */
    s32 master_vol;                /* +0x1A4 */
    u64 *finish_dma_pkt;           /* +0x1A8 */
    u8 tail_pad[0x14];             /* +0x1AC */
} EnbPssMovieCtx;

typedef struct EnbPssMpegPacket {
    u8 header_00[0x08]; /* +0x00 */
    s32 data_offset;    /* +0x08 */
    s32 data_size;      /* +0x0C */
    s64 pts;            /* +0x10 */
    s64 dts;            /* +0x18 */
} EnbPssMpegPacket;

/* 0x002695E0 */
void EnbPssMovie_IdleThreadEntry(void);
/* 0x00269600 */
void EnbPssMovie_EndFrameLoop(void);
/* 0x00269610 */
void EnbPssMovie_BeginFrameLoop(s32 vsync_mode);
/* 0x00269660 */
s32 EnbPssMovie_VifDmaHandler(void);
/* 0x002696B0 */
s32 EnbPssMovie_VBlankHandler(void);
/* 0x00269860 */
void EnbPssMovie_BuildClearPacket(void *tag_buf, void *data_buf, s32 dbp_idx, s32 w, s32 h, void *out_rgba_ptr);
/* 0x00269BC0 */
void EnbPssMovie_InitGsAndClear(s32 x, s32 y, s32 w, s32 h, s32 dither_unused);
/* 0x00269E70 */
void EnbPssMovie_RequestStop(void);
/* 0x00269E80 */
s32 EnbPssMovie_GetRequiredWorkSize(s32 video_mode);
/* 0x00269E90 */
void EnbPssMovie_SetFrameCallback(void *cb);
/* 0x00269EA0 */
void EnbPssMovie_SetFadeColor(s32 r, s32 g, s32 b, s32 duration);
/* 0x00269ED0 */
s32 EnbPssMovie_InitContextFromMem(void *work_mem, s32 work_size, s32 volume, s32 video_mode, s32 width, s32 height);
/* 0x00269F10 */
s32 EnbPssMovie_PlayFromFile(const char *filename, void *work_mem, s32 work_size, void *frame_cb,
                             s32 volume, s32 video_mode, s32 width, s32 height);
/* 0x0026A040 */
s32 EnbPssMovie_CdStreamReadCallback(void *dst_buf, s32 byte_count);
/* 0x0026A090 */
void EnbPssMovie_StartThreadsAndHandlers(void);
/* 0x0026A310 */
s32 EnbPssMovie_GetVsyncSemaId(void);
/* 0x0026A320 */
void EnbPssMovie_YieldMainThread(void);
/* 0x0026A330 */
s32 EnbPssMovie_RunLoop(s32 total_size, s32 (*read_cb)(void *, s32), void (*frame_cb)(void));
/* 0x0026A770 */
s32 EnbPssMovie_InitContext(void *work_mem, s32 work_size, s32 video_mode, u64 fade_rgba,
                            s32 volume, s32 width, s32 height);
/* 0x0026ACC0 */
s32 EnbPssMovie_CalcWorkSizeByMode(s32 video_mode);
/* 0x0026AD30 */
void EnbPssMovie_UpdateFadeOut(void);
/* 0x0026AE40 */
void *EnbPssMovie_GetVideoOut(void);
/* 0x0026AE60 */
void *EnbPssMovie_GetDBuff(void);
/* 0x0026AE80 */
void *EnbPssMovie_GetAudioStream(void);
/* 0x0026AEA0 */
void *EnbPssMovie_GetMpegObj(void);
/* 0x0026AEC0 */
void *EnbPssMovie_GetClearVertexSlot(s32 idx, s32 sub);
/* 0x0026AF00 */
void EnbPssMovie_InvokeFrameCallback(void);
/* 0x0026AF30 */
s32 EnbPssMpeg_AudioStreamCallback(void *mpeg_raw, void *packet_raw, u8 *ring_base);
/* 0x0026B0F0 */
s32 EnbPssMpeg_VideoStreamCallback(void *mpeg_raw, void *packet_raw, u8 *ring_base);
/* 0x0026B2E0 */
void EnbPssReadRing_Consume(void *ring_raw, s32 byte_count);
/* 0x0026B330 */
s32 EnbPssReadRing_GetReadSpan(void *ring_raw, u8 **out_ptr);
/* 0x0026B390 */
void EnbPssReadRing_CommitWrite(void *ring_raw, s32 byte_count);
/* 0x0026B410 */
s32 EnbPssReadRing_GetWritePtr(void *ring_raw, u8 **out_ptr);
/* 0x0026B450 */
void EnbPssReadRing_CloseNoop(void *ring_raw);
/* 0x0026B460 */
void EnbPssReadRing_Reset(void *ring_raw);
/* 0x0026B8F0 */
s32 EnbPssVideoDec_ConsumeFrameTag(void *dec_raw, void *tag_out_raw);
/* 0x0026BAA0 */
s32 EnbPssVideoDec_PollAndPushTag(void *dec_raw, void *tag_tmp_raw);
/* 0x0026BBE0 */
void EnbPssVideoDec_AlignBitCursor(void *dec_raw);
/* 0x0026BC30 */
s32 EnbPssVideoDec_GetQueuedBitPos(void *dec_raw);
/* 0x0026BC80 */
s32 EnbPssVideoDec_StopDmaAndDeleteSema(void *dec_raw);
/* 0x0026BD10 */
s32 EnbPssVideoDec_SuspendDmaState(void *dec_raw);

#endif /* ENB_MOVIE_PSS_MOVIE_DECODER_H */
