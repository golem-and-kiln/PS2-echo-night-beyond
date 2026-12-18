#ifndef RENDER_DRAW_VIEWPORT_FOG_H
#define RENDER_DRAW_VIEWPORT_FOG_H

#include "common.h"
#include "types/all_types.h"

#define ENB_GS_REG_XYOFFSET_2 0x19ULL
#define ENB_GS_REG_SCISSOR_2  0x41ULL
#define ENB_GS_REG_FRAME_2    0x4DULL
#define ENB_GS_REG_ZBUF_2     0x4FULL

typedef void (*EnbViewportFogWidgetShowFn)(void *self, s32 visible);
typedef void (*EnbViewportFogWorldPostFn)(void *self, void *viewport_raw, const void *rot_matrix_raw);

typedef struct EnbDrawFogHookView {
    u32 vtable_word;     /* +0x00 */
    u32 sub_vtable_word; /* +0x04 */
    f32 fog_density;     /* +0x08 */
    u32 reserved_0c;     /* +0x0C */
} EnbDrawFogHookView;

typedef struct EnbViewportFogEnvCamCfg {
    u8 reserved_00[0x2C]; /* +0x00 */
    f32 fov_rad;          /* +0x2C */
} EnbViewportFogEnvCamCfg;

typedef struct EnbViewportFogEnvView {
    u8 reserved_00[0xB4];                   /* +0x00 */
    const EnbViewportFogEnvCamCfg *cam_cfg; /* +0xB4 */
} EnbViewportFogEnvView;

typedef struct EnbViewportFogWorldDoc {
    u32 header_00;   /* +0x00 */
    u32 doc_core_04; /* +0x04 */
} EnbViewportFogWorldDoc;

typedef struct EnbViewportFogVisorNode {
    const u32 *vtable_slots; /* +0x00 */
} EnbViewportFogVisorNode;

typedef struct EnbViewportFogWorldView {
    u8 reserved_00[0x20];            /* +0x0000 */
    void *active_ghost_scene;        /* +0x0020 */
    u8 reserved_28[0xA68];           /* +0x0028 */
    u8 render_unit[0xC10];           /* +0x0A90 */
    EnbViewportFogVisorNode visor_node; /* +0x16A0 */
    u8 reserved_16a8[0xC48];         /* +0x16A8 */
    EnbViewportFogWorldDoc *doc_22f0;/* +0x22F0 */
} EnbViewportFogWorldView;

typedef struct EnbViewportFogWidgetView {
    u8 reserved_00[0x48]; /* +0x00 */
    EnbVec3f pos;         /* +0x48 */
} EnbViewportFogWidgetView;

typedef struct EnbViewportFogOwner {
    u8 reserved_00[0x10]; /* +0x00 */
    void *dispatch_scene; /* +0x10 */
} EnbViewportFogOwner;

typedef struct EnbViewportFogWidgetVtable32 {
    u32 slots[8];
} EnbViewportFogWidgetVtable32;

typedef struct EnbViewportFogFileBind {
    u32 header_addr; /* +0x00 */
    u32 vtable_addr; /* +0x04 */
    u32 data_addr;   /* +0x08 */
    u32 size_bytes;  /* +0x0C */
    u8 owned_flag;   /* +0x10 */
    u8 pad_11[3];    /* +0x11 */
} EnbViewportFogFileBind;

typedef struct EnbViewportFogTaskDesc {
    u32 vtable_addr; /* +0x00 */
    u32 task_param;  /* +0x04 */
    u8 active_flag;  /* +0x08 */
    u8 pad_09[3];    /* +0x09 */
} EnbViewportFogTaskDesc;

typedef struct EnbViewportFogPadState {
    u32 header_addr;      /* +0x00 */
    u32 held_buttons;     /* +0x04 */
    u32 pressed_buttons;  /* +0x08 */
    u32 released_buttons; /* +0x0C */
    u8 reserved_10[0x28]; /* +0x10 */
    u32 active_mask;      /* +0x38 */
    u32 tail_state;       /* +0x3C */
} EnbViewportFogPadState;

typedef struct EnbViewportFogResList {
    u32 vtable_addr;                   /* +0x000 */
    u8 reserved_04[0x6C];              /* +0x004 */
    EnbChannelDescriptor channel_desc; /* +0x070 */
    u8 ptr_array[0x230];               /* +0x07C */
    u8 byte_stream[0x118];             /* +0x2AC */
    u8 table_7c[0x14C];                /* +0x3C4 */
    EnbViewportFogPadState pad_state;  /* +0x510 */
} EnbViewportFogResList;

typedef struct EnbViewportFogSceneBase {
    u32 vtable_addr;                /* +0x000 */
    u32 sub_vtable_addr;            /* +0x004 */
    u32 owner_handle;               /* +0x008 */
    u32 status_word;                /* +0x00C */
    u32 owner_addr;                 /* +0x010 */
    u8 vm_pushed;                   /* +0x014 */
    u8 pad_15[3];                   /* +0x015 */
    EnbViewportFogFileBind file_bind;/* +0x018 */
    EnbViewportFogTaskDesc task_desc;/* +0x02C */
    EnbViewportFogResList res_list; /* +0x038 */
} EnbViewportFogSceneBase;

typedef struct EnbViewportFogRegionCursor {
    u32 vtable_addr;      /* +0x00 */
    u32 range_addr;       /* +0x04 */
    s32 sel_idx;          /* +0x08 */
    s32 prev_idx;         /* +0x0C */
    s32 max_idx;          /* +0x10 */
    u8 dirty_flag;        /* +0x14 */
    u8 pad_15[3];         /* +0x15 */
    u32 clamp_fn_addr;    /* +0x18 */
    u8 reserved_1c[0x1C]; /* +0x1C */
    u32 owner_slot;       /* +0x38 */
    u8 reserved_3c[0x14]; /* +0x3C */
} EnbViewportFogRegionCursor;

typedef struct EnbViewportFogSlotAccessor {
    u32 vtable_addr;  /* +0x00 */
    u32 reserved_04;  /* +0x04 */
    u32 widget_addr;  /* +0x08 */
    u32 slot_record;  /* +0x0C */
} EnbViewportFogSlotAccessor;

typedef struct EnbViewportFogListSlot {
    u32 vtable_addr;      /* +0x00 */
    u8 reserved_04[0x80]; /* +0x04 */
    s32 cursor_idx;       /* +0x84 */
    u32 reserved_88;      /* +0x88 */
} EnbViewportFogListSlot;

typedef struct EnbGhostRegionSceneState {
    EnbViewportFogSceneBase base;            /* +0x000 */
    EnbViewportFogRegionCursor cursor;       /* +0x588 */
    u8 cursor_storage[0x20];                 /* +0x5D8 */
    EnbViewportFogSlotAccessor slot_accessor;/* +0x5F8 */
    u32 cam_aux_vtable;                      /* +0x608 */
    f32 confirm_timer;                       /* +0x60C */
    u8 confirm_active;                       /* +0x610 */
    u8 pad_611[3];                           /* +0x611 */
    u8 modal_locked;                         /* +0x614 */
    u8 pad_615[3];                           /* +0x615 */
} EnbGhostRegionSceneState;

typedef struct EnbGhostFilterContainerState {
    EnbViewportFogSceneBase base;            /* +0x000 */
    EnbViewportFogListSlot list_slot;        /* +0x588 */
    EnbViewportFogSlotAccessor slot_accessor;/* +0x614 */
    u32 cam_aux_vtable;                      /* +0x624 */
    u8 is_solved;                            /* +0x628 */
    u8 pad_629[3];                           /* +0x629 */
    s32 initial_grid[5][5];                  /* +0x62C */
    s32 active_grid[5][5];                   /* +0x690 */
    f32 sfx_timer;                           /* +0x6F4 */
    s32 pending_sfx_id;                      /* +0x6F8 */
    u8 sfx_timer_active;                     /* +0x6FC */
    u8 pad_6fd[3];                           /* +0x6FD */
    EnbVec3f step_ptmf;                      /* +0x700 */
    f32 status_timer;                        /* +0x70C */
} EnbGhostFilterContainerState;

STATIC_ASSERT(sizeof(EnbDrawFogHookView) == 0x10, "EnbDrawFogHookView size mismatch");
STATIC_ASSERT(offsetof(EnbDrawFogHookView, fog_density) == 0x08, "EnbDrawFogHookView fog_density mismatch");
STATIC_ASSERT(sizeof(EnbGhostRegionSceneState) == 0x618, "EnbGhostRegionSceneState size mismatch");
STATIC_ASSERT(offsetof(EnbGhostRegionSceneState, base.res_list) == 0x38, "EnbGhostRegionSceneState res_list mismatch");
STATIC_ASSERT(offsetof(EnbGhostRegionSceneState, base.res_list.pad_state) == 0x548, "EnbGhostRegionSceneState pad_state mismatch");
STATIC_ASSERT(offsetof(EnbGhostRegionSceneState, cursor) == 0x588, "EnbGhostRegionSceneState cursor mismatch");
STATIC_ASSERT(offsetof(EnbGhostRegionSceneState, slot_accessor) == 0x5F8, "EnbGhostRegionSceneState slot_accessor mismatch");
STATIC_ASSERT(offsetof(EnbGhostRegionSceneState, cam_aux_vtable) == 0x608, "EnbGhostRegionSceneState cam_aux_vtable mismatch");
STATIC_ASSERT(offsetof(EnbGhostRegionSceneState, modal_locked) == 0x614, "EnbGhostRegionSceneState modal_locked mismatch");
STATIC_ASSERT(sizeof(EnbGhostFilterContainerState) == 0x710, "EnbGhostFilterContainerState size mismatch");
STATIC_ASSERT(offsetof(EnbGhostFilterContainerState, list_slot.cursor_idx) == 0x60C, "EnbGhostFilterContainerState cursor_idx mismatch");
STATIC_ASSERT(offsetof(EnbGhostFilterContainerState, slot_accessor) == 0x614, "EnbGhostFilterContainerState slot_accessor mismatch");
STATIC_ASSERT(offsetof(EnbGhostFilterContainerState, cam_aux_vtable) == 0x624, "EnbGhostFilterContainerState cam_aux_vtable mismatch");
STATIC_ASSERT(offsetof(EnbGhostFilterContainerState, initial_grid) == 0x62C, "EnbGhostFilterContainerState initial_grid mismatch");
STATIC_ASSERT(offsetof(EnbGhostFilterContainerState, active_grid) == 0x690, "EnbGhostFilterContainerState active_grid mismatch");
STATIC_ASSERT(offsetof(EnbGhostFilterContainerState, step_ptmf) == 0x700, "EnbGhostFilterContainerState step_ptmf mismatch");
STATIC_ASSERT(offsetof(EnbGhostFilterContainerState, status_timer) == 0x70C, "EnbGhostFilterContainerState status_timer mismatch");

void EnbDrawViewport_SetFogDensity(void *draw_hook, const void *fog_ctrl);
void EnbGhostClipScene_DrawOverlay(void *scene_raw, void *viewport_raw);

void EnbGifStream_PushScissor2(void *cursor_raw, const u64 *val_ptr);
void *EnbGsScissor2_Init(void *dst_raw, const void *src_raw);
void EnbGifStream_PushXyOffset2(void *cursor_raw, const u64 *val_ptr);
void *EnbGsXyOffset2_Init(void *dst_raw, const void *src_raw);
void EnbGifStream_PushZbuf2(void *cursor_raw, const u64 *val_ptr);
void *EnbGsZbuf2_Init(void *dst_raw, const void *src_raw);
void EnbGifStream_PushFrame2(void *cursor_raw, const u64 *val_ptr);
void *EnbGsFrame2_Init(void *dst_raw, const void *src_raw);

void EnbGhostRegionScene_CleanupFull(void *scene_raw);
void EnbGhostRegionScene_OnCancel(void *scene_raw);
void EnbGhostRegionScene_DrawOverlay(void *scene_raw, void *viewport_raw);
void EnbGhostRegionScene_Update(void *scene_raw, void *pad_input, f32 dt);
void EnbGhostRegionScene_Load(void *scene_raw);
void EnbGhostRegionScene_Cleanup(void *scene_raw);
s32 EnbGhostRegionScene_Open(void *scene_raw, void *owner_raw, void *param_raw);
void *EnbGhostRegionScene_Construct(void *scene_raw);
const void *EnbGhostRegionScene_GetSceneName(const void *scene_raw);

void EnbGhostFilterStub_NoopA(void *self_raw);
s32 EnbGhostFilterStub_ReturnOne(void *self_raw);
s32 EnbGhostFilterStub_ReturnZeroA(void *self_raw);
s32 EnbGhostFilterStub_ReturnZeroB(void *self_raw);
void EnbGhostFilterStub_NoopB(void *self_raw);

void EnbGhostRegionScene_DrawOverlayThunk(void *subobj_raw, void *viewport_raw);
void *EnbGhostRegionScene_DestroyThunk(void *subobj_raw, s16 delete_flag);

void EnbGhostWorldScene_RenderPass(void *draw_ctx_raw, void *viewport_raw, const void *rot_matrix_raw);
void EnbGhostWorldScene_StepVoiceIfActive(void *unused_raw);

void EnbGhostFilterContainer_ResetFlagsAndSlots(void *scene_raw);
void EnbGhostFilterContainer_SyncSlotStates(void *scene_raw);
void EnbGhostFilterContainer_CleanupFull(void *scene_raw);
void EnbGhostFilterContainer_DrawOverlay(void *scene_raw, void *viewport_raw);
void EnbGhostFilterContainer_StepStatusTimer(void *scene_raw, f32 dt);
void EnbGhostFilterContainer_HandleConfirmInput(void *scene_raw, void *pad_input);
void EnbGhostFilterContainer_Update(void *scene_raw, void *pad_input, f32 dt);
void EnbGhostFilterContainer_Load(void *scene_raw);
void EnbGhostFilterContainer_Cleanup(void *scene_raw);
s32 EnbGhostFilterContainer_Open(void *scene_raw, void *owner_raw, void *param_raw);
void *EnbGhostFilterContainer_Construct(void *scene_raw);

#endif
