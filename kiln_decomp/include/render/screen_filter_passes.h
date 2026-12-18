#ifndef ENB_RENDER_SCREEN_FILTER_PASSES_H
#define ENB_RENDER_SCREEN_FILTER_PASSES_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ENB_FILTER_DEFAULT_BGR 0x808080U
#define ENB_FILTER_ALPHA_SIGN_BIT 0x80U
#define ENB_FILTER_SPRITE_BLEND_PRIM 0x5CU
#define ENB_FILTER_SPRITE_OPAQUE_PRIM 0x1CU
#define ENB_FILTER_STRIP_BLEND_PRIM 0x46U
#define ENB_FILTER_STRIP_OPAQUE_PRIM 0x06U
#define ENB_FILTER_DISPATCH_TAG_HI 0x004E0000U

#define ENB_GS_DMA_CNT_QWC(qwc) (0x10000000ULL | (u64)(u32)(qwc))
#define ENB_GS_DMA_CNT_VIF_HI(qwc) (0x50000000U | (u32)(qwc))
#define ENB_GS_GIF_AD_TAG_LO(nloop) (0x1000000000008000ULL | (u64)(u32)(nloop))
#define ENB_GS_GIF_TAG_LO_RAW(hi32, lo16) (((u64)(u32)(hi32) << 32) | (u64)(u32)(lo16))

#define ENB_GS_REG_RGBAQ 0x01ULL
#define ENB_GS_REG_TEX0_1 0x06ULL
#define ENB_GS_REG_CLAMP_1 0x08ULL
#define ENB_GS_REG_TEX1_1 0x14ULL
#define ENB_GS_REG_TEXFLUSH 0x3FULL
#define ENB_GS_REG_SCISSOR_1 0x40ULL
#define ENB_GS_REG_ALPHA_1 0x42ULL
#define ENB_GS_REG_TEST_1 0x47ULL
#define ENB_GS_REG_XYZ2 0x05ULL
#define ENB_GS_REG_AD 0x0EULL

#define ENB_GS_TEST_FILTER_DEFAULT 0x31003ULL
#define ENB_GS_ALPHA_BLEND_ADD 0x48ULL
#define ENB_GS_ALPHA_BLEND_SUB 0x42ULL
#define ENB_GS_CLEAR_PRIM_REGLIST 0x55EULL
#define ENB_GS_CLEAR_PRIM_OPAQUE_HI 0x30034000U
#define ENB_GS_CLEAR_PRIM_ALPHA_HI 0x30234000U
#define ENB_GS_QUAD_Z_FILTER 0x7FFF
#define ENB_GS_QUAD_Z_BLUR 0x7FFF0
#define ENB_GS_SCREEN_FIXED_WIDTH 0xE00000
#define ENB_GS_SUBPIXEL_ORIGIN_Y 0x800
#define ENB_GS_SUBPIXEL_ORIGIN_X 0x800
#define ENB_GS_FRAME_WIDTH_F 448.0f

u32 *EnbDocFlags_FillTail256Words(void *dst_raw, const void *src_raw);
u8 *EnbDocFlags_FillTail256Bytes(void *dst_raw, const void *src_raw);
void EnbDispatchList_InvokeSlot10(void *list_raw, s32 ctx_a, s32 tag_lo, void *user_ctx);
s32 *EnbDynArrayS32_EraseAt(EnbDynArrayS32 *arr, s32 index);
void EnbScreenFilter_DrawTexLayers(EnbScreenFilterState *filter, EnbDrawViewport *viewport, const EnbRect4i *rect);
f32 EnbFilterRectF32_GetY1(const EnbFilterRectF32 *rect);
f32 EnbFilterRectF32_GetX1(const EnbFilterRectF32 *rect);
void EnbQuadWriter_PushVec3f(EnbQuadWriterCursor *cursor, f32 x, f32 y, f32 z);
f32 EnbFilterRectF32_GetY0(const EnbFilterRectF32 *rect);
f32 EnbFilterRectF32_GetX0(const EnbFilterRectF32 *rect);
void EnbScreenFilter_DrawBlurLayers(EnbScreenFilterState *filter, const EnbRect4i *rect, EnbDrawViewport *viewport);
void EnbScreenFilter_DrawClearPass(EnbScreenFilterState *filter, const EnbRect4i *rect, EnbDrawViewport *viewport);
void EnbScreenFilter_PushClamp1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbScreenFilter_PushRgbaqReg(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbScreenFilter_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbScreenFilter_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbScreenFilter_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbScreenFilter_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val);

#ifdef __cplusplus
}
#endif

#endif /* ENB_RENDER_SCREEN_FILTER_PASSES_H */
