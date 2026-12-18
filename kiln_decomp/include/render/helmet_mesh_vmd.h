#ifndef ENB_RENDER_HELMET_MESH_VMD_H
#define ENB_RENDER_HELMET_MESH_VMD_H

#include "common.h"
#include "types/all_types.h"

/*
 * Helmet battery/visor overlay mesh, debug tweaker bindings, multi-pass GS alpha
 * clear/resolve renderer, and VMD manager lifecycle (0x0026ECE0..0x00271230).
 */

typedef struct EnbHelmetQuadNode {
    u8 reserved_00[0x0C];           /* 0x00 */
    s32 pos_x;                      /* 0x0C */
    s32 pos_y;                      /* 0x10 */
    u32 rgba;                       /* 0x14 */
    u8 reserved_18[0x28];           /* 0x18 */
    s32 width;                      /* 0x40 */
    s32 height;                     /* 0x44 */
    f32 scale_x;                    /* 0x48 */
    f32 scale_y;                    /* 0x4C */
    f32 scale_z;                    /* 0x50 */
} EnbHelmetQuadNode;

typedef struct EnbHelmetTweenVtable {
    u8 reserved_00[0x0C];                           /* 0x00 */
    void (*get_color)(void *self, u32 *out_rgba);   /* 0x0C */
    u8 reserved_10[0x18];                           /* 0x10 */
    void (*step)(void *self);                       /* 0x28 */
} EnbHelmetTweenVtable;

typedef struct EnbHelmetTweenSlot {
    const EnbHelmetTweenVtable *vtable; /* 0x00 */
    u8 reserved_04;                     /* 0x04 */
    u8 active;                          /* 0x05 */
    u8 flags;                           /* 0x06 */
    u8 reserved_07[0x11];               /* 0x07 */
    u32 start_rgba;                     /* 0x18 */
    u8 reserved_1c[0x10];               /* 0x1C */
    u32 end_rgba;                       /* 0x2C */
    u8 reserved_30[0x14];               /* 0x30 */
    u32 ptmf_words[3];                  /* 0x44..0x4F */
    f32 cur_val;                        /* 0x50 */
    f32 duration;                       /* 0x54 */
} EnbHelmetTweenSlot; /* sizeof == 0x58 */

typedef struct EnbHelmetPanelViewport {
    u32 vtable_word;                    /* 0x000 */
    u8 reserved_04[0x6C];               /* 0x004 */
    u8 channel_desc[0x0C];              /* 0x070 */
    u8 ptr_array[0x230];                /* 0x07C */
    u8 inline_stream[0x118];            /* 0x2AC */
    u8 region_table[0x14C];             /* 0x3C4 */
    u8 aux_rect[0x40];                  /* 0x510 */
} EnbHelmetPanelViewport; /* sizeof == 0x550 */

typedef struct EnbHelmetMeshState {
    const void *vtable;                 /* 0x000 */
    EnbHelmetPanelViewport panel_a;     /* 0x004 */
    EnbHelmetPanelViewport panel_b;     /* 0x554 */
    s32 mode;                           /* 0xAA4 */
    u8 pending_mode_apply;              /* 0xAA8 */
    u8 reserved_aa9[0x03];              /* 0xAA9 */
    f32 state_timer;                    /* 0xAAC */
    u32 reserved_ab0;                   /* 0xAB0 */
    u8 is_resetting;                    /* 0xAB4 */
    u8 reserved_ab5[0x03];              /* 0xAB5 */
    EnbHelmetQuadNode *quad_nodes[5];   /* 0xAB8..0xAC8 */
    EnbHelmetTweenSlot tween_a;         /* 0xACC */
    EnbHelmetTweenSlot tween_b;         /* 0xB24 */
    EnbHelmetTweenSlot tween_c;         /* 0xB7C */
    f32 saved_timer;                    /* 0xBD4 */
    f32 prev_charge_frac;               /* 0xBD8 */
} EnbHelmetMeshState; /* sizeof == 0xBDC */

typedef struct EnbVmdMgrEntry {
    u8 raw_bytes[0x28];                 /* 0x00 */
} EnbVmdMgrEntry; /* sizeof == 0x28 */

typedef struct EnbVmdMgrSub {
    const void *vtable;                 /* 0x0000 */
    EnbVmdMgrEntry entries[255];        /* 0x0004 */
    u8 reserved_27dc[0x14];             /* 0x27DC */
    u8 zorder_table[0x100];             /* 0x27F0 */
} EnbVmdMgrSub;

typedef struct EnbVmdMgrState {
    const void *vtable;                 /* 0x0000 */
    u8 flags[2];                        /* 0x0004 */
    u8 reserved_06[0x0A];               /* 0x0006 */
    EnbVmdMgrSub sub;                   /* 0x0010 */
} EnbVmdMgrState;

void *EnbHelmetMesh_Construct(void *mesh_raw);
void EnbHelmetMesh_BuildTweakerPanel(void *mesh_raw, void *panel_raw);
void EnbHelmetMesh_Render(void *mesh_raw, void *viewport_raw);
void EnbHelmetMesh_ApplyEffectState(void *mesh_raw, s32 mode);
void EnbHelmetMesh_ResetState(void *mesh_raw, s32 mode);
void EnbHelmetMesh_SetMode(void *mesh_raw, s32 mode);
void EnbHelmetMesh_Step(void *mesh_raw, f32 dt);
void EnbWorldGraphC_ReleaseNodes(void *graph_c);
void EnbHelmetMesh_LoadAsset(void *mesh_raw);
void *EnbVmdMgr_Init(void *vmd_mgr);
void *EnbVmdMgr_Destroy(void *vmd_mgr, s16 delete_flag);
void *EnbVmdMgr_Construct(void *vmd_mgr);
void EnbVmd_SubmitHudOverlayTextures(u8 *hud_flags, EnbRenderContext *ctx, u8 hud_slot);

#endif
