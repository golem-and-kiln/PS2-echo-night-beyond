#ifndef ENB_RENDER_GHOST_SHADER_SCENES_H
#define ENB_RENDER_GHOST_SHADER_SCENES_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostTweakerFolderVtable {
    u8 pad_00[0x28];
    void (*add_item)(void *folder_raw, void *item_raw, s32 enabled);
} EnbGhostTweakerFolderVtable;

typedef struct EnbGhostTweakerFolderView {
    const EnbGhostTweakerFolderVtable *vtable;
} EnbGhostTweakerFolderView;

typedef struct EnbGhostOscView {
    f32 cur_00;         /* +0x00 */
    u8 dir_04;          /* +0x04 */
    u8 pad_05[3];
    f32 vel_08;         /* +0x08 */
    f32 rate_base_0C;   /* +0x0C */
    f32 rate_jit_10;    /* +0x10 */
    f32 target_14;      /* +0x14 */
    f32 val_lo_18;      /* +0x18 */
    f32 jit_lo_1C;      /* +0x1C */
    f32 val_hi_20;      /* +0x20 */
    f32 jit_hi_24;      /* +0x24 */
    f32 prob_28;        /* +0x28 */
    f32 hold_param_2C;  /* +0x2C */
} EnbGhostOscView;

typedef struct EnbGhostCursorVtable {
    u32 reserved_00[3];
    void (*step_input)(void *cursor_raw, void *pad_raw, s32 active, f32 dt); /* +0x0C */
    u32 reserved_10[3];
    void (*set_slot)(void *cursor_raw, s32 slot);                           /* +0x1C */
} EnbGhostCursorVtable;

typedef struct EnbGhostCursorView {
    const EnbGhostCursorVtable *vtable; /* +0x00 */
    s32 state_04;                       /* +0x04 */
    s32 cur_slot_08;                    /* +0x08 */
    s32 state_0C;                       /* +0x0C */
    s32 state_10;                       /* +0x10 */
    u8 active_14;                       /* +0x14 */
    u8 pad_15[3];
    void *fn_18;                        /* +0x18 */
    s32 target_slot_1C;                 /* +0x1C */
    u8 pad_20[0x18];                    /* +0x20 */
    s32 mode_38;                        /* +0x38 */
    u8 pad_3C[0x14];                    /* +0x3C */
    u8 storage_50[0x20];                /* +0x50 */
} EnbGhostCursorView;

typedef struct EnbGhostTitleListSlotView {
    const EnbGhostCursorVtable *vtable; /* +0x00 */
    u32 pad_04;                         /* +0x04 */
    s32 cur_idx_08;                     /* +0x08 */
    u32 pad_0C[2];                      /* +0x0C */
    u8 dirty_14;                        /* +0x14 */
    u8 pad_15[3];
    u8 pad_18[0x58];                    /* +0x18 */
    u8 cursor_grid_70[4];               /* +0x70 */
    s32 col_74;                         /* +0x74 */
    s32 row_78;                         /* +0x78 */
    u8 pad_7C[0x08];                    /* +0x7C */
    s32 cell_val_84;                    /* +0x84 */
    u32 pad_88;                         /* +0x88 */
} EnbGhostTitleListSlotView;

typedef struct EnbGhostSceneOwnerView {
    u8 pad_00[0x10];
    void *dispatch_target;              /* +0x10 */
} EnbGhostSceneOwnerView;

typedef union EnbGhostOwnerSlot {
    s32 val;
    EnbGhostSceneOwnerView *ptr;
} EnbGhostOwnerSlot;

typedef struct EnbGhostFileBindHandle {
    const void *vtable_00;                /* +0x00 */
    const void *desc_vtable_04;           /* +0x04 */
    u32 desc_flags_08;                    /* +0x08 */
    u32 desc_tag_0C;                      /* +0x0C */
    u8 desc_active_10;                    /* +0x10 */
    u8 pad_11[3];
    u32 bind_word_14;                     /* +0x14 */
    EnbTaggedTaskDescriptor task_desc_18; /* +0x18 */
} EnbGhostFileBindHandle;

typedef struct EnbGhostLinkHandleView {
    u8 stack_pushed_00;                 /* +0x00 */
    u8 pad_01[3];
    EnbGhostFileBindHandle bind_handle; /* +0x04 */
} EnbGhostLinkHandleView;

typedef struct EnbGhostPadPollState {
    u32 header_00;                      /* +0x00 */
    u32 held_buttons;                   /* +0x04 */
    u32 pressed_buttons;                /* +0x08 */
    u32 released_buttons;               /* +0x0C */
    u8 body_10[0x28];                   /* +0x10 */
    u32 active_mask;                    /* +0x38 */
    u32 tail_3c;                        /* +0x3C */
} EnbGhostPadPollState;

typedef struct EnbGhostViewportBlock {
    const void *vtable;                 /* +0x000 */
    u8 region_head_04[0x6C];            /* +0x004 */
    EnbChannelDescriptor channel_70;    /* +0x070 */
    u8 res_array_7C[0x230];             /* +0x07C */
    EnbInlineByteStream stream_2AC;     /* +0x2AC */
    u8 region_tail_2FC[0xC8];           /* +0x2FC */
    u8 proj_fade_3C4[0x148];            /* +0x3C4 */
    s32 pad_mode_50C;                   /* +0x50C */
    EnbGhostPadPollState pad_510;       /* +0x510 */
} EnbGhostViewportBlock;

typedef struct EnbGhostSlotAccessorView {
    const void *vtable;                 /* +0x00 */
    union {
        s32 id_04;
        u8 flag_04;
    } state_04;                         /* +0x04 */
    void *widget_08;                    /* +0x08 */
    void *slot_record_0C;               /* +0x0C */
} EnbGhostSlotAccessorView;

typedef struct EnbGhostSubSceneVtable {
    u8 pad_00[0x18];
    void (*draw)(void *scene_raw, void *viewport_raw); /* +0x18 */
} EnbGhostSubSceneVtable;

typedef struct EnbGhostSubSceneView {
    const EnbGhostSubSceneVtable *vtable;
} EnbGhostSubSceneView;

typedef struct EnbGhostShaderBaseAView {
    const void *primary_vtable;         /* +0x000 */
    const void *secondary_vtable;       /* +0x004 */
    u32 owner_handle;                   /* +0x008 */
    u32 status_word;                    /* +0x00C */
    EnbGhostOwnerSlot owner_10;         /* +0x010 */
    EnbGhostLinkHandleView link;        /* +0x014 */
    EnbGhostViewportBlock viewport;     /* +0x038 */
    EnbGhostCursorView cursor_588;      /* +0x588 */
    EnbGhostTitleListSlotView list_5F8; /* +0x5F8 */
    EnbGhostSlotAccessorView slot_684;  /* +0x684 */
    const void *cam_aux_vtable_694;     /* +0x694 */
    char passcode_698[8];               /* +0x698 */
    EnbVec3f state_ptmf_6A0;            /* +0x6A0 */
    s32 state_param_6AC;                /* +0x6AC */
    s32 state_param_6B0;                /* +0x6B0 */
    u8 state_flag_6B4;                  /* +0x6B4 */
    u8 pad_6B5[3];
    f32 timer_6B8;                      /* +0x6B8 */
    s32 code_mode_6BC;                  /* +0x6BC */
} EnbGhostShaderBaseAView;

typedef struct EnbGhostShaderAView {
    const void *primary_vtable;         /* +0x000 */
    const void *secondary_vtable;       /* +0x004 */
    u32 owner_handle;                   /* +0x008 */
    u32 status_word;                    /* +0x00C */
    EnbGhostOwnerSlot owner_10;         /* +0x010 */
    EnbGhostLinkHandleView link;        /* +0x014 */
    EnbGhostViewportBlock viewport;     /* +0x038 */
    EnbGhostCursorView cursor_588;      /* +0x588 */
    EnbGhostSlotAccessorView slot_5F8;  /* +0x5F8 */
    const void *cam_aux_vtable_608;     /* +0x608 */
    EnbVec3f state_ptmf_60C;            /* +0x60C */
    f32 se_delay_timer_618;             /* +0x618 */
    s32 se_delay_id_61C;                /* +0x61C */
    u8 se_delay_active_620;             /* +0x620 */
    u8 pad_621[3];
    s32 se_state_624;                   /* +0x624 */
    u32 emitter_handle_628;             /* +0x628 */
    EnbGhostOscView osc1_62C;           /* +0x62C */
    EnbGhostOscView osc2_65C;           /* +0x65C */
} EnbGhostShaderAView;

typedef struct EnbGhostConfirmPromptBlock {
    u8 body_00[0x7F4];                  /* +0x000 (+0x854 in ShaderB) */
    s32 prompt_param_7F4;               /* +0x7F4 (+0x1048 in ShaderB) */
    u32 pad_7F8;                        /* +0x7F8 (+0x104C in ShaderB) */
} EnbGhostConfirmPromptBlock;

typedef struct EnbGhostShaderBView {
    const void *primary_vtable;            /* +0x000 */
    const void *secondary_vtable;          /* +0x004 */
    u32 owner_handle;                      /* +0x008 */
    u32 status_word;                       /* +0x00C */
    const void *stay_entry_vtable_10;      /* +0x010 */
    void *stay_entry_buf_14;               /* +0x014 */
    u32 stay_entry_count_18;               /* +0x018 */
    s32 stay_entry_cap_1C;                 /* +0x01C */
    u32 stay_entries_20[16];               /* +0x020 */
    const void *stay_node_vtable_60;       /* +0x060 */
    void *stay_node_buf_64;                /* +0x064 */
    u32 stay_node_count_68;                /* +0x068 */
    s32 stay_node_cap_6C;                  /* +0x06C */
    u8 stay_node_data_70[0x140];           /* +0x070 */
    EnbGhostSubSceneView *sub_scene_1B0;   /* +0x1B0 */
    s32 scene_param_1B4;                   /* +0x1B4 */
    EnbGhostLinkHandleView link;           /* +0x1B8 */
    EnbGhostViewportBlock viewport;        /* +0x1DC */
    EnbGhostCursorView cursor_72C;         /* +0x72C */
    EnbGhostCursorView cursor_79C;         /* +0x79C */
    EnbGhostSlotAccessorView slot_80C;     /* +0x80C */
    EnbGhostSlotAccessorView slot_81C;     /* +0x81C */
    EnbVec3f state_ptmf_82C;               /* +0x82C */
    f32 se_delay_timer_838;                /* +0x838 */
    s32 se_delay_id_83C;                   /* +0x83C */
    u8 se_delay_active_840;                /* +0x840 */
    u8 pad_841[3];
    f32 fade_timer_844;                    /* +0x844 */
    u32 pad_848;                           /* +0x848 */
    s32 active_slot_84C;                   /* +0x84C */
    u32 pad_850;                           /* +0x850 */
    EnbGhostConfirmPromptBlock prompt_854; /* +0x854 */
    u8 prompt_active_1050;                 /* +0x1050 */
    u8 pad_1051[3];
} EnbGhostShaderBView;

void EnbGhostShaderBaseA_CleanupScene(void *scene_raw);
s32 EnbGhostShaderBaseA_SetParam10(void *scene_raw, s32 val);
void *EnbGhostShaderBaseA_Construct(void *scene_raw, u32 owner_handle);
void EnbGhostShaderA_CreateTweakerItems(void *osc_raw, const char *folder_name);
void EnbGhostOsc_ReverseRate(void *osc_raw);
void EnbGhostOsc_PickNextTarget(void *osc_raw);
void EnbGhostOsc_Step(void *osc_raw, s32 clamp_zero, f32 dt);
void EnbGhostShaderA_CleanupScene(void *scene_raw);
s32 EnbGhostShaderA_SetMode(void *scene_raw, s32 mode);
void *EnbGhostShaderA_Construct(void *scene_raw, u32 owner_handle);
void EnbGhostOsc_ResetAndPick(void *osc_raw);
void EnbGhostShaderB_CreateTweakerFolder(void);
void EnbGhostShaderB_CleanupScene(void *scene_raw);
s32 EnbGhostShaderB_SwitchScene(void *scene_raw, s32 param);
void *EnbGhostShaderB_Construct(void *scene_raw, u32 owner_handle);

#endif /* ENB_RENDER_GHOST_SHADER_SCENES_H */
