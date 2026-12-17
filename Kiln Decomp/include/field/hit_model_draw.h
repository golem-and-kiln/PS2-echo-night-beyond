#ifndef ENB_FIELD_HIT_MODEL_DRAW_H
#define ENB_FIELD_HIT_MODEL_DRAW_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void EnbHitBspRef_SetRight(void *out_node_raw, const void *node_ref_raw);
s32 EnbHitBspRef_HasRight(const void *node_ref_raw);
s32 EnbHitBspRef_HasExtra(const void *node_ref_raw);
s32 EnbHitBspRef_IsNull(const void *node_ref_raw);
void EnbHitBspRef_SetExtra(void *out_node_raw, const void *node_ref_raw);
void EnbHitModel_DrawVisibleMeshes(void *draw_ctx_raw, const void *hit_model_raw, const void *vis_matrices_raw);
void EnbHitBsp_DrawNode(EnbHitDrawCtx *draw_ctx, EnbDrawViewport *viewport, const EnbHitMesh *mesh, EnbHitBspNode *const *node_ref);
void EnbVec4i_Set(EnbVec4i *vec, s32 x, s32 y, s32 z, s32 w);
f32 *EnbVec4f_IndexF32Mut(f32 *vec, s32 idx);
const f32 *EnbVec4f_IndexF32(const f32 *vec, s32 idx);
EnbVec4f *EnbDrawViewport_GetLightColorBase(EnbVec4f *light_dirs);
EnbVec4f *EnbVec4f_ClampScalarRange(void *vec_raw, f32 min_val, f32 max_val);
EnbVec4f *EnbVu0_TransformVec4(const void *mat_raw, EnbVec4f *out, const EnbVec4f *in);
const EnbVec4f *EnbVec4f_IdentityPtr(const EnbVec4f *vec);
EnbVec4f *EnbVec4f_IdentityMutPtr(EnbVec4f *vec);
void EnbHitGif_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *alpha1_val);
void EnbHitGif_PushTest1(EnbGifStreamCursor *cursor, const u64 *test1_val);
void EnbHitDrawCtx_RenderModel(EnbHitDrawCtx *draw_ctx, EnbDrawViewport *viewport, EnbHitModelHeader *const *hit_ref, const EnbMat44 *mesh_matrices);

#ifdef __cplusplus
}
#endif

#endif /* ENB_FIELD_HIT_MODEL_DRAW_H */
