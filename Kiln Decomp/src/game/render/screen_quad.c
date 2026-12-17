/* PS2 full-screen quads, color fades, textured GS strip blits, and screen capture/upload. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "hw/ee_regs.h"
#include "sdk/ee_sdk.h"
#include "render/screen_quad.h"
#include "render/draw_core.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static u8 EnbScreenQuad_FloatToByte(f32 val) {
    u32 bits_val;

    if (val >= 2147483648.0f) {
        bits_val = ((u32)(s32)(val - 2147483648.0f)) | (1U << 31);
    } else {
        bits_val = (u32)(s32)val;
    }
    return (u8)(bits_val & 0xFFU);
}

static void EnbScreenQuad_PushDmaDirectWords(EnbGifStreamCursor *cursor, u32 qwc) {
    cursor->write_ptr[0] = 0x10000000ULL | (u64)qwc;
    cursor->write_ptr[1] = (u64)(0x50000000U | qwc) << 32;
    cursor->write_ptr += 2;
}

static void EnbScreenQuad_EmitStripClearSprites(EnbGifStreamCursor *cursor,
                                                s32 x0, s32 y0, s32 x1, s32 y1,
                                                s32 sub_x0, s32 sub_y0,
                                                s32 sub_x1, s32 sub_y1,
                                                u32 prim_word, s32 z_val,
                                                const u8 *rgba_bytes) {
    s32 x_start_block = x0 & ~0x3F;
    s32 x_end_block = (x1 + 0x3F) & ~0x3F;
    s32 strip_count = (x_end_block - x_start_block) >> 6;
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    u64 rgbaq_reg = 0ULL;
    EnbGifTag gif_tag;
    EnbQuadWordBlock gif_quad;
    void *cursor_raw = cursor;
    void *tag_quad_raw = &gif_tag;
    s32 cur_x;

    EnbGsRgbaqReg_Pack(&rgbaq_reg, (s32)rgba_bytes[0], (s32)rgba_bytes[1],
                       (s32)rgba_bytes[2], (s32)rgba_bytes[3], 0);
    EnbGifStream_PushRgbaqPacket(cursor, &rgbaq_reg);

    {
        s32 pkt_qwc = (strip_count * 3) + 1;
        DmaPacket_WriteRetTag(&ret_tag, (u16)pkt_qwc);
        DmaPacket_WriteCntTag(&cnt_tag, (u32)pkt_qwc);
        GifPacket_PushQuad(cursor_raw, &ret_tag, &cnt_tag);
    }

    EnbGifTag_Pack3RegPrim(&gif_tag, 1U, strip_count, (s32)prim_word, 0x0EU, 0x05U, 0x05U);
    EnbQuadWordBlock_Copy(&gif_quad, tag_quad_raw);
    EnbGifStream_PushQuadword(cursor_raw, &gif_quad);

    for (cur_x = x0; cur_x < x1; cur_x++) {
        s32 next_x = ((cur_x + 0x40) & ~0x3F) - 1;
        u64 scissor_bits = ((u64)(u32)cur_x) |
                           (((u64)(u32)next_x) << 16) |
                           (((u64)(u32)y0) << 32) |
                           (((u64)(u32)(y1 - 1)) << 48);

        EnbGifStream_PushRegAd(cursor, (s32)ENB_GS_REG_SCISSOR_1, scissor_bits);
        EnbQuadWriter_PushTriple(cursor_raw, (u32)sub_x0, (u32)sub_y0, (u32)z_val);
        EnbQuadWriter_PushTriple(cursor_raw, (u32)sub_x1, (u32)sub_y1, (u32)z_val);
        cur_x = next_x;
    }
}

static void EnbScreenQuad_DrawTexturedGridCommon(EnbDrawViewport *viewport,
                                                 const EnbRect4i *dst_rect,
                                                 const EnbPoint2i *uv_start,
                                                 const EnbPoint2i *uv_end,
                                                 const u8 *rgba_bytes,
                                                 s32 z_val,
                                                 u8 use_uv_flag,
                                                 s32 strip_w_units,
                                                 s32 strip_h_units,
                                                 s32 pixel_shift) {
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    void *cursor_raw = cursor;
    s32 strip_w_coord = (pixel_shift != 0) ? strip_w_units : (strip_w_units << 4);
    s32 strip_h_coord = (pixel_shift != 0) ? strip_h_units : (strip_h_units << 4);
    s32 cols = (dst_rect->x1 - dst_rect->x0) / strip_w_coord;
    s32 rows = (dst_rect->y1 - dst_rect->y0) / strip_h_coord;
    s32 strip_count = cols * rows;
    u32 pkt_qwc = (u32)((strip_count * 5) + 1);
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    u64 rgbaq_packed = ((u64)rgba_bytes[0]) |
                       (((u64)rgba_bytes[1]) << 8) |
                       (((u64)rgba_bytes[2]) << 16) |
                       (((u64)rgba_bytes[3]) << 24);
    u64 rgbaq_copy = 0ULL;
    u64 prim_bits = (use_uv_flag != 0U) ? 0x50AB4000ULL : 0x508B4000ULL;
    s32 row;
    s32 cur_y;

    DmaPacket_WriteRetTag(&ret_tag, (u16)pkt_qwc);
    DmaPacket_WriteCntTag(&cnt_tag, pkt_qwc);
    GifPacket_PushQuad(cursor_raw, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(cursor, 1U, 1);

    EnbGsRgbaqReg_Copy(&rgbaq_copy, &rgbaq_packed);
    EnbGifStream_PushRgbaqReg(cursor, &rgbaq_copy);

    EnbScreenQuad_PushDmaDirectWords(cursor, pkt_qwc);

    cursor->write_ptr[0] = (prim_bits << 32) | 0x8000ULL | (u64)(u32)strip_count;
    cursor->write_ptr[1] = 0x5353EULL;
    cursor->write_ptr += 2;

    cur_y = (pixel_shift != 0) ? dst_rect->y0 : (dst_rect->y0 >> 4);
    for (row = 0; row < rows; row++) {
        s32 cur_x = (pixel_shift != 0) ? dst_rect->x0 : (dst_rect->x0 >> 4);
        s32 col;

        for (col = 0; col < cols; col++) {
            s32 clamp_x0 = (cur_x <= 0) ? 0 : cur_x;
            s32 clamp_y0 = (cur_y <= 0) ? 0 : cur_y;
            s32 max_x = (cur_x + strip_w_units) - 1;
            s32 max_y = (cur_y + strip_h_units) - 1;
            u64 scissor_bits = ((u64)(u32)clamp_x0) |
                               (((u64)(u32)max_x) << 16) |
                               (((u64)(u32)clamp_y0) << 32) |
                               (((u64)(u32)max_y) << 48);
            s32 dst_x0 = ((pixel_shift != 0) ? (viewport->gs_offset_x + dst_rect->x0)
                                             : ((viewport->gs_offset_x << 4) + dst_rect->x0));
            s32 dst_y0 = ((pixel_shift != 0) ? (viewport->gs_offset_y + dst_rect->y0)
                                             : ((viewport->gs_offset_y << 4) + dst_rect->y0));
            s32 dst_x1 = ((pixel_shift != 0) ? (viewport->gs_offset_x + dst_rect->x1)
                                             : ((viewport->gs_offset_x << 4) + dst_rect->x1));
            s32 dst_y1 = ((pixel_shift != 0) ? (viewport->gs_offset_y + dst_rect->y1)
                                             : ((viewport->gs_offset_y << 4) + dst_rect->y1));

            if (pixel_shift != 0) {
                dst_x0 <<= 4;
                dst_y0 <<= 4;
                dst_x1 <<= 4;
                dst_y1 <<= 4;
            }

            cursor->write_ptr[0] = scissor_bits;
            cursor->write_ptr[1] = ENB_GS_REG_SCISSOR_1;
            cursor->write_ptr += 2;

            cursor->write_ptr[0] = ((u64)(u32)(uv_start->x << pixel_shift)) |
                                   (((u64)(u32)(uv_start->y << pixel_shift)) << 32);
            cursor->write_ptr[1] = 0ULL;
            cursor->write_ptr += 2;

            EnbQuadWriter_PushTriple(cursor_raw, (u32)dst_x0, (u32)dst_y0, (u32)z_val);

            cursor->write_ptr[0] = ((u64)(u32)(uv_end->x << pixel_shift)) |
                                   (((u64)(u32)(uv_end->y << pixel_shift)) << 32);
            cursor->write_ptr[1] = 0ULL;
            cursor->write_ptr += 2;

            EnbQuadWriter_PushTriple(cursor_raw, (u32)dst_x1, (u32)dst_y1, (u32)z_val);
            cur_x += strip_w_units;
        }
        cur_y += strip_h_units;
    }

    {
        const EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
        u64 restore_scissor = ((u64)(u32)cur_tex->viewport_rect.x0) |
                              (((u64)(u32)(cur_tex->viewport_rect.x1 - 1)) << 16) |
                              (((u64)(u32)cur_tex->viewport_rect.y0) << 32) |
                              (((u64)(u32)(cur_tex->viewport_rect.y1 - 1)) << 48);
        u64 scissor_copy = 0ULL;

        DmaPacket_WriteRetTag(&ret_tag, 2U);
        DmaPacket_WriteCntTag(&cnt_tag, 2U);
        GifPacket_PushQuad(cursor_raw, &ret_tag, &cnt_tag);
        EnbGifStream_PushAdTag(cursor, 1U, 1);

        EnbGsScissorReg_Copy(&scissor_copy, &restore_scissor);
        EnbGifStream_PushScissorReg(cursor, &scissor_copy);
    }
}

void EnbScreenFadeParams_Reset(EnbScreenFadeParams *fade) {
    fade->alpha_cur = 0.0f;
    fade->alpha_step = 0.0f;
    fade->packed_rgba = 0U;
    fade->target_rgba = 0U;
}

void EnbScreenFadeParams_EvalColor(u32 *out_rgba, const EnbScreenFadeParams *fade) {
    f32 ratio;
    EnbPackedWord32 src_col;
    EnbPackedWord32 dst_col;
    s32 delta_a;
    s32 delta_b;
    s32 delta_g;
    s32 delta_r;
    f32 val_a;
    f32 val_b;
    f32 val_g;
    f32 val_r;
    u8 out_a;
    u8 out_b;
    u8 out_g;
    u8 out_r;

    if (!(fade->alpha_cur < fade->alpha_step)) {
        *out_rgba = fade->target_rgba;
        return;
    }

    src_col.u = fade->packed_rgba;
    dst_col.u = fade->target_rgba;

    delta_a = (s32)dst_col.ub[3] - (s32)src_col.ub[3];
    delta_b = (s32)dst_col.ub[2] - (s32)src_col.ub[2];
    delta_g = (s32)dst_col.ub[1] - (s32)src_col.ub[1];
    delta_r = (s32)dst_col.ub[0] - (s32)src_col.ub[0];

    EnbMath_ClampS32Ptr(&kEnbDraw_ColorMinZeroS32, &delta_a, &kEnbDraw_ColorMax255S32);
    EnbMath_ClampS32Ptr(&kEnbDraw_ColorMinZeroS32, &delta_b, &kEnbDraw_ColorMax255S32);
    EnbMath_ClampS32Ptr(&kEnbDraw_ColorMinZeroS32, &delta_g, &kEnbDraw_ColorMax255S32);
    EnbMath_ClampS32Ptr(&kEnbDraw_ColorMinZeroS32, &delta_r, &kEnbDraw_ColorMax255S32);

    ratio = (fade->alpha_cur < fade->alpha_step) ? (fade->alpha_cur / fade->alpha_step) : 1.0f;
    if (ratio <= 0.0f) {
        *out_rgba = fade->packed_rgba;
        return;
    }
    if (!(ratio < 1.0f)) {
        *out_rgba = fade->target_rgba;
        return;
    }

    val_a = (f32)src_col.ub[3] + (ratio * ((f32)dst_col.ub[3] - (f32)src_col.ub[3]));
    val_b = (f32)src_col.ub[2] + (ratio * ((f32)dst_col.ub[2] - (f32)src_col.ub[2]));
    val_g = (f32)src_col.ub[1] + (ratio * ((f32)dst_col.ub[1] - (f32)src_col.ub[1]));
    val_r = (f32)src_col.ub[0] + (ratio * ((f32)dst_col.ub[0] - (f32)src_col.ub[0]));

    out_a = EnbScreenQuad_FloatToByte(*EnbMath_ClampF32Ptr(&kEnbDraw_ColorMinZeroF32, &val_a, &kEnbDraw_ColorMax255F32));
    out_b = EnbScreenQuad_FloatToByte(*EnbMath_ClampF32Ptr(&kEnbDraw_ColorMinZeroF32, &val_b, &kEnbDraw_ColorMax255F32));
    out_g = EnbScreenQuad_FloatToByte(*EnbMath_ClampF32Ptr(&kEnbDraw_ColorMinZeroF32, &val_g, &kEnbDraw_ColorMax255F32));
    out_r = EnbScreenQuad_FloatToByte(*EnbMath_ClampF32Ptr(&kEnbDraw_ColorMinZeroF32, &val_r, &kEnbDraw_ColorMax255F32));

    *out_rgba = ((u32)out_a << 24) | ((u32)out_b << 16) | ((u32)out_g << 8) | (u32)out_r;
}

void EnbScreenFadeParams_Start(void *fade_raw, const u32 *target_rgba, f32 duration) {
    EnbScreenFadeParams *fade = fade_raw;
    if (duration > 0.0f) {
        u32 cur_rgba = 0U;
        EnbScreenFadeParams_EvalColor(&cur_rgba, fade);
        fade->packed_rgba = cur_rgba;
        fade->target_rgba = *target_rgba;
        fade->alpha_cur = 0.0f;
        fade->alpha_step = duration;
    } else {
        u32 col = *target_rgba;
        fade->target_rgba = col;
        fade->packed_rgba = col;
        fade->alpha_step = 0.0f;
        fade->alpha_cur = 0.0f;
    }
}

void EnbScreenFadeParams_SetImmediate(void *fade_raw, const u32 *color_rgba) {
    EnbScreenFadeParams *fade = fade_raw;
    u32 col = *color_rgba;
    fade->target_rgba = col;
    fade->packed_rgba = col;
    fade->alpha_step = 0.0f;
    fade->alpha_cur = 0.0f;
}

void EnbScreenFade_DrawFullQuad(const EnbScreenFadeParams *fade, EnbDrawViewport *viewport) {
    EnbPackedWord32 quad_rgba;
    EnbScreenTexDesc tex_copy = *viewport->tex_stack_top;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    const EnbRect4i *cur_rect;
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    s32 sub_x0;
    s32 sub_x1;
    s32 sub_y0;
    s32 sub_y1;
    u32 prim_bits;
    u64 zbuf_reg;

    quad_rgba.u = 0U;
    EnbScreenFadeParams_EvalColor(&quad_rgba.u, fade);

    EnbScreenQuad_PushDmaDirectWords(cursor, 4U);

    cursor->write_ptr[0] = ((u64)0x10000004ULL << 32) | 0x03ULL;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;

    zbuf_reg = (tex_copy.tex0 & 0x1FFULL) |
               (((tex_copy.tex0 >> 24) & 0xFULL) << 24) |
               (1ULL << 32);

    cursor->write_ptr[0] = zbuf_reg;
    cursor->write_ptr[1] = ENB_GS_REG_ZBUF_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x44ULL;
    cursor->write_ptr[1] = ENB_GS_REG_ALPHA_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x30000ULL;
    cursor->write_ptr[1] = ENB_GS_REG_TEST_1;
    cursor->write_ptr += 2;

    cur_rect = EnbDrawViewport_GetCurrentViewportRect(viewport);
    {
        s32 empty_x0 = EnbRect4i_GetX0(&kEnbScreen_EmptyRect);
        s32 cur_x0 = EnbRect4i_GetX0(cur_rect);
        s32 empty_x1 = EnbRect4i_GetX1(&kEnbScreen_EmptyRect);
        s32 cur_x1 = EnbRect4i_GetX1(cur_rect);

        x0 = *EnbMath_MaxS32Ptr(&cur_x0, &empty_x0);
        x1 = *EnbMath_MinS32Ptr(&cur_x1, &empty_x1);
    }
    y0 = EnbRect4i_GetY0(cur_rect);
    y1 = EnbRect4i_GetY1(cur_rect);

    sub_x0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&kEnbScreen_EmptyRect));
    sub_x1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&kEnbScreen_EmptyRect));
    sub_y0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&kEnbScreen_EmptyRect));
    sub_y1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&kEnbScreen_EmptyRect));

    prim_bits = (quad_rgba.ub[3] < 0x80U) ? 0x46U : 0x06U;
    EnbScreenQuad_EmitStripClearSprites(cursor, x0, y0, x1, y1,
                                        sub_x0, sub_y0, sub_x1, sub_y1,
                                        prim_bits, 0x7FFF0, quad_rgba.ub);

    {
        const EnbRect4i *vp_rect = &EnbDrawViewport_GetCurrentTexDesc(viewport)->viewport_rect;
        u64 scissor_reg = 0ULL;
        u64 zbuf_restore = 0ULL;

        EnbGsScissorReg_Pack(&scissor_reg,
                             EnbRect4i_GetX0(vp_rect), EnbRect4i_GetX1(vp_rect) - 1,
                             EnbRect4i_GetY0(vp_rect), EnbRect4i_GetY1(vp_rect) - 1);
        EnbGifStream_PushScissor1Packet(cursor, &scissor_reg);

        EnbGsZbufReg_Copy(&zbuf_restore, &tex_copy.clut_or_misc);
        EnbGifStream_PushZbuf1(cursor, &zbuf_restore);
    }
}

const void *EnbScreenTexDesc_GetViewportRect(const void *tex_desc_raw) {
    const EnbScreenTexDesc *tex_desc = tex_desc_raw;
    return &tex_desc->viewport_rect;
}

EnbScreenTexDesc *EnbDrawViewport_GetCurrentTexDesc(const void *viewport_raw) {
    const EnbDrawViewport *viewport = viewport_raw;
    return viewport->tex_stack_top;
}

s32 EnbRect4i_GetY1(const void *rect_raw) {
    const EnbRect4i *rect = rect_raw;
    return rect->y1;
}

s32 EnbRect4i_GetY0(const void *rect_raw) {
    const EnbRect4i *rect = rect_raw;
    return rect->y0;
}

s32 EnbRect4i_GetX1(const void *rect_raw) {
    const EnbRect4i *rect = rect_raw;
    return rect->x1;
}

s32 EnbRect4i_GetX0(const void *rect_raw) {
    const EnbRect4i *rect = rect_raw;
    return rect->x0;
}

const void *EnbDrawViewport_GetCurrentViewportRect(const void *viewport_raw) {
    const EnbDrawViewport *viewport = viewport_raw;
    return &viewport->tex_stack_top->viewport_rect;
}

void EnbScreenFadeParams_Advance(EnbScreenFadeParams *fade, f32 dt) {
    f32 next_val = fade->alpha_cur + dt;
    fade->alpha_cur = *EnbMath_ClampF32Ptr(&kEnbDraw_ClampMinZeroF32, &next_val, &fade->alpha_step);
}

void EnbScreenQuad_DrawTexturedGrid(EnbDrawViewport *viewport, const EnbRect4i *dst_rect,
                                    const EnbPoint2i *uv_start, const EnbPoint2i *uv_end,
                                    const u8 *rgba_bytes, s32 z_val, u8 use_uv_flag,
                                    s32 strip_w_units, s32 strip_h_units) {
    EnbScreenQuad_DrawTexturedGridCommon(viewport, dst_rect, uv_start, uv_end, rgba_bytes,
                                         z_val, use_uv_flag, strip_w_units, strip_h_units, 0);
}

void EnbGifStream_PushScissorReg(EnbGifStreamCursor *cursor, const u64 *scissor_val) {
    cursor->write_ptr[0] = *scissor_val;
    cursor->write_ptr += 1;
    cursor->write_ptr[0] = ENB_GS_REG_SCISSOR_1;
    cursor->write_ptr += 1;
}

u64 *EnbGsScissorReg_Copy(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

void EnbGifStream_PushRgbaqReg(EnbGifStreamCursor *cursor, const u64 *rgbaq_val) {
    cursor->write_ptr[0] = *rgbaq_val;
    cursor->write_ptr += 1;
    cursor->write_ptr[0] = ENB_GS_REG_RGBAQ;
    cursor->write_ptr += 1;
}

u64 *EnbGsRgbaqReg_Copy(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

void EnbScreenQuad_DrawTexturedGridPixels(EnbDrawViewport *viewport, const EnbRect4i *dst_rect,
                                          const EnbPoint2i *uv_start, const EnbPoint2i *uv_end,
                                          const u8 *rgba_bytes, s32 z_val, u8 use_uv_flag,
                                          s32 strip_w_units, s32 strip_h_units) {
    EnbScreenQuad_DrawTexturedGridCommon(viewport, dst_rect, uv_start, uv_end, rgba_bytes,
                                         z_val, use_uv_flag, strip_w_units, strip_h_units, 4);
}

void EnbDrawViewport_PushRenderTargetSwapped(EnbDrawViewport *viewport,
                                             const EnbScreenTexDesc *target_desc,
                                             s32 copy_flag) {
    EnbDrawViewport_PushRenderTarget(target_desc, viewport, copy_flag);
}

void EnbScreenImage_Capture(EnbScreenImage *screen_img, const EnbDrawViewport *viewport) {
    s32 w = screen_img->width;
    s32 h = screen_img->height;
    u32 needed_bytes = (u32)((w * h) << 2);
    void *pixel_buf = screen_img->mem_buf.data;
    const EnbDrawDispEnv *env;
    u64 frame_reg;
    s32 dbp;
    s32 dbw;
    s32 dpsm;
    s32 half_h;
    void *env_uncached;

    if (screen_img->mem_buf.size < needed_bytes) {
        if (gEnbScreenImage_WarnBufSmall != 0U) {
            s32 choice = EnbDebug_AssertPrompt(kEnbStr_EN3_Draw_cpp, 0x1F1,
                                               kEnbScreenImage_WarnBufSmallMsg);
            gEnbScreenImage_WarnBufSmall = ((choice & 0xFF) == 1) ? 1U : 0U;
        }
        return;
    }

    if (((uptr)pixel_buf & 0x3FU) != 0U) {
        if (gEnbScreenImage_WarnUnaligned != 0U) {
            s32 choice = EnbDebug_AssertPrompt(kEnbStr_EN3_Draw_cpp, 0x1F6,
                                               kEnbScreenImage_WarnAlignMsg);
            gEnbScreenImage_WarnUnaligned = ((choice & 0xFF) == 1) ? 1U : 0U;
        }
        return;
    }

    env = (viewport->active_field_idx == 0) ? &viewport->disp_env_pair->field_even
                                            : &viewport->disp_env_pair->field_odd;
    frame_reg = env->frame_reg;

    SCE__sceGsSyncPath(0, 0);
    while ((EE_D1_CHCR & 0x100U) != 0U) {
    }

    dbp = (s32)(((frame_reg & 0x1FFULL) << 13) / 256);
    dbw = (s32)((frame_reg >> 16) & 0x3FULL);
    dpsm = (s32)((frame_reg >> 24) & 0x3FULL);
    half_h = h / 2;

    env_uncached = enb_ee_uncached_ptr(&gEnbDraw_StoreImageEnv[gEnbDraw_StoreImageSlot * 0x70]);
    sceGsSetDefStoreImage(env_uncached, dbp, dbw, dpsm, 0, 0, w, half_h);
    FlushCache(0);
    SCE__sceGsExecStoreImage(env_uncached, pixel_buf);

    gEnbDraw_StoreImageSlot = (gEnbDraw_StoreImageSlot + 1) % 8;
    SCE__sceGsSyncPath(0, 0);
    while ((EE_D1_CHCR & 0x100U) != 0U) {
    }
    FlushCache(0);

    env_uncached = enb_ee_uncached_ptr(&gEnbDraw_StoreImageEnv[gEnbDraw_StoreImageSlot * 0x70]);
    sceGsSetDefStoreImage(env_uncached, dbp, dbw, dpsm, 0, half_h, w, half_h);
    FlushCache(0);
    {
        u8 *pixel_bytes = pixel_buf;
        SCE__sceGsExecStoreImage(env_uncached, pixel_bytes + (needed_bytes >> 1));
    }

    gEnbDraw_StoreImageSlot = (gEnbDraw_StoreImageSlot + 1) % 8;
    SCE__sceGsSyncPath(0, 0);
    while ((EE_D1_CHCR & 0x100U) != 0U) {
    }
    screen_img->is_ready = 1;
}

void EnbScreenImage_Upload(const EnbScreenImage *screen_img, EnbDrawViewport *viewport) {
    const EnbDrawDispEnv *env;
    u64 frame_reg;
    s32 dbp;
    s32 dbw;
    s32 dpsm;

    if (screen_img->is_ready == 0) {
        return;
    }

    env = (viewport->active_field_idx == 0) ? &viewport->disp_env_pair->field_even
                                            : &viewport->disp_env_pair->field_odd;
    frame_reg = env->frame_reg;
    dbp = (s32)(((frame_reg & 0x1FFULL) << 13) / 256);
    dbw = (s32)((frame_reg >> 16) & 0x3FULL);
    dpsm = (s32)((frame_reg >> 24) & 0x3FULL);

    EnbGsTex_PushUploadPacket(viewport->gif_cursor, dbp, dbw, dpsm, 0, 0,
                              screen_img->width, screen_img->height,
                              screen_img->mem_buf.data, (s32)screen_img->mem_buf.size);
}

void EnbScreenImage_Reset(EnbScreenImage *screen_img) {
    EnbOwnedMemBuf_Clear(&screen_img->mem_buf);
    screen_img->is_ready = 0;
}

void EnbScreenImage_Resize(EnbScreenImage *screen_img, s32 width, s32 height) {
    EnbOwnedMemBuf_Clear(&screen_img->mem_buf);
    screen_img->is_ready = 0;
    EnbOwnedMemBuf_Realloc(&screen_img->mem_buf, (width * height) << 2);
    screen_img->width = width;
    screen_img->height = height;
}

void EnbDrawViewport_PushRenderTarget(const EnbScreenTexDesc *target_desc,
                                      EnbDrawViewport *viewport, s32 copy_flag) {
    EnbGifStreamCursor *cursor = viewport->gif_cursor;

    EnbScreenQuad_PushDmaDirectWords(cursor, 3U);
    cursor->write_ptr[0] = ((u64)0x10000003ULL << 32) | 0x8002ULL;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = target_desc->tex0;
    cursor->write_ptr[1] = ENB_GS_REG_FRAME_1;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = target_desc->clut_or_misc;
    cursor->write_ptr[1] = ENB_GS_REG_ZBUF_1;
    cursor->write_ptr += 2;

    EnbDrawViewport_SetScissorRect(viewport, &target_desc->viewport_rect);

    if (copy_flag == 0) {
        return;
    }

    EnbScreenQuad_PushDmaDirectWords(cursor, 2U);
    cursor->write_ptr[0] = ((u64)0x10000002ULL << 32) | 0x8001ULL;
    cursor->write_ptr[1] = ENB_GIF_REG_AD;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x30000ULL;
    cursor->write_ptr[1] = ENB_GS_REG_TEST_1;
    cursor->write_ptr += 2;

    {
        EnbPackedWord32 clear_col;
        const EnbRect4i *cur_rect = EnbDrawViewport_GetCurrentViewportRect(viewport);
        s32 target_x0 = EnbRect4i_GetX0(&target_desc->viewport_rect);
        s32 cur_x0 = EnbRect4i_GetX0(cur_rect);
        s32 target_x1 = EnbRect4i_GetX1(&target_desc->viewport_rect);
        s32 cur_x1 = EnbRect4i_GetX1(cur_rect);
        s32 x0 = *EnbMath_MaxS32Ptr(&cur_x0, &target_x0);
        s32 x1 = *EnbMath_MinS32Ptr(&cur_x1, &target_x1);
        s32 y0 = EnbRect4i_GetY0(cur_rect);
        s32 y1 = EnbRect4i_GetY1(cur_rect);
        s32 sub_x0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&target_desc->viewport_rect));
        s32 sub_x1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&target_desc->viewport_rect));
        s32 sub_y0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&target_desc->viewport_rect));
        s32 sub_y1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&target_desc->viewport_rect));
        u32 prim_bits;
        const EnbRect4i *vp_rect;
        u64 scissor_reg = 0ULL;

        clear_col.u = target_desc->clear_rgba;
        prim_bits = (clear_col.ub[3] < 0x80U) ? 0x46U : 0x06U;
        EnbScreenQuad_EmitStripClearSprites(cursor, x0, y0, x1, y1,
                                            sub_x0, sub_y0, sub_x1, sub_y1,
                                            prim_bits, 0, clear_col.ub);

        vp_rect = &EnbDrawViewport_GetCurrentTexDesc(viewport)->viewport_rect;
        EnbGsScissorReg_Pack(&scissor_reg,
                             EnbRect4i_GetX0(vp_rect), EnbRect4i_GetX1(vp_rect) - 1,
                             EnbRect4i_GetY0(vp_rect), EnbRect4i_GetY1(vp_rect) - 1);
        EnbGifStream_PushScissor1Packet(cursor, &scissor_reg);

        EnbScreenQuad_PushDmaDirectWords(cursor, 2U);
        cursor->write_ptr[0] = ((u64)0x10000002ULL << 32) | 0x8001ULL;
        cursor->write_ptr[1] = ENB_GIF_REG_AD;
        cursor->write_ptr += 2;

        cursor->write_ptr[0] = 0x70000ULL;
        cursor->write_ptr[1] = ENB_GS_REG_TEST_1;
        cursor->write_ptr += 2;
    }
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
