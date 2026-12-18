#ifndef MENU_TITLE_SUB_SCENE_H
#define MENU_TITLE_SUB_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbTitlePadPollState {
    u32 header_00;         /* +0x00 */
    u32 held_buttons;      /* +0x04 */
    u32 pressed_buttons;   /* +0x08 */
    u32 released_buttons;  /* +0x0C */
    u8 body_10[0x28];      /* +0x10 */
    u32 active_mask;       /* +0x38 */
    u32 tail_3c;           /* +0x3C */
} EnbTitlePadPollState;

typedef struct EnbTitleSubSceneObj {
    const void *vtable;             /* +0x000 */
    const void *sub_vtable_04;      /* +0x004 */
    u32 pad_08[2];                  /* +0x008 */
    const void *stay_entry_vt;      /* +0x010 */
    void *stay_entry_buf;           /* +0x014 */
    s32 pause_state;                /* +0x018 */
    u32 stay_entry_cap;             /* +0x01C */
    u32 stay_inline_buf[16];        /* +0x020 */
    const void *stay_node_vt;       /* +0x060 */
    void *stay_node_buf;            /* +0x064 */
    u32 stay_node_count;            /* +0x068 */
    u32 stay_node_cap;              /* +0x06C */
    u8 stay_node_data[0x140];       /* +0x070 */
    void *owner_flag_ref;           /* +0x1B0 */
    const void *viewport_vt;        /* +0x1B4 */
    u8 viewport_head[0x78];         /* +0x1B8 */
    u8 ptr_array_230[0x1C];         /* +0x230 */
    u8 viewport_mid[0x14];          /* +0x24C */
    u8 region_alist_224[0x23C];     /* +0x224..+0x45F (overlaps viewport internals) */
    u8 region_stream_460[0x118];    /* +0x460 */
    u8 region_table_578[0x148];     /* +0x578 */
    s32 sub_phase;                  /* +0x6C0 */
    EnbTitlePadPollState pad_6c4;   /* +0x6C4 */
    const void *cursor_vt;          /* +0x704 */
    u32 cursor_data_08[3];          /* +0x708 */
    u8 cursor_active_flag;          /* +0x718 */
    u8 cursor_pad_719[3];           /* +0x719 */
    s32 (*cursor_clamp_fn)(s32, s32, s32); /* +0x71C */
    u8 cursor_tail_720[0x54];       /* +0x720 */
    const void *region_arr_vt;      /* +0x774 */
    u32 region_arr_pad;             /* +0x778 */
    EnbGhostRegionEntryA regions[2];/* +0x77C */
    u32 region_tail_pad;            /* +0x86C */
    u32 pad_870;                    /* +0x870 */
    s32 selected_option;            /* +0x874 */
} EnbTitleSubSceneObj;

typedef struct EnbTitleSubSceneView {
    const void *vtable;             /* +0x000 */
    const void *sub_vtable_04;      /* +0x004 */
    u32 pad_08[2];                  /* +0x008 */
    const void *stay_entry_vt;      /* +0x010 */
    void *stay_entry_buf;           /* +0x014 */
    s32 pause_state;                /* +0x018 */
    u32 stay_entry_cap;             /* +0x01C */
    u32 stay_inline_buf[16];        /* +0x020 */
    const void *stay_node_vt;       /* +0x060 */
    u8 stay_node_body[0x150];       /* +0x064 */
    void *owner_flag_ref;           /* +0x1B0 */
    const void *viewport_vt;        /* +0x1B4 */
    u8 viewport_pre[0x78];          /* +0x1B8 */
    u8 ptr_array_230[0x18];         /* +0x230 */
    u8 viewport_post[0x330];        /* +0x248 */
    u8 fade_slot_578[0x148];        /* +0x578 */
    s32 sub_phase;                  /* +0x6C0 */
    EnbTitlePadPollState pad_6c4;   /* +0x6C4 */
    const void *cursor_vt;          /* +0x704 */
    u32 cursor_col_val;             /* +0x708 */
    u32 cursor_row_val;             /* +0x70C */
    u32 cursor_min_val;             /* +0x710 */
    u32 cursor_max_val;             /* +0x714 */
    u8 cursor_active_flag;          /* +0x718 */
    u8 cursor_pad_719[3];           /* +0x719 */
    s32 (*cursor_clamp_fn)(s32, s32, s32); /* +0x71C */
    u8 cursor_tail[0x54];           /* +0x720 */
    const void *region_arr_vt;      /* +0x774 */
    u32 region_arr_pad;             /* +0x778 */
    EnbGhostRegionEntryA regions[2];/* +0x77C */
    u32 tail_86c[2];                /* +0x86C */
    s32 selected_option;            /* +0x874 */
} EnbTitleSubSceneView;

typedef struct EnbTitleMenuObj {
    const void *vtable;             /* +0x000 */
    const void *sub_vtable_04;      /* +0x004 */
    u32 pad_08[2];                  /* +0x008 */
    const void *stay_entry_vt;      /* +0x010 */
    void *stay_entry_buf;           /* +0x014 */
    s32 pause_state;                /* +0x018 */
    u32 stay_entry_cap;             /* +0x01C */
    u32 stay_inline_buf[16];        /* +0x020 */
    const void *stay_node_vt;       /* +0x060 */
    void *stay_node_buf;            /* +0x064 */
    u32 stay_node_count;            /* +0x068 */
    u32 stay_node_cap;              /* +0x06C */
    u8 stay_node_body[0x140];       /* +0x070 */
    u8 stack_vm_pushed;             /* +0x1B0 */
    u8 pad_1b1[3];                  /* +0x1B1 */
    u8 bind_handle_1b4[0x14];       /* +0x1B4 */
    u8 bind_slot_1c8[0x0C];         /* +0x1C8 */
    const void *widget_vt_1d4;      /* +0x1D4 */
    u32 widget_words_1d8[4];        /* +0x1D8 */
    u8 widget_byte_1e8;             /* +0x1E8 */
    u8 widget_pad_1e9[3];           /* +0x1E9 */
    s32 (*widget_clamp_fn)(s32, s32, s32); /* +0x1EC */
    u8 widget_body_1f0[0x1C];       /* +0x1F0 */
    u32 widget_clear_20c;           /* +0x20C */
    u8 widget_tail_210[0x14];       /* +0x210 */
    u8 widget_storage_224[0x20];    /* +0x224 */
    const void *list_vt_244;        /* +0x244 */
    s32 list_selected_248;          /* +0x248 */
    s32 list_cached_24c;            /* +0x24C */
    u32 list_word_250;              /* +0x250 */
    u32 list_word_254;              /* +0x254 */
    u8 list_dirty_258;              /* +0x258 */
    u8 list_pad_259[0x5B];          /* +0x259 */
    u8 cursor_2b4[4];               /* +0x2B4 */
    s32 cursor_col_2b8;             /* +0x2B8 */
    s32 cursor_row_2bc;             /* +0x2BC */
    u32 cursor_pad_2c0[2];          /* +0x2C0 */
    s32 selected_menu_2c8;          /* +0x2C8 */
    u32 cursor_pad_2cc;             /* +0x2CC */
    const void *panel_vt_2d0;       /* +0x2D0 */
    u8 panel_head_2d4[0x78];        /* +0x2D4 */
    u8 panel_ptr_arr_34c[0x14];     /* +0x34C */
    u8 panel_mid_360[0x21C];        /* +0x360 */
    u8 panel_sub_57c[0x110];        /* +0x57C */
    s32 panel_mode_68c;             /* +0x68C */
    u32 panel_tail_690;             /* +0x690 */
    u8 fade_ctrl_694[0x148];        /* +0x694 */
    s32 menu_phase_7dc;             /* +0x7DC */
    EnbTitlePadPollState pad_7e0;   /* +0x7E0 */
    f32 idle_timer_820;             /* +0x820 */
    const void *region_arr_vt_824;  /* +0x824 */
    u8 auto_demo_flag_828;          /* +0x828 */
    u8 pad_829[3];                  /* +0x829 */
    EnbGhostRegionEntryA regions[2];/* +0x82C */
    u32 pad_91c[2];                 /* +0x91C */
    void *doc_ptr_924;              /* +0x924 */
    u8 sub_scene_928[0x704];        /* +0x928 */
    u8 sub_scene_tail_102c[0x70];   /* +0x102C */
    u8 sub_scene_end_109c[0x104];   /* +0x109C */
    s32 *mode_ptr_11a0;             /* +0x11A0 */
    s32 selected_action_11a4;       /* +0x11A4 */
    s32 sub_action_11a8;            /* +0x11A8 */
    u8 enter_mode_11ac;             /* +0x11AC */
    u8 pad_11ad[3];                 /* +0x11AD */
} EnbTitleMenuObj;

typedef struct EnbTitleWidgetNode {
    const void *vtable;             /* +0x00 */
    u8 body_04[0x44];               /* +0x04 */
    EnbVec3f pos_48;                /* +0x48 */
} EnbTitleWidgetNode;

typedef struct EnbTitleVtableObj {
    u32 reserved_00[7];
    void (*cleanup_slot)(void *self, s32 mode); /* +0x1C */
} EnbTitleVtableObj;

typedef struct EnbTitleSlotHost {
    const EnbTitleVtableObj *vtable; /* +0x00 */
} EnbTitleSlotHost;

void *EnbTitleSubScene_Destroy(void *self_raw, s16 delete_flag);
void EnbTitleSubScene_SyncCursorWidgets(void *scene_raw);
void EnbTitleSubScene_Draw(void *scene_raw, void *render_ctx);
void EnbTitleSubScene_EnqueueRender(void *scene_raw);
void EnbTitleSubScene_Update(void *scene_raw, void *pad_input, f32 dt);
void EnbTitleSubScene_ClearViewport(void *scene_raw);
void EnbTitleSubScene_OnExit(void *scene_raw);
void EnbTitleSubScene_OnEnter(void *scene_raw);
void *EnbTitleSubScene_Construct(void *scene_raw, void *owner_flag_ref);
void *EnbTitleRegionSlot_ResetVtables(void *slot_raw);
s32 EnbMath_ClampS32Range(s32 min_val, s32 val, s32 max_val);
void EnbTitleMenu_EnterOptionSub(void *menu_raw);
void EnbTitleMenu_SetupWidgets(void *menu_raw);
void EnbTitleMenu_Draw(void *menu_raw, void *render_ctx);
void EnbTitleMenu_EnqueueRender(void *menu_raw);
void EnbTitleMenu_Update(void *menu_raw, void *pad_input, f32 dt);
void EnbTitleMenu_OnExit(void *menu_raw);
void EnbTitleMenu_OnEnter(void *menu_raw);
void *EnbTitleMenu_Construct(void *menu_raw, void *doc_ptr, void *mode_ptr);
void *EnbTitleStaySlot_Destroy(void *self_raw, s16 delete_flag);

#endif /* MENU_TITLE_SUB_SCENE_H */
