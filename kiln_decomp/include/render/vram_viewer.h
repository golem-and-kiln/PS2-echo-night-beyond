#ifndef RENDER_VRAM_VIEWER_H
#define RENDER_VRAM_VIEWER_H

#include "types/all_types.h"

#define ENB_VRAM_BACKDROP_RGBA ((0x80U << 24) | 0x010101U)

void *EnbVramViewer_Create(void);
void EnbVramViewer_Render(EnbVramViewer *viewer, EnbRenderContext *render_ctx);
void EnbGifTag_Pack6RegPrim(
    EnbGifTag *out,
    u32 eop,
    s32 nloop,
    s32 prim,
    u32 reg0,
    u32 reg1,
    u32 reg2,
    u32 reg3,
    u32 reg4,
    u32 reg5);
void EnbQuadStreamWriter_PushStq(EnbQuadStreamWriter *writer, const EnbVec2f *uv, f32 q);
void EnbGifTag_Pack5RegPrim(
    EnbGifTag *out,
    u32 eop,
    s32 nloop,
    s32 prim,
    u32 reg0,
    u32 reg1,
    u32 reg2,
    u32 reg3,
    u32 reg4);
EnbGifStreamCursor *EnbRenderContext_GetGifCursor(EnbRenderContext *render_ctx);
void *EnbVramViewer_Destroy(void *self_raw, s16 delete_flag);
void *EnbTweakerComboByte_Destroy(void *self_raw, s16 delete_flag);
void EnbTweakerComboByte_FormatValue(EnbTweakerComboByte *widget, char *out_buf, s32 buf_size);
s32 EnbTweakerComboByte_StepValue(EnbTweakerComboByte *widget, s32 delta, s32 wrap_flag, s32 step_scale);

#endif /* RENDER_VRAM_VIEWER_H */
