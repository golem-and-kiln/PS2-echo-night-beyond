#include "boot/cdvd_bind.h"
#include <stdarg.h>
#include <string.h>

/* Upstream ee_sdk.h declares SDK/CRT symbols with empty () parameter lists. */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* 0x001B3240 */
void EnbFileMgrSub_Init(void) {
}

/* 0x001B3250 */
s32 EnbCdvd_LookupFile(void *cdvd_handle, void *out_file_or_dst, const void *path_spec_or_lba, ...) {
    va_list args;
    void *dst_buf;
    u8 rmode[4];
    s32 retry_count;
    s32 err;
    s32 ret_val = 0;

    (void)cdvd_handle;
    va_start(args, path_spec_or_lba);
    dst_buf = va_arg(args, void *);
    va_end(args);

    rmode[0] = 0U;
    rmode[1] = 1U;
    rmode[2] = 0U;
    rmode[3] = 0U;
    FlushCache(0);

    retry_count = 0;
    do {
        while (sceCdRead(path_spec_or_lba, out_file_or_dst, dst_buf, rmode) == 0) {
        }
        sceCdSync(0);
        err = (s32)sceCdGetError();
        if (err != 0 && (kEnbRoData_Table_387[0] & 0xFFU) != 0U) {
            const void *fmt_ptr = kEnbRoData_Table_1964;
            const char *fmt = fmt_ptr;
            s32 keep_prompt;
            retry_count += 1;
            keep_prompt = EnbDebug_AssertPrompt(kEnbStr_PS2_Cdvd_cpp, 0x45, fmt, retry_count);
            kEnbRoData_Table_387[0] = (kEnbRoData_Table_387[0] & ~0xFFU) | (((keep_prompt & 0xFF) == 1) ? 1U : 0U);
        }
    } while (err != 0 && err != 1);

    FlushCache(0);
    CRT__memcpy(&ret_val, &dst_buf, sizeof(ret_val));
    return ret_val;
}

/* 0x001B3350 */
s32 EnbCdvd_ReadSectors(void *cdvd_handle, void *dst, u32 lsn, u32 sector_count, s32 mode) {
    u32 loc_info[16];
    u32 *out_pair = dst;
    s32 found;

    (void)cdvd_handle;
    (void)mode;
    found = (s32)Sce_InternalHelper_806(loc_info, lsn);
    while (found == 0) {
        if (sector_count == 0U) {
            return 0;
        }
        found = (s32)Sce_InternalHelper_806(loc_info, lsn);
    }

    FlushCache(0);
    out_pair[0] = loc_info[0];
    out_pair[1] = loc_info[1];
    return 1;
}

/* 0x001B33F0 */
void EnbCdvd_SyncReady(void *cdvd_handle, s32 mode) {
    (void)cdvd_handle;
    while (sceCdInit(0) == 0) {
    }
    SCE__sceCdMmode((u32)mode & 0xFFU);
}

/* 0x001B3440 */
void EnbFileMgrHandle_Init(void *handle) {
    EnbFileBindHeader *hdr = handle;
    const void *bnd_ptr = kEnbStr_BND;
    CRT__memcpy(&hdr->base_data, &bnd_ptr, sizeof(hdr->base_data));
}

/* 0x001B3450 */
const EnbFileBindEntry *EnbFileBind_FindEntry(const void *bind_hdr_raw, const char *path) {
    const EnbFileBindHeader *hdr = bind_hdr_raw;
    const u8 *base_bytes = hdr->base_data;
    const void *archive_ptr = base_bytes;
    const EnbFileBindArchiveHeader *archive = archive_ptr;
    const void *records_ptr = base_bytes + sizeof(EnbFileBindArchiveHeader);
    const EnbFileBindRecord *records = records_ptr;
    s32 count = archive->entry_count;
    s32 i;

    for (i = 0; i < count; i++) {
        u32 name_off = records[i].name_offset;
        const void *name_ptr = base_bytes + name_off + 1U;
        const char *entry_name = name_ptr;
        if (SCE__strcasecmp(entry_name, path) == 0) {
            return &records[i].base;
        }
    }
    return NULL;
}

/* 0x001B34D0 */
s32 EnbFileBind_ParseHeader(void *bind_hdr_raw, const void *data) {
    EnbFileBindHeader *hdr = bind_hdr_raw;
    const u8 *base_bytes = data;
    const void *archive_ptr = data;
    const EnbFileBindArchiveHeader *archive = archive_ptr;
    const void *records_ptr = base_bytes + sizeof(EnbFileBindArchiveHeader);
    const EnbFileBindRecord *records = records_ptr;
    s32 count = archive->entry_count;

    CRT__memcpy(&hdr->base_data, &data, sizeof(hdr->base_data));
    if (count > 0) {
        u32 last_off = records[count - 1].name_offset;
        const void *last_ptr = base_bytes + last_off;
        const char *last_name = last_ptr;
        (void)strlen(last_name);
    }
    return 1;
}
