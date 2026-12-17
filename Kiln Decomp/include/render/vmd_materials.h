#ifndef RENDER_VMD_MATERIALS_H
#define RENDER_VMD_MATERIALS_H

#include "types/all_types.h"

#define ENB_VMD_SUBCLASS_NONE 0x0U
#define ENB_VMD_SUBCLASS_BATCH 0x1U
#define ENB_VMD_SUBCLASS_SPLIT 0x2U

#define ENB_VMD_MAT_PARAM_DEFAULT 0U
#define ENB_VMD_MAT_PARAM_COLOR0 1U
#define ENB_VMD_MAT_PARAM_COLOR1 2U
#define ENB_VMD_MAT_PARAM_COLOR2 3U
#define ENB_VMD_MAT_PARAM_COLOR3 4U
#define ENB_VMD_MAT_PARAM_COLOR4 5U

void EnbVmdObject_NoOpSlot(void);
void EnbVmdRenderMode_SetDmaTableTag(u8 *out_mode, EnbGifStreamCursor *cursor, s8 mode_idx);
void EnbVmdObject_GetMaterialMatrixByName(EnbVmdObject *obj, EnbMat44 *out_mat, const char *name);
EnbVmdMaterial *EnbVmdObject_FindMaterialByName(EnbVmdObject *obj, const char *name);
void EnbVmdObject_SetMaterialParam(EnbVmdObject *obj, const char *name, u8 mode, f32 value);
void EnbVmdObject_ResetAllMaterialParams(EnbVmdObject *obj, f32 value);
void EnbVmdObject_Render(EnbVmdObject *obj, EnbRenderContext *ctx, void *model_pos, void *render_opts);
void EnbVmdObject_SubmitMaterialPacket(
    EnbVmdObject *obj,
    void *unused_ctx,
    EnbGifStreamCursor *cursor,
    void *unused_opts,
    EnbVmdMaterial *mat);
void EnbVmdObject_BindMaterialGsPacket(
    EnbVmdObject *obj,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag);
void EnbVmdObject_EmitMaterialBlendPacket(
    EnbVmdObject *obj,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat);

#endif /* RENDER_VMD_MATERIALS_H */
