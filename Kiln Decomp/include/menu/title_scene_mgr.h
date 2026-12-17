#ifndef MENU_TITLE_SCENE_MGR_H
#define MENU_TITLE_SCENE_MGR_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbTitleSceneListObj {
    const void *vtable;             /* +0x000 */
    const void *sub_vtable_04;      /* +0x004 */
    u32 pad_08[2];                  /* +0x008 */
    const void *stay_entry_vt;      /* +0x010 */
    u8 stay_entry_body[0x50];       /* +0x014 */
    const void *stay_node_vt;       /* +0x060 */
    u8 stay_node_body[0x150];       /* +0x064 */
    u8 bind_flag_1b0;               /* +0x1B0 */
    u8 pad_1b1[3];                  /* +0x1B1 */
    u8 bind_handle_1b4[0x14];       /* +0x1B4 */
    u8 bind_slot_1c8[0x10];         /* +0x1C8 */
    const void *region_arr_vt_1d8;  /* +0x1D8 */
    u32 pad_1dc;                    /* +0x1DC */
    EnbGhostRegionEntryA regions[2];/* +0x1E0 */
    u32 pad_2d0[2];                 /* +0x2D0 */
    const void *viewport_vt_2d8;    /* +0x2D8 */
    u8 viewport_pre_2dc[0x6C];      /* +0x2DC */
    u8 alist_348[0x23C];            /* +0x348 */
    u8 stream_584[0x118];           /* +0x584 */
    u8 table_69c[0x18C];            /* +0x69C */
    const void *cursor_vt_828;      /* +0x828 */
    u8 pad_82c[0x74];               /* +0x82C */
    const void *sub_mgr_vt_8a0;     /* +0x8A0 */
    const void *sub_mgr_ext_8a4;    /* +0x8A4 */
    u8 sub_mgr_pre_8a8[0x08];       /* +0x8A8 */
    u8 sub_slot_list_8b0[0x100];    /* +0x8B0 */
    u8 sub_zone_9b0[0x550];         /* +0x9B0 */
    u8 sub_vmd_f00[0x80];           /* +0xF00 */
} EnbTitleSceneListObj;

typedef struct EnbTitleSceneHostObj {
    const void *vtable;             /* +0x000 */
    const void *sub_vtable_04;      /* +0x004 */
    u32 pad_08[2];                  /* +0x008 */
    const void *stay_entry_vt;      /* +0x010 */
    u8 stay_entry_body[0x50];       /* +0x014 */
    const void *stay_node_vt;       /* +0x060 */
    u8 stay_node_body[0x150];       /* +0x064 */
    const void *host_vt_1b0;        /* +0x1B0 */
    u8 bind_flag_1b4;               /* +0x1B4 */
    u8 pad_1b5[3];                  /* +0x1B5 */
    u8 bind_handle_1b8[0x14];       /* +0x1B8 */
    u8 bind_slot_1cc[0x14];         /* +0x1CC */
    const void *region_arr_vt_1e0;  /* +0x1E0 */
    u32 pad_1e4;                    /* +0x1E4 */
    EnbGhostRegionEntryA regions[2];/* +0x1E8 */
    u32 pad_2d8[2];                 /* +0x2D8 */
    const void *viewport_vt_2e0;    /* +0x2E0 */
    u8 viewport_pre_2e4[0x6C];      /* +0x2E4 */
    u8 alist_350[0x23C];            /* +0x350 */
    u8 stream_58c[0x118];           /* +0x58C */
    u8 table_6a4[0x18C];            /* +0x6A4 */
    const void *cursor_vt_830;      /* +0x830 */
} EnbTitleSceneHostObj;

typedef struct EnbTitleSubDestructVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
} EnbTitleSubDestructVtable;

typedef struct EnbTitleSubDestructHost {
    const EnbTitleSubDestructVtable *vtable; /* +0x00 */
} EnbTitleSubDestructHost;

typedef struct EnbTitleSceneMgrObj {
    const void *vtable;             /* +0x00 */
    u8 sub_vtable_04[0x28];         /* +0x04 */
    void *doc_ptr;                  /* +0x2C */
    s32 saved_mode;                 /* +0x30 */
    void *scenes[4];                /* +0x34..+0x40 (option, slot, menu, movie) */
    u8 scene_slots_44[0x10];        /* +0x44 */
} EnbTitleSceneMgrObj;

const char *EnbTitleSceneList_GetTypeName(void *self_raw);
void EnbTitleSceneMgr_SubmitSubOverlay(void *self_raw, void *render_ctx);
void EnbMovieSub_ClearMem(void *scene_raw);
void *EnbTitleMenu_Destroy(void *self_raw, s16 delete_flag);
void *EnbTitleSceneList_Destroy(void *self_raw, s16 delete_flag);
void *EnbTitleSceneHost_Destroy(void *self_raw, s16 delete_flag);
void EnbTitleSceneMgr_SelectScene(void *mgr_raw);
void EnbTitleSceneMgr_LeaveMenuAlt(void *mgr_raw);
void EnbTitleSceneMgr_LeaveMenu(void *mgr_raw);
void EnbTitleSceneMgr_EnterSavedMenu(void *mgr_raw);
void EnbTitleSceneMgr_EnterSubMenu(void *mgr_raw);
void EnbTitleSceneMgr_EnqueueRender(void *mgr_raw);
void EnbTitleSceneMgr_OnEnter(void *mgr_raw);

#endif /* MENU_TITLE_SCENE_MGR_H */
