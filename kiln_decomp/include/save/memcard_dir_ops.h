#ifndef ENB_SAVE_MEMCARD_DIR_OPS_H
#define ENB_SAVE_MEMCARD_DIR_OPS_H

#include "common.h"
#include "types/all_types.h"
#include "types/save.h"


typedef struct EnbMcDirGetEntry {
    u8 create_time[8];
    u8 modify_time[8];
    u32 size_bytes;
    u16 attr;
    u16 reserved_16;
    u32 reserved_18;
    u32 reserved_1c;
    u8 name[0x20];
} EnbMcDirGetEntry;

typedef struct EnbMcMgrView {
    s32 port_00;
    s32 slot_04;
    s32 card_mode_08;
    s32 card_active_0C;
    s32 free_space_10;
} EnbMcMgrView;

typedef struct EnbMcAsyncTaskVtable {
    const void *slot_00;
    const void *slot_04;
    const void *slot_08;
    void (*on_complete)(void *task_raw);
    void (*on_error)(void *task_raw, s32 err_group);
    void (*on_card_changed_to_2)(void *task_raw);
    void (*on_card_left_2)(void *task_raw);
} EnbMcAsyncTaskVtable;

typedef struct EnbMcAsyncTaskView {
    const EnbMcAsyncTaskVtable *vtable_00;
    EnbMcMgrView *mc_mgr_04;
} EnbMcAsyncTaskView;

typedef struct EnbMcTaskHostView {
    const EnbMcAsyncTaskVtable *vtable_00;
    EnbMcMgrView *mc_mgr_04;
    s32 state_08;
    s32 state_0C;
    s32 state_10;
    const void *sub_vtable_14;
    const void *sub_node_vtable_18;
    void *sub_node_parent_1C;
    u32 sub_node_flag_20;
    s32 sub_host_id_24;
} EnbMcTaskHostView;

typedef struct EnbMcTimestampView {
    u8 pad_00[4];
    s16 part_04;
    s16 part_06;
    s16 part_08;
    s16 part_0A;
} EnbMcTimestampView;

void *EnbMemCardManager_Construct(void *mc_mgr);
void EnbMcDir_FormatSaveSlotName(char *out_buf, s32 slot_idx);
const char *EnbPath_Basename(const char *path);
char *EnbMcDir_BuildSavePath(void *out_name, const char *fmt, ...);
void *EnbMcQueryVtableA_Destroy(void *self_raw);
void *EnbMcQueryVtableB_Destroy(void *self_raw);
void *EnbMcQueryVtableC_Destroy(void *self_raw);
void *EnbMcQueryVtableD_Destroy(void *self_raw);
void *EnbMcQueryVtableE_Destroy(void *self_raw);
void *EnbMcTaskHost_Destroy(void *self_raw, s16 delete_flag);
void *EnbMcSlotTimestamp_Reset(void *ts_raw);
void *EnbMcDir_Reset(void *dir_raw);
void *EnbMcHeader_Init(void *hdr_raw);
void EnbMcHelper_NoopA(void);
void EnbMcHelper_NoopB(void);
s32 EnbMcDir_ContainsFormattedEntry(const void *dir_raw, const char *fmt, ...);
const EnbDocMcDirEntry *EnbMcDir_FindEntry(const EnbDocMcDir *dir, const char *filename);
void *EnbMcDir_BindBuffer(void *dir_raw, void *entries_buf, s32 max_entries);
s32 EnbMcAsyncTask_GetLastSyncResult(void);
void EnbMcAsyncTask_RequestMkdir(void *task_raw, const char *dir_path);
void EnbMcAsyncTask_RequestFormat(void *task_raw);
void EnbMcAsyncTask_RequestWriteFile(
    void *task_raw, const char *path, const void *data, s32 size);
void EnbMcAsyncTask_RequestReadSlot(
    void *task_raw, const char *path, void *dst_buf, s32 size);
void EnbMcAsyncTask_RequestWriteSlot(
    void *task_raw, const char *path, const void *src_buf, s32 size);
void EnbMcAsyncTask_RequestGetDir(
    void *task_raw, const char *path, void *dir_table_raw, s32 max_entries);
void EnbMcAsyncTask_RequestGetInfo(void *task_raw);
void EnbMcAsyncTask_StepUpdate(void *task_raw);
void *EnbMcAsyncTask_Destroy(void *self_raw, s16 delete_flag);
void EnbMcTaskHost_Broadcast(
    void *host_raw, u32 target_id, u32 msg_id, void *param_raw);
void *EnbMcTaskHost_Construct(
    void *host_raw, const void *vtable_raw, void *mc_mgr_raw);

#endif /* ENB_SAVE_MEMCARD_DIR_OPS_H */
