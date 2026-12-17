#ifndef BOOT_CDVD_BIND_H
#define BOOT_CDVD_BIND_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

void EnbFileMgrSub_Init(void);
s32 EnbCdvd_LookupFile(void *cdvd_handle, void *out_file_or_dst, const void *path_spec_or_lba, ...);
s32 EnbCdvd_ReadSectors(void *cdvd_handle, void *dst, u32 lsn, u32 sector_count, s32 mode);
void EnbCdvd_SyncReady(void *cdvd_handle, s32 mode);
void EnbFileMgrHandle_Init(void *handle);
const EnbFileBindEntry *EnbFileBind_FindEntry(const void *bind_hdr_raw, const char *path);
s32 EnbFileBind_ParseHeader(void *bind_hdr_raw, const void *data);

#endif /* BOOT_CDVD_BIND_H */
