#ifndef ENB_MENU_ENDING_SCENE_CTRL_H
#define ENB_MENU_ENDING_SCENE_CTRL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbEndingDramaViewVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
} EnbEndingDramaViewVtable;

typedef struct EnbEndingDramaView {
    const EnbEndingDramaViewVtable *vtable; /* +0x00 */
} EnbEndingDramaView;

typedef struct EnbEndingWorldSub {
    u8 reserved_00[0x10];
    u8 voice_sub_10[4]; /* +0x10 */
} EnbEndingWorldSub;

typedef struct EnbEndingStaySlotEntry {
    void *scene_ptr;
    u32 tag_word;
} EnbEndingStaySlotEntry;

typedef struct EnbEndingStaySlotList {
    const void *vtable;                  /* +0x00 */
    EnbEndingStaySlotEntry *entries;     /* +0x04 */
    s32 count;                           /* +0x08 */
    s32 capacity;                        /* +0x0C */
    EnbEndingStaySlotEntry inline_entries[8]; /* +0x10 */
} EnbEndingStaySlotList;

typedef struct EnbEndingStayLinkList {
    const void *vtable;                  /* +0x00 */
    void *items;                         /* +0x04 */
    s32 count;                           /* +0x08 */
    s32 capacity;                        /* +0x0C */
    u8 inline_storage[0x140];            /* +0x10 */
} EnbEndingStayLinkList;

typedef struct EnbEndingSceneMgr {
    const void *vtable;                  /* +0x000 */
    const void *sub_vtable_04;           /* +0x004 */
    u8 reserved_08[0x08];                /* +0x008 */
    EnbEndingStaySlotList list_10;       /* +0x010 */
    EnbEndingStayLinkList links_60;      /* +0x060 */
    s32 cutscene_idx_1b0;                /* +0x1B0 */
    u8 unload_flag_1b4;                  /* +0x1B4 */
    u8 pad_1b5[3];                       /* +0x1B5 */
    EnbEndingWorldSub *world_1b8;        /* +0x1B8 */
    EnbEndingDramaView *drama_view_1bc;  /* +0x1BC */
} EnbEndingSceneMgr;

typedef struct EnbEndingSceneObj {
    const void *vtable;                  /* +0x00 */
    const void *sub_vtable_04;           /* +0x04 */
    u8 reserved_08[0x24];                /* +0x08 */
    void *stay_sub_2c;                   /* +0x2C */
    u32 slot_30;                         /* +0x30 */
    u32 slot_34;                         /* +0x34 */
    u32 slot_38;                         /* +0x38 */
    u32 slot_3c;                         /* +0x3C */
    u32 slot_40;                         /* +0x40 */
    u32 slot_44;                         /* +0x44 */
} EnbEndingSceneObj;

typedef struct EnbEndingCutsceneEntry {
    u8 header_00[2];                     /* +0x00 */
    char scene_name[0x32];               /* +0x02 */
} EnbEndingCutsceneEntry;

STATIC_ASSERT(sizeof(EnbEndingCutsceneEntry) == 0x34, "EnbEndingCutsceneEntry size");

/* 0x002683A0 */
void *EnbEndingScene_Construct(void *scene_raw, void *stay_sub_raw);
/* 0x00268450 */
const char *EnbEndingScene_GetTypeName(void);
/* 0x00268460 */
s32 EnbEndingScene_OnExit(void *scene_raw);
/* 0x00268470 */
void EnbEndingSceneMgr_OnExit(void *mgr_raw);
/* 0x002684D0 */
f32 EnbEndingSceneMgr_Step(void *mgr_raw, void *input_raw, f32 dt);
/* 0x002684E0 */
void EnbEndingSceneMgr_OnEnter(void *mgr_raw);
/* 0x00268640 */
void *EnbEndingSceneMgr_Construct(void *mgr_raw, u32 channel_id, void *world_raw, s32 unload_flag);
/* 0x00268760 */
const char *EnbEndingSceneMgr_GetTypeName(void);
/* 0x00268770 */
void *EnbEndingSceneMgr_DestroySubThunk(void *sub_raw, s16 delete_flag);
/* 0x00268780 */
void *EnbEndingScene_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* ENB_MENU_ENDING_SCENE_CTRL_H */
