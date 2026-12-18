#ifndef RENDER_VMD_CTRL_CORE_H
#define RENDER_VMD_CTRL_CORE_H

#include "types/all_types.h"

s32 EnbVmd_BuildGifPacketDryRun(void *obj, void *model_pos, void *render_opts, s32 max_bytes);
s32 EnbVmd_CalcPacketSizeForCtrl(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts);
s32 EnbVmdTempObject_CalcPacketSize(void *unused_obj, void *model_pos, void *render_opts);
s32 EnbVmd_DryRunWithOptions(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts, s32 max_bytes);
void *EnbVmdCtrl_CleanupOwned(EnbVmdCtrlObject *ctrl);
void EnbVmdTempObject_ResetState(void *self);
void EnbVmd_EmitTintColorVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat);
void EnbVmd_EmitAlphaFadeVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat);
void EnbVmd_EmitSpecularColorVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat);
void EnbVmd_EmitFresnelParamsVector(EnbVec4f *out_vec, const EnbVmdDrawMaterial *mat);
void EnbVmd_TransformScreenFadeVector(EnbVec4f *out_vec, const EnbRenderContext *render_ctx, const EnbVmdData *vmd_data);
void EnbVmd_InitDefaultRenderOpts(void *opts_out);
void EnbVmd_ResolveHudTexOverrides(const EnbVmdTexQueue *tex_queue, EnbGifStreamCursor *cursor);
void *EnbVmdDmaMode_Destroy(void *self_raw, s16 delete_flag);

#endif /* RENDER_VMD_CTRL_CORE_H */
