#ifndef ENB_RENDER_PARTICLE_DRAW_QUAD_H
#define ENB_RENDER_PARTICLE_DRAW_QUAD_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbQuadCtrlScaleDesc {
    u8 reserved_00[0x20];
    f32 inv_scale_20; /* +0x20 */
} EnbQuadCtrlScaleDesc;

typedef struct EnbQuadCtrlVtable {
    u32 reserved_00[28];
    void (*submit_pass)(void *ctrl, EnbRenderContext *render_ctx, void *prim_start, void *prim_end,
                        const void *bone_mats, s32 mat_count, s32 mat_idx); /* +0x70 */
} EnbQuadCtrlVtable;

typedef struct EnbQuadDrawCtrl {
    const EnbQuadCtrlVtable *vtable;         /* +0x00 */
    const EnbQuadCtrlScaleDesc *const *desc_ptr_04; /* +0x04 */
} EnbQuadDrawCtrl;

typedef struct EnbQuadPrimBounds {
    s16 x; /* +0x00 */
    s16 y; /* +0x02 */
    s16 z; /* +0x04 */
} EnbQuadPrimBounds;

typedef struct EnbQuadPrimMatDesc {
    u8 reserved_00[0x34];
    u8 layer_34; /* +0x34 */
} EnbQuadPrimMatDesc;

typedef struct EnbQuadPrimNode {
    u32 reserved_00;                  /* +0x00 */
    const EnbQuadPrimBounds *bounds;  /* +0x04 */
    u8 reserved_08[0x24];             /* +0x08 */
    const EnbQuadPrimMatDesc *mat;    /* +0x2C */
} EnbQuadPrimNode;

typedef struct EnbQuadDrawChain {
    const void *vtable;     /* +0x00 */
    void *ctrl;             /* +0x04 */
    void *render_ctx;       /* +0x08 */
    void *prim_start;       /* +0x0C */
    void *prim_end;         /* +0x10 */
    const void *bone_mats;  /* +0x14 */
    s32 mat_count;          /* +0x18 */
    s32 mat_idx;            /* +0x1C */
    const void *light_arr;  /* +0x20 */
    const void *light_list; /* +0x24 */
} EnbQuadDrawChain;

typedef struct EnbDrawZOrderAux {
    const void *vtable;               /* +0x0000 */
    EnbQuadDrawChain entries[255];    /* +0x0004 */
    u8 pad_27dc[4];                   /* +0x27DC */
    s32 count;                        /* +0x27E0 */
    u8 pad_27e4[0x0C];                /* +0x27E4 */
    EnbDrawZOrderContext zorder_table;/* +0x27F0 */
} EnbDrawZOrderAux;

typedef struct EnbGhostMirrorPlaneState {
    u8 plane_id_00;     /* +0x00 */
    u8 pad_01[0x0F];    /* +0x01 */
    EnbVec3f pos_10;    /* +0x10 */
    f32 w_1c;           /* +0x1C */
    u8 shadow_active_20;/* +0x20 */
    u8 pad_21[3];       /* +0x21 */
} EnbGhostMirrorPlaneState;

/* Host pointer sizes differ from PS2 EE 32-bit pointers; omit pointer-bearing STATIC_ASSERTs. */

/* 0x00268790 */
void EnbParticleDraw_SubmitQuad(void *emitter_raw, const void *ctrl_raw, EnbRenderContext *render_ctx,
                                void *prim_start, void *prim_end, const void *bone_mats,
                                s32 mat_count, s32 mat_idx, const void *light_arr, const void *light_list);
/* 0x00268920 */
void EnbDrawZOrderAux_Flush(void *zorder_aux, void *viewport_raw);
/* 0x00268940 */
void EnbMapEnv_ResetHudBuffer(void *hud_env_base);
/* 0x00268950 */
void EnbDrawZOrderAux_Cleanup(void *zorder_aux);
/* 0x00268960 */
void EnbDrawZOrderAux_Reset(void *zorder_aux);
/* 0x00268A20 */
void EnbQuadDrawChain_Execute(void *chain_raw, void *render_ctx_raw);
/* 0x00268A70 */
void EnbGhostTail_SetMirrorPlane(void *tail_sub, s32 enabled, s32 plane_id, const EnbVec3f *pos);
/* 0x00268AA0 */
void EnbGhostTail_SetShadowActive(void *tail_sub, s32 slot, s32 active);
/* 0x00268AB0 */
s32 EnbHitCull_TestAndProject(EnbHitCullNode *cull_node, EnbVec4f *out_vec, const void *draw_param);

#endif /* ENB_RENDER_PARTICLE_DRAW_QUAD_H */
