#ifndef ENB_RENDER_GHOST_RENDER_PASS_H
#define ENB_RENDER_GHOST_RENDER_PASS_H

#include "common.h"
#include "types/all_types.h"

void EnbGhostRenderPass_RenderEffect(void *node_raw, void *viewport_raw);
void EnbGifAd_WriteTest1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGifAd_WriteAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGifAd_WriteZbuf1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGhostRenderPass_FlushSceneEffect(void *node_raw, void *viewport_raw);
void EnbGifAd_WriteFogCol(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbGhostRender_TransformBones(void *bone_obj_raw, void *viewport_raw);
void EnbGhostRenderPass_ProfileFlush(void *adapter_raw, void *viewport_raw);

#endif
