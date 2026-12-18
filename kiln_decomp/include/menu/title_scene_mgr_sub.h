#ifndef ENB_MENU_TITLE_SCENE_MGR_SUB_H
#define ENB_MENU_TITLE_SCENE_MGR_SUB_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbTitleSceneMgrSubVtable {
    u32 reserved_00[17];
    void (*update_cursor)(void *mgr_raw); /* +0x44 */
} EnbTitleSceneMgrSubVtable;

typedef struct EnbTitleSubCursorVtable {
    u32 reserved_00[7];
    void (*set_selected)(void *cursor_raw, s32 index); /* +0x1C */
} EnbTitleSubCursorVtable;

typedef struct EnbTitleSubCursorObj {
    const EnbTitleSubCursorVtable *vtable; /* +0x00 */
    u8 reserved_04[0x04];                  /* +0x04 */
    s32 selected_slot;                     /* +0x08 */
} EnbTitleSubCursorObj;

typedef struct EnbTitleSubPadInput {
    const void *vtable;                    /* +0x00 */
    u32 pad_state_a;                       /* +0x04 */
    u32 held_buttons;                      /* +0x08 */
    u8 reserved_0c[0x2C];                  /* +0x0C */
    u32 button_mask;                       /* +0x38 */
    u8 reserved_3c[0x04];                  /* +0x3C */
} EnbTitleSubPadInput;

typedef struct EnbTitleSubViewport {
    const void *vtable;                    /* +0x000 */
    u8 reserved_004[0x78];                 /* +0x004 */
    u8 ptr_array[0x230];                   /* +0x07C */
    u8 reserved_2ac[0x118];                /* +0x2AC */
    u8 fade_ctrl[0x148];                   /* +0x3C4 */
    s32 step_state;                        /* +0x50C */
    EnbTitleSubPadInput pad_input;         /* +0x510 */
} EnbTitleSubViewport;

typedef struct EnbTitleSubWidget {
    const void *vtable;                    /* +0x00 */
    u8 reserved_04[0x10];                  /* +0x04 */
    f32 pos_x_or_tint;                     /* +0x14 */
    u8 reserved_18[0x08];                  /* +0x18 */
    f32 pos_y_or_alpha;                    /* +0x20 */
} EnbTitleSubWidget;

typedef struct EnbTitleSubDestroyVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self_raw, s16 delete_flag); /* +0x08 */
} EnbTitleSubDestroyVtable;

typedef struct EnbTitleSubDestroyHost {
    const EnbTitleSubDestroyVtable *vtable; /* +0x00 */
} EnbTitleSubDestroyHost;

typedef struct EnbTitleSubMemcardInfo {
    u32 reserved_00[2];                    /* +0x00 */
    s32 status_code;                       /* +0x08 */
    s32 check_state;                       /* +0x0C */
    s32 free_blocks;                       /* +0x10 */
} EnbTitleSubMemcardInfo;

typedef struct EnbTitleSceneMgrSubState {
    const EnbTitleSceneMgrSubVtable *vtable; /* +0x0000 */
    const void *sub_vtable;                  /* +0x0004 */
    u8 reserved_0008[0x10];                  /* +0x0008 */
    s32 scene_state;                         /* +0x0018 */
    u8 reserved_001c[0x194];                 /* +0x001C */
    u8 vm_pushed;                            /* +0x01B0 */
    u8 reserved_01b1[0x03];                  /* +0x01B1 */
    u8 file_handle[0x14];                    /* +0x01B4 */
    u8 reserved_01c8[0x110];                 /* +0x01C8 */
    EnbTitleSubViewport viewport;            /* +0x02D8 */
    EnbTitleSubCursorObj cursor;             /* +0x0828 */
    u8 reserved_0834[0x64];                  /* +0x0834 */
    void *pss_ctrl;                          /* +0x0898 */
    u8 confirm_mode;                         /* +0x089C */
    u8 reserved_089d[0x03];                  /* +0x089D */
    u8 title_mgr[0x7D0];                     /* +0x08A0 */
    s32 active_mode;                         /* +0x1070 */
    u8 reserved_1074[0x28];                  /* +0x1074 */
    EnbPtmf step_callback;                   /* +0x109C */
    s32 action_id;                           /* +0x10A8 */
    u8 pending_flag;                         /* +0x10AC */
    u8 reserved_10ad[0x03];                  /* +0x10AD */
    s32 target_slot;                         /* +0x10B0 */
    u8 slot_list[0x1F4];                     /* +0x10B4 */
} EnbTitleSceneMgrSubState;

/* 0x00256D60 */ void EnbTitleSceneMgrSub_CheckSlotReady(void *mgr_raw, s32 expected_slot);
/* 0x00256E00 */ void EnbTitleSceneMgrSub_OnConfirmChoice(void *mgr_raw);
/* 0x00256E90 */ void EnbTitleSceneMgrSub_OpenSlotSelector(void *mgr_raw);
/* 0x00256FA0 */ void EnbTitleSceneMgrSub_ShowPrompt(void *mgr_raw);
/* 0x00257070 */ void EnbTitleSceneMgrSub_CancelToParent(void *mgr_raw);
/* 0x002570B0 */ void EnbTitleSceneMgrSub_DrawDebugOverlay(void *mgr_raw, void *render_ctx);
/* 0x002572F0 */ void EnbTitleSceneMgrSub_EnqueueRender(void *mgr_raw);
/* 0x00257330 */ void EnbTitleSceneMgrSub_Cleanup(void *mgr_raw);
/* 0x00257660 */ void EnbTitleSceneMgrSub_OnExit(void *mgr_raw);
/* 0x00257720 */ void EnbTitleSceneMgrSub_Noop(void *mgr_raw);
/* 0x00257730 */ void EnbTitleSceneMgrSub_StepPollStatus(void *mgr_raw);
/* 0x00257790 */ void EnbTitleSceneMgrSub_StepConfirm(void *mgr_raw);
/* 0x00257920 */ void EnbTitleSceneMgrSub_StepTransition(void *mgr_raw);
/* 0x00257990 */ void EnbTitleSceneMgrSub_StepMenuInput(void *mgr_raw);
/* 0x00257C10 */ void EnbTitleSceneMgrSub_StepSaveOp(void *mgr_raw);
/* 0x00257C90 */ void EnbTitleSceneMgrSub_StepFadeAndInput(void *mgr_raw, void *pad_input, f32 dt);

#endif /* ENB_MENU_TITLE_SCENE_MGR_SUB_H */
