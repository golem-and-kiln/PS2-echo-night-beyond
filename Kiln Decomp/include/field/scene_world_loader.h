#ifndef ENB_FIELD_SCENE_WORLD_LOADER_H
#define ENB_FIELD_SCENE_WORLD_LOADER_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbTitleSceneMgrView {
    const void *vtable;    /* +0x000 */
    void *stream_slots;    /* +0x004 */
    u32 stream_count;      /* +0x008 */
    u8 stream_owned;       /* +0x00C */
    u8 align_0d[3];        /* +0x00D..+0x00F */
    u32 active_state;      /* +0x010 */
    u8 ready_flag;         /* +0x014 */
    u8 align_15[3];        /* +0x015..+0x017 */
    u8 camera_block[0xC4C]; /* +0x018..+0xC63 */
    u32 tail_state;        /* +0xC64 */
    u8 tail_mgr[0x44];     /* +0xC68 */
} EnbTitleSceneMgrView;

typedef struct EnbGhostSceneCleanupSubVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
    u32 reserved_0c;
    void (*release_slot)(void *self, s32 flag); /* +0x10 */
} EnbGhostSceneCleanupSubVtable;

typedef struct EnbGhostSceneCleanupSubObj {
    const EnbGhostSceneCleanupSubVtable *vtable; /* +0x00 */
} EnbGhostSceneCleanupSubObj;

typedef struct EnbGhostSceneCleanupObj {
    u8 reserved_00[0x144];                    /* +0x000..+0x143 */
    EnbGhostSceneCleanupSubObj *sub_a;        /* +0x144 */
    EnbGhostSceneCleanupSubObj *sub_b;        /* +0x148 */
    u32 reserved_14c;                         /* +0x14C */
    EnbGhostSceneCleanupSubObj *sub_c;        /* +0x150 */
} EnbGhostSceneCleanupObj;

typedef struct EnbSceneLoaderBaseSlotVtable {
    u32 reserved_00[3];
    void (*load_menu_map)(void *self, const char *path); /* +0x0C */
} EnbSceneLoaderBaseSlotVtable;

typedef struct EnbSceneItemParamHeader {
    s32 count;          /* +0x00 */
    u32 reserved[3];    /* +0x04..+0x0F */
    u8 entries[1];      /* +0x10 */
} EnbSceneItemParamHeader;

typedef struct EnbSceneDataLoaderView {
    const void *vtable;                              /* +0x000 */
    const EnbSceneLoaderBaseSlotVtable *base_vtable; /* +0x004 */
    u8 body_08[0x968];                               /* +0x008..+0x96F */
    u8 fmg_bank_a[0x30];                             /* +0x970..+0x99F */
    EnbDynArrayS32 route_ids;                        /* +0x9A0..+0x9BB */
    u8 route_vec[0x1C];                              /* +0x9BC..+0x9D7 */
    u8 fmg_bank_b[0x30];                             /* +0x9D8..+0xA07 */
    void *item_entries;                              /* +0xA08 */
    s32 item_count;                                  /* +0xA0C */
    u8 item_owned;                                   /* +0xA10 */
    u8 align_a11[3];                                 /* +0xA11..+0xA13 */
    EnbOwnedMemBuf item_buf;                         /* +0xA14..+0xA23 */
    u32 task_param;                                  /* +0xA24 */
    EnbOwnedMemBuf extra_buf;                        /* +0xA28..+0xA37 */
    void *slot_ptrs[2];                              /* +0xA38..+0xA3F */
} EnbSceneDataLoaderView;

typedef struct EnbWorldSoundStreamSlot {
    s32 state; /* +0x00 */
} EnbWorldSoundStreamSlot;

typedef struct EnbMainGameSceneMgrInitView {
    u32 active_state;       /* +0x00 */
    u32 secondary_state;    /* +0x04 */
    EnbOwnedMemBuf buf_a;   /* +0x08 */
    EnbOwnedMemBuf buf_b;   /* +0x1C */
    u8 reserved_2c[0x10];   /* +0x2C..+0x3B */
    u32 tail_state;         /* +0x3C */
} EnbMainGameSceneMgrInitView;

typedef struct EnbPastVisionSceneTable {
    EnbSceneManifestEntry *entries; /* +0x00 */
    u32 count;                      /* +0x04 */
} EnbPastVisionSceneTable;

typedef struct EnbPastVisionCamView {
    u8 reserved_00[0x10];              /* +0x00..+0x0F */
    void *world_scene;                 /* +0x10 */
    EnbGhostSceneCleanupSubObj *view;  /* +0x14 */
} EnbPastVisionCamView;

typedef struct EnbSceneDrawHookSubObj {
    const void *vtable; /* +0x00 */
} EnbSceneDrawHookSubObj;

typedef struct EnbWorldCamCtrlView {
    u32 reserved_00[2]; /* +0x00..+0x07 */
    u32 ready_state;    /* +0x08 */
} EnbWorldCamCtrlView;

void *EnbTitleSceneManager_Construct(void *mgr_raw, EnbDocument *doc);
void EnbGhostSceneObj_Cleanup(void *scene_obj);
void EnbSceneDataLoader_ResetStayStorage(void *loader);
s32 EnbSceneDataLoader_GetResourceByName(void *loader, const void *out_name, void *in_name);
void *EnbSceneDataLoader_PreDestroyHook(void *self_raw);
void EnbSceneDataLoader_LoadSaveDataTxt(void *loader);
void EnbSceneDataLoader_InitWorldTables(void *stay_fog);
s32 EnbWorldSoundStream_Pause(void *stream_slot_raw);
void *EnbMainGameSceneManager_Construct(void *mgr_raw, EnbDocument *doc);
s32 EnbPastVisionCam_SelectScene(void *obj, s32 scene_id);
void EnbSceneDrawHook_Init(void *hook_obj);
void EnbSceneDrawHookSub_Init(void *sub_obj);
s32 EnbWorldCamCtrl_IsReady(void *cam_ctrl);
void EnbHudFont_CalcTextBounds(f32 *out_w, f32 *out_h, const void *text_ptr, s32 unused_flag);
void EnbHudFont_SyncCursorRange(void *min_ptr, void *max_ptr);
void EnbHudFont_ApplyAlignFlags(u32 flags);
void EnbHudFont_SetCharSpacing(f32 x_gap, f32 y_gap);

#endif
