#ifndef BOOT_FILE_MANAGER_H
#define BOOT_FILE_MANAGER_H

#include "types/all_types.h"

void *EnbFileSystemHandle_Destroy(void *self_raw, s16 delete_flag);
void EnbFileSystemHandle_Noop(void);
s32 EnbFileSystemHandle_GetFileSize(void *self_raw, const EnbFilePathSpec *path_spec);
s32 EnbFileSystemHandle_FileExists(void *self_raw, const EnbFilePathSpec *path_spec);
s32 EnbFileSystemHandle_LoadFile(
    void *self_raw,
    EnbOwnedMemBuf *out_buf,
    const EnbFilePathSpec *path_spec,
    s32 extra_flag);
s32 EnbFileSystemHandle_UnsupportedStub(void);
s32 EnbFileCdvd_ReadAlloc(
    void *fs_raw,
    EnbOwnedMemBuf *out_buf,
    const char *path_str,
    s32 offset,
    s32 read_size,
    s32 assert_flag,
    const char *alloc_tag);
s32 EnbFileCdvd_ReadIntoMemBuf(
    void *fs_raw,
    EnbOwnedMemBuf *out_buf,
    const char *path_str,
    s32 offset,
    s32 read_size,
    s32 assert_flag,
    const char *alloc_tag);
s32 EnbFileManager_ReadAlloc(
    void *mgr_raw,
    EnbOwnedMemBuf *out_buf,
    const EnbFilePathSpec *path_spec,
    s32 assert_flag);
s32 EnbFileManager_ReadIntoMemBuf(
    void *mgr_raw,
    EnbOwnedMemBuf *out_buf,
    const EnbFilePathSpec *path_spec,
    s32 assert_flag);
s32 EnbFileManager_GetFileSize(void *mgr_raw, const EnbFilePathSpec *path_spec);
s32 EnbFileManager_FileExists(void *mgr_raw, const EnbFilePathSpec *path_spec);
void EnbFileManager_InitArchive(void *mgr_raw);
EnbOwnedMemBuf *EnbFileBind_ExtractSubFile(
    EnbOwnedMemBuf *out_sub_buf,
    void *bind_hdr_raw,
    const EnbFilePathSpec *path_spec);
char *EnbFilePath_FormatSafe(void *out_buf, const char *fmt, ...);
void EnbFileBindHandle_Reset(void *handle_raw);
s32 EnbFileBindHandle_LoadFromFs(void *handle_raw, const void *path_spec_raw);
void *EnbFileManager_Destroy(void *mgr_raw, s16 delete_flag);
char *EnbFile_AdvanceStr128(void *base, s32 idx);
char *EnbFile_AdvanceStr(void *base, s32 offset);
const u32 *EnbMath_ClampU32Ptr(const u32 *min_value, const u32 *value, const u32 *max_value);
s32 EnbWorldDocCache_Dispatch(void *cache_obj, s32 limit, s32 param2, const s32 *args_pair);

#endif /* BOOT_FILE_MANAGER_H */
