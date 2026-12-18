#ifndef ENB_RENDER_GHOST_CLIP_SCENE_H
#define ENB_RENDER_GHOST_CLIP_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostClipPadInput {
    const void *vtable;          /* +0x00 */
    u32 pad_state_a;             /* +0x04 */
    u32 held_buttons;            /* +0x08 */
    u8 reserved_0c[0x2C];        /* +0x0C */
    u32 button_mask;             /* +0x38 */
    u8 reserved_3c[0x04];        /* +0x3C */
} EnbGhostClipPadInput;

typedef struct EnbGhostClipFadeTarget {
    u8 reserved_00[0x68];        /* +0x00 */
    s32 target_slot;             /* +0x68 */
} EnbGhostClipFadeTarget;

typedef struct EnbGhostClipFadeHost {
    u8 reserved_00[0x58];        /* +0x00 */
    EnbGhostClipFadeTarget *target_panel; /* +0x58 */
} EnbGhostClipFadeHost;

typedef struct EnbGhostClipFadeCtrl {
    u8 reserved_00[0x1C];        /* +0x00 */
    EnbGhostClipFadeHost *host;  /* +0x1C */
    u8 reserved_20[0x128];       /* +0x20 */
    s32 pending_cmd_state;       /* +0x148 */
} EnbGhostClipFadeCtrl;

typedef struct EnbGhostClipWidget {
    const void *vtable;          /* +0x00 */
    u8 reserved_04[0x08];        /* +0x04 */
    s32 pos_x;                   /* +0x0C */
    s32 pos_y;                   /* +0x10 */
    u8 reserved_14[0x2C];        /* +0x14 */
    s32 width;                   /* +0x40 */
    s32 height;                  /* +0x44 */
    EnbVec3f tint_or_mode;       /* +0x48 */
    u8 reserved_54[0x1C];        /* +0x54 */
    void *payload_ptr;           /* +0x70 */
    void *tex_ptr;               /* +0x74 */
} EnbGhostClipWidget;

typedef struct EnbGhostClipViewport {
    const void *vtable;          /* +0x000 */
    u8 reserved_004[0x6C];       /* +0x004 */
    u8 channel_desc[0x0C];       /* +0x070 */
    u8 ptr_array[0x230];         /* +0x07C */
    u8 byte_stream[0x118];       /* +0x2AC */
    EnbGhostClipFadeCtrl fade;   /* +0x3C4 */
    EnbGhostClipPadInput pad_input; /* +0x510 */
} EnbGhostClipViewport;

typedef struct EnbGhostClipOwner {
    u8 reserved_00[0x10];        /* +0x00 */
    void *dispatch_scene;        /* +0x10 */
} EnbGhostClipOwner;

typedef struct EnbGhostClipSceneState {
    const void *vtable;          /* +0x000 */
    const void *sub_vtable;      /* +0x004 */
    u8 reserved_008[0x08];       /* +0x008 */
    s32 bounds_rect[4];          /* +0x010 (x0, y0, x1, y1) */
    s32 state_a;                 /* +0x020 */
    s32 state_b;                 /* +0x024 */
    EnbGhostClipOwner *owner;    /* +0x028 */
    u8 vm_pushed;                /* +0x02C */
    u8 reserved_02d[0x03];       /* +0x02D */
    u8 file_handle[0x14];        /* +0x030 */
    u8 task_desc[0x10];          /* +0x044 */
    EnbGhostClipWidget *cursor_widget; /* +0x050 */
    EnbGhostClipViewport viewport;     /* +0x054 */
    u8 confirm_active;           /* +0x5A4 */
    u8 reserved_5a5[0x03];       /* +0x5A5 */
    f32 confirm_timer;           /* +0x5A8 */
} EnbGhostClipSceneState;

typedef struct EnbGhostClipFolderVtable {
    u32 reserved_00[10];
    void (*add_child)(void *folder_raw, void *item_raw, s32 visible); /* +0x28 */
} EnbGhostClipFolderVtable;

typedef struct EnbGhostClipFolderObj {
    const EnbGhostClipFolderVtable *vtable; /* +0x00 */
} EnbGhostClipFolderObj;

/* 0x00254010 */ const char *EnbGhostClip_GetTypeName(void);
/* 0x00254020 */ void EnbGhostClip_DrawClipThunk(void *sub_raw, void *render_ctx);
/* 0x00254030 */ void *EnbGhostClip_DestroyBaseThunk(void *sub_raw, s16 delete_flag);
/* 0x00254040 */ void EnbGhostClip_EnqueueRender(void *scene_raw);
/* 0x00254060 */ void EnbGhostClip_Draw(void *scene_raw, void *render_ctx);
/* 0x00254200 */ void EnbGhostClip_StepUpdate(void *scene_raw, void *pad_input, f32 dt);
/* 0x002547D0 */ s32 EnbGhostClipPad_CheckMask40(const void *pad_raw);
/* 0x002547F0 */ s32 EnbGhostClipPad_CheckMask10(const void *pad_raw);
/* 0x00254810 */ s32 EnbGhostClipPad_CheckMask20(const void *pad_raw);
/* 0x00254830 */ s32 EnbGhostClipPad_CheckMask80(const void *pad_raw);
/* 0x00254850 */ void EnbGhostClip_ResetCursorVelocity(void *vel_raw);
/* 0x00254860 */ void EnbGhostClip_OnExit(void *scene_raw);
/* 0x002548F0 */ void EnbGhostClip_OnEnter(void *scene_raw);
/* 0x00254C00 */ void EnbGhostClip_CleanupScene(void *scene_raw);
/* 0x00254C90 */ s32 EnbGhostClip_ResetWithOwner(void *scene_raw, void *owner_raw);
/* 0x00254D30 */ void *EnbGhostClip_Construct(void *scene_raw, u32 owner_handle);
/* 0x00254E40 */ void EnbGhostClip_DrawSubThunk(void *sub_raw, void *render_ctx);
/* 0x00254E50 */ void *EnbGhostClip_DestroyDerivedSubThunk(void *sub_raw, s16 delete_flag);

#endif /* ENB_RENDER_GHOST_CLIP_SCENE_H */
