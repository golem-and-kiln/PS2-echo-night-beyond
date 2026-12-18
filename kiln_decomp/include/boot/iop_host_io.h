#ifndef BOOT_IOP_HOST_IO_H
#define BOOT_IOP_HOST_IO_H

#include "common.h"
#include "types/all_types.h"

#define ENB_IOP_CD_MODE_DVD 2
#define ENB_HOST_IO_OPEN_PERMS 0x1FF
#define ENB_HOST_IO_STAT_BUF_BYTES 0x40U
#define ENB_HOST_IO_STAT_SIZE_OFF 0x08U
#define ENB_PS2_RAM_128MB_BYTES 0x08000000U
#define ENB_PS2_RAM_32MB_BYTES 0x02000000U
#define ENB_PS2_MEM_PROBE_RESERVE 0x003C9A80U
#define ENB_PS2_HEAP_ARENA_BYTES 0x05FFFFF0U

s32 EnbIop_LoadModule(const char *path, s32 arg_len, const char *args);
s32 EnbIop_RebootFromImg(EnbEcho3App *app, const char *ioprp_path);
void EnbIop_InitChannels(EnbEcho3App *app, s32 mode);
void EnbEcho3App_InitBaseState(void *app);
void EnbTextStreamStorage_Clear(void *stream_storage);
s32 EnbMemStreamBuf_Read(void *stream_buf, void *dst_buf, s32 len);
void EnbMemStreamBuf_Reset(void *stream_buf);
s32 EnbMemStreamBuf_OpenFile(void *stream_buf, const char *path, s32 mode);
void *EnbMemStreamBuf_Init(void *stream_buf, void *buf, s32 capacity);
s32 EnbHostIo_FileExists(const char *path);
s32 EnbHostIo_GetFileSize(const char *path);
s32 EnbHostIo_Open(void *stream, const char *path, s32 mode);
s32 EnbHostIo_Tell(void *stream);
s32 EnbHostIo_Seek(void *stream, s32 offset, s32 origin);
s32 EnbHostIo_Write(void *stream, const void *src, s32 size);
s32 EnbHostIo_Read(void *stream, void *dst, s32 size);
void EnbDebugToggleItem_Slot10(void *self_raw);
s32 EnbHostIo_GetSize(void *stream);

#endif /* BOOT_IOP_HOST_IO_H */
