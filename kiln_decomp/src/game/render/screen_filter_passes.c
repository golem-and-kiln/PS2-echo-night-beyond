#include "render/screen_filter_passes.h"

#include "globals.h"
#include "game_protos.h"

static void enb_filter_emit_dma_cnt(EnbGifStreamCursor *cursor, u32 qwc) {
    u64 *q = cursor->write_ptr;
    u32 *words;
    void *q_raw = q;

    words = q_raw;
    words[2] = 0U;
    words[3] = ENB_GS_DMA_CNT_VIF_HI(qwc);
    q[0] = ENB_GS_DMA_CNT_QWC(qwc);
    cursor->write_ptr = q + 2;
}

static void enb_filter_emit_gif_tag(EnbGifStreamCursor *cursor, u64 tag_lo, u64 tag_hi) {
    u64 *q = cursor->write_ptr;

    q[0] = tag_lo;
    q[1] = tag_hi;
    cursor->write_ptr = q + 2;
}

static void enb_filter_emit_ad_pair(EnbGifStreamCursor *cursor, u64 reg_val, u64 reg_addr) {
    u64 *q = cursor->write_ptr;

    q[0] = reg_val;
    q[1] = reg_addr;
    cursor->write_ptr = q + 2;
}

static void enb_filter_emit_alpha1_pair(EnbGifStreamCursor *cursor, s32 alpha_fixed, s32 *out_abs_alpha) {
    s32 shifted = alpha_fixed >> 15;
    u64 alpha_reg;

    enb_filter_emit_dma_cnt(cursor, 2U);
    enb_filter_emit_gif_tag(cursor, ENB_GS_GIF_AD_TAG_LO(1U), ENB_GS_REG_AD);
    if (shifted >= 0) {
        alpha_reg = ENB_GS_ALPHA_BLEND_ADD;
        *out_abs_alpha = shifted;
    } else {
        alpha_reg = ENB_GS_ALPHA_BLEND_SUB;
        *out_abs_alpha = -shifted;
    }
    enb_filter_emit_ad_pair(cursor, alpha_reg, ENB_GS_REG_ALPHA_1);
    enb_filter_emit_ad_pair(cursor, ENB_GS_ALPHA_BLEND_SUB, ENB_GS_REG_ALPHA_1);
}

static void enb_filter_emit_alpha1_single(EnbGifStreamCursor *cursor, s32 alpha_fixed, s32 *out_abs_alpha) {
    s32 shifted = alpha_fixed >> 15;
    u64 alpha_reg;

    if (shifted >= 0) {
        alpha_reg = ENB_GS_ALPHA_BLEND_ADD;
        *out_abs_alpha = shifted;
    } else {
        alpha_reg = ENB_GS_ALPHA_BLEND_SUB;
        *out_abs_alpha = -shifted;
    }
    enb_filter_emit_ad_pair(cursor, alpha_reg, ENB_GS_REG_ALPHA_1);
    enb_filter_emit_ad_pair(cursor, ENB_GS_ALPHA_BLEND_SUB, ENB_GS_REG_ALPHA_1);
}

static u64 enb_filter_pack_scissor(s32 x0, s32 x1, s32 y0, s32 y1) {
    return ((u64)(u32)x0) |
           ((u64)(u32)x1 << 16) |
           ((u64)(u32)y0 << 32) |
           ((u64)(u32)y1 << 48);
}

static void enb_filter_emit_clear_xy_vert(
    EnbGifStreamCursor *cursor,
    s32 x_coord,
    s32 y_coord,
    s32 origin_x,
    s32 origin_y,
    s32 z_val) {
    u64 *q = cursor->write_ptr;
    void *q_raw = q;
    u32 *words = q_raw;

    words[0] = (u32)((origin_x + x_coord) << 4);
    words[1] = (u32)((origin_y + y_coord) << 4);
    words[2] = (u32)z_val;
    words[3] = 0U;
    cursor->write_ptr = q + 2;
}

static void enb_filter_emit_tex_band(
    EnbDrawViewport *viewport,
    const EnbRect4i *band_rect,
    const EnbFilterRectF32 *uv_rect,
    const u32 *colors,
    s32 sx0,
    s32 sx1,
    s32 sy0,
    s32 sy1) {
    void *vp_raw = viewport;
    EnbGifStreamCursor *cursor = EnbRenderContext_GetGifCursor(vp_raw);
    void *cursor_raw = cursor;
    EnbQuadWriterCursor *quad_cursor = cursor_raw;
    EnbQuadStreamWriter *stream_writer = cursor_raw;
    EnbGifTag tag;
    u32 ret_dma_tag[2];
    u8 max_alpha = 0U;
    s32 i;
    u32 c0;
    u32 c1;
    u32 c2;
    u32 c3;
    s32 prim;
    EnbRgbaByteColor rgba_tmp;
    u32 color_word;

    (void)band_rect;

    for (i = 0; i < 4; i++) {
        max_alpha |= (u8)((colors[i] >> 24) & 0xFFU);
    }
    prim = (max_alpha < ENB_FILTER_ALPHA_SIGN_BIT)
        ? (s32)ENB_FILTER_SPRITE_BLEND_PRIM
        : (s32)ENB_FILTER_SPRITE_OPAQUE_PRIM;

    ret_dma_tag[0] = 0U;
    ret_dma_tag[1] = 0U;
    DmaPacket_WriteRetTag(ret_dma_tag, 13U);
    DmaPacket_WriteCntTag(NULL, 13U);
    EnbGifTag_Pack3RegPrim(&tag, 1U, 4, prim, 1U, 2U, 5U);
    {
        void *tag_raw = &tag;
        EnbGifStream_PushQuadword(stream_writer, tag_raw);
    }

    c0 = *EnbWordValue_Assign(&color_word, &colors[0]);
    rgba_tmp.red = (u8)(c0 & 0xFFU);
    rgba_tmp.green = (u8)((c0 >> 8) & 0xFFU);
    rgba_tmp.blue = (u8)((c0 >> 16) & 0xFFU);
    rgba_tmp.alpha = (u8)((c0 >> 24) & 0xFFU);
    EnbQuadStreamWriter_PushRgba(stream_writer, &rgba_tmp);
    EnbQuadWriter_PushVec3f(quad_cursor, EnbFilterRectF32_GetX0(uv_rect), EnbFilterRectF32_GetY0(uv_rect), 1.0f);
    EnbQuadWriter_PushTriple(quad_cursor, (u32)sx0, (u32)sy0, ENB_GS_QUAD_Z_FILTER);

    c1 = *EnbWordValue_Assign(&color_word, &colors[1]);
    rgba_tmp.red = (u8)(c1 & 0xFFU);
    rgba_tmp.green = (u8)((c1 >> 8) & 0xFFU);
    rgba_tmp.blue = (u8)((c1 >> 16) & 0xFFU);
    rgba_tmp.alpha = (u8)((c1 >> 24) & 0xFFU);
    EnbQuadStreamWriter_PushRgba(stream_writer, &rgba_tmp);
    EnbQuadWriter_PushVec3f(quad_cursor, EnbFilterRectF32_GetX1(uv_rect), EnbFilterRectF32_GetY0(uv_rect), 1.0f);
    EnbQuadWriter_PushTriple(quad_cursor, (u32)sx1, (u32)sy0, ENB_GS_QUAD_Z_FILTER);

    c2 = *EnbWordValue_Assign(&color_word, &colors[2]);
    rgba_tmp.red = (u8)(c2 & 0xFFU);
    rgba_tmp.green = (u8)((c2 >> 8) & 0xFFU);
    rgba_tmp.blue = (u8)((c2 >> 16) & 0xFFU);
    rgba_tmp.alpha = (u8)((c2 >> 24) & 0xFFU);
    EnbQuadStreamWriter_PushRgba(stream_writer, &rgba_tmp);
    EnbQuadWriter_PushVec3f(quad_cursor, EnbFilterRectF32_GetX0(uv_rect), EnbFilterRectF32_GetY1(uv_rect), 1.0f);
    EnbQuadWriter_PushTriple(quad_cursor, (u32)sx0, (u32)sy1, ENB_GS_QUAD_Z_FILTER);

    c3 = *EnbWordValue_Assign(&color_word, &colors[3]);
    rgba_tmp.red = (u8)(c3 & 0xFFU);
    rgba_tmp.green = (u8)((c3 >> 8) & 0xFFU);
    rgba_tmp.blue = (u8)((c3 >> 16) & 0xFFU);
    rgba_tmp.alpha = (u8)((c3 >> 24) & 0xFFU);
    EnbQuadStreamWriter_PushRgba(stream_writer, &rgba_tmp);
    EnbQuadWriter_PushVec3f(quad_cursor, EnbFilterRectF32_GetX1(uv_rect), EnbFilterRectF32_GetY1(uv_rect), 1.0f);
    EnbQuadWriter_PushTriple(quad_cursor, (u32)sx1, (u32)sy1, ENB_GS_QUAD_Z_FILTER);
}

u32 *EnbDocFlags_FillTail256Words(void *dst_raw, const void *src_raw) {
    u32 *dst = dst_raw;
    const u32 *src = src_raw;
    u32 *end = dst + 256;
    u32 *cur = dst;

    while (cur != end) {
        cur++;
        *end = *src++;
    }
    return dst;
}

u8 *EnbDocFlags_FillTail256Bytes(void *dst_raw, const void *src_raw) {
    u8 *dst = dst_raw;
    const u8 *src = src_raw;
    u8 *end = dst + 0x400;
    u8 *cur = dst;

    while (cur != end) {
        cur++;
        *end = *src++;
    }
    return dst;
}

void EnbDispatchList_InvokeSlot10(void *list_raw, s32 ctx_a, s32 tag_lo, void *user_ctx) {
    EnbDispatchListObj *list = list_raw;
    if (list->count != 0) {
        u32 full_tag = ENB_FILTER_DISPATCH_TAG_HI | ((u32)tag_lo & 0xFFFFU);
        EnbDispatchListItem **cur = list->items;

        while (cur != list->items + list->count) {
            EnbDispatchListItem *item = *cur;

            item->vtable->slot_10(item, ctx_a, (s32)full_tag, user_ctx, NULL);
            cur++;
        }
    }
}

s32 *EnbDynArrayS32_EraseAt(EnbDynArrayS32 *arr, s32 index) {
    if (arr->count > 0) {
        s32 i;

        arr->count -= 1;
        for (i = index; i < arr->count; i++) {
            arr->items[i] = arr->items[i + 1];
        }
        return &arr->items[index];
    }
    return &arr->items[arr->count];
}

void EnbScreenFilter_DrawTexLayers(EnbScreenFilterState *filter, EnbDrawViewport *viewport, const EnbRect4i *rect) {
    EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 1);
    void *slot_raw = rec->slot_bytes + 8;
    const EnbScreenSlotTexInfo *tex_info = slot_raw;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    f32 width_scale;
    s32 i;
    s32 layer_count;

    EnbGsTex_UploadImageAndClut(cursor, slot_raw, 1U);

    enb_filter_emit_dma_cnt(cursor, 6U);
    enb_filter_emit_gif_tag(cursor, ENB_GS_GIF_TAG_LO_RAW(0x10000006U, 0x8005U), ENB_GS_REG_AD);
    enb_filter_emit_ad_pair(cursor, ENB_GS_TEST_FILTER_DEFAULT, ENB_GS_REG_TEST_1);
    enb_filter_emit_ad_pair(cursor, 0ULL, ENB_GS_REG_CLAMP_1);
    enb_filter_emit_ad_pair(cursor, 0ULL, ENB_GS_REG_TEXFLUSH);
    enb_filter_emit_ad_pair(cursor, tex_info->tex1_reg, ENB_GS_REG_TEX1_1);
    enb_filter_emit_ad_pair(cursor, tex_info->tex0_reg, ENB_GS_REG_TEX0_1);

    width_scale = (f32)(rect->x1 - rect->x0) / ENB_GS_FRAME_WIDTH_F;
    layer_count = filter->config.tex_layer_count;

    for (i = 0; i < layer_count; i++) {
        const EnbScreenTexLayer *layer = &filter->tex_layers[i];
        s32 span_fixed;
        s32 abs_alpha;
        s32 x_px;
        s32 span_px;
        s32 half_span;
        u32 fade_rgba;
        EnbFilterRectF32 uv_top;
        EnbFilterRectF32 uv_bot;
        u32 colors_top[4];
        u32 colors_bot[4];
        EnbRect4i band_rect;
        s32 y0_base;
        s32 y0_mid;
        s32 sx0;
        s32 sx1;
        s32 sy0;
        s32 sy1;

        if (layer->life_fixed <= 0) {
            continue;
        }

        span_fixed = layer->span_px << 15;
        if (span_fixed > (ENB_GS_SCREEN_FIXED_WIDTH - layer->offset_x_fixed)) {
            span_fixed = ENB_GS_SCREEN_FIXED_WIDTH - layer->offset_x_fixed;
        }

        enb_filter_emit_alpha1_pair(cursor, layer->alpha_fixed, &abs_alpha);

        x_px = ((s32)((f32)layer->offset_x_fixed * width_scale)) >> 15;
        span_px = ((s32)((f32)span_fixed * width_scale)) >> 15;
        half_span = span_px / 2;

        fade_rgba = (((u32)abs_alpha & 0xFFU) << 24) | ENB_FILTER_DEFAULT_BGR;

        uv_top.x0 = layer->uv_u;
        uv_top.y0 = layer->uv_v;
        uv_top.x1 = layer->uv_u + 1.0f;
        uv_top.y1 = layer->uv_v + 0.5f;

        uv_bot.x0 = layer->uv_u;
        uv_bot.y0 = layer->uv_v + 0.5f;
        uv_bot.x1 = layer->uv_u + 1.0f;
        uv_bot.y1 = layer->uv_v + 1.0f;

        colors_top[0] = ENB_FILTER_DEFAULT_BGR;
        colors_top[1] = ENB_FILTER_DEFAULT_BGR;
        colors_top[2] = fade_rgba;
        colors_top[3] = fade_rgba;

        colors_bot[0] = fade_rgba;
        colors_bot[1] = fade_rgba;
        colors_bot[2] = ENB_FILTER_DEFAULT_BGR;
        colors_bot[3] = ENB_FILTER_DEFAULT_BGR;

        y0_base = rect->y0 + x_px;
        band_rect.x0 = rect->x0;
        band_rect.y0 = y0_base;
        band_rect.x1 = rect->x1;
        band_rect.y1 = y0_base + half_span;

        sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&band_rect));
        sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&band_rect));
        sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&band_rect));
        sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&band_rect));
        enb_filter_emit_tex_band(viewport, &band_rect, &uv_top, colors_top, sx0, sx1, sy0, sy1);

        y0_mid = y0_base + half_span;
        band_rect.x0 = rect->x0;
        band_rect.y0 = y0_mid;
        band_rect.x1 = rect->x1;
        band_rect.y1 = y0_mid + half_span;

        sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&band_rect));
        sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&band_rect));
        sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&band_rect));
        sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&band_rect));
        enb_filter_emit_tex_band(viewport, &band_rect, &uv_bot, colors_bot, sx0, sx1, sy0, sy1);
    }
}

f32 EnbFilterRectF32_GetY1(const EnbFilterRectF32 *rect) {
    return rect->y1;
}

f32 EnbFilterRectF32_GetX1(const EnbFilterRectF32 *rect) {
    return rect->x1;
}

void EnbQuadWriter_PushVec3f(EnbQuadWriterCursor *cursor, f32 x, f32 y, f32 z) {
    void *cur_raw = cursor->write_cursor;
    f32 *fv = cur_raw;

    fv[0] = x;
    fv[1] = y;
    fv[2] = z;
    cursor->write_cursor += 1;
}

f32 EnbFilterRectF32_GetY0(const EnbFilterRectF32 *rect) {
    return rect->y0;
}

f32 EnbFilterRectF32_GetX0(const EnbFilterRectF32 *rect) {
    return rect->x0;
}

void EnbScreenFilter_DrawBlurLayers(EnbScreenFilterState *filter, const EnbRect4i *rect, EnbDrawViewport *viewport) {
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    void *cursor_raw = cursor;
    EnbQuadWriterCursor *quad_cursor = cursor_raw;
    f32 width_scale;
    s32 layer_count;
    s32 i;

    enb_filter_emit_dma_cnt(cursor, 2U);
    enb_filter_emit_gif_tag(cursor, ENB_GS_GIF_TAG_LO_RAW(0x10000002U, 0x8001U), ENB_GS_REG_AD);
    enb_filter_emit_ad_pair(cursor, ENB_GS_TEST_FILTER_DEFAULT, ENB_GS_REG_TEST_1);

    width_scale = (f32)(rect->y1 - rect->y0) / ENB_GS_FRAME_WIDTH_F;
    layer_count = filter->config.clear_layer_count;

    for (i = 0; i < layer_count; i++) {
        const EnbScreenClearLayer *layer = &filter->clear_layers[i];
        s32 span_fixed;
        s32 abs_alpha;
        s32 y_off;
        s32 h_off;
        u32 rgba_word;
        EnbRect4i band_rect;
        const EnbRect4i *vp_rect;
        s32 clip_x0;
        s32 clip_x1;
        s32 clip_y0;
        s32 clip_y1;
        s32 sx0;
        s32 sx1;
        s32 sy0;
        s32 sy1;
        u64 rgbaq_reg;
        s32 strip_count;
        s32 prim_mode;
        EnbGifTag tag;
        s32 x_cur;
        s32 span_px_diff;
        const EnbScreenTexDesc *cur_tex;
        const void *restore_rect_raw;
        const EnbRect4i *restore_rect;
        u64 scissor_reg;

        if (layer->life_fixed <= 0) {
            continue;
        }

        span_fixed = layer->span_px << 15;
        if (span_fixed > (ENB_GS_SCREEN_FIXED_WIDTH - layer->offset_x_fixed)) {
            span_fixed = ENB_GS_SCREEN_FIXED_WIDTH - layer->offset_x_fixed;
        }

        enb_filter_emit_alpha1_pair(cursor, layer->alpha_fixed, &abs_alpha);

        y_off = ((s32)((f32)layer->offset_x_fixed * width_scale)) >> 15;
        h_off = ((s32)((f32)span_fixed * width_scale)) >> 15;
        rgba_word = (((u32)abs_alpha & 0xFFU) << 24) | ENB_FILTER_DEFAULT_BGR;

        band_rect.x0 = rect->x0;
        band_rect.y0 = rect->y0 + y_off;
        band_rect.x1 = rect->x1;
        band_rect.y1 = band_rect.y0 + h_off;

        {
            const void *vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport);
            vp_rect = vp_raw;
        }
        clip_x0 = *EnbMath_MaxS32Ptr(&band_rect.x0, &vp_rect->x0);
        clip_x1 = *EnbMath_MinS32Ptr(&band_rect.x1, &vp_rect->x1);
        clip_y0 = EnbRect4i_GetY0(vp_rect);
        clip_y1 = EnbRect4i_GetY1(vp_rect);

        sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&band_rect));
        sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&band_rect));
        sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&band_rect));
        sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&band_rect));

        EnbGsRgbaqReg_Pack(
            &rgbaq_reg,
            (s32)(rgba_word & 0xFFU),
            (s32)((rgba_word >> 8) & 0xFFU),
            (s32)((rgba_word >> 16) & 0xFFU),
            (s32)((rgba_word >> 24) & 0xFFU),
            0);
        EnbGifStream_PushRgbaqPacket(cursor, &rgbaq_reg);

        span_px_diff = ((clip_x1 + 0x40) & ~0x3F) - (clip_x0 & ~0x3F);
        strip_count = (span_px_diff >= 0) ? (span_px_diff >> 6) : ((span_px_diff + 0x3F) >> 6);

        enb_filter_emit_dma_cnt(cursor, (u32)(strip_count * 3 + 1));
        prim_mode = (abs_alpha < (s32)ENB_FILTER_ALPHA_SIGN_BIT)
            ? (s32)ENB_FILTER_STRIP_BLEND_PRIM
            : (s32)ENB_FILTER_STRIP_OPAQUE_PRIM;
        EnbGifTag_Pack3RegPrim(&tag, 1U, strip_count, prim_mode, 0xEU, 5U, 5U);
        {
        const void *tag_raw = &tag;
        EnbGifStream_PushQuadword(cursor_raw, tag_raw);
    }

        for (x_cur = clip_x0; x_cur < clip_x1; x_cur += 1) {
            s32 next_x = ((x_cur + 0x40) & ~0x3F) - 1;
            u64 strip_scissor = enb_filter_pack_scissor(x_cur, next_x, clip_y0, clip_y1 - 1);

            EnbGifStream_PushRegAd(cursor, 0x40, strip_scissor);
            EnbQuadWriter_PushTriple(quad_cursor, (u32)sx0, (u32)sy0, ENB_GS_QUAD_Z_BLUR);
            EnbQuadWriter_PushTriple(quad_cursor, (u32)sx1, (u32)sy1, ENB_GS_QUAD_Z_BLUR);
            x_cur = next_x;
        }

        cur_tex = EnbDrawViewport_GetCurrentTexDesc(viewport);
        restore_rect_raw = EnbScreenTexDesc_GetViewportRect(cur_tex);
        restore_rect = restore_rect_raw;
        EnbGsScissorReg_Pack(
            &scissor_reg,
            EnbRect4i_GetX0(restore_rect),
            EnbRect4i_GetX1(restore_rect) - 1,
            EnbRect4i_GetY0(restore_rect),
            EnbRect4i_GetY1(restore_rect) - 1);
        EnbGifStream_PushScissor1Packet(cursor, &scissor_reg);
    }
}

void EnbScreenFilter_DrawClearPass(EnbScreenFilterState *filter, const EnbRect4i *rect, EnbDrawViewport *viewport) {
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    s32 abs_alpha;
    s32 span_diff;
    s32 strip_count;
    s32 x_cur;
    s32 i;
    s32 half_w;
    s32 half_h;
    s32 origin_x;
    s32 origin_y;
    u64 rgba_reg;
    u32 prim_hi;
    u64 scissor_reg;

    enb_filter_emit_dma_cnt(cursor, 3U);
    enb_filter_emit_gif_tag(cursor, ENB_GS_GIF_TAG_LO_RAW(0x10000003U, 0x8002U), ENB_GS_REG_AD);
    enb_filter_emit_ad_pair(cursor, ENB_GS_TEST_FILTER_DEFAULT, ENB_GS_REG_TEST_1);
    enb_filter_emit_alpha1_single(cursor, filter->clear_alpha, &abs_alpha);

    span_diff = ((rect->x1 + 0x40) & ~0x3F) - (rect->x0 & ~0x3F);
    strip_count = (span_diff >= 0) ? (span_diff >> 6) : ((span_diff + 0x3F) >> 6);

    enb_filter_emit_dma_cnt(cursor, (u32)(strip_count * 3 + 5));
    rgba_reg = (((u64)(u32)abs_alpha) << 24) | (u64)ENB_FILTER_DEFAULT_BGR;
    enb_filter_emit_gif_tag(cursor, ENB_GS_GIF_TAG_LO_RAW(0x10000000U, 0x8001U), ENB_GS_REG_AD);
    enb_filter_emit_ad_pair(cursor, rgba_reg, ENB_GS_REG_RGBAQ);

    prim_hi = (abs_alpha == 0xFF) ? ENB_GS_CLEAR_PRIM_OPAQUE_HI : ENB_GS_CLEAR_PRIM_ALPHA_HI;
    enb_filter_emit_gif_tag(cursor, ENB_GS_GIF_TAG_LO_RAW(prim_hi, strip_count), ENB_GS_CLEAR_PRIM_REGLIST);

    half_w = (rect->x1 - rect->x0) / 2;
    origin_x = (ENB_GS_SUBPIXEL_ORIGIN_X - half_w) - rect->x0;
    half_h = (rect->y1 - rect->y0) / 2;
    origin_y = (ENB_GS_SUBPIXEL_ORIGIN_Y - half_h) - rect->y0;

    x_cur = 1;
    for (i = 0; i < strip_count; i++) {
        s32 next_x = (x_cur + 0x40) & ~0x3F;
        u64 strip_scissor = enb_filter_pack_scissor(x_cur, next_x - 1, rect->y0, rect->y1 - 1);

        enb_filter_emit_ad_pair(cursor, strip_scissor, ENB_GS_REG_SCISSOR_1);
        enb_filter_emit_clear_xy_vert(cursor, rect->x0, rect->y0, origin_x, origin_y, ENB_GS_QUAD_Z_FILTER);
        enb_filter_emit_clear_xy_vert(cursor, rect->x1, rect->y1, origin_x, origin_y, ENB_GS_QUAD_Z_FILTER);
        x_cur = next_x;
    }

    enb_filter_emit_gif_tag(cursor, ENB_GS_GIF_TAG_LO_RAW(0x10000000U, 0x8001U), ENB_GS_REG_AD);
    scissor_reg = enb_filter_pack_scissor(rect->x0, rect->x1 - 1, rect->y0, rect->y1 - 1);
    enb_filter_emit_ad_pair(cursor, scissor_reg, ENB_GS_REG_SCISSOR_1);
}

void EnbScreenFilter_PushClamp1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *q = cursor->write_ptr;

    q[0] = *reg_val;
    q[1] = ENB_GS_REG_CLAMP_1;
    cursor->write_ptr = q + 2;
}

void EnbScreenFilter_PushRgbaqReg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *q = cursor->write_ptr;

    q[0] = *reg_val;
    q[1] = ENB_GS_REG_RGBAQ;
    cursor->write_ptr = q + 2;
}

void EnbScreenFilter_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *q = cursor->write_ptr;

    q[0] = *reg_val;
    q[1] = ENB_GS_REG_TEST_1;
    cursor->write_ptr = q + 2;
}

void EnbScreenFilter_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *q = cursor->write_ptr;

    q[0] = *reg_val;
    q[1] = ENB_GS_REG_TEX0_1;
    cursor->write_ptr = q + 2;
}

void EnbScreenFilter_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *q = cursor->write_ptr;

    q[0] = *reg_val;
    q[1] = ENB_GS_REG_TEX1_1;
    cursor->write_ptr = q + 2;
}

void EnbScreenFilter_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    u64 *q = cursor->write_ptr;

    q[0] = *reg_val;
    q[1] = ENB_GS_REG_TEXFLUSH;
    cursor->write_ptr = q + 2;
}
