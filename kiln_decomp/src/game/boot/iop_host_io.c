/* IOP boot/CDVD helpers, buffered host file stream, and HostIO wrapper methods. */

#include "boot/iop_host_io.h"
#include "globals.h"
#include "game_protos.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static s32 enb_mem_stream_is_sjis_lead(u8 ch) {
    return ((ch >= 0x81U && ch < 0xA0U) || (ch >= 0xE0U && ch < 0xEBU)) ? 1 : 0;
}

static s32 enb_mem_stream_next_byte(EnbMemStreamBuf *buf) {
    if (buf->avail_bytes == 0) {
        EnbHostIo_Seek(buf, buf->pos_08, 0);
        buf->avail_bytes = EnbHostIo_Read(buf, buf->base_ptr, buf->capacity);
        buf->cur_ptr = buf->base_ptr;
    }
    if (buf->avail_bytes == 0) {
        return -1;
    }
    buf->pos_08 += 1;
    buf->avail_bytes -= 1;
    {
        u8 *cur = buf->cur_ptr;
        s32 ch = (s32)(s8)*cur;
        buf->cur_ptr = cur + 1;
        return ch;
    }
}

/* 0x00186570 */
s32 EnbIop_LoadModule(const char *path, s32 arg_len, const char *args) {
    while ((s32)sceSifLoadModule(path, arg_len, args) < 0) {
    }
    return 1;
}

/* 0x001865D0 */
s32 EnbIop_RebootFromImg(EnbEcho3App *app, const char *ioprp_path) {
    (void)app;
    sceSifInitRpc(0);
    while ((s32)sceCdInit(0) == 0) {
    }
    SCE__sceCdMmode(ENB_IOP_CD_MODE_DVD);
    while ((s32)sceSifRebootIop(ioprp_path) == 0) {
    }
    while ((s32)SCE__sceSifSyncIop() == 0) {
    }
    return 1;
}

/* 0x00186660 */
void EnbIop_InitChannels(EnbEcho3App *app, s32 mode) {
    (void)app;
    while ((s32)sceCdInit(0) == 0) {
    }
    SCE__sceCdMmode((s32)(u8)mode);
}

/* 0x001866B0 */
void EnbEcho3App_InitBaseState(void *app) {
    EnbEcho3App *app_obj = app;
    void *probe_block;
    u32 probe_128mb;
    u32 probe_32mb;

    app_obj->vtable = kEnbStayDataFull_Vtable;
    sceSifInitRpc(0);
    (void)gEnbBss_Buffer_940[0];

    probe_128mb = (ENB_PS2_RAM_128MB_BYTES - ENB_PS2_MEM_PROBE_RESERVE) - 0x10U;
    probe_block = CRT__malloc(probe_128mb);
    if (probe_block == NULL) {
        probe_32mb = (ENB_PS2_RAM_32MB_BYTES - ENB_PS2_MEM_PROBE_RESERVE) - 0x10U;
        probe_block = CRT__malloc(probe_32mb);
    }
    CRT__free(probe_block);
    (void)CRT__malloc(ENB_PS2_HEAP_ARENA_BYTES);
}

/* 0x001872C0 */
void EnbTextStreamStorage_Clear(void *stream_storage) {
    EnbTextStreamStorage *storage = stream_storage;
    storage->write_offset = 0U;
    storage->read_offset = 0U;
    storage->active_flag = 0U;
}

/* 0x00187340 */
s32 EnbMemStreamBuf_Read(void *stream_buf, void *dst_buf, s32 len) {
    EnbMemStreamBuf *buf = stream_buf;
    char *dst = dst_buf;
    s32 out_idx = 0;

    if (len <= 0) {
        return 0;
    }

    while (out_idx < (len - 1)) {
        s32 ch = enb_mem_stream_next_byte(buf);
        if (ch == '\r') {
            s32 next_ch = enb_mem_stream_next_byte(buf);
            if (next_ch == '\n' && ch != -1) {
                break;
            }
            {
                s8 *cur_bytes = buf->cur_ptr;
                s8 *base_bytes = buf->base_ptr;
                if (cur_bytes > base_bytes) {
                    buf->pos_08 -= 1;
                    buf->avail_bytes += 1;
                    cur_bytes -= 1;
                    *cur_bytes = (s8)ch;
                    buf->cur_ptr = cur_bytes;
                }
            }
            break;
        }
        if (ch == '\n') {
            break;
        }
        if (ch == -1) {
            if (out_idx == 0) {
                return 0;
            }
            break;
        }

        dst[out_idx] = (char)ch;
        if (enb_mem_stream_is_sjis_lead((u8)ch) != 0) {
            s32 trail;
            if (out_idx >= (len - 2)) {
                break;
            }
            trail = enb_mem_stream_next_byte(buf);
            out_idx += 1;
            dst[out_idx] = (char)trail;
        }
        out_idx += 1;
    }

    dst[out_idx] = '\0';
    return out_idx + 1;
}

/* 0x001876A0 */
void EnbMemStreamBuf_Reset(void *stream_buf) {
    EnbMemStreamBuf *buf = stream_buf;
    if (buf->vtable != NULL && buf->vtable->slot_10 != NULL) {
        buf->vtable->slot_10(buf);
    }
    buf->pos_08 = 0;
    buf->cur_ptr = buf->base_ptr;
    buf->avail_bytes = 0;
}

/* 0x001876E0 */
s32 EnbMemStreamBuf_OpenFile(void *stream_buf, const char *path, s32 mode) {
    EnbMemStreamBuf *buf = stream_buf;
    EnbMemStreamBuf_Reset(buf);
    return EnbHostIo_Open(buf, path, mode);
}

/* 0x00187750 */
void *EnbMemStreamBuf_Init(void *stream_buf, void *buf, s32 capacity) {
    EnbMemStreamBuf *stream = stream_buf;
    stream->vtable = &kEnbDebugToggleItem_Vtable;
    stream->state_04 = -1;
    stream->base_ptr = buf;
    stream->capacity = capacity;
    stream->pos_08 = 0;
    stream->cur_ptr = buf;
    stream->avail_bytes = 0;
    return stream;
}

/* 0x00187790 (compatible with file_manager.c: FileExists returns 1/0) */
s32 EnbHostIo_FileExists(const char *path) {
    u8 stat_buf[ENB_HOST_IO_STAT_BUF_BYTES];
    s32 res = (s32)sceGetstat(path, stat_buf);
    return (res >= 0) ? 1 : 0;
}

/* 0x001877C0 (compatible with file_manager.c: GetFileSize returns byte size or 0) */
s32 EnbHostIo_GetFileSize(const char *path) {
    u8 stat_buf[ENB_HOST_IO_STAT_BUF_BYTES];
    s32 res = (s32)sceGetstat(path, stat_buf);
    if (res < 0) {
        return 0;
    }
    {
        s32 sz = ((s32)stat_buf[ENB_HOST_IO_STAT_SIZE_OFF]) |
                 ((s32)stat_buf[ENB_HOST_IO_STAT_SIZE_OFF + 1U] << 8) |
                 ((s32)stat_buf[ENB_HOST_IO_STAT_SIZE_OFF + 2U] << 16) |
                 ((s32)stat_buf[ENB_HOST_IO_STAT_SIZE_OFF + 3U] << 24);
        return sz;
    }
}

/* 0x001877F0 (compatible with game_protos.h & file_manager.c: opens fd on stream) */
s32 EnbHostIo_Open(void *stream, const char *path, s32 mode) {
    EnbMemStreamBuf *buf = stream;
    if (buf->state_04 >= 0) {
        if (buf->vtable != NULL && buf->vtable->slot_10 != NULL) {
            buf->vtable->slot_10(buf);
        } else {
            EnbDebugToggleItem_Slot10(buf);
        }
    }
    buf->state_04 = (s32)SCE__sceOpen(path, mode, ENB_HOST_IO_OPEN_PERMS);
    return (buf->state_04 >= 0) ? 1 : 0;
}

/* 0x00187860 */
s32 EnbHostIo_Tell(void *stream) {
    EnbMemStreamBuf *buf = stream;
    return (s32)sceLseek(buf->state_04, 0, 1);
}

/* 0x00187870 */
s32 EnbHostIo_Seek(void *stream, s32 offset, s32 origin) {
    EnbMemStreamBuf *buf = stream;
    return (s32)sceLseek(buf->state_04, offset, origin);
}

/* 0x00187880 */
s32 EnbHostIo_Write(void *stream, const void *src, s32 size) {
    EnbMemStreamBuf *buf = stream;
    return (s32)sceWrite(buf->state_04, src, size);
}

/* 0x00187890 */
s32 EnbHostIo_Read(void *stream, void *dst, s32 size) {
    EnbMemStreamBuf *buf = stream;
    s32 read_bytes = (s32)SCE__sceRead(buf->state_04, dst, size);
    const s32 *clamped = EnbMath_MaxS32Ptr(&read_bytes, &kEnbHostIo_ZeroReadCount);
    return *clamped;
}

/* 0x001878D0 */
void EnbDebugToggleItem_Slot10(void *self_raw) {
    EnbMemStreamBuf *buf = self_raw;
    sceClose(buf->state_04);
    buf->state_04 = -1;
}

/* 0x00187900 (compatible with game_protos.h & file_manager.c: queries stream byte size) */
s32 EnbHostIo_GetSize(void *stream) {
    EnbMemStreamBuf *buf = stream;
    s32 saved_pos = (s32)sceLseek(buf->state_04, 0, 1);
    s32 end_size = (s32)sceLseek(buf->state_04, 0, 2);
    sceLseek(buf->state_04, saved_pos, 0);
    return end_size;
}
