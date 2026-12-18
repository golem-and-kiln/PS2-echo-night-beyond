#ifndef MENU_SAVE_LOAD_SCENES_H
#define MENU_SAVE_LOAD_SCENES_H

#include "common.h"
#include "types/all_types.h"


typedef struct EnbSaveLoadCursorVtable {
    u32 reserved_00[7];
    void (*reset_or_activate)(void *self, s32 param); /* +0x1C */
} EnbSaveLoadCursorVtable;

typedef struct EnbSaveLoadSubSlot {
    const void *vtable;                 /* +0x000 */
    const void *sub_vtable_04;          /* +0x004 */
    u8 reserved_08[0x1AC];              /* +0x008 */
    u8 region_node_1b4[0x550];          /* +0x1B4 */
    u8 vmd_group_704[0x70];             /* +0x704 */
    u8 title_mgr_774[0x7FC];            /* +0x774 */
    u8 stay_slot_list_f70[0x214];       /* +0xF70 */
    EnbDocSaveSlotList *slot_list_1184; /* +0x1184 */
    u8 reserved_1188[0x0C];             /* +0x1188 */
    u8 archive_handle_1194[0x1C];       /* +0x1194 */
} EnbSaveLoadSubSlot;

typedef struct EnbSaveWorldDocView {
    u8 pad_00[0x22F0];
    void *active_doc;
} EnbSaveWorldDocView;

typedef struct EnbSlotScene {
    const void *vtable;                 /* +0x000 */
    const void *sub_vtable_04;          /* +0x004 */
    u8 reserved_08[0x08];               /* +0x008 */
    u8 stay_entry_10[0x50];             /* +0x010 */
    u8 stay_node_60[0x150];             /* +0x060 */
    u8 anim_active_1b0;                 /* +0x1B0 */
    u8 pad_1b1[3];                      /* +0x1B1 */
    u8 file_handle_1b4[0x14];           /* +0x1B4 */
    u8 task_desc_1c8[0x0C];             /* +0x1C8 */
    void *doc_ptr_1d4;                  /* +0x1D4 */
    const void *region_arr_vt_1d8;      /* +0x1D8 */
    u32 region_pad_1dc;                 /* +0x1DC */
    EnbGhostRegionEntryA regions_1e0[2];/* +0x1E0 */
    u32 pad_2d0[2];                     /* +0x2D0 */
    const void *viewport_vt_2d8;        /* +0x2D8 */
    u8 viewport_pre_2dc[0x6C];          /* +0x2DC */
    u8 chan_desc_348[0x0C];             /* +0x348 */
    u8 widget_arr_354[0x230];           /* +0x354 */
    u8 inline_stream_584[0x118];        /* +0x584 */
    u8 menu_layout_69c[0x18C];          /* +0x69C */
    const EnbSaveLoadCursorVtable *cursor_vt_828; /* +0x828 */
    u32 cursor_word_82c;                /* +0x82C */
    u32 cursor_word_830;                /* +0x830 */
    u32 cursor_word_834;                /* +0x834 */
    u32 cursor_word_838;                /* +0x838 */
    u8 cursor_flag_83c;                 /* +0x83C */
    u8 pad_83d[3];                      /* +0x83D */
    void *cursor_clamp_840;             /* +0x840 */
    u8 cursor_rest_844[0x1C];           /* +0x844 */
    u32 cursor_state_860;               /* +0x860 */
    u8 cursor_tail_864[0x14];           /* +0x864 */
    u8 cursor_storage_878[0x20];        /* +0x878 */
    EnbSaveLoadSubSlot *sub_slot_898;   /* +0x898 */
    u8 save_mode_89c;                   /* +0x89C */
    u8 pad_89d[3];                      /* +0x89D */
    u8 title_mgr_8a0[0x7FC];            /* +0x8A0 */
    EnbPtmf step_cb_109c;               /* +0x109C */
    u32 pad_10a8;                       /* +0x10A8 */
    u8 memcard_busy_10ac;               /* +0x10AC */
    u8 pad_10ad[3];                     /* +0x10AD */
    u8 pad_10b0[0x0C];                  /* +0x10B0 */
    EnbSceneRenderTint tint_10bc;       /* +0x10BC */
    u8 slot_list_10d8[0x1E0];           /* +0x10D8 */
} EnbSlotScene;

typedef struct EnbSaveScene {
    const void *vtable;                 /* +0x000 */
    const void *sub_vtable_04;          /* +0x004 */
    u8 reserved_08[0x08];               /* +0x008 */
    u8 list_10[0x50];                   /* +0x010 */
    u8 links_60[0x150];                 /* +0x060 */
    u8 push_active_1b0;                 /* +0x1B0 */
    u8 pad_1b1[3];                      /* +0x1B1 */
    u8 file_handle_1b4[0x14];           /* +0x1B4 */
    EnbTaggedTaskDescriptor task_desc_1c8; /* +0x1C8 */
    u8 title_mgr_1d4[0x7FC];            /* +0x1D4 */
    EnbSlotScene *slot_scene_9d0;       /* +0x9D0 */
} EnbSaveScene;

typedef struct EnbSaveLoadDestructibleVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
} EnbSaveLoadDestructibleVtable;

typedef struct EnbSaveLoadDestructible {
    const EnbSaveLoadDestructibleVtable *vtable;
} EnbSaveLoadDestructible;

/* SlotScene (Save/Load Slot Selector) */
void EnbSlotScene_Step(void *scene_raw, void *input_raw, f32 dt);
void EnbSlotScene_OnEnter(void *scene_raw);
void *EnbSlotScene_Construct(void *scene_raw, void *doc_ptr, s32 mode);
const void *EnbSlotScene_GetTypeId(void *scene_raw);
void EnbSlotScene_SubDrawThunk(void *sub_self_raw, void *render_ctx);
void *EnbSlotScene_SubDestroyThunk(void *sub_self_raw, s16 delete_flag);

/* SaveScene (In-Game Save Confirmation Scene) */
void EnbSaveScene_SubmitOverlay(void *unused_raw, void *render_ctx);
void EnbSaveScene_EnqueueRender(void *scene_raw);
void EnbEndCreditScene_CleanupSub(void *scene_raw);
void EnbSaveScene_OnExit(void *scene_raw);
void EnbSaveScene_Step(void *scene_raw, void *input_raw, f32 dt);
void EnbSaveScene_OnEnter(void *scene_raw);
void *EnbSaveScene_Construct(void *scene_raw);
const void *EnbSaveScene_GetTypeId(void *scene_raw);
void EnbSaveScene_SubmitOverlayThunk(void *sub_self_raw, void *render_ctx);
void *EnbSaveScene_DestroyThunk(void *sub_self_raw, s16 delete_flag);

/* Save/Load Slot Sub-Views */
void *EnbSaveLoadSubSlot_Destroy(void *self_raw, s16 delete_flag);
s32 EnbSaveLoadSubSlot_CountUsedSlots(const void *self_raw);
const void *EnbSaveLoadSubSlot_GetUsedSlotByOrder(const void *self_raw, s32 order_idx);
void *EnbSaveLoadSubSlot_FindUsedSlotEntry(void *self_raw, s32 order_idx);
void *EnbSaveSlotView_GetDefaultEntry(void *self_raw);
void *EnbSaveSlotView_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void *EnbSaveLoadSubSlot_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void EnbSaveSlotPanel_DrawThunk(void *sub_self_raw, void *render_ctx);
void *EnbSaveSlotPanel_DestroyThunk(void *sub_self_raw, s16 delete_flag);

#endif /* MENU_SAVE_LOAD_SCENES_H */
