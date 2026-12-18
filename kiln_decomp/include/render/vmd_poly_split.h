#ifndef RENDER_VMD_POLY_SPLIT_H
#define RENDER_VMD_POLY_SPLIT_H

#include "common.h"
#include "types/all_types.h"
#include "render/vmd_scissor_rig.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EnbVmdSplitMeshBatch {
    u8 reserved_00[3];
    u8 vert_count;
    u8 reserved_04[8];
    const s16 *pos_stream;
    const s8 *normal_stream;
    const s16 *uv_stream;
    const u8 *color_stream;
    u8 reserved_1c[0x10];
    s32 valid_flag;
} EnbVmdSplitMeshBatch;

typedef struct EnbVmdPolySplitCtrl {
    EnbVmdScissorRig base;          /* +0x000..+0x1F7 */
    u8 reserved_1f8[8];             /* +0x1F8 */
    EnbVec4f view_light_pos_200;    /* +0x200 */
    EnbVec4f view_light_dir_210;    /* +0x210 */
    f32 spec_scale_220;             /* +0x220 */
    u32 gs_prim_template_224;       /* +0x224 */
} EnbVmdPolySplitCtrl;

typedef struct EnbVmdPolyMeshBoneView {
    u8 reserved_00[0x30];
    s16 bone_id_30;
} EnbVmdPolyMeshBoneView;

typedef struct EnbVmdRenderTargetMatrixView {
    u8 reserved_00[0x4A0];
    EnbMat44 mat_4a0;
    u8 reserved_4e0[0x2D0];
    u8 alt_slot_7b0;
    u8 alt_slot_7b1;
    u8 force_primary_only_7b2;
} EnbVmdRenderTargetMatrixView;

typedef struct EnbVmdCtrlSpecFieldsView {
    u8 reserved_00[0x150];
    EnbVec4f tint_150;
    EnbVec4f spec_160;
    EnbVec4f alpha_170;
    EnbVec4f fresnel_180;
} EnbVmdCtrlSpecFieldsView;

typedef struct EnbVmdPolySplitLightBuf {
    u8 reserved_00[0x410];
    u8 reserved_410[0x90];
    EnbMat44 bone_mats[2];
} EnbVmdPolySplitLightBuf;

typedef struct EnbVmdPolySplitSpecSrcView {
    u8 reserved_00[0x410];
    u8 reserved_410[0xE0];
    EnbVec3f light_pos_4f0;
    u8 reserved_4fc[0xC4];
    EnbVec3f light_dir_5c0;
} EnbVmdPolySplitSpecSrcView;

typedef enum EnbVmdSplitVariant {
    ENB_VMD_SPLIT_BASE = 0,
    ENB_VMD_SPLIT_LIT = 1,
    ENB_VMD_SPLIT_SPEC = 2,
    ENB_VMD_SPLIT_ENV = 3
} EnbVmdSplitVariant;

void *EnbVmdPolySplitBase_Destroy(void *self_raw, s16 delete_flag);
void EnbVmdPolySplitBase_EmitMesh(void *ctrl, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch, const EnbMat44 *bone_mats, s32 *active_bone_cache, const void *mat_arg);
void EnbVmdPolySplitLit_EmitMesh(void *ctrl, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch, const EnbMat44 *bone_mats, s32 *active_bone_cache, const EnbSpanController *span_ctrl);
void EnbVmdPolySplitSpec_EmitMesh(void *ctrl, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch, const EnbMat44 *bone_mats, s32 *active_bone_cache, const EnbSpanController *span_ctrl);
void EnbVmdPolySplitEnv_EmitMesh(void *ctrl, EnbRenderContext *render_ctx, const void *model_pos, const EnbVmdMesh *mesh, const void *batch, const EnbMat44 *bone_mats, s32 *active_bone_cache, const EnbSpanController *span_ctrl);

void EnbVmdPolySplit_EmitDualPassTri(void *ctrl, EnbRenderContext *render_ctx, void *v0, void *v1, void *v2);
void EnbVmdPolySplit_SetupRenderTargetRegs(void *ctrl, EnbRenderContext *render_ctx, EnbGifStreamCursor *cursor);
void EnbVmdPolySplit_PushGsRegPair(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbVmdPolySplit_TransformNormalCamSpace(void *ctrl, const EnbRenderContext *render_ctx, void *vert);
void EnbVmdPolySplit_EvalRimSpecular(void *ctrl, const EnbRenderContext *render_ctx, void *vert);
void EnbVmdPolySplit_EvalLightmapUv(void *ctrl, const EnbRenderContext *render_ctx, void *vert);
void EnbVmdPolySplit_SetupLightVectors(void *ctrl, const EnbRenderContext *render_ctx, const void *light_data_raw);
void EnbVmdPolySplit_ConfigurePassState(void *ctrl, const EnbVmdDrawMaterial *mat);

#ifdef __cplusplus
}
#endif

#endif
