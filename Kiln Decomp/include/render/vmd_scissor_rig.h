#ifndef RENDER_VMD_SCISSOR_RIG_H
#define RENDER_VMD_SCISSOR_RIG_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EnbVmdScissorVert {
    EnbVec4f pos_local;      /* +0x00 */
    EnbVec4f ndc;            /* +0x10 */
    EnbVec4f stq;            /* +0x20 */
    EnbVec4f color;          /* +0x30 */
    EnbVec4f screen_pos;     /* +0x40 */
    EnbVec4f normal;         /* +0x50 */
    EnbVec4f tangent_or_uv;  /* +0x60 */
    EnbVec4f extra_vec;      /* +0x70 */
    union {
        EnbVec4f world_pos;  /* +0x80 */
        const u8 *cull_flags;
    } tail_80;
    s32 fog_fixed_1c;        /* +0x90: used during packing/scratch */
    s32 pad_94;              /* +0x94 */
    f32 fog_alpha;           /* +0x98 */
    s32 flags_9c;            /* +0x9C */
    f32 lightmap_u;          /* +0xA0 */
} EnbVmdScissorVert;

typedef struct EnbVmdScissorRig {
    const void *vtable;          /* +0x000 */
    f32 guard_min_x;             /* +0x004 */
    f32 guard_max_x;             /* +0x008 */
    f32 guard_min_y;             /* +0x00C */
    f32 guard_max_y;             /* +0x010 */
    f32 near_z;                  /* +0x014 */
    u8 reserved_018[0x118];      /* +0x018 */
    u8 clip_normal_flag;         /* +0x130 */
    u8 reserved_131[3];          /* +0x131 */
    s32 clip_mask_all;           /* +0x134 */
    s32 clip_mask_near;          /* +0x138 */
    s32 clip_mask_neg_x;         /* +0x13C */
    s32 clip_mask_pos_x;         /* +0x140 */
    s32 clip_mask_neg_y;         /* +0x144 */
    s32 clip_mask_pos_y;         /* +0x148 */
    u8 reserved_14c[0x44];       /* +0x14C */
    u32 gs_ref_addr_190;         /* +0x190 */
    u32 gs_ref_qwc_194;          /* +0x194 */
    u64 *saved_dma_ptr_198;      /* +0x198 */
    u32 gs_alpha_lo_19c;         /* +0x19C */
    s32 tri_vert_count_1a0;      /* +0x1A0 */
    s32 draw_mode_1a4;           /* +0x1A4 */
    u8 reserved_1a8[8];          /* +0x1A8 */
    EnbMat44 clip_mat_1b0;       /* +0x1B0 */
    f32 tex_stride_1f0;          /* +0x1F0 */
    s32 prim_reg_count_1f4;      /* +0x1F4 */
} EnbVmdScissorRig;

typedef struct EnbVmdVu0WorkRegs {
    EnbVec4f vf[32];
} EnbVmdVu0WorkRegs;

typedef struct EnbVmdFogClipView {
    u8 reserved_00[0x390];
    f32 fog_near;
    f32 fog_far;
    f32 fade_min;
    f32 fade_max;
} EnbVmdFogClipView;

typedef struct EnbVmdEnvProjParams {
    u32 header_00;
    f32 near_plane_04;
} EnbVmdEnvProjParams;

typedef struct EnbVmdEnvProjSub {
    u32 header_00;
    const EnbVmdEnvProjParams *params_04;
} EnbVmdEnvProjSub;

typedef struct EnbVmdEnvProjRoot {
    u32 header_00;
    const EnbVmdEnvProjSub *sub_04;
} EnbVmdEnvProjRoot;

typedef struct EnbVmdSceneLightItem {
    u8 reserved_00[0x44];
    f32 intensity_44;
    u8 reserved_48[0x08];
} EnbVmdSceneLightItem;

typedef struct EnbVmdSceneLightList {
    EnbVmdSceneLightItem *items;
} EnbVmdSceneLightList;

typedef struct EnbVmdDmaPair {
    u64 lo;
    u64 hi;
} EnbVmdDmaPair;

typedef enum EnbVmdClipAxisMode {
    ENB_VMD_CLIP_POS_Y = 0,
    ENB_VMD_CLIP_NEG_Y = 1,
    ENB_VMD_CLIP_POS_X = 2,
    ENB_VMD_CLIP_NEG_X = 3,
    ENB_VMD_CLIP_NEAR_Z = 4
} EnbVmdClipAxisMode;

EnbVmdVu0WorkRegs *EnbVmdScissorRig_GetVu0Regs(void);

void EnbVmdScissorRig_EvalFogAlpha(void *rig, const EnbRenderContext *render_ctx, void *vert, u8 enable_fade);
void EnbVmdScissorRig_ClipTriPosY(void *rig, EnbRenderContext *render_ctx, void *v0, void *v1, void *v2, EnbVec4f *edge_deltas);
void EnbVmdScissorRig_ClipTriNegY(void *rig, EnbRenderContext *render_ctx, void *v0, void *v1, void *v2, EnbVec4f *edge_deltas);
void EnbVmdScissorRig_ClipTriPosX(void *rig, EnbRenderContext *render_ctx, void *v0, void *v1, void *v2, EnbVec4f *edge_deltas);
void EnbVmdScissorRig_ClipTriNegX(void *rig, EnbRenderContext *render_ctx, void *v0, void *v1, void *v2, EnbVec4f *edge_deltas);
void EnbVmdScissorRig_ClipTriNearZ(void *rig, EnbRenderContext *render_ctx, void *v0, void *v1, void *v2, EnbVec4f *edge_deltas);

void EnbVmdScissorRig_ClipEdgeY(void *rig, void *out_vert, const void *v0, const void *v1, const EnbVec4f *delta, f32 plane_y, f32 t_ndc);
void EnbVmdScissorRig_InterpVertexY(void *rig, void *out_vert, const void *v0, const void *v1, f32 plane_y, f32 t_ndc, f32 cross_denom, f32 dx_world, f32 dy_world, f32 dz_world);
void EnbVmdScissorRig_ClipEdgeX(void *rig, void *out_vert, const void *v0, const void *v1, const EnbVec4f *delta, f32 plane_x, f32 t_ndc);
void EnbVmdScissorRig_InterpVertexX(void *rig, void *out_vert, const void *v0, const void *v1, f32 plane_x, f32 t_ndc, f32 cross_denom, f32 dx_world, f32 dy_world, f32 dz_world);
void EnbVmdScissorRig_ClipEdgeNearZ(void *rig, void *out_vert, const void *v0, const void *v1, f32 t_ndc, f32 plane_z);

s32 EnbVmdScissorRig_TransformAndClassifyVert(void *rig, void *vert);
void EnbVmdScissorRig_BeginScissor(void *rig, s32 unused_mode, EnbGifStreamCursor *cursor);
void EnbVmdScissorRig_EmitClippedTri(void *rig, EnbRenderContext *render_ctx, void *v0, void *v1, void *v2);
void EnbVmdScissorRig_EndScissor(void *rig, EnbGifStreamCursor *cursor);
void EnbVmdScissorRig_ConcatClipMatrix(void *rig, const EnbMat44 *proj_view_mat, const EnbMat44 *model_mat);
void EnbVmd_FlushDebugLightRig(void *light_rig, EnbRenderContext *render_ctx, EnbVmdData *vmd_data);

void *EnbVmdScissorRig_Destroy(void *self_raw, s16 delete_flag);
void *EnbVmdPolySplitSubA_Destroy(void *self_raw, s16 delete_flag);
void *EnbVmdPolySplitSubB_Destroy(void *self_raw, s16 delete_flag);
void *EnbVmdPolySplitSubC_Destroy(void *self_raw, s16 delete_flag);
void *EnbVmdPolySplitNode_Destroy(void *self_raw, s16 delete_flag);

#ifdef __cplusplus
}
#endif

#endif
