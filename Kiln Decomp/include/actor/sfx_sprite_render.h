#ifndef ACTOR_SFX_SPRITE_RENDER_H
#define ACTOR_SFX_SPRITE_RENDER_H

#include "common.h"
#include "types/all_types.h"
#include "actor/sfx_types.h"

void *EnbSfxSpriteRender_Destroy(void *self_raw, s16 delete_flag);
void EnbSfxSpriteRender_ResetRot(EnbSfxSpriteRender *sprite);
void EnbSfxSpriteRender_Draw(void *self_raw, void *render_ctx_raw);
void EnbSfxGif_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbSfxGif_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbSfxGif_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val);
s32 EnbSfxVu0_TransformProjectVert(EnbRenderContext *render_ctx, EnbVec4i *out_xyzw, const EnbVec4f *in_pos);
void EnbSfxVu0_TransformProjectVert3(EnbRenderContext *render_ctx, EnbVec4i *out_verts, const EnbVec4f *in_verts);
void EnbSfxSpriteRender_InitTrackTargets(EnbSfxSpriteRender *sprite, EnbSfxTrackTargetObj *target);
void EnbSfxSpriteRender_Update(void *self_raw, const void *pos_raw, f32 dt);
s32 EnbSfxSpriteRender_BindDesc(void *self_raw, const void *arg_raw);
void EnbSfxSpriteRender_DrawWhite(void *self_raw, void *render_ctx);
void EnbSfxSpriteRender_DrawThunk(void *sub_self_raw, void *render_ctx_raw);
void *EnbSfxSpriteRender_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void *EnbSfxRenderBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxRenderBase_Construct(void *self_raw);
void *EnbSfxNoDraw_Destroy(void *self_raw, s16 delete_flag);
void *EnbSfxRenderBase_DestroyThunk(void *sub_self_raw, s16 delete_flag);
void *EnbSfxNoDraw_DestroyThunk(void *sub_self_raw, s16 delete_flag);

#endif /* ACTOR_SFX_SPRITE_RENDER_H */
