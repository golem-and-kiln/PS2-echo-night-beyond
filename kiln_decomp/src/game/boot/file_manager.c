#include <stdarg.h>
#include <string.h>
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "boot/memory_arena_core.h"
#include "boot/memory_containers.h"
#include "core/task_hooks_thunks.h"
#include "math/scalar_utils.h"
#include "menu/tweaker_widgets.h"
#include "boot/file_bind_archive.h"
#include "boot/file_manager.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void EnbFileMgr_FreeInArenaSlot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGhost_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static s32 enb_file_is_bind_device_active(s32 device_idx) {
    u32 mode = kEnbFile_DeviceModeMap[device_idx];
    if (mode == 1U) {
        return 1;
    }
    if (mode == 2U) {
        const s8 *bnd_flag = EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0);
        return (*bnd_flag != 0) ? 1 : 0;
    }
    return 0;
}

static const char *EnbFileMgr_Basename(const char *path) {
    const char *cur = path;
    for (;;) {
        const char *slash = strrchr(cur, '/');
        if (slash != NULL) {
            cur = slash + 1;
            continue;
        }
        const char *backslash = strrchr(cur, '\\');
        if (backslash != NULL) {
            cur = backslash + 1;
            continue;
        }
        break;
    }
    return cur;
}

static void enb_file_set_buf_vtable(EnbOwnedMemBuf *buf, const void *vt) {
    buf->vtable = vt;
}

static void enb_file_set_stream_vtable(EnbFileHostIoStream *stream, const void *vt) {
    stream->vtable = vt;
}

static void EnbFileMgr_CloseHostStream(EnbFileHostIoStream *stream) {
    enb_file_set_stream_vtable(stream, &kEnbDebugToggleItem_Vtable);
    stream->vtable->close(stream);
}

void *EnbFileSystemHandle_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL) {
        EnbFileSystemHandleObj *handle = self_raw;
        handle->vtable = kEnbTaggedTaskDescriptor_Vtable;
        handle->vtable = kEnbFileManagerBase_Vtable;
        handle->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            EnbFileMgr_FreeInArenaSlot0(self_raw);
        }
    }
    return self_raw;
}

void EnbFileSystemHandle_Noop(void) {
}

s32 EnbFileSystemHandle_GetFileSize(void *self_raw, const EnbFilePathSpec *path_spec) {
    EnbFileSystemHandleObj *handle = self_raw;
    EnbOwnedMemBuf sub_buf;
    EnbFileBind_ExtractSubFile(&sub_buf, handle->bind_ptr, path_spec);
    s32 sub_size = sub_buf.size;
    enb_file_set_buf_vtable(&sub_buf, kEnbSceneLinkCursor_Vtable);
    EnbOwnedMemBuf_Clear(&sub_buf);

    if (sub_size > 0) {
        return sub_size;
    }
    if (handle->fallback_flag != 0U) {
        EnbFileSystemEx2Obj *fallback_fs = gEnbGp_State_68;
        return fallback_fs->vtable->get_file_size(fallback_fs, path_spec->path);
    }
    return 0;
}

s32 EnbFileSystemHandle_FileExists(void *self_raw, const EnbFilePathSpec *path_spec) {
    EnbFileSystemHandleObj *handle = self_raw;
    EnbOwnedMemBuf sub_buf;
    EnbFileBind_ExtractSubFile(&sub_buf, handle->bind_ptr, path_spec);
    s32 found = (sub_buf.size > 0) ? 1 : 0;
    enb_file_set_buf_vtable(&sub_buf, kEnbSceneLinkCursor_Vtable);
    EnbOwnedMemBuf_Clear(&sub_buf);

    if (found != 0) {
        return 1;
    }
    if (handle->fallback_flag != 0U) {
        EnbFileSystemEx2Obj *fallback_fs = gEnbGp_State_68;
        return fallback_fs->vtable->file_exists(fallback_fs, path_spec->path);
    }
    return 0;
}

s32 EnbFileSystemHandle_LoadFile(
    void *self_raw,
    EnbOwnedMemBuf *out_buf,
    const EnbFilePathSpec *path_spec,
    s32 extra_flag) {
    EnbFileSystemHandleObj *handle = self_raw;
    EnbOwnedMemBuf sub_buf;
    EnbFileBind_ExtractSubFile(&sub_buf, handle->bind_ptr, path_spec);
    void *sub_data = sub_buf.data;
    s32 sub_size = sub_buf.size;

    EnbOwnedMemBuf_Clear(out_buf);
    out_buf->data = sub_data;
    out_buf->size = sub_size;
    out_buf->owned = 0U;

    enb_file_set_buf_vtable(&sub_buf, kEnbSceneLinkCursor_Vtable);
    EnbOwnedMemBuf_Clear(&sub_buf);

    if (out_buf->size > 0) {
        return 1;
    }
    if (handle->fallback_flag != 0U) {
        EnbFileSystemEx2Obj *fallback_fs = gEnbGp_State_68;
        return fallback_fs->vtable->load_file(fallback_fs, out_buf, path_spec->path, extra_flag);
    }
    return 0;
}

s32 EnbFileSystemHandle_UnsupportedStub(void) {
    if (gEnbFile_AssertUnsupported != 0U) {
        s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_File_cpp, 0x374, kEnbFileErr_NotSupported);
        gEnbFile_AssertUnsupported = (u8)((((u32)res & 0xFFU) == 1U) ? 1U : 0U);
    }
    return 0;
}

s32 EnbFileCdvd_ReadAlloc(
    void *fs_raw,
    EnbOwnedMemBuf *out_buf,
    const char *path_str,
    s32 offset,
    s32 read_size,
    s32 assert_flag,
    const char *alloc_tag) {
    (void)fs_raw;
    EnbFileHostIoStream stream;
    enb_file_set_stream_vtable(&stream, &kEnbDebugToggleItem_Vtable);
    stream.fd = -1;

    if (EnbHostIo_Open(&stream, path_str, 1) == 0) {
        if (assert_flag != 0 && gEnbFile_AssertOpenFailAlloc != 0U) {
            s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_File_cpp, 0x347, kEnbFileErr_OpenFailed, path_str);
            gEnbFile_AssertOpenFailAlloc = (u8)((((u32)res & 0xFFU) == 1U) ? 1U : 0U);
        }
        EnbFileMgr_CloseHostStream(&stream);
        return 0;
    }

    EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 1, NULL);
    if (read_size < 0) {
        read_size = EnbHostIo_GetSize(&stream);
    }

    void *buf = EnbOwnedMemBuf_Realloc(out_buf, read_size);
    if (buf == NULL) {
        EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 2, NULL);
        EnbFileMgr_CloseHostStream(&stream);
        return 0;
    }

    /* Merged internal block 0x0014B000: tag allocation, seek, read, flush, and finish notify. */
    EnbMemoryArena_TagLastAlloc(buf, alloc_tag);
    if (offset != 0) {
        EnbHostIo_Seek(&stream, offset, 0);
    }
    EnbHostIo_Read(&stream, buf, read_size);
    FlushCache(0);
    EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 2, NULL);
    EnbFileMgr_CloseHostStream(&stream);
    return 1;
}

s32 EnbFileCdvd_ReadIntoMemBuf(
    void *fs_raw,
    EnbOwnedMemBuf *out_buf,
    const char *path_str,
    s32 offset,
    s32 read_size,
    s32 assert_flag,
    const char *alloc_tag) {
    (void)fs_raw;
    EnbFileHostIoStream stream;
    enb_file_set_stream_vtable(&stream, &kEnbDebugToggleItem_Vtable);
    stream.fd = -1;

    if (EnbHostIo_Open(&stream, path_str, 1) == 0) {
        if (assert_flag != 0 && gEnbFile_AssertOpenFailMemBuf != 0U) {
            s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_File_cpp, 0x321, kEnbFileErr_OpenFailed, path_str);
            gEnbFile_AssertOpenFailMemBuf = (u8)((((u32)res & 0xFFU) == 1U) ? 1U : 0U);
        }
        EnbFileMgr_CloseHostStream(&stream);
        return 0;
    }

    EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 1, NULL);
    s32 actual_size = (read_size < 0) ? EnbHostIo_GetSize(&stream) : read_size;
    if ((u32)actual_size > out_buf->size) {
        if (gEnbFile_AssertBufTooSmallHost != 0U) {
            s32 res = EnbDebug_AssertPrompt(
                kEnbStr_EN3_File_cpp,
                0x32F,
                kEnbFileErr_BufTooSmall,
                out_buf->size,
                read_size);
            gEnbFile_AssertBufTooSmallHost = (u8)((((u32)res & 0xFFU) == 1U) ? 1U : 0U);
        }
    }

    if (out_buf->owned != 0U) {
        EnbMemoryArena_TagLastAlloc(out_buf->data, alloc_tag);
    }
    if (offset != 0) {
        EnbHostIo_Seek(&stream, offset, 0);
    }
    EnbHostIo_Read(&stream, out_buf->data, actual_size);
    FlushCache(0);
    EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 2, NULL);
    EnbFileMgr_CloseHostStream(&stream);
    return 1;
}

s32 EnbFileManager_ReadAlloc(
    void *mgr_raw,
    EnbOwnedMemBuf *out_buf,
    const EnbFilePathSpec *path_spec,
    s32 assert_flag) {
    EnbFileManagerObj *mgr = mgr_raw;

    if (enb_file_is_bind_device_active(path_spec->device_idx) != 0) {
        const EnbFileBindEntry *entry = EnbFileBind_FindEntry(&mgr->bind_header, path_spec->path);
        if (entry != NULL) {
            EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 1, NULL);
            s32 aligned_size = (s32)((entry->size + 0x7FFU) & 0xFFFFF800U);
            const char *base_name = EnbFileMgr_Basename(path_spec->path);
            void *dst = EnbOwnedMemBuf_ReallocFormatted(out_buf, aligned_size, base_name);
            u32 sector_off = entry->offset >> 11U;
            u32 sector_cnt = (entry->size + 0x7FFU) >> 11U;
            EnbCdvd_ReadSectors(&mgr->cdvd_handle, dst, mgr->cdvd_lba + sector_off, sector_cnt, 1);
            EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 2, NULL);
            return 1;
        }
        if (assert_flag != 0 && gEnbFile_AssertBindNotFoundAlloc != 0U) {
            s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_File_cpp, 0x30E, kEnbFileErr_OpenFailed, path_spec->path);
            gEnbFile_AssertBindNotFoundAlloc = (u8)((((u32)res & 0xFFU) == 1U) ? 1U : 0U);
        }
        return 0;
    }

    const char *base_name = EnbFileMgr_Basename(path_spec->path);
    return EnbFileCdvd_ReadAlloc(mgr_raw, out_buf, path_spec->path, 0, -1, assert_flag, base_name);
}

s32 EnbFileManager_ReadIntoMemBuf(
    void *mgr_raw,
    EnbOwnedMemBuf *out_buf,
    const EnbFilePathSpec *path_spec,
    s32 assert_flag) {
    if (out_buf->data == NULL) {
        return 0;
    }

    EnbFileManagerObj *mgr = mgr_raw;
    if (enb_file_is_bind_device_active(path_spec->device_idx) != 0) {
        const EnbFileBindEntry *entry = EnbFileBind_FindEntry(&mgr->bind_header, path_spec->path);
        if (entry != NULL) {
            EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 1, NULL);
            u32 aligned_size = (entry->size + 0x7FFU) & 0xFFFFF800U;
            if ((u32)out_buf->size < aligned_size) {
                if (gEnbFile_AssertBufTooSmallCdvd != 0U) {
                    s32 res = EnbDebug_AssertPrompt(
                        kEnbStr_EN3_File_cpp,
                        0x2D8,
                        kEnbFileErr_BufTooSmall,
                        out_buf->size,
                        aligned_size);
                    gEnbFile_AssertBufTooSmallCdvd = (u8)((((u32)res & 0xFFU) == 1U) ? 1U : 0U);
                }
                EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 2, NULL);
                return 0;
            }

            u32 sector_off = entry->offset >> 11U;
            u32 sector_cnt = (entry->size + 0x7FFU) >> 11U;
            EnbCdvd_ReadSectors(&mgr->cdvd_handle, out_buf->data, mgr->cdvd_lba + sector_off, sector_cnt, 1);
            EnbWorldDocCache_Dispatch(&gEnbApp_SubsystemPtrList, 2, 2, NULL);
            return 1;
        }
        if (assert_flag != 0 && gEnbFile_AssertBindNotFoundMemBuf != 0U) {
            s32 res = EnbDebug_AssertPrompt(kEnbStr_EN3_File_cpp, 0x2E6, kEnbFileErr_OpenFailed, path_spec->path);
            gEnbFile_AssertBindNotFoundMemBuf = (u8)((((u32)res & 0xFFU) == 1U) ? 1U : 0U);
        }
        return 0;
    }

    const char *base_name = EnbFileMgr_Basename(path_spec->path);
    return EnbFileCdvd_ReadIntoMemBuf(mgr_raw, out_buf, path_spec->path, 0, -1, assert_flag, base_name);
}

s32 EnbFileManager_GetFileSize(void *mgr_raw, const EnbFilePathSpec *path_spec) {
    EnbFileManagerObj *mgr = mgr_raw;
    const s8 *bnd_flag = EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0);
    if (*bnd_flag != 0) {
        const EnbFileBindEntry *entry = EnbFileBind_FindEntry(&mgr->bind_header, path_spec->path);
        return (entry != NULL) ? (s32)entry->size : 0;
    }
    return EnbHostIo_GetFileSize(path_spec->path);
}

s32 EnbFileManager_FileExists(void *mgr_raw, const EnbFilePathSpec *path_spec) {
    EnbFileManagerObj *mgr = mgr_raw;
    const s8 *bnd_flag = EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0);
    if (*bnd_flag == 0) {
        return EnbHostIo_FileExists(path_spec->path);
    }
    return (EnbFileBind_FindEntry(&mgr->bind_header, path_spec->path) != NULL) ? 1 : 0;
}

void EnbFileManager_InitArchive(void *mgr_raw) {
    EnbFileManagerObj *mgr = mgr_raw;
    EnbFilePathSpec path_spec;
    EnbFileCdLookupOut cd_file;

    EnbPathStatic_Format(path_spec.path, 0, EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0));
    if (*EnbFile_AdvanceStr(path_spec.path, 0) != '\0') {
        EnbCdvd_SyncReady(&mgr->cdvd_handle, 2);
        EnbCdvd_LookupFile(&mgr->cdvd_handle, &cd_file, &path_spec, 1);
        mgr->cdvd_lba = cd_file.lsn;
        EnbCdvd_ReadSectors(&mgr->cdvd_handle, gEnbGp_State_135, cd_file.lsn, 1U, 1);
        EnbOwnedMemBuf_ReallocFormatted(&mgr->bind_buf, 0x40000, kEnbFileStr_BindInfoTag);
        s32 sector_cnt = (mgr->bind_buf.size >= 0) ? (mgr->bind_buf.size >> 11) : ((mgr->bind_buf.size + 0x7FF) >> 11);
        EnbCdvd_ReadSectors(&mgr->cdvd_handle, mgr->bind_buf.data, mgr->cdvd_lba, (u32)sector_cnt, 1);
        EnbFileBind_ParseHeader(&mgr->bind_header, mgr->bind_buf.data);
    }
}

EnbOwnedMemBuf *EnbFileBind_ExtractSubFile(
    EnbOwnedMemBuf *out_sub_buf,
    void *bind_hdr_raw,
    const EnbFilePathSpec *path_spec) {
    char norm_path[256];
    EnbFilePath_FormatSafe(norm_path, path_spec->path);

    const char *prefix = EnbFile_AdvanceStr128(gEnbGp_State_49, path_spec->device_idx);
    s32 prefix_len = (s32)strlen(prefix);
    if (prefix_len > 0 && strncmp(prefix, norm_path, (u32)prefix_len) == 0) {
        s32 path_len = (s32)strlen(norm_path);
        s32 zero = 0;
        s32 start_req = 0;
        const s32 *start_clamped = EnbMath_ClampS32Ptr(&zero, &start_req, &path_len);
        s32 src_req = start_req + prefix_len;
        const s32 *src_clamped = EnbMath_ClampS32Ptr(&zero, &src_req, &path_len);
        char *dst = norm_path + *start_clamped;
        const char *src = norm_path + *src_clamped;
        const char *end = norm_path + path_len;
        while (src <= end) {
            *dst++ = *src++;
        }
        char *scan = norm_path;
        while (*scan != '\0') {
            if (*scan == '/') {
                *scan = '\\';
            }
            scan++;
        }
    }

    const EnbFileBindEntry *entry = EnbFileBind_FindEntry(bind_hdr_raw, norm_path);
    const EnbFileBindHeader *bind_hdr = bind_hdr_raw;
    enb_file_set_buf_vtable(out_sub_buf, kEnbSceneLinkCursor_Vtable);
    if (entry != NULL) {
        out_sub_buf->data = EnbPtr_AdvanceBytes(bind_hdr->base_data, (s32)entry->offset);
        out_sub_buf->size = (s32)entry->size;
        out_sub_buf->owned = 0U;
    } else {
        out_sub_buf->data = NULL;
        out_sub_buf->size = 0;
        out_sub_buf->owned = 0U;
    }
    return out_sub_buf;
}

char *EnbFilePath_FormatSafe(void *out_buf_raw, const char *fmt, ...) {
    char *out_buf = out_buf_raw;
    if (fmt != NULL) {
        va_list args;
        va_start(args, fmt);
        SCE__vsnprintf(out_buf, 0x100, fmt, args);
        va_end(args);
        *EnbStr_OffsetPtr256(out_buf, 0xFF) = '\0';
    } else {
        *EnbStr_OffsetPtr256(out_buf, 0) = '\0';
    }
    return out_buf;
}

void EnbFileBindHandle_Reset(void *handle_raw) {
    EnbFileBindHandleObj *handle = handle_raw;
    EnbOwnedMemBuf_Clear(&handle->buf);
    EnbFileMgrHandle_Init(handle_raw);
}

s32 EnbFileBindHandle_LoadFromFs(void *handle_raw, const void *path_spec_raw) {
    const EnbFilePathSpec *path_spec = path_spec_raw;
    EnbFileBindHandleObj *handle = handle_raw;
    EnbOwnedMemBuf_Clear(&handle->buf);
    EnbFileMgrHandle_Init(handle_raw);

    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    if (fs->vtable->load_file(fs, &handle->buf, path_spec->path, 1) == 0) {
        return 0;
    }
    return EnbFileBind_ParseHeader(handle_raw, handle->buf.data);
}

void *EnbFileManager_Destroy(void *mgr_raw, s16 delete_flag) {
    if (mgr_raw != NULL) {
        EnbFileManagerObj *mgr = mgr_raw;
        mgr->vtable = kEnbFileManager_Vtable;
        enb_file_set_buf_vtable(&mgr->bind_buf, kEnbSceneLinkCursor_Vtable);
        EnbOwnedMemBuf_Clear(&mgr->bind_buf);
        gEnbFile_ActiveHandlePtr = NULL;
        mgr->vtable = kEnbFileManagerBase_Vtable;
        mgr->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            EnbFileMgr_FreeInArenaSlot0(mgr_raw);
        }
    }
    return mgr_raw;
}

char *EnbFile_AdvanceStr128(void *base, s32 idx) {
    char *str = base;
    return str + (idx << 7);
}

char *EnbFile_AdvanceStr(void *base, s32 offset) {
    char *str = base;
    return str + offset;
}

const u32 *EnbMath_ClampU32Ptr(const u32 *min_value, const u32 *value, const u32 *max_value) {
    if (*value < *min_value) {
        return min_value;
    }
    return (*max_value < *value) ? max_value : value;
}

s32 EnbWorldDocCache_Dispatch(void *cache_obj, s32 limit, s32 param2, const s32 *args_pair) {
    EnbTaskPtrArray *task_list = cache_obj;
    if (task_list->count > 0) {
        u32 full_tag = ((u32)param2 & 0xFFFFU) | 0x004E0000U;
        s32 i;
        for (i = 0; i < task_list->count; i++) {
            EnbFileTaskDispatchObj *task = task_list->items[i];
            task->vtable->dispatch_msg(task, limit, full_tag, args_pair, 0);
        }
    }
    return 0;
}
