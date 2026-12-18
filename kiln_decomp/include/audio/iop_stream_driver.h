#ifndef ENB_AUDIO_IOP_STREAM_DRIVER_H
#define ENB_AUDIO_IOP_STREAM_DRIVER_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbIopAudioStream {
    s32 state;             /* +0x00 */
    u8 prebuffer[0x28];    /* +0x04 */
    s32 prebuf_written;    /* +0x2C */
    u8 *ee_ring_buf;       /* +0x30 */
    s32 ee_read_pos;       /* +0x34 */
    s32 ee_buffered;       /* +0x38 */
    s32 ee_ring_size;      /* +0x3C */
    s32 total_written;     /* +0x40 */
    u32 iop_ring_addr;     /* +0x44 */
    s32 iop_ring_size;     /* +0x48 */
    s32 iop_write_pos;     /* +0x4C */
    u32 iop_stop_pos;      /* +0x50 */
    s32 iop_total_sent;    /* +0x54 */
    u32 iop_zero_buf_addr; /* +0x58 */
    s32 init_volume;       /* +0x5C */
} EnbIopAudioStream;

typedef struct EnbCdSeekFile {
    u32 lsn;              /* +0x00 */
    u32 size;             /* +0x04 */
    char name[16];        /* +0x08 */
    u8 date[8];           /* +0x18 */
    u32 flag;             /* +0x20 */
} EnbCdSeekFile;

typedef struct EnbCdReadMode {
    u8 trycount;          /* +0x00 */
    u8 spindlctrl;        /* +0x01 */
    u8 datapattern;       /* +0x02 */
    u8 pad;               /* +0x03 */
} EnbCdReadMode;

typedef struct EnbCdHostStream {
    s32 is_cdrom;         /* +0x00 */
    s32 file_size;        /* +0x04 */
    EnbCdSeekFile cd_file;/* +0x08 */
    u32 cur_lsn;          /* +0x2C */
    void *cd_ring_buf;    /* +0x30 */
    s32 host_fd;          /* +0x34 */
} EnbCdHostStream;

STATIC_ASSERT(sizeof(EnbCdSeekFile) == 0x24, "EnbCdSeekFile size");

/* 0x00268B50 */
s32 EnbIopStream_TransferRingDma(u32 iop_base0, s32 iop_size0, u32 iop_base1, s32 iop_size1,
                                 const u8 *ee_base0, s32 ee_size0, const u8 *ee_base1, s32 ee_size1);
/* 0x00268EC0 */
void EnbIopStream_SetMasterVolume(s32 volume);
/* 0x00268F30 */
s32 EnbIopStream_StepFeed(void *stream_raw);
/* 0x00269130 */
s32 EnbIopStream_IsPrebuffered(void *stream_raw);
/* 0x00269150 */
void EnbIopStream_AdvanceRingWrite(void *stream_raw, s32 byte_count);
/* 0x002691E0 */
void EnbIopStream_GetRingWriteSpans(void *stream_raw, u8 **out_ptr0, s32 *out_size0,
                                    u8 **out_ptr1, s32 *out_size1);
/* 0x002692A0 */
void EnbIopStream_Stop(void *stream_raw);
/* 0x00269360 */
void EnbIopStream_Start(void *stream_raw);
/* 0x002693F0 */
s32 EnbIopStream_Shutdown(void *stream_raw);
/* 0x00269470 */
s32 EnbIopStream_Init(void *stream_raw, u8 *ee_ring_buf, s32 ee_ring_size, s32 iop_ring_size);

/* 0x0026B490 */
s32 EnbCdStream_Read(void *stream_raw, void *dst_buf, s32 byte_count);
/* 0x0026B5E0 */
s32 EnbCdStream_Close(void *stream_raw);
/* 0x0026B630 */
s32 EnbCdStream_Open(void *stream_raw, const char *path);

#endif /* ENB_AUDIO_IOP_STREAM_DRIVER_H */
