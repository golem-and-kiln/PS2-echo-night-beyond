#include "movie/pss_sync_memcard.h"
#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern char *EnbMcDir_BuildSavePath(void *out_name, const char *fmt, ...);
extern s32 EnbMcDir_ContainsFormattedEntry(const void *dir_raw, const char *fmt, ...);
extern void *EnbMcDir_BindBuffer(void *dir_raw, void *entries_buf, s32 max_entries);
extern s32 EnbMcAsyncTask_GetLastSyncResult(void);
extern void EnbMcAsyncTask_RequestMkdir(void *task_raw, const char *dir_path);
extern void EnbMcAsyncTask_RequestFormat(void *task_raw);
extern void EnbMcAsyncTask_RequestWriteFile( void *task_raw, const char *path, const void *data, s32 size);
extern void EnbMcAsyncTask_RequestReadSlot( void *task_raw, const char *path, void *dst_buf, s32 size);
extern void EnbMcAsyncTask_RequestWriteSlot( void *task_raw, const char *path, const void *src_buf, s32 size);
extern void EnbMcAsyncTask_RequestGetDir( void *task_raw, const char *path, void *dir_table_raw, s32 max_entries);
extern void EnbMcAsyncTask_RequestGetInfo(void *task_raw);
extern void EnbMcAsyncTask_StepUpdate(void *task_raw);
extern void *EnbMcAsyncTask_Destroy(void *self_raw, s16 delete_flag);
extern void EnbMcTaskHost_Broadcast( void *host_raw, u32 target_id, u32 msg_id, void *param_raw);

static const char *enb_mc_read_ro_cstr(const void *slot_raw) {
    u32 ptr_word = 0U;

    CRT__memcpy(&ptr_word, slot_raw, sizeof(ptr_word));
    return (const char *)(uptr)ptr_word;
}

static void enb_mc_copy_empty_cstr32(char *dst) {
    char *nul_slot;

    if (kEnbStr_Empty[0] != '\0') {
        CRT__strncpy(dst, kEnbStr_Empty, 0x1F);
        nul_slot = Crt_InternalHelper_091(dst, 0x1F);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(dst, 0);
        *nul_slot = '\0';
    }
}

static void enb_mc_format_base_dir(char *dst) {
    char tmp_buf[32];

    enb_mc_copy_empty_cstr32(tmp_buf);
    EnbName32_Format((EnbName32 *)tmp_buf, kEnbStr_s_4, kEnbStr_BASLUS_20928);
    CRT__strcpy(dst, tmp_buf);
}

static EnbMemCardSlotInfo *enb_mc_resolve_port_slot(s32 port, u32 *assert_guard, s32 line_no) {
    if ((u32)port < 2U) {
        const u32 *slot_ptrs = (const u32 *)kEnbRoData_Table_1324;
        return (EnbMemCardSlotInfo *)(uptr)slot_ptrs[port];
    }
    if ((u8)assert_guard[0] != 0U) {
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MemCard_cpp, line_no, kEnbStr_GetMemCard_SlotID_d_Erro, port);
        assert_guard[0] = ((u8)keep != 0U) ? 1U : 0U;
    }
    return (EnbMemCardSlotInfo *)gEnbBss_Buffer_791;
}

static EnbDocMcHeader *enb_mc_get_port_header(const EnbMemCardTask *task) {
    EnbDocMcHeader *headers = (EnbDocMcHeader *)(void *)gEnbBss_Buffer_783;

    return &headers[task->port_slot->port];
}

static void enb_mc_init_task_common(
    EnbMemCardTask *task,
    s32 port,
    const void *vtable,
    u32 *assert_guard,
    s32 line_no) {
    EnbMemCardSlotInfo *slot_info = enb_mc_resolve_port_slot(port, assert_guard, line_no);

    EnbSingletonController_Init((EnbSingletonController *)task, (u32)(uptr)slot_info);
    task->vtable = (const EnbMemCardTaskVtable *)vtable;
    task->done_flag = 0U;
    task->phase = 0;
}

/* 0x00259A90 */
void *EnbMemCardTask_Destroy(void *self_raw, s16 delete_flag) {
    EnbMemCardTask *task = (EnbMemCardTask *)self_raw;

    (void)delete_flag;
    if (task != NULL) {
        task->vtable = (const EnbMemCardTaskVtable *)gEnbData_Table_591;
        EnbMcAsyncTask_Destroy(task, 0);
    }
    return task;
}

/* 0x00259AD0 */
void EnbMemCardCheckTask_OnStart(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    EnbMcTaskHost_Broadcast(task->port_slot, 5U, 0xDU, (void *)(uptr)task->port_slot->port);
    task->done_flag = 2U;
}

/* 0x00259B10 */
void EnbMemCardCheckTask_Step(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    if (task->phase == 0) {
        EnbMcTaskHost_Broadcast(task->port_slot, 5U, 0xBU, (void *)(uptr)task->port_slot->port);
        EnbMcAsyncTask_RequestFormat(task);
        task->phase++;
    } else if (task->phase == 1) {
        task->done_flag = 1U;
        EnbMcTaskHost_Broadcast(task->port_slot, 5U, 0xCU, (void *)(uptr)task->port_slot->port);
    }
}

/* 0x00259BA0 */
void EnbMemCardScanTask_OnStart(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    EnbMcTaskHost_Broadcast(task->port_slot, 5U, 0xAU, (void *)(uptr)task->port_slot->port);
    task->done_flag = 2U;
}

/* 0x00259BE0 */
void EnbMemCardScanTask_Step(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    EnbDocMcDir dir_buf;
    EnbDocMcHeader *slot_hdr;

    EnbMcDir_BindBuffer(&dir_buf, gEnbBss_Buffer_782, 0x20);
    slot_hdr = enb_mc_get_port_header(task);

    switch (task->phase) {
    case 0:
        EnbMemCardScanTask_CaseChdir(task, slot_hdr);
        break;
    case 1:
        EnbMemCardScanTask_CaseCheckSpace(task);
        break;
    case 2:
        EnbMemCardScanTask_CaseReadHeader(task, slot_hdr);
        break;
    case 3:
        EnbDocSaveSlotList_PopulateAll(task->param10.slot_list, slot_hdr, &dir_buf);
        EnbMcAsyncTask_RequestGetInfo(task);
        task->phase++;
        break;
    case 4:
        task->done_flag = 1U;
        EnbMcTaskHost_Broadcast(task->port_slot, 5U, 9U, (void *)(uptr)task->port_slot->port);
        break;
    default:
        break;
    }
}

/* 0x00259C50 */
void EnbMemCardScanTask_CaseChdir(void *task_raw, void *slot_info_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    (void)slot_info_raw;
    enb_mc_format_base_dir(task->data.scan_path);
    EnbMcAsyncTask_RequestGetDir(task, task->data.scan_path, gEnbBss_Buffer_782, 0x20);
    task->phase++;
}

/* 0x00259CE0 */
void EnbMemCardScanTask_CaseCheckSpace(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    char path_buf[32];

    if (EnbMcAsyncTask_GetLastSyncResult() <= 0) {
        task->phase = 4;
        return;
    }
    EnbMcDir_BuildSavePath(path_buf, (const char *)kEnbRoData_Table_2776);
    CRT__strcpy(task->data.scan_path, path_buf);
    EnbMcAsyncTask_RequestGetDir(task, task->data.scan_path, gEnbBss_Buffer_782, 0x20);
    task->phase++;
}

/* 0x00259D40 */
void EnbMemCardScanTask_CaseReadHeader(void *task_raw, void *slot_info_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    EnbDocMcDir dir_buf;
    char path_buf[32];

    EnbMcDir_BindBuffer(&dir_buf, gEnbBss_Buffer_782, 0x20);
    EnbMcDir_BuildSavePath(path_buf, enb_mc_read_ro_cstr(kEnbRoData_Table_1321));
    CRT__strcpy(task->data.scan_path, path_buf);
    if (EnbMcDir_ContainsFormattedEntry(&dir_buf, task->data.scan_path) != 0) {
        EnbMcAsyncTask_RequestReadSlot(task, task->data.scan_path, slot_info_raw, 0x120);
    }
    task->phase++;
}

/* 0x00259DF0 */
void EnbMemCardLoadTask_OnStart(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    EnbMcTaskHost_Broadcast(task->port_slot, 5U, 7U, (void *)(uptr)task->port_slot->port);
    task->done_flag = 2U;
}

/* 0x00259E30 */
void EnbMemCardLoadTask_Step(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    EnbDocMcHeader *slot_hdr = enb_mc_get_port_header(task);
    char path_buf[32];

    switch (task->phase) {
    case 0:
        EnbMcTaskHost_Broadcast(task->port_slot, 5U, 5U, (void *)(uptr)5U);
        EnbMcDir_BuildSavePath(path_buf, kEnbStr_s_d_3, enb_mc_read_ro_cstr(kEnbRoData_Table_1322), task->param10.slot_idx);
        CRT__strcpy(task->data.io.path, path_buf);
        EnbMcAsyncTask_RequestReadSlot(task, task->data.io.path, gEnbBss_Buffer_784, 0x1384);
        task->phase++;
        break;
    case 1:
        EnbMcDir_BuildSavePath(path_buf, enb_mc_read_ro_cstr(kEnbRoData_Table_1321));
        CRT__strcpy(task->data.io.path, path_buf);
        EnbMcAsyncTask_RequestReadSlot(task, task->data.io.path, slot_hdr, 0x120);
        task->phase++;
        break;
    case 2:
        EnbDocument_ImportSaveRecord(task->data.io.doc, (const EnbDocSaveRecord *)(const void *)gEnbBss_Buffer_784);
        task->done_flag = 1U;
        EnbMcTaskHost_Broadcast(task->port_slot, 5U, 6U, (void *)(uptr)task->port_slot->port);
        break;
    default:
        break;
    }
}

/* 0x00259F80 */
void EnbMemCardSaveTask_OnStart(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    EnbMcTaskHost_Broadcast(task->port_slot, 5U, 4U, (void *)(uptr)task->port_slot->port);
    task->done_flag = 2U;
}

/* 0x00259FC0 */
void EnbMemCardSaveTask_Step(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    EnbDocMcDir dir_buf;
    EnbDocMcHeader *slot_hdr;
    char path_buf[32];

    EnbMcDir_BindBuffer(&dir_buf, gEnbBss_Buffer_782, 0x20);
    slot_hdr = enb_mc_get_port_header(task);

    switch (task->phase) {
    case 0:
        EnbMemCardSaveTask_CaseChdir(task);
        break;
    case 1:
        EnbMemCardSaveTask_CaseFormat(task);
        break;
    case 2:
        EnbMcDir_BuildSavePath(path_buf, (const char *)kEnbRoData_Table_2776);
        CRT__strcpy(task->data.io.path, path_buf);
        EnbMcAsyncTask_RequestGetDir(task, task->data.io.path, gEnbBss_Buffer_782, 0x20);
        task->phase++;
        break;
    case 3:
        EnbMemCardSaveTask_CaseClearMaskAndWriteHdr(task, slot_hdr);
        break;
    case 4:
        EnbMemCardSaveTask_CaseWriteIconFile(task, &dir_buf);
        break;
    case 5:
        EnbMcDir_BuildSavePath(path_buf, kEnbStr_s_d_3, enb_mc_read_ro_cstr(kEnbRoData_Table_1322), task->param10.slot_idx);
        CRT__strcpy(task->data.io.path, path_buf);
        EnbMcAsyncTask_RequestWriteSlot(task, task->data.io.path, gEnbBss_Buffer_784, 0x1384);
        task->phase++;
        break;
    case 6:
        EnbMcDir_BuildSavePath(path_buf, (const char *)kEnbRoData_Table_2776);
        CRT__strcpy(task->data.io.path, path_buf);
        EnbMcAsyncTask_RequestGetDir(task, task->data.io.path, gEnbBss_Buffer_782, 0x20);
        task->phase++;
        break;
    case 7:
        EnbMemCardSaveTask_CaseWriteIconSys(task, &dir_buf);
        break;
    case 8:
        EnbMcDir_BuildSavePath(path_buf, kEnbStr_BASLUS_20928);
        CRT__strcpy(task->data.io.path, path_buf);
        if (EnbMcDir_ContainsFormattedEntry(&dir_buf, task->data.io.path) == 0) {
            EnbMcAsyncTask_RequestWriteSlot(task, task->data.io.path, NULL, 0);
        }
        task->phase++;
        break;
    case 9:
        slot_hdr->slot_mask |= (1U << (u32)task->param10.slot_idx);
        EnbMcDir_BuildSavePath(path_buf, enb_mc_read_ro_cstr(kEnbRoData_Table_1321));
        CRT__strcpy(task->data.io.path, path_buf);
        EnbMcAsyncTask_RequestWriteSlot(task, task->data.io.path, slot_hdr, 0x120);
        task->phase++;
        break;
    case 10: {
        EnbDocument *doc = task->data.io.doc;
        s32 next_steps;

        if (task->data.io.slot_list != NULL) {
            EnbDocSaveSlotList_PopulateAll(task->data.io.slot_list, slot_hdr, &dir_buf);
        }
        next_steps = doc->step_count + 1;
        doc->step_count = *EnbMath_MinS32Ptr(&next_steps, (const s32 *)kEnbRoData_Table_1335);
        task->done_flag = 1U;
        EnbMcTaskHost_Broadcast(task->port_slot, 5U, 3U, (void *)(uptr)task->port_slot->port);
        break;
    }
    default:
        break;
    }
}

/* 0x0025A030 */
void EnbMemCardSaveTask_CaseChdir(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    EnbMcTaskHost_Broadcast(task->port_slot, 5U, 2U, (void *)(uptr)2U);
    enb_mc_format_base_dir(task->data.io.path);
    EnbMcAsyncTask_RequestGetDir(task, task->data.io.path, gEnbBss_Buffer_782, 0x20);
    task->phase++;
}

/* 0x0025A0D0 */
void EnbMemCardSaveTask_CaseFormat(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    if (EnbMcAsyncTask_GetLastSyncResult() == 0) {
        EnbMcAsyncTask_RequestFormat(task);
    }
    task->phase++;
}

/* 0x0025A140 */
void EnbMemCardSaveTask_CaseClearMaskAndWriteHdr(void *task_raw, void *slot_info_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    EnbDocMcHeader *slot_hdr = (EnbDocMcHeader *)slot_info_raw;
    char path_buf[32];

    slot_hdr->slot_mask &= ~(1U << (u32)task->param10.slot_idx);
    EnbMcDir_BuildSavePath(path_buf, enb_mc_read_ro_cstr(kEnbRoData_Table_1321));
    CRT__strcpy(task->data.io.path, path_buf);
    EnbMcAsyncTask_RequestWriteSlot(task, task->data.io.path, slot_hdr, 0x120);
    task->phase++;
}

/* 0x0025A1A0 */
void EnbMemCardSaveTask_CaseWriteIconFile(void *task_raw, const void *dir_table_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    char path_buf[32];

    EnbMcDir_BuildSavePath(path_buf, enb_mc_read_ro_cstr(kEnbRoData_Table_1323));
    CRT__strcpy(task->data.io.path, path_buf);
    if (EnbMcDir_ContainsFormattedEntry(dir_table_raw, task->data.io.path) == 0) {
        const void *icon_data = (const void *)(uptr)(u32)gEnbBss_Buffer_778;
        EnbMcAsyncTask_RequestWriteFile(task, task->data.io.path, icon_data, gEnbBss_Buffer_781);
    }
    task->phase++;
}

/* 0x0025A290 */
void EnbMemCardSaveTask_CaseWriteIconSys(void *task_raw, const void *dir_table_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    char path_buf[32];

    EnbMcDir_BuildSavePath(path_buf, kEnbStr_icon_sys);
    CRT__strcpy(task->data.io.path, path_buf);
    if (EnbMcDir_ContainsFormattedEntry(dir_table_raw, task->data.io.path) == 0) {
        EnbMcAsyncTask_RequestWriteFile(task, task->data.io.path, gEnbBss_Buffer_765, 0x3C4);
    }
    task->phase++;
}

/* 0x0025A410 */
void *EnbMemCardSaveTask_Init(
    void *task_raw,
    void *slot_ctx_raw,
    s32 slot_idx,
    void *doc_raw,
    void *slot_list_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;
    EnbDocument *doc = (EnbDocument *)doc_raw;
    EnbDocMcHeader *mc_hdr;
    EnbDocMcSlotSummary *summary;
    s32 next_save_seq;
    s32 map_code;
    char str_a[16];
    char str_b[20];
    s32 hi_id = 0;
    s32 lo_id = 0;
    s32 packed = 0;
    s32 area_val;
    f32 play_time_val = 0.0f;

    EnbSingletonController_Init((EnbSingletonController *)task, (u32)(uptr)slot_ctx_raw);
    task->vtable = (const EnbMemCardTaskVtable *)gEnbData_Table_589;
    task->done_flag = 0U;
    task->phase = 0;
    task->param10.slot_idx = slot_idx;
    task->data.io.doc = doc;
    enb_mc_format_base_dir(task->data.io.path);
    task->data.io.slot_list = (EnbDocSaveSlotList *)slot_list_raw;

    EnbDocument_ExportSaveRecord(doc, (EnbDocSaveRecord *)(void *)gEnbBss_Buffer_784);
    next_save_seq = gEnbBss_Buffer_785 + 1;
    gEnbBss_Buffer_785 = *EnbMath_MinS32Ptr(&next_save_seq, (const s32 *)kEnbRoData_Table_1333);

    mc_hdr = enb_mc_get_port_header(task);
    if ((u32)slot_idx >= 8U) {
        if ((u8)kEnbRoData_Table_1334[0] != 0U) {
            s32 keep = EnbDebug_AssertPrompt(
                kEnbStr_EN3_MemCard_cpp,
                0x1DE,
                (const char *)kEnbRoData_Table_2779,
                slot_idx);
            kEnbRoData_Table_1334[0] = ((u8)keep != 0U) ? 1U : 0U;
        }
        return task;
    }

    mc_hdr->slot_tag = slot_idx;
    CRT__memcpy(&map_code, gEnbBss_Buffer_786, sizeof(map_code));
    summary = &mc_hdr->slots[slot_idx];
    summary->map_id = (s16)map_code;

    EnbString_InitEmpty(str_a);
    EnbString_Format(str_a, kEnbStr_m_03d_02d_2, map_code / 100, map_code % 100);
    EnbString_AssignCStr(str_b, EnbString_CStr(str_a));
    if (SCE__sscanf(str_b, kEnbStr_m_03d_02d, &hi_id, &lo_id) == 2) {
        packed = (hi_id * 100) + (lo_id % 100);
    }
    area_val = EnbDocCore_GetKeyValueFlagAlt(&doc->core, 0x75300000U | ((u32)packed & 0xFFFFU), 0);
    summary->area_id = (s16)area_val;
    CRT__memcpy(&play_time_val, gEnbBss_Buffer_784, sizeof(play_time_val));
    summary->play_time = play_time_val;
    summary->save_flags = (u32)gEnbBss_Buffer_785;

    return task;
}

/* 0x0025A6A0 */
void EnbMemCardProbeTask_OnStart(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    task->done_flag = 2U;
}

/* 0x0025A6B0 */
void EnbMemCardProbeTask_Step(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    if (task->phase == 0) {
        EnbMcAsyncTask_RequestGetInfo(task);
        task->phase++;
    } else if (task->phase == 1) {
        task->done_flag = 1U;
    }
}

/* 0x0025A710 */
void EnbMemCardTask_NotifyComplete(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    EnbMcTaskHost_Broadcast(task->port_slot, 5U, 1U, (void *)(uptr)task->port_slot->port);
}

/* 0x0025A730 */
void EnbMemCardTask_NotifyStart(void *task_raw) {
    EnbMemCardTask *task = (EnbMemCardTask *)task_raw;

    EnbMcTaskHost_Broadcast(task->port_slot, 5U, 0U, (void *)(uptr)task->port_slot->port);
}

/* 0x0025A750 */
void *EnbMemCardManager_AllocScanTask(void *mc_mgr_raw, s32 port, void *slot_list_raw) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;
    EnbMemCardTask *task = &mc_mgr->inline_task;
    EnbDocSaveSlotList *slot_list = (EnbDocSaveSlotList *)slot_list_raw;

    enb_mc_init_task_common(task, port, gEnbData_Table_587, kEnbRoData_Table_1332, 0x12A);
    task->param10.slot_list = slot_list;
    enb_mc_format_base_dir(task->data.scan_path);
    EnbDocSaveSlotList_Reset(slot_list);
    return task;
}

/* 0x0025A880 */
void *EnbMemCardManager_AllocLoadTask(void *mc_mgr_raw, s32 port, s32 slot_idx, void *doc_raw) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;
    EnbMemCardTask *task = &mc_mgr->inline_task;

    enb_mc_init_task_common(task, port, gEnbData_Table_588, kEnbRoData_Table_1332, 0x12A);
    task->param10.slot_idx = slot_idx;
    task->data.io.doc = (EnbDocument *)doc_raw;
    enb_mc_format_base_dir(task->data.io.path);
    return task;
}

/* 0x0025A9C0 */
void EnbMemCardManager_UnregisterListener(void *mc_mgr_raw, void *listener_raw) {
    (void)mc_mgr_raw;
    EnbGhostEventSource_RemoveListener(gEnbBss_Buffer_792, listener_raw);
    EnbGhostEventSource_RemoveListener(gEnbBss_Buffer_795, listener_raw);
}

/* 0x0025AA00 */
void EnbMemCardManager_RegisterListener(void *mc_mgr_raw, void *listener_raw) {
    (void)mc_mgr_raw;
    EnbGhostU32Buf_Append(gEnbBss_Buffer_792, listener_raw);
    EnbGhostU32Buf_Append(gEnbBss_Buffer_795, listener_raw);
}

/* 0x0025AA40 */
void *EnbMemCardManager_GetSlotInfo(void *mc_mgr_raw, s32 port) {
    (void)mc_mgr_raw;
    return enb_mc_resolve_port_slot(port, kEnbRoData_Table_1331, 0x11D);
}

/* 0x0025AAD0 */
s32 EnbMemCardManager_StartCheck(void *mc_mgr_raw, s32 port) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;

    if (mc_mgr->active_task != NULL) {
        return 0;
    }
    enb_mc_init_task_common(&mc_mgr->inline_task, port, gEnbData_Table_586, kEnbRoData_Table_1332, 0x12A);
    mc_mgr->active_task = &mc_mgr->inline_task;
    return 1;
}

/* 0x0025ABC0 */
s32 EnbMemCardManager_StartScan(void *mc_mgr_raw, s32 port, void *slot_list_raw) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;

    if (mc_mgr->active_task != NULL) {
        return 0;
    }
    mc_mgr->active_task = (EnbMemCardTask *)EnbMemCardManager_AllocScanTask(mc_mgr, port, slot_list_raw);
    return 1;
}

/* 0x0025AC10 */
s32 EnbMemCardManager_StartLoad(void *mc_mgr_raw, s32 port, s32 slot_idx, void *doc_raw) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;

    if (mc_mgr->active_task != NULL) {
        return 0;
    }
    mc_mgr->active_task = (EnbMemCardTask *)EnbMemCardManager_AllocLoadTask(mc_mgr, port, slot_idx, doc_raw);
    return 1;
}

/* 0x0025AC60 */
s32 EnbMemCardManager_StartSave(
    void *mc_mgr_raw,
    s32 port,
    s32 slot_idx,
    void *doc_raw,
    void *slot_list_raw) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;
    EnbMemCardSlotInfo *slot_info;

    if (mc_mgr->active_task != NULL) {
        return 0;
    }
    slot_info = enb_mc_resolve_port_slot(port, kEnbRoData_Table_1332, 0x12A);
    mc_mgr->active_task = (EnbMemCardTask *)EnbMemCardSaveTask_Init(
        &mc_mgr->inline_task,
        slot_info,
        slot_idx,
        doc_raw,
        slot_list_raw);
    return 1;
}

/* 0x0025AD60 */
void EnbMemCardManager_UnlockPort(void *mc_mgr_raw) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;

    mc_mgr->locked_port = -1;
}

/* 0x0025AD70 */
void EnbMemCardManager_LockPort(void *mc_mgr_raw, s32 port) {
    EnbMemCardManager *mc_mgr = (EnbMemCardManager *)mc_mgr_raw;

    if (port == 0 || port == 1) {
        mc_mgr->locked_port = port;
    } else if ((u8)kEnbRoData_Table_1330[0] != 0U) {
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MemCard_cpp, 0xC4, kEnbStr_LockOperationPort_PortID, port);
        kEnbRoData_Table_1330[0] = ((u8)keep != 0U) ? 1U : 0U;
    }
}

/* 0x0025ADE0 */
s32 EnbMemCardManager_Update(void *mc_mgr, f32 dt) {
    EnbMemCardManager *mgr = (EnbMemCardManager *)mc_mgr;

    (void)dt;
    if (mgr->active_task == NULL) {
        if ((u32)mgr->locked_port < 2U) {
            enb_mc_init_task_common(
                &mgr->inline_task,
                mgr->locked_port,
                gEnbData_Table_590,
                kEnbRoData_Table_1332,
                0x12A);
            mgr->active_task = &mgr->inline_task;
        } else {
            enb_mc_init_task_common(
                &mgr->inline_task,
                mgr->active_port,
                gEnbData_Table_590,
                kEnbRoData_Table_1332,
                0x12A);
            mgr->active_task = &mgr->inline_task;
            mgr->active_port ^= 1;
        }
    }

    EnbMcAsyncTask_StepUpdate(mgr->active_task);
    if (mgr->active_task != NULL && mgr->active_task->done_flag != 0U) {
        mgr->active_task->vtable->destroy(mgr->active_task, -1);
        mgr->active_task = NULL;
    }
    return 0;
}

/* 0x0025AFB0 */
s32 EnbMemCardManager_Init(void *mc_mgr) {
    char icon_path[0x110];
    const char *icon_name;
    EnbMemCardFsObj *fs;
    const char *path;

    (void)mc_mgr;
    if (EnbMemCard_Init() != 0 && (u8)kEnbRoData_Table_1325[0] != 0U) {
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_MemCard_cpp, 0x6C, (const char *)kEnbRoData_Table_2780);
        kEnbRoData_Table_1325[0] = ((u8)keep != 0U) ? 1U : 0U;
    }

    path = EnbPathStatic_Format(icon_path, 1, kEnbStr_staydata_icon_nebula_ico);
    fs = *(EnbMemCardFsObj **)gEnbFileSystem_ActivePtr;
    fs->vtable->read_file(fs, gEnbBss_Buffer_777, path, 1);
    fs = *(EnbMemCardFsObj **)gEnbFileSystem_ActivePtr;
    gEnbBss_Buffer_781 = fs->vtable->get_file_size(fs, path);

    icon_name = enb_mc_read_ro_cstr(kEnbRoData_Table_1323);
    CRT__memset(gEnbBss_Buffer_765, 0, 0x3C4);
    CRT__strcpy((char *)gEnbBss_Buffer_765, kEnbStr_PS2D);
    CRT__strcpy((char *)gEnbBss_Buffer_772, (const char *)kEnbRoData_Table_2781);
    gEnbBss_Buffer_766 = 0xEU;
    gEnbBss_Buffer_767 = 0x60;
    CRT__memcpy(gEnbBss_Buffer_768, kEnbRoData_Table_1326, 0x40);
    CRT__memcpy(gEnbBss_Buffer_769, kEnbRoData_Table_1327, 0x30);
    CRT__memcpy(gEnbBss_Buffer_770, kEnbRoData_Table_1328, 0x30);
    CRT__memcpy(gEnbBss_Buffer_771, kEnbRoData_Table_1329, 0x10);
    CRT__strcpy((char *)gEnbBss_Buffer_773, icon_name);
    CRT__strcpy((char *)gEnbBss_Buffer_774, icon_name);
    CRT__strcpy((char *)gEnbBss_Buffer_775, icon_name);

    return 0;
}
