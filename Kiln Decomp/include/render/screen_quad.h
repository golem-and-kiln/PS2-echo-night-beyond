#ifndef RENDER_SCREEN_QUAD_H
#define RENDER_SCREEN_QUAD_H

#include "common.h"
#include "types/all_types.h"

void EnbScreenFadeParams_Reset(EnbScreenFadeParams *fade);
void EnbScreenFadeParams_EvalColor(u32 *out_rgba, const EnbScreenFadeParams *fade);
void EnbScreenFadeParams_Start(void *fade_raw, const u32 *target_rgba, f32 duration);
void EnbScreenFadeParams_SetImmediate(void *fade_raw, const u32 *color_rgba);
void EnbScreenFade_DrawFullQuad(const EnbScreenFadeParams *fade, EnbDrawViewport *viewport);
const void *EnbScreenTexDesc_GetViewportRect(const void *tex_desc_raw);
EnbScreenTexDesc *EnbDrawViewport_GetCurrentTexDesc(const void *viewport_raw);
s32 EnbRect4i_GetY1(const void *rect_raw);
s32 EnbRect4i_GetY0(const void *rect_raw);
s32 EnbRect4i_GetX1(const void *rect_raw);
s32 EnbRect4i_GetX0(const void *rect_raw);
const void *EnbDrawViewport_GetCurrentViewportRect(const void *viewport_raw);
void EnbScreenFadeParams_Advance(EnbScreenFadeParams *fade, f32 dt);
void EnbScreenQuad_DrawTexturedGrid(EnbDrawViewport *viewport, const EnbRect4i *dst_rect,
                                    const EnbPoint2i *uv_start, const EnbPoint2i *uv_end,
                                    const u8 *rgba_bytes, s32 z_val, u8 use_uv_flag,
                                    s32 strip_w_units, s32 strip_h_units);
void EnbGifStream_PushScissorReg(EnbGifStreamCursor *cursor, const u64 *scissor_val);
u64 *EnbGsScissorReg_Copy(u64 *dest, const u64 *src);
void EnbGifStream_PushRgbaqReg(EnbGifStreamCursor *cursor, const u64 *rgbaq_val);
u64 *EnbGsRgbaqReg_Copy(u64 *dest, const u64 *src);
void EnbScreenQuad_DrawTexturedGridPixels(EnbDrawViewport *viewport, const EnbRect4i *dst_rect,
                                          const EnbPoint2i *uv_start, const EnbPoint2i *uv_end,
                                          const u8 *rgba_bytes, s32 z_val, u8 use_uv_flag,
                                          s32 strip_w_units, s32 strip_h_units);
void EnbDrawViewport_PushRenderTargetSwapped(EnbDrawViewport *viewport,
                                             const EnbScreenTexDesc *target_desc,
                                             s32 copy_flag);
void EnbScreenImage_Capture(EnbScreenImage *screen_img, const EnbDrawViewport *viewport);
void EnbScreenImage_Upload(const EnbScreenImage *screen_img, EnbDrawViewport *viewport);
void EnbScreenImage_Reset(EnbScreenImage *screen_img);
void EnbScreenImage_Resize(EnbScreenImage *screen_img, s32 width, s32 height);
void EnbDrawViewport_PushRenderTarget(const EnbScreenTexDesc *target_desc,
                                      EnbDrawViewport *viewport, s32 copy_flag);

#endif /* RENDER_SCREEN_QUAD_H */
