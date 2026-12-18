#ifndef SAVE_MEMCARD_REQUESTS_H
#define SAVE_MEMCARD_REQUESTS_H

#include "types/all_types.h"

s32 EnbMemCard_GetErrorState(void);
s32 EnbMemCard_GetSlotActive(s32 port, s32 slot);
s32 EnbMemCard_GetSlotMode(s32 port, s32 slot);
s32 EnbMemCard_CheckSlotSpace(s32 port, s32 slot);
s32 EnbMemCard_RequestMkdir(s32 port, s32 slot, const char *dir_path);
s32 EnbMemCard_RequestFormat(s32 port, s32 slot);
s32 EnbMemCard_RequestWriteFile(s32 port, s32 slot, const char *path, const void *data, s32 size);
s32 EnbMemCard_RequestReadSlot(s32 port, s32 slot, const char *path, void *dst_buf, s32 size);
s32 EnbMemCard_RequestWriteSlot(s32 port, s32 slot, const char *path, const void *src_buf, s32 size);
s32 EnbMemCard_RequestGetDir(s32 port, s32 slot, const char *path, s32 mode, s32 max_entries, void *dir_table);
s32 EnbMemCard_RequestGetInfo(s32 port, s32 slot);

#endif /* SAVE_MEMCARD_REQUESTS_H */
