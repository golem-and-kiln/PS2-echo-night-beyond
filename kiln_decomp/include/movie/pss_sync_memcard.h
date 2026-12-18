#ifndef MOVIE_PSS_SYNC_MEMCARD_H
#define MOVIE_PSS_SYNC_MEMCARD_H

#include "common.h"
#include "types/all_types.h"


typedef struct EnbMemCardTaskVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
    void (*step)(void *self);                       /* +0x0C */
    void (*on_start)(void *self);                   /* +0x10 */
} EnbMemCardTaskVtable;

typedef struct EnbMemCardSlotInfo {
    s32 port;                           /* +0x00 */
    s32 slot;                           /* +0x04 */
    s32 card_type;                      /* +0x08 */
    s32 formatted;                      /* +0x0C */
    s32 free_clusters;                  /* +0x10 */
} EnbMemCardSlotInfo;

typedef struct EnbMemCardTask {
    const EnbMemCardTaskVtable *vtable; /* +0x00 */
    EnbMemCardSlotInfo *port_slot;      /* +0x04 */
    u8 done_flag;                       /* +0x08 */
    u8 pad_09[3];                       /* +0x09 */
    s32 phase;                          /* +0x0C */
    union {
        EnbDocSaveSlotList *slot_list;
        s32 slot_idx;
    } param10;                          /* +0x10 */
    union {
        char scan_path[32];             /* +0x14 for ScanTask */
        struct {
            EnbDocument *doc;           /* +0x14 for Load/SaveTask */
            char path[32];              /* +0x18 for Load/SaveTask */
            EnbDocSaveSlotList *slot_list; /* +0x38 for SaveTask */
        } io;
    } data;
} EnbMemCardTask;

typedef struct EnbMemCardManager {
    s32 locked_port;                    /* +0x00 */
    s32 active_port;                    /* +0x04 */
    EnbMemCardTask *active_task;        /* +0x08 */
    u8 reserved_0c[0x34];               /* +0x0C */
    EnbMemCardTask inline_task;         /* +0x40 */
} EnbMemCardManager;

typedef struct EnbMemCardFsVtable {
    u32 reserved_00[5];
    void (*read_file)(void *fs, void *dst_buf, const char *path, s32 mode); /* +0x14 */
    u32 reserved_18;
    s32 (*get_file_size)(void *fs, const char *path);                       /* +0x1C */
} EnbMemCardFsVtable;

typedef struct EnbMemCardFsObj {
    const EnbMemCardFsVtable *vtable;
} EnbMemCardFsObj;

void *EnbMemCardTask_Destroy(void *self_raw, s16 delete_flag);
void EnbMemCardCheckTask_OnStart(void *task_raw);
void EnbMemCardCheckTask_Step(void *task_raw);
void EnbMemCardScanTask_OnStart(void *task_raw);
void EnbMemCardScanTask_Step(void *task_raw);
void EnbMemCardScanTask_CaseChdir(void *task_raw, void *slot_info_raw);
void EnbMemCardScanTask_CaseCheckSpace(void *task_raw);
void EnbMemCardScanTask_CaseReadHeader(void *task_raw, void *slot_info_raw);
void EnbMemCardLoadTask_OnStart(void *task_raw);
void EnbMemCardLoadTask_Step(void *task_raw);
void EnbMemCardSaveTask_OnStart(void *task_raw);
void EnbMemCardSaveTask_Step(void *task_raw);
void EnbMemCardSaveTask_CaseChdir(void *task_raw);
void EnbMemCardSaveTask_CaseFormat(void *task_raw);
void EnbMemCardSaveTask_CaseClearMaskAndWriteHdr(void *task_raw, void *slot_info_raw);
void EnbMemCardSaveTask_CaseWriteIconFile(void *task_raw, const void *dir_table_raw);
void EnbMemCardSaveTask_CaseWriteIconSys(void *task_raw, const void *dir_table_raw);
void *EnbMemCardSaveTask_Init(void *task_raw, void *slot_ctx_raw, s32 slot_idx, void *doc_raw, void *slot_list_raw);
void EnbMemCardProbeTask_OnStart(void *task_raw);
void EnbMemCardProbeTask_Step(void *task_raw);
void EnbMemCardTask_NotifyComplete(void *task_raw);
void EnbMemCardTask_NotifyStart(void *task_raw);
void *EnbMemCardManager_AllocScanTask(void *mc_mgr_raw, s32 port, void *slot_list_raw);
void *EnbMemCardManager_AllocLoadTask(void *mc_mgr_raw, s32 port, s32 slot_idx, void *doc_raw);
void EnbMemCardManager_UnregisterListener(void *mc_mgr_raw, void *listener_raw);
void EnbMemCardManager_RegisterListener(void *mc_mgr_raw, void *listener_raw);
void *EnbMemCardManager_GetSlotInfo(void *mc_mgr_raw, s32 port);
s32 EnbMemCardManager_StartCheck(void *mc_mgr_raw, s32 port);
s32 EnbMemCardManager_StartScan(void *mc_mgr_raw, s32 port, void *slot_list_raw);
s32 EnbMemCardManager_StartLoad(void *mc_mgr_raw, s32 port, s32 slot_idx, void *doc_raw);
s32 EnbMemCardManager_StartSave(void *mc_mgr_raw, s32 port, s32 slot_idx, void *doc_raw, void *slot_list_raw);
void EnbMemCardManager_UnlockPort(void *mc_mgr_raw);
void EnbMemCardManager_LockPort(void *mc_mgr_raw, s32 port);
s32 EnbMemCardManager_Update(void *mc_mgr, f32 dt);
s32 EnbMemCardManager_Init(void *mc_mgr);

#endif /* MOVIE_PSS_SYNC_MEMCARD_H */
