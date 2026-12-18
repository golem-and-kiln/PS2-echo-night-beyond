#ifndef ENB_MENU_OPTION_SCENE_CTRL_H
#define ENB_MENU_OPTION_SCENE_CTRL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbOptionWidgetVtable {
    u32 reserved_00[7];
    void (*on_ready)(void *widget, s32 param); /* +0x1C */
} EnbOptionWidgetVtable;

typedef struct EnbOptionDtorVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
    u32 reserved_0c;
    void *(*destroy_slot10)(void *self, s16 delete_flag); /* +0x10 */
} EnbOptionDtorVtable;

typedef struct EnbOptionDtorHost {
    const EnbOptionDtorVtable *vtable;
} EnbOptionDtorHost;

typedef struct EnbOptionEventDesc {
    u32 pad_00[4];
    u32 base_ptr_10;            /* +0x10 */
} EnbOptionEventDesc;

typedef struct EnbOptionSlotEvent {
    u32 pad_00;
    const EnbOptionEventDesc *desc; /* +0x04 */
    u32 offset_a;               /* +0x08 */
    u32 offset_b;               /* +0x0C */
    u32 pad_10;
    u8 has_focus;               /* +0x14 */
    u8 pad_15[3];
} EnbOptionSlotEvent;

typedef struct EnbOptionPanelBox {
    u8 pad_00[0x68];
    u32 data_ptr_68;            /* +0x68 */
} EnbOptionPanelBox;

typedef struct EnbOptionPanelLayout {
    u8 pad_00[0x58];
    EnbOptionPanelBox *box_58;  /* +0x58 */
    u8 pad_5c[0x74];
    EnbOptionPanelBox *box_d0;  /* +0xD0 */
} EnbOptionPanelLayout;

typedef struct EnbOptionStaySlot {
    const void *vtable;         /* +0x00 */
    u32 data_ptr;               /* +0x04 */
    s32 count_08;               /* +0x08 */
    u32 cap_0c;                 /* +0x0C */
    u32 entries[16];            /* +0x10..+0x4F */
} EnbOptionStaySlot;

typedef struct EnbOptionPadInput {
    u8 pad_00[0x08];
    u32 buttons_now;            /* +0x08 */
    u8 pad_0c[0x2C];
    u32 repeat_mask;            /* +0x38 */
    u8 pad_3c[0x74];            /* +0x3C..+0xAF */
} EnbOptionPadInput;

typedef struct EnbOptionCursorState {
    const void *vtable;         /* +0x00 */
    u32 cur_val;                /* +0x04 */
    s32 selected_idx;           /* +0x08 */
    u32 min_val;                /* +0x0C */
    u32 max_val;                /* +0x10 */
    u8 wrap_flag;               /* +0x14 */
    u8 pad_15[3];
    void *clamp_fn;             /* +0x18 */
    u8 pad_1c[0x1C];
    void *owner_ptr;            /* +0x38 */
    u8 pad_3c[0x14];
    u8 inline_50[0x20];         /* +0x50..+0x6F */
} EnbOptionCursorState;

typedef struct EnbOptionSceneObj {
    const void *vtable;         /* +0x000 */
    const void *ext_vtable;     /* +0x004 */
    u32 pad_08[2];              /* +0x008 */
    EnbOptionStaySlot stay_10;  /* +0x010..+0x05F */
    const void *node_vt_60;     /* +0x060 */
    u32 node_data_64;           /* +0x064 */
    u32 node_count_68;          /* +0x068 */
    u32 node_cap_6c;            /* +0x06C */
    u8 pad_70[0x140];           /* +0x070..+0x1AF */
    const void *host_vt_1b0;    /* +0x1B0 */
    u8 bind_flag_1b4;           /* +0x1B4 */
    u8 pad_1b5[3];
    u32 bind_handle_1b8;        /* +0x1B8 */
    const void *cursor_vt_1bc;  /* +0x1BC */
    u32 bind_word_1c0;          /* +0x1C0 */
    u32 bind_word_1c4;          /* +0x1C4 */
    u8 bind_flag_1c8;           /* +0x1C8 */
    u8 pad_1c9[3];
    u8 task_1cc[0x0C];          /* +0x1CC..+0x1D7 */
    s32 mode_1d8;               /* +0x1D8 */
    void *doc_ptr_1dc;          /* +0x1DC */
    const void *regions_vt_1e0; /* +0x1E0 */
    u32 pad_1e4;                /* +0x1E4 */
    u8 regions_1e8[0xF0];       /* +0x1E8..+0x2D7 */
    u8 pad_2d8[0x08];           /* +0x2D8..+0x2DF */
    const void *vp_vt_2e0;      /* +0x2E0 */
    u8 vp_body_2e4[0x6C];       /* +0x2E4..+0x34F */
    u8 vp_stream_350[0x0C];     /* +0x350..+0x35B */
    u8 item_list_35c[0x364];    /* +0x35C..+0x6BF */
    EnbOptionPanelLayout *panel_6c0; /* +0x6C0 */
    u8 fade_pad_6c4[0xC8];      /* +0x6C4..+0x78B */
    u8 pad_78c[0x60];           /* +0x78C..+0x7EB */
    s32 cam_mode_7ec;           /* +0x7EC */
    EnbOptionPadInput pad_7f0;  /* +0x7F0..+0x82F */
    EnbOptionCursorState cursor_830; /* +0x830..+0x89F */
    void *child_slots_8a0[3];   /* +0x8A0..+0x8AB */
} EnbOptionSceneObj;

typedef struct EnbOptionFadeCursorEntry {
    u32 pad_00[3];
    u32 cursor_off;             /* +0x0C */
    u32 limit_off;              /* +0x10 */
} EnbOptionFadeCursorEntry;

typedef struct EnbGhostWorldSubObj {
    const void *vtable;         /* +0x000 */
    u32 pad_04;                 /* +0x004 */
    u8 filter_08[0xD0];         /* +0x008..+0x0D7 */
    u8 mem_buf_d8[0x10];        /* +0x0D8..+0x0E7 */
    void *owner_e8;             /* +0x0E8 */
    EnbOptionDtorHost *sub_ec;  /* +0x0EC */
} EnbGhostWorldSubObj;

typedef struct EnbGhostTreeOwnerSub {
    u8 pad_000[0xA14];
    u8 anim_ctrl_a14[0x04];     /* +0xA14 */
    void *anim_data_a18;        /* +0xA18 */
    u32 anim_count_a1c;         /* +0xA1C */
    u8 pad_a20[0xAE0];          /* +0xA20..+0x14FF */
    u8 matrix_node_1500[0x40];  /* +0x1500..+0x153F */
    u8 anim_tail_1540[0xBA0];   /* +0x1540..+0x20DF */
    u8 *voice_slot_20e0;        /* +0x20E0 */
} EnbGhostTreeOwnerSub;

typedef struct EnbGhostTreeNodeObj {
    u8 pad_00[0xE8];
    EnbGhostTreeOwnerSub *owner;/* +0xE8 */
} EnbGhostTreeNodeObj;

void EnbOptionScene_OnSlotEvent(void *scene_raw, void *event_raw);
void EnbOptionScene_DrawPanel(void *scene_raw, void *viewport_raw);
void EnbOptionScene_EnqueueDraw(void *scene_raw);
void EnbOptionScene_Step(void *scene_raw, void *pad_ctrl, f32 dt);
void EnbTitleSceneList_ReleaseSlots(void *mgr_raw);
void EnbOptionScene_ExitAndRelease(void *scene_raw);
void EnbOptionScene_LoadResources(void *scene_raw);
void *EnbOptionScene_Construct(void *scene_raw, void *doc_ptr, s32 mode);
const char *EnbOptionScene_GetTypeName(void);
void EnbOptionScene_DrawPanelThunk(void *sub_raw, void *viewport_raw);
void *EnbOptionSceneCtrl_DestroyThunk(void *sub_raw, s16 delete_flag);
void EnbOptionScene_OnSlotEventThunk(void *sub_raw, void *event_raw);
void *EnbGhostWorldSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbAudioChannelSub_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostTreeNode_NoOpSlot(void *node_raw);
void *EnbGhostTreeNode_GetAnimTail(void *node_raw);
void *EnbGhostTreeNode_GetAnimEntry(void *node_raw, u32 idx);
void EnbGhostTreeNode_CopyAnimMatrices(void *node_raw, const EnbMat44 *src_matrices, s32 max_count);
void *EnbGhostTreeNode_GetVoiceSlot28(void *node_raw);
void EnbGhostTreeNode_UpdateFilterSub(void *node_raw, f32 dt);
void EnbGhostTreeNode_AttachParent(void *node_raw, EnbGhostMatrixNode *parent);

#endif /* ENB_MENU_OPTION_SCENE_CTRL_H */
