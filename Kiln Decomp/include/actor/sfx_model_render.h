#ifndef ACTOR_SFX_MODEL_RENDER_H
#define ACTOR_SFX_MODEL_RENDER_H

#include "common.h"
#include "types/all_types.h"
#include "actor/sfx_types.h"

void EnbSfxModelRender_Draw(void *self_raw, void *render_ctx_raw);
void EnbSfxModelRender_InitTrackTargets(EnbSfxModelRender *model, EnbSfxTrackTargetObj *target);
void EnbSfxModelRender_Update(void *self_raw, const void *state_raw, f32 dt);
s32 EnbSfxModelRender_BindDesc(void *self_raw, const void *arg_raw);
void EnbSfxModelSlot_RenderTinted(void *self_raw, void *render_ctx, const void *rgba);
void EnbSfxModelUnit_PrepareSlots(void *unit_raw, const EnbSceneModelLoadDesc *load_desc);
void EnbSfxVmdObj_RenderTinted(void *self_raw, EnbRenderContext *render_ctx, void *bone_mats, s32 mat_count, const void *rgba_raw);
void *EnbSfxModelSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxModelSlot_Construct(void *slot_raw);
void *EnbSfxModelRender_Destroy(void *self_raw, s16 delete_flag);
void EnbSfxModelSlot_RenderWhite(void *self_raw, void *render_ctx);
void EnbSfxVmdObj_RenderWhite(void *self_raw, EnbRenderContext *render_ctx, void *bone_mats, s32 mat_count);
void EnbSfxModelRender_DrawThunk(void *sub_self_raw, void *render_ctx_raw);
void *EnbSfxModelRender_DestroyThunk(void *sub_self_raw, s16 delete_flag);

#endif /* ACTOR_SFX_MODEL_RENDER_H */
