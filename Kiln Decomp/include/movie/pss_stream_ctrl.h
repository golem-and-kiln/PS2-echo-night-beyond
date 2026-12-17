#ifndef ENB_MOVIE_PSS_STREAM_CTRL_H
#define ENB_MOVIE_PSS_STREAM_CTRL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPssStreamVtable {
    u32 reserved_00[18];
    void (*on_confirm)(void *self_raw);                       /* +0x48 */
    u32 reserved_4c;
    s32 (*get_slot_count)(void *self_raw);                    /* +0x50 */
    void *(*get_slot_entry)(void *self_raw, s32 slot_idx);    /* +0x54 */
} EnbPssStreamVtable;

typedef struct EnbPssCursorVtable {
    u32 reserved_00[7];
    void (*set_selected)(void *cursor_raw, s32 slot_idx);     /* +0x1C */
} EnbPssCursorVtable;

typedef struct EnbPssCursorState {
    const EnbPssCursorVtable *vtable; /* +0x00 */
    u32 reserved_04;                  /* +0x04 */
    s32 selected_slot;                /* +0x08 */
    s32 clamp_min;                    /* +0x0C */
    s32 clamp_max;                    /* +0x10 */
    u8 cursor_active;                 /* +0x14 */
    u8 reserved_15[0x03];             /* +0x15 */
    void *clamp_fn;                   /* +0x18 */
    u8 reserved_1c[0x1C];             /* +0x1C */
    s32 item_stride_reset;            /* +0x38 */
    u8 reserved_3c[0x14];             /* +0x3C */
    u8 storage_buf[0x20];             /* +0x50 */
} EnbPssCursorState;

typedef struct EnbPssPadInput {
    const void *vtable;               /* +0x00 */
    u32 pad_state_a;                  /* +0x04 */
    u32 held_buttons;                 /* +0x08 */
    u8 reserved_0c[0x2C];             /* +0x0C */
    u32 button_mask;                  /* +0x38 */
    u8 reserved_3c[0x04];             /* +0x3C */
} EnbPssPadInput;

typedef struct EnbPssViewport {
    const void *vtable;               /* +0x000 */
    u8 reserved_004[0x6C];            /* +0x004 */
    u8 channel_desc[0x0C];            /* +0x070 */
    u8 ptr_array[0x230];              /* +0x07C */
    u8 byte_stream[0x118];            /* +0x2AC */
    u8 fade_ctrl[0x14C];              /* +0x3C4 */
    EnbPssPadInput pad_input;         /* +0x510 */
} EnbPssViewport;

typedef struct EnbPssSlotWidget {
    const void *vtable;               /* +0x00 */
    u8 reserved_04[0x44];             /* +0x04 */
    EnbVec3f tint_or_mode;            /* +0x48 */
    u8 reserved_54[0x1C];             /* +0x54 */
    void *text_or_str;                /* +0x70 */
    void *tex_ptr;                    /* +0x74 */
} EnbPssSlotWidget;

typedef struct EnbPssStreamWidget {
    const void *vtable;               /* +0x00 */
    u8 reserved_04[0x0C];             /* +0x04 */
    s32 count_or_state;               /* +0x10 */
} EnbPssStreamWidget;

typedef struct EnbPssTweakerFolderVtable {
    u32 reserved_00[10];
    void (*add_child)(void *folder_raw, void *item_raw, s32 visible); /* +0x28 */
} EnbPssTweakerFolderVtable;

typedef struct EnbPssTweakerFolder {
    const EnbPssTweakerFolderVtable *vtable; /* +0x00 */
} EnbPssTweakerFolder;

typedef struct EnbPssMemcardStatus {
    u32 reserved_00[2];               /* +0x00 */
    s32 status_code;                  /* +0x08 */
    s32 progress_pct;                 /* +0x0C */
    s32 block_count;                  /* +0x10 */
} EnbPssMemcardStatus;

typedef struct EnbPssStreamCtrlState {
    const EnbPssStreamVtable *vtable; /* +0x0000 */
    const void *sub_vtable;           /* +0x0004 */
    u8 reserved_0008[0x08];           /* +0x0008 */
    const void *stay_entry_vtable;    /* +0x0010 */
    void *stay_entry_data;            /* +0x0014 */
    s32 scene_state;                  /* +0x0018 */
    s32 stay_entry_limit;             /* +0x001C */
    u8 stay_entry_body[0x40];         /* +0x0020 */
    const void *stay_node_vtable;     /* +0x0060 */
    void *stay_node_data;             /* +0x0064 */
    s32 stay_node_word;               /* +0x0068 */
    s32 stay_node_limit;              /* +0x006C */
    u8 stay_channels[0x140];          /* +0x0070 */
    void *slot_mgr;                   /* +0x01B0 */
    EnbPssViewport viewport;          /* +0x01B4 */
    EnbPssCursorState cursor;         /* +0x0704 */
    u8 title_mgr[0x7FC];              /* +0x0774 */
    const void *save_slot_vtable;     /* +0x0F70 */
    u32 save_slot_tag;                /* +0x0F74 */
    u8 save_slot_entries[0xF0];       /* +0x0F78 */
    u8 reserved_1068[0x08];           /* +0x1068 */
    s32 operation_mode;               /* +0x1070 */
    const char *time_fmt;             /* +0x1074 */
    const char *date_fmt;             /* +0x1078 */
    char time_buf[0x80];              /* +0x107C */
    char date_buf[0x80];              /* +0x10FC */
    s32 next_scene_mode;              /* +0x117C */
    u8 leave_requested;               /* +0x1180 */
    u8 reserved_1181[0x03];           /* +0x1181 */
    u8 *slot_list_buf;                /* +0x1184 */
    EnbPtmf step_callback;            /* +0x1188 */
    const void *area_buf_vtable;      /* +0x1194 */
    u32 area_buf_ptr;                 /* +0x1198 */
    u32 area_buf_cap;                 /* +0x119C */
    u8 area_buf_owned;                /* +0x11A0 */
    u8 reserved_11a1[0x03];           /* +0x11A1 */
    u32 area_buf_tag;                 /* +0x11A4 */
    s32 area_entry_count;             /* +0x11A8 */
    u8 pending_refresh;               /* +0x11AC */
    u8 reserved_11ad[0x03];           /* +0x11AD */
} EnbPssStreamCtrlState;

/* 0x00254E60 */ void *EnbPssStreamCtrl_DestroyBase(void *ctrl_raw, s16 delete_flag);
/* 0x00254F80 */ s32 EnbPssStreamCtrl_GetMaxSlotCount(void *ctrl_raw);
/* 0x00254F90 */ void *EnbPssStreamCtrl_GetSlotEntry(void *ctrl_raw, s32 slot_idx);
/* 0x00254FA0 */ void *EnbPssStreamCtrl_InvokeDrawSlot(void *ctrl_raw, s32 slot_idx);
/* 0x00254FB0 */ void EnbPssStreamCtrl_Noop(void *ctrl_raw);
/* 0x00254FC0 */ void EnbPssStreamCtrl_RequestExitIfModeA(void *ctrl_raw, s32 mode);
/* 0x00255000 */ void EnbPssStreamCtrl_RequestExitIfModeB(void *ctrl_raw, s32 mode);
/* 0x00255040 */ void EnbPssStreamCtrl_BeginFadeOut(void *ctrl_raw);
/* 0x002550B0 */ void EnbPssStreamCtrl_ReleaseResources(void *ctrl_raw);
/* 0x00255100 */ void EnbPssStreamCtrl_DrawViewport(void *ctrl_raw, void *render_ctx);
/* 0x00255110 */ void EnbPssStreamCtrl_EnqueueRender(void *ctrl_raw);
/* 0x00255150 */ void EnbPssStreamCtrl_OnExit(void *ctrl_raw);
/* 0x002551B0 */ void EnbPssStreamCtrl_EnterReturnMode(void *ctrl_raw);
/* 0x00255210 */ void EnbPssStreamCtrl_RefreshOrSelectSlot(void *ctrl_raw);
/* 0x002553E0 */ const void *EnbPssStreamCtrl_GetDefaultSlotEntry(void *ctrl_raw);
/* 0x00255450 */ s32 EnbPssStreamCtrl_GetInvalidIndex(void *ctrl_raw);
/* 0x00255460 */ void EnbPssStreamCtrl_StepConfirmAction(void *ctrl_raw);
/* 0x00255530 */ void EnbPssStreamCtrl_StepTransition(void *ctrl_raw);
/* 0x00255590 */ void EnbPssStreamCtrl_EnterOverwriteConfirm(void *ctrl_raw);
/* 0x002555F0 */ void EnbPssStreamCtrl_CancelToParent(void *ctrl_raw);
/* 0x00255620 */ void EnbPssStreamCtrl_StepSaveWait(void *ctrl_raw);
/* 0x002556F0 */ void EnbPssStreamCtrl_StartSaveWrite(void *ctrl_raw);
/* 0x00255760 */ void EnbPssStreamCtrl_StepLoadWait(void *ctrl_raw);
/* 0x002557E0 */ void EnbPssStreamCtrl_StartSlotLoad(void *ctrl_raw);
/* 0x002558E0 */ void EnbPssStreamCtrl_OnConfirmSave(void *ctrl_raw);
/* 0x002559C0 */ void EnbPssStreamCtrl_OnConfirmLoad(void *ctrl_raw);
/* 0x00255AA0 */ void EnbPssStreamCtrl_OnSelectSaveSlot(void *ctrl_raw);
/* 0x00255C00 */ void EnbPssStreamCtrl_OnSelectLoadSlot(void *ctrl_raw);
/* 0x00255D00 */ void EnbPssStreamCtrl_OnEnterSaveMenu(void *ctrl_raw);
/* 0x00255DB0 */ void EnbPssStreamCtrl_OnEnterLoadMenu(void *ctrl_raw);
/* 0x00255F10 */ void EnbPssStreamCtrl_StepFadeReturn(void *ctrl_raw);
/* 0x00255FF0 */ void EnbPssStreamCtrl_OnIdleA(void *ctrl_raw);
/* 0x00256000 */ void EnbPssStreamCtrl_StepInputAndFade(void *ctrl_raw, void *pad_input, f32 dt);
/* 0x002561F0 */ void EnbPssStreamCtrl_OnIdleB(void *ctrl_raw);
/* 0x00256200 */ void EnbPssStreamCtrl_StepUpdate(void *ctrl_raw, void *pad_input, f32 dt);
/* 0x00256270 */ void EnbPssStreamCtrl_UpdateSlotPreview(void *ctrl_raw);
/* 0x00256550 */ void EnbPssStreamCtrl_InitSlotMenu(void *ctrl_raw);
/* 0x00256AB0 */ void *EnbPssStreamCtrl_Construct(void *ctrl_raw, void *slot_mgr_raw, u32 owner_handle);
/* 0x00256D40 */ const char *EnbPssStreamCtrl_GetSaveTypeName(void);
/* 0x00256D50 */ const char *EnbPssStreamCtrl_GetLoadTypeName(void);
/* 0x002573B0 */ void *EnbPssStreamCtrl_Destroy(void *ctrl_raw, s16 delete_flag);

#endif /* ENB_MOVIE_PSS_STREAM_CTRL_H */
