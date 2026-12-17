#include "audio/iop_stream_driver.h"
#include "globals.h"
#include <string.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_iop_sif_dma_sync(const void *src, u32 dest, s32 size) {
    EnbSifDmaTransfer dma_req;
    s32 dma_id;

    dma_req.src = (uptr)src;
    dma_req.dest = (uptr)dest;
    dma_req.size = size;
    dma_req.attr = 0;
    FlushCache(0);
    dma_id = sceSifSetDma(&dma_req, 1);
    while (sceSifDmaStat(dma_id) >= 0) {
    }
}

/* 0x00268B50 */
s32 EnbIopStream_TransferRingDma(u32 iop_base0, s32 iop_size0, u32 iop_base1, s32 iop_size1,
                                 const u8 *ee_base0, s32 ee_size0, const u8 *ee_base1, s32 ee_size1) {
    s32 total_iop = iop_size0 + iop_size1;
    s32 total_ee = ee_size0 + ee_size1;

    if (total_iop < total_ee) {
        s32 excess = total_ee - total_iop;
        if (excess < ee_size1) {
            ee_size1 -= excess;
        } else {
            ee_size0 -= (excess - ee_size1);
            ee_size1 = 0;
        }
    }

    if (ee_size0 >= iop_size0) {
        s32 overflow = ee_size0 - iop_size0;
        if (iop_size0 > 0) {
            enb_iop_sif_dma_sync(ee_base0, iop_base0, iop_size0);
        }
        if (overflow > 0) {
            enb_iop_sif_dma_sync(ee_base0 + iop_size0, iop_base1, overflow);
        }
        if (ee_size1 > 0) {
            enb_iop_sif_dma_sync(ee_base1, iop_base1 + (u32)overflow, ee_size1);
        }
    } else {
        s32 rem_iop0 = iop_size0 - ee_size0;
        if (ee_size1 >= rem_iop0) {
            s32 tail_ee1 = ee_size1 - rem_iop0;
            if (ee_size0 > 0) {
                enb_iop_sif_dma_sync(ee_base0, iop_base0, ee_size0);
            }
            if (rem_iop0 > 0) {
                enb_iop_sif_dma_sync(ee_base1, iop_base0 + (u32)ee_size0, rem_iop0);
            }
            if (tail_ee1 > 0) {
                enb_iop_sif_dma_sync(ee_base1 + rem_iop0, iop_base1, tail_ee1);
            }
        } else {
            if (ee_size0 > 0) {
                enb_iop_sif_dma_sync(ee_base0, iop_base0, ee_size0);
            }
            if (ee_size1 > 0) {
                enb_iop_sif_dma_sync(ee_base1, iop_base0 + (u32)ee_size0, ee_size1);
            }
        }
    }

    return ee_size0 + ee_size1;
}

/* 0x00268EC0 */
void EnbIopStream_SetMasterVolume(s32 volume) {
    s32 core_idx;

    for (core_idx = 0; core_idx < 2; core_idx++) {
        SCE__sceSdRemote(1, 0x8010, 0x980 | core_idx, volume);
        SCE__sceSdRemote(1, 0x8010, 0xA80 | core_idx, volume);
    }
}

/* 0x00268F30 */
s32 EnbIopStream_StepFeed(void *stream_raw) {
    EnbIopAudioStream *stream = stream_raw;
    u32 iop_base0 = 0U;
    s32 iop_size0 = 0;
    u32 iop_base1 = 0U;
    s32 iop_size1 = 0;
    s32 ee_read_off;
    s32 ee_avail;
    s32 ee_tail;
    s32 ee_size0;
    s32 ee_size1;
    s32 transferred = 0;

    if (stream->state == 0 || stream->state == 3) {
        return 0;
    }

    if (stream->state == 1) {
        s32 ring_size = stream->iop_ring_size;
        s32 sent = stream->iop_total_sent;
        iop_base0 = stream->iop_ring_addr + (u32)(sent % ring_size);
        iop_size0 = ring_size - sent;
        iop_base1 = 0U;
        iop_size1 = 0;
    } else if (stream->state == 2) {
        u32 iop_ring_addr = stream->iop_ring_addr;
        u32 cur_pos = (u32)SCE__sceSdRemote(1, 0x8100, 0) & 0x00FFFFFFU;
        s32 ring_size = stream->iop_ring_size;
        s32 write_pos = stream->iop_write_pos;
        s32 raw_free = (s32)((s32)(cur_pos - iop_ring_addr) + ring_size - write_pos - 0x400) % ring_size;
        s32 aligned_free = (raw_free / 0x400) * 0x400;
        s32 tail_iop = ring_size - write_pos;

        if (tail_iop >= aligned_free) {
            iop_base0 = iop_ring_addr + (u32)write_pos;
            iop_size0 = aligned_free;
            iop_base1 = 0U;
            iop_size1 = 0;
        } else {
            iop_base0 = iop_ring_addr + (u32)write_pos;
            iop_size0 = tail_iop;
            iop_base1 = iop_ring_addr;
            iop_size1 = aligned_free - tail_iop;
        }
    }

    ee_read_off = (stream->ee_ring_size + (stream->ee_read_pos - stream->ee_buffered)) % stream->ee_ring_size;
    ee_avail = (stream->ee_buffered / 0x400) * 0x400;
    ee_tail = (stream->ee_ring_size + stream->ee_read_pos) - ee_read_off;
    ee_size0 = (ee_tail < ee_avail) ? ee_tail : ee_avail;
    ee_size1 = ee_avail - ee_size0;

    if (iop_size0 + iop_size1 >= 0x400 && ee_size0 + ee_size1 >= 0x400) {
        transferred = EnbIopStream_TransferRingDma(
            iop_base0, iop_size0, iop_base1, iop_size1,
            stream->ee_ring_buf + ee_read_off, ee_size0,
            stream->ee_ring_buf, ee_size1);
    }

    stream->ee_buffered -= transferred;
    stream->iop_total_sent += transferred;
    stream->iop_write_pos = (stream->iop_write_pos + transferred) % stream->iop_ring_size;
    return transferred;
}

/* 0x00269130 */
s32 EnbIopStream_IsPrebuffered(void *stream_raw) {
    EnbIopAudioStream *stream = stream_raw;

    return (stream->iop_total_sent >= stream->iop_ring_size) ? 1 : 0;
}

/* 0x00269150 */
void EnbIopStream_AdvanceRingWrite(void *stream_raw, s32 byte_count) {
    EnbIopAudioStream *stream = stream_raw;
    u32 count = (u32)byte_count;

    if (stream->state == 0) {
        u32 prebuf_free = (u32)(0x28 - stream->prebuf_written);
        u32 take = (count < prebuf_free) ? count : prebuf_free;

        stream->prebuf_written += (s32)take;
        if ((u32)stream->prebuf_written >= 0x28U) {
            stream->state = 1;
        }
        count -= take;
    }

    stream->ee_read_pos = (s32)(((u32)stream->ee_read_pos + count) % (u32)stream->ee_ring_size);
    stream->ee_buffered += (s32)count;
    stream->total_written += (s32)count;
}

/* 0x002691E0 */
void EnbIopStream_GetRingWriteSpans(void *stream_raw, u8 **out_ptr0, s32 *out_size0,
                                    u8 **out_ptr1, s32 *out_size1) {
    EnbIopAudioStream *stream = stream_raw;

    if (stream->state == 0) {
        *out_ptr0 = stream->prebuffer + stream->prebuf_written;
        *out_size0 = 0x28 - stream->prebuf_written;
        *out_ptr1 = stream->ee_ring_buf;
        *out_size1 = stream->ee_ring_size;
    } else {
        s32 free_bytes = stream->ee_ring_size - stream->ee_buffered;
        s32 tail_bytes = stream->ee_ring_size - stream->ee_read_pos;

        if (tail_bytes >= free_bytes) {
            *out_ptr0 = stream->ee_ring_buf + stream->ee_read_pos;
            *out_size0 = free_bytes;
            *out_ptr1 = NULL;
            *out_size1 = 0;
        } else {
            *out_ptr0 = stream->ee_ring_buf + stream->ee_read_pos;
            *out_size0 = tail_bytes;
            *out_ptr1 = stream->ee_ring_buf;
            *out_size1 = free_bytes - tail_bytes;
        }
    }
}

/* 0x002692A0 */
void EnbIopStream_Stop(void *stream_raw) {
    EnbIopAudioStream *stream = stream_raw;
    u32 cur_pos;

    stream->state = 3;
    SCE__sceSdRemote(1, 0x8010, 0xF80, 0);
    SCE__sceSdRemote(1, 0x8010, 0x1080, 0);
    cur_pos = (u32)SCE__sceSdRemote(1, 0x80E0, 0, 2, 0, 0);
    stream->iop_stop_pos = (cur_pos & 0x00FFFFFFU) - stream->iop_ring_addr;
    SCE__sceSdRemote(1, 0x80D0, 0, 0, stream->iop_zero_buf_addr, 0x4000, 0x800);

    stream->state = 0;
    stream->prebuf_written = 0;
    stream->ee_read_pos = 0;
    stream->ee_buffered = 0;
    stream->total_written = 0;
    stream->iop_total_sent = 0;
    stream->iop_write_pos = 0;
    stream->iop_stop_pos = 0U;
}

/* 0x00269360 */
void EnbIopStream_Start(void *stream_raw) {
    EnbIopAudioStream *stream = stream_raw;

    SCE__sceSdRemote(1, 0x8010, 0xF80, 0x7FFF);
    SCE__sceSdRemote(1, 0x8010, 0x1080, 0x7FFF);
    SCE__sceSdRemote(1, 0x80E0, 0, 0x13, stream->iop_ring_addr + stream->iop_stop_pos,
                     (stream->iop_ring_size / 2) << 10, stream->iop_ring_addr + stream->iop_stop_pos);
    stream->state = 2;
}

/* 0x002693F0 */
s32 EnbIopStream_Shutdown(void *stream_raw) {
    EnbIopAudioStream *stream = stream_raw;
    s32 core_idx;

    Sce_InternalHelper_651(stream->iop_ring_addr);
    Sce_InternalHelper_651(stream->iop_zero_buf_addr);
    for (core_idx = 0; core_idx < 2; core_idx++) {
        SCE__sceSdRemote(1, 0x8010, 0x980 | core_idx, 0);
        SCE__sceSdRemote(1, 0x8010, 0xA80 | core_idx, 0);
    }
    return 1;
}

/* 0x00269470 */
s32 EnbIopStream_Init(void *stream_raw, u8 *ee_ring_buf, s32 ee_ring_size, s32 iop_ring_size) {
    EnbIopAudioStream *stream = stream_raw;
    s32 core_idx;

    stream->state = 0;
    stream->prebuf_written = 0;
    stream->ee_ring_buf = ee_ring_buf;
    stream->ee_read_pos = 0;
    stream->ee_buffered = 0;
    stream->ee_ring_size = ee_ring_size;
    stream->total_written = 0;
    stream->iop_total_sent = 0;
    stream->iop_ring_size = iop_ring_size;
    stream->iop_write_pos = 0;
    stream->iop_stop_pos = 0U;

    stream->iop_ring_addr = (u32)(uptr)SCE__sceSifAllocSysMemory(0, iop_ring_size, 0);
    if (stream->iop_ring_addr == 0U) {
        return 0;
    }

    stream->iop_zero_buf_addr = (u32)(uptr)SCE__sceSifAllocSysMemory(0, 0x800, 0);
    if (stream->iop_zero_buf_addr == 0U) {
        return 0;
    }

    CRT__memset(ee_ring_buf, 0, 0x800U);
    enb_iop_sif_dma_sync(ee_ring_buf, stream->iop_zero_buf_addr, 0x800);
    SCE__sceSdRemote(1, 0x80D0, 0, 0, stream->iop_zero_buf_addr, 0x4000, 0x800);

    for (core_idx = 0; core_idx < 2; core_idx++) {
        SCE__sceSdRemote(1, 0x8010, 0x980 | core_idx, stream->init_volume);
        SCE__sceSdRemote(1, 0x8010, 0xA80 | core_idx, stream->init_volume);
    }
    return 1;
}

/* 0x0026B490 */
s32 EnbCdStream_Read(void *stream_raw, void *dst_buf, s32 byte_count) {
    EnbCdHostStream *stream = stream_raw;
    s32 read_count;

    if (stream->is_cdrom != 0) {
        s32 sector_count = byte_count >> 11;
        s32 err = 0;

        do {
            read_count = sceCdStRead(sector_count, dst_buf, 1, &err);
            if (err == 1) {
                EnbCdReadMode mode;

                while (sceCdStStop() == 0) {
                }
                mode.trycount = 0U;
                mode.spindlctrl = 0U;
                mode.datapattern = 0U;
                while (sceCdStStart(stream->cur_lsn, &mode) == 0) {
                }
            } else if (err != 0) {
                SCE__sceCdDiskReady(0);
                while (sceCdStSeekF(stream->cur_lsn) == 0) {
                }
            }
        } while (err != 0);

        stream->cur_lsn += (u32)read_count;
        return read_count << 11;
    }

    return SCE__sceRead(stream->host_fd, dst_buf, byte_count);
}

/* 0x0026B5E0 */
s32 EnbCdStream_Close(void *stream_raw) {
    EnbCdHostStream *stream = stream_raw;

    if (stream->is_cdrom != 0) {
        sceCdStStop();
        Sce_InternalHelper_651(stream->cd_ring_buf);
    } else {
        sceClose(stream->host_fd);
    }
    return 1;
}

/* 0x0026B630 */
s32 EnbCdStream_Open(void *stream_raw, const char *path) {
    EnbCdHostStream *stream = stream_raw;
    char dev_buf[64];
    char full_path[268];
    char *colon = (char *)Crt_InternalHelper_911(path, ':');

    if (colon != NULL) {
        s32 prefix_len = (s32)(colon - path);

        CRT__strncpy(dev_buf, path, prefix_len);
        dev_buf[prefix_len] = '\0';
        if (strcmp(dev_buf, kEnbStr_cdrom0) == 0) {
            s32 len = (s32)strlen(colon + 1);
            s32 i;
            const void *suffix;

            stream->is_cdrom = 1;
            for (i = 0; i < len; i++) {
                char *ch = &colon[1 + i];
                if (*ch == '/') {
                    *ch = '\\';
                }
                *ch = (char)Sce_InternalHelper_985((s32)*ch);
            }
            suffix = ((char *)Crt_InternalHelper_911(path, ';') != NULL)
                         ? (const void *)kEnbRoData_Table_2838
                         : (const void *)kEnbRoData_Table_2839;
            Sce_InternalHelper_960(full_path, kEnbStr_s_s_5, colon + 1, suffix);
        } else {
            stream->is_cdrom = 0;
            Sce_InternalHelper_960(full_path, kEnbStr_s_s_6, dev_buf, colon + 1);
        }
    } else {
        CRT__strcpy(dev_buf, kEnbStr_host0);
        stream->is_cdrom = 0;
        Sce_InternalHelper_960(full_path, kEnbStr_s_s_6, dev_buf, path);
    }

    if (stream->is_cdrom != 0) {
        EnbCdReadMode mode;

        if (gEnbGp_State_17 == 0) {
            SCE__sceCdDiskReady(0);
            gEnbGp_State_17 = 1;
        }
        stream->cd_ring_buf = SCE__sceSifAllocSysMemory(0, 0x28010, 0);
        sceCdStInit(0x50, 5, (void *)(((uptr)stream->cd_ring_buf + 0x0FU) & ~(uptr)0x0FU));
        if (Sce_InternalHelper_806(&stream->cd_file, full_path) == 0) {
            return 0;
        }
        stream->file_size = (s32)stream->cd_file.size;
        stream->cur_lsn = stream->cd_file.lsn;
        mode.trycount = 0U;
        mode.spindlctrl = 0U;
        mode.datapattern = 0U;
        sceCdStStart(stream->cd_file.lsn, &mode);
    } else {
        stream->host_fd = SCE__sceOpen(full_path, 1);
        if (stream->host_fd < 0) {
            return 0;
        }
        stream->file_size = sceLseek(stream->host_fd, 0, 2);
        if (stream->file_size < 0) {
            sceClose(stream->host_fd);
            return 0;
        }
        if (sceLseek(stream->host_fd, 0, 0) < 0) {
            sceClose(stream->host_fd);
            return 0;
        }
    }

    return 1;
}
