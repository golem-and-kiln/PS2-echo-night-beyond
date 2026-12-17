#ifndef RENDER_VMD_DRAW_PASSES_H
#define RENDER_VMD_DRAW_PASSES_H

#include "types/all_types.h"

void EnbVmd_HudSlotNoop(void);
void EnbVmd_EmitHudPass(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *sort_owner,
    void *sort_head,
    void *sort_tail,
    void *bone_mats,
    s32 mat_count,
    s32 mesh_idx);
void EnbVmd_RenderSubmeshPass(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count);
void EnbVmd_RenderSubmeshFromDesc(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    const void *desc_raw);
void EnbVmd_EmitDrawBatches(
    EnbVmdObject *obj,
    EnbRenderContext *render_ctx,
    void *model_pos,
    void *render_opts,
    s32 pass_flag);
void EnbVmd_InitSubmeshSpan(EnbVmdSubmeshSpan *span, const void *mesh_raw);
void EnbVmd_EmitSplitBatches(
    EnbVmdObject *obj,
    EnbRenderContext *render_ctx,
    void *model_pos,
    void *render_opts,
    s32 pass_flag);
void EnbVmd_DrawWithCallbacks(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count,
    u8 pass_mode);
void EnbVmd_EmitMapBatches(
    EnbVmdObject *obj,
    EnbRenderContext *render_ctx,
    void *model_pos,
    void *render_opts,
    u32 shadow_arg0,
    u32 shadow_arg1,
    u32 shadow_arg2,
    u32 shadow_arg3);
void EnbVmd_RenderModel(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count);
void EnbVmd_EmitSplitPrim(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const void *prim_raw);
void EnbVmd_EmitRenderPassHeader(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const void *mesh_raw,
    const void *skin_mats);
void *EnbVmd_EmitViewportMatrixBlock(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const EnbVmdData *vmd_data,
    void *bone_mats,
    s32 mat_count);
void EnbVmd_EmitScaleVectorPacket(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor);
void EnbVmd_EmitLightSetupPacket(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor);
void EnbVmd_EmitEnvLightMatrixPacket(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const EnbVmdData *vmd_data,
    const void *model_mat);
void EnbVmd_EmitRenderModeFlag(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const void *unused_arg0,
    const void *unused_arg1,
    u8 mode_flag);
void EnbVmd_EmitTexClampRegister(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor);
void EnbVmd_EndDrawNoop(void);
void EnbVmd_EmitViewportClipPlanes(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor);
void EnbVmd_EmitTexGroupDmaCall(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    u8 pass_slot);

#endif /* RENDER_VMD_DRAW_PASSES_H */
