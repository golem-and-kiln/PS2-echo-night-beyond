#include "save/memcard_dir_ops.h"

#include <stdarg.h>
#include <stddef.h>
#include <string.h>

#include "boot/memory_arena_core.h"
#include "event/debug_assert_prompt.h"
#include "game_protos.h"
#include "globals.h"
#include "math/scalar_utils.h"
#include "save/memcard_ops.h"
#include "save/memcard_requests.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_mc_copy_bounded_31(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x1F);
        ((char *)Crt_InternalHelper_091(dst, 0x1F))[0] = '\0';
    } else {
        ((char *)Crt_InternalHelper_091(dst, 0))[0] = '\0';
    }
}

static void enb_mc_copy_bounded_127(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x7F);
        EnbStr_Advance128(dst, 0x7F)[0] = '\0';
    } else {
        EnbStr_Advance128(dst, 0)[0] = '\0';
    }
}

static void *enb_mc_destroy_query_vtable(
    void *self_raw, const void *vtable_init) {
    if (self_raw != NULL) {
        *(const void **)self_raw = vtable_init;
        *(const void **)self_raw = gEnbData_Table_591;
        EnbMcAsyncTask_Destroy(self_raw, 0);
    }
    return self_raw;
}

static void enb_mc_notify_if_err(EnbMcAsyncTaskView *task, s32 err_flag) {
    if (err_flag != 0) {
        task->vtable_00->on_error(task, 1);
    }
}

static s32 enb_mc_assert_once(
    u32 *flag_table, s32 line, const char *fmt, s32 err_code) {
    volatile u8 *enabled = (volatile u8 *)(void *)flag_table;
    if (*enabled != 0) {
        s32 res = EnbDebug_AssertPrompt(kEnbStr_PS2_MemCard_cpp, line, fmt, err_code);
        *enabled = ((res & 0xFF) == 1) ? 1U : 0U;
    }
    return 4;
}

static s32 enb_mc_map_error_code(s32 err_code) {
    switch (err_code) {
    case 0x01:
    case 0x02:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
        return 2;
    case 0x03:
    case 0x04:
        return 3;
    case 0x1E:
    case 0x1F:
    case 0x32:
    case 0x3D:
    case 0x47:
    case 0x64:
        return 4;
    case 0x00:
    case 0x2D:
    case 0x2E:
    case 0x33:
    case 0x34:
    case 0x3C:
    case 0x3E:
    case 0x46:
    case 0x48:
        return enb_mc_assert_once(
            kEnbRoData_Table_1337,
            0xE1,
            (const char *)(const void *)kEnbRoData_Table_2782,
            err_code);
    case 0x28:
    case 0x63:
        return enb_mc_assert_once(
            kEnbRoData_Table_1338,
            0xE6,
            (const char *)(const void *)kEnbRoData_Table_2783,
            err_code);
    default:
        return enb_mc_assert_once(
            kEnbRoData_Table_1339, 0xE9, kEnbStr_libfsmc_MessageID_d, err_code);
    }
}

void *EnbMemCardManager_Construct(void *mc_mgr) {
    EnbMcMgrView *mgr = (EnbMcMgrView *)mc_mgr;
    gEnbMemCard_ManagerPtr = mc_mgr;
    mgr->slot_04 = 0;
    mgr->card_mode_08 = 0;
    mgr->port_00 = -1;
    return mc_mgr;
}

void EnbMcDir_FormatSaveSlotName(char *out_buf, s32 slot_idx) {
    const char *prefix =
        *(const char * const *)(const void *)kEnbRoData_Table_1322;
    EnbMcDir_BuildSavePath(out_buf, kEnbStr_s_d_3, prefix, slot_idx);
}

const char *EnbPath_Basename(const char *path) {
    const char *cur = path;
    char *slash;

    for (;;) {
        slash = strrchr(cur, '/');
        if (slash != NULL) {
            cur = slash + 1;
            continue;
        }
        slash = strrchr(cur, '\\');
        if (slash != NULL) {
            cur = slash + 1;
            continue;
        }
        break;
    }
    return cur;
}

char *EnbMcDir_BuildSavePath(void *out_name, const char *fmt, ...) {
    char tmp_buf[0x20];
    va_list args;

    enb_mc_copy_bounded_31((char *)out_name, kEnbStr_Empty);
    enb_mc_copy_bounded_31(tmp_buf, kEnbStr_Empty);

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(tmp_buf, 0x20, fmt, args);
        ((char *)Crt_InternalHelper_091(tmp_buf, 0x1F))[0] = '\0';
    } else {
        ((char *)Crt_InternalHelper_091(tmp_buf, 0))[0] = '\0';
    }
    va_end(args);

    EnbName32_Format(
        (EnbName32 *)out_name, kEnbStr_s_s_4, kEnbStr_BASLUS_20928, tmp_buf);
    return out_name;
}

void *EnbMcQueryVtableA_Destroy(void *self_raw) {
    return enb_mc_destroy_query_vtable(self_raw, gEnbData_Table_586);
}

void *EnbMcQueryVtableB_Destroy(void *self_raw) {
    return enb_mc_destroy_query_vtable(self_raw, gEnbData_Table_587);
}

void *EnbMcQueryVtableC_Destroy(void *self_raw) {
    return enb_mc_destroy_query_vtable(self_raw, gEnbData_Table_588);
}

void *EnbMcQueryVtableD_Destroy(void *self_raw) {
    return enb_mc_destroy_query_vtable(self_raw, gEnbData_Table_589);
}

void *EnbMcQueryVtableE_Destroy(void *self_raw) {
    return enb_mc_destroy_query_vtable(self_raw, gEnbData_Table_590);
}

void *EnbMcTaskHost_Destroy(void *self_raw, s16 delete_flag) {
    EnbMcTaskHostView *host = (EnbMcTaskHostView *)self_raw;
    if (host != NULL) {
        void *sub = &host->sub_vtable_14;
        if (sub != NULL) {
            void *node = &host->sub_node_vtable_18;
            host->sub_vtable_14 = kEnbGhostSoundSubB_Vtable;
            host->sub_node_flag_20 = 0;
            if (node != NULL) {
                host->sub_node_vtable_18 = kEnbGhostSoundSubA_Vtable;
            }
            if (node != NULL) {
                host->sub_node_vtable_18 = kEnbMapGridSlot_Vtable;
            }
        }
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(host);
        }
    }
    return self_raw;
}

void *EnbMcSlotTimestamp_Reset(void *ts_raw) {
    EnbMcTimestampView *ts = (EnbMcTimestampView *)ts_raw;
    ts->part_04 = 0;
    ts->part_06 = 0;
    ts->part_08 = 0;
    ts->part_0A = 0;
    return ts_raw;
}

void *EnbMcDir_Reset(void *dir_raw) {
    EnbDocMcDir *dir = (EnbDocMcDir *)dir_raw;
    dir->entries = NULL;
    dir->count = 0;
    return dir_raw;
}

void *EnbMcHeader_Init(void *hdr_raw) {
    EnbDocMcHeader *hdr = (EnbDocMcHeader *)hdr_raw;
    s32 i;

    for (i = 0; i < 8; i++) {
        EnbDocMcSlotSummary *slot = &hdr->slots[i];
        slot->map_id = 0;
        slot->area_id = 0;
        slot->play_time = 0.0f;
        slot->save_flags = 0;
        CRT__memset(slot->reserved_0c, 0, sizeof(slot->reserved_0c));
    }

    hdr->magic = 0x00334E45U;
    hdr->reserved_04 = 0x20031119U;
    hdr->slot_mask = 0;
    hdr->slot_tag = 0;
    CRT__memset(hdr->reserved_10, 0, sizeof(hdr->reserved_10));

    for (i = 0; i < 8; i++) {
        EnbDocMcSlotSummary *slot = &hdr->slots[i];
        slot->map_id = 0;
        slot->area_id = 0;
        slot->play_time = 0.0f;
        slot->save_flags = 0;
        CRT__memset(slot->reserved_0c, 0, sizeof(slot->reserved_0c));
    }
    return hdr_raw;
}

void EnbMcHelper_NoopA(void) {
}

void EnbMcHelper_NoopB(void) {
}

s32 EnbMcDir_ContainsFormattedEntry(const void *dir_raw, const char *fmt, ...) {
    const EnbDocMcDir *dir = (const EnbDocMcDir *)dir_raw;
    char path_buf[0x80];
    const EnbDocMcDirEntry *found;
    const EnbDocMcDirEntry *end;
    va_list args;

    enb_mc_copy_bounded_127(path_buf, kEnbStr_EmptyName128);

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(path_buf, 0x80, fmt, args);
        EnbStr_Advance128(path_buf, 0x7F)[0] = '\0';
    } else {
        EnbStr_Advance128(path_buf, 0)[0] = '\0';
    }
    va_end(args);

    found = EnbMcDir_FindEntry(dir, path_buf);
    end = dir->entries + dir->count;
    return (found != end) ? 1 : 0;
}

const EnbDocMcDirEntry *EnbMcDir_FindEntry(
    const EnbDocMcDir *dir, const char *filename) {
    char path_buf[0x80];
    const char *base;
    const EnbDocMcDirEntry *cur;
    const EnbDocMcDirEntry *end;

    enb_mc_copy_bounded_127(path_buf, kEnbStr_EmptyName128);
    if (filename != NULL) {
        CRT__strncpy(path_buf, filename, 0x7F);
        EnbStr_Advance128(path_buf, 0x7F)[0] = '\0';
    } else {
        EnbStr_Advance128(path_buf, 0)[0] = '\0';
    }

    base = EnbPath_Basename(path_buf);
    end = dir->entries + dir->count;
    for (cur = dir->entries; cur != end; cur++) {
        if (strcmp(base, (const char *)cur + 0x20) == 0) {
            return cur;
        }
    }
    return end;
}

void *EnbMcDir_BindBuffer(
    void *dir_raw, void *entries_buf, s32 max_entries) {
    EnbDocMcDir *dir = (EnbDocMcDir *)dir_raw;
    dir->entries = (EnbDocMcDirEntry *)entries_buf;
    dir->count = max_entries;
    return dir_raw;
}

s32 EnbMcAsyncTask_GetLastSyncResult(void) {
    return gEnbMemCard_LastSyncResult;
}

void EnbMcAsyncTask_RequestMkdir(void *task_raw, const char *dir_path) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    EnbMcMgrView *mgr = task->mc_mgr_04;
    enb_mc_notify_if_err(
        task, EnbMemCard_RequestMkdir(mgr->port_00, mgr->slot_04, dir_path));
}

void EnbMcAsyncTask_RequestFormat(void *task_raw) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    EnbMcMgrView *mgr = task->mc_mgr_04;
    enb_mc_notify_if_err(task, EnbMemCard_RequestFormat(mgr->port_00, mgr->slot_04));
}

void EnbMcAsyncTask_RequestWriteFile(
    void *task_raw, const char *path, const void *data, s32 size) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    EnbMcMgrView *mgr = task->mc_mgr_04;
    enb_mc_notify_if_err(
        task,
        EnbMemCard_RequestWriteFile(mgr->port_00, mgr->slot_04, path, data, size));
}

void EnbMcAsyncTask_RequestReadSlot(
    void *task_raw, const char *path, void *dst_buf, s32 size) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    EnbMcMgrView *mgr = task->mc_mgr_04;
    enb_mc_notify_if_err(
        task,
        EnbMemCard_RequestReadSlot(mgr->port_00, mgr->slot_04, path, dst_buf, size));
}

void EnbMcAsyncTask_RequestWriteSlot(
    void *task_raw, const char *path, const void *src_buf, s32 size) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    EnbMcMgrView *mgr = task->mc_mgr_04;
    enb_mc_notify_if_err(
        task,
        EnbMemCard_RequestWriteSlot(mgr->port_00, mgr->slot_04, path, src_buf, size));
}

void EnbMcAsyncTask_RequestGetDir(
    void *task_raw, const char *path, void *dir_table_raw, s32 max_entries) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    EnbMcMgrView *mgr = task->mc_mgr_04;
    EnbMcDirGetEntry *entries = (EnbMcDirGetEntry *)dir_table_raw;
    s32 i;

    for (i = 0; i < max_entries; i++) {
        EnbMcDirGetEntry *entry = &entries[i];
        CRT__memset(entry->create_time, 0, 8);
        CRT__memset(entry->modify_time, 0, 8);
        entry->size_bytes = 0;
        entry->attr = 0;
        CRT__memset(entry->name, 0, 0x20);
        entry->reserved_1c = 0;
    }

    enb_mc_notify_if_err(
        task,
        EnbMemCard_RequestGetDir(
            mgr->port_00, mgr->slot_04, path, 0, max_entries, dir_table_raw));
}

void EnbMcAsyncTask_RequestGetInfo(void *task_raw) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    EnbMcMgrView *mgr = task->mc_mgr_04;
    enb_mc_notify_if_err(task, EnbMemCard_RequestGetInfo(mgr->port_00, mgr->slot_04));
}

void EnbMcAsyncTask_StepUpdate(void *task_raw) {
    EnbMcAsyncTaskView *task = (EnbMcAsyncTaskView *)task_raw;
    s32 active_flag = EnbMemCard_Update();
    s32 err_code = EnbMemCard_GetErrorState();
    EnbMcMgrView *mgr;
    s32 prev_mode;
    u32 mapped_mode;
    s32 port;
    s32 slot;
    s32 cur_mode;

    if (active_flag > 0) {
        return;
    }

    mgr = task->mc_mgr_04;
    prev_mode = mgr->card_mode_08;
    mapped_mode = (active_flag != 0) ? ((u32)enb_mc_map_error_code(err_code) & 0xFFU) : 0U;

    slot = mgr->slot_04;
    port = mgr->port_00;

    if (mapped_mode == 2U) {
        s32 zero = 0;
        mgr->card_mode_08 = 0;
        mgr->card_active_0C = 0;
        mgr->free_space_10 =
            *EnbMath_MaxS32Ptr((const s32 *)(const void *)kEnbRoData_Table_1336, &zero);
    } else if (mapped_mode == 3U) {
        s32 zero = 0;
        mgr->card_mode_08 = 2;
        mgr->card_active_0C = 0;
        mgr->free_space_10 =
            *EnbMath_MaxS32Ptr((const s32 *)(const void *)kEnbRoData_Table_1336, &zero);
    } else {
        s32 space = EnbMemCard_CheckSlotSpace(port, slot);
        s32 active = EnbMemCard_GetSlotActive(port, slot);
        s32 card_mode = EnbMemCard_GetSlotMode(port, slot);
        mgr = task->mc_mgr_04;
        mgr->card_mode_08 = card_mode;
        mgr->card_active_0C = active;
        mgr->free_space_10 =
            *EnbMath_MaxS32Ptr((const s32 *)(const void *)kEnbRoData_Table_1336, &space);
    }

    cur_mode = task->mc_mgr_04->card_mode_08;
    if (cur_mode != prev_mode) {
        if (cur_mode == 2 && prev_mode != 2) {
            task->vtable_00->on_card_changed_to_2(task);
        } else if (prev_mode == 2 && cur_mode != 2) {
            task->vtable_00->on_card_left_2(task);
        }
    }

    if (active_flag == 0) {
        task->vtable_00->on_complete(task);
    } else {
        s32 notify_code = enb_mc_map_error_code(err_code);
        task->vtable_00->on_error(task, notify_code);
    }
}

void *EnbMcAsyncTask_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL) {
        *(const void **)self_raw = kEnbSingletonController_Vtable;
        gEnbSingleton_ControllerPtr = NULL;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}

void EnbMcTaskHost_Broadcast(
    void *host_raw, u32 target_id, u32 msg_id, void *param_raw) {
    EnbMcTaskHostView *host = (EnbMcTaskHostView *)host_raw;
    EnbPlayerSubsysGroup_Broadcast(&host->sub_vtable_14, target_id, msg_id, param_raw);
}

void *EnbMcTaskHost_Construct(
    void *host_raw, const void *vtable_raw, void *mc_mgr_raw) {
    EnbMcTaskHostView *host = (EnbMcTaskHostView *)host_raw;
    host->vtable_00 = (const EnbMcAsyncTaskVtable *)vtable_raw;
    host->mc_mgr_04 = (EnbMcMgrView *)mc_mgr_raw;
    host->state_08 = 0;
    host->state_0C = 0;
    host->state_10 = 0;
    host->sub_vtable_14 = kEnbGhostSoundSubB_Vtable;
    host->sub_node_vtable_18 = kEnbMapGridSlot_Vtable;
    host->sub_node_parent_1C = &host->sub_host_id_24;
    host->sub_node_flag_20 = 0;
    host->sub_host_id_24 = 4;
    host->sub_node_vtable_18 = kEnbGhostSoundSubA_Vtable;
    return host_raw;
}
