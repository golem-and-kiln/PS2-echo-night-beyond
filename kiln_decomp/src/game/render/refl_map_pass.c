#include "render/refl_map_pass.h"

#include "game_protos.h"
#include "globals.h"
#include "render/refl_vram_setup.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static s32 EnbReflMap_CeilDiv64(s32 value) {
    return (value / 64) + ((value % 64) != 0 ? 1 : 0);
}

static s32 EnbReflMap_DivPages(s32 total_bytes) {
    return (total_bytes + 0x1FFF) / 8192;
}

static void EnbReflMap_BeginTargetPass(
    EnbDrawViewport *viewport,
    u32 tbp,
    s32 psm,
    s32 width,
    s32 height) {
    EnbScreenTexDesc tex_desc;

    EnbRect4i_Construct(&tex_desc.viewport_rect);
    EnbScreenColor_Construct(&tex_desc.scale_x);
    EnbVec4_InitWOne(&tex_desc.origin_pos);
    EnbScreenTexDesc_Init(&tex_desc, tbp, psm, width, height, 0ULL);
    EnbScreenTexDesc_PushCopy(&viewport->tex_stack_top, &tex_desc);
    EnbDrawViewport_PushRenderTarget(&tex_desc, viewport, 0);
    EnbDrawViewport_UpdateProjection(viewport, (f32)width / 512.0f, (f32)height / 448.0f, 1.0f);
}

static void EnbReflMap_EndTargetPass(EnbDrawViewport *viewport) {
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *current;

    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    current = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, current, 0);
}

static void EnbReflMap_PushFba1(EnbDrawViewport *viewport, u64 fba_val) {
    void *cursor_raw = viewport->gif_cursor;
    EnbPacketCursor *pkt = cursor_raw;
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    u64 fba_copy = 0ULL;

    DmaPacket_WriteRetTag(&ret_tag, 2U);
    DmaPacket_WriteCntTag(&cnt_tag, 2U);
    GifPacket_PushQuad(pkt, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(viewport->gif_cursor, 1U, 1);
    EnbGsFrameReg_Copy(&fba_copy, &fba_val);
    EnbGifStream_PushFba1(viewport->gif_cursor, &fba_copy);
}

static void EnbReflMap_EmitGsSetup(EnbDrawViewport *viewport, const EnbReflGsPassConfig *cfg) {
    void *cursor_raw = viewport->gif_cursor;
    EnbPacketCursor *pkt = cursor_raw;
    u64 clamp_reg = 0ULL;
    u64 alpha_reg = 0ULL;
    u64 test_reg = 0ULL;
    u64 tex0_reg = 0ULL;
    u64 tex1_reg = 0ULL;
    u64 texflush_reg = 0ULL;
    u64 frame_reg = 0ULL;
    u64 zbuf_reg = 1ULL << 32;
    u64 clamp_copy = 0ULL;
    u64 alpha_copy = 0ULL;
    u64 test_copy = 0ULL;
    u64 tex0_copy = 0ULL;
    u64 tex1_copy = 0ULL;
    u64 texflush_copy = 0ULL;
    u64 frame_copy = 0ULL;
    u64 zbuf_copy = 0ULL;
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    u16 qwc = (u16)(cfg->ad_nloop + 1);

    EnbGsClampReg_Pack(&clamp_reg, 2, 2, 0, cfg->clamp_max_u, 0, cfg->clamp_max_v);
    EnbGsAlphaReg_Pack(&alpha_reg, 0, cfg->alpha_b, cfg->alpha_c, 1, cfg->alpha_fix);
    EnbGsTestReg_Pack(
        &test_reg,
        cfg->test_ate,
        cfg->test_atst,
        cfg->test_aref,
        cfg->test_afail,
        cfg->test_date,
        cfg->test_datm,
        1,
        1);
    EnbGsTex0Reg_Pack(
        &tex0_reg,
        cfg->tex0_tbp_pages,
        cfg->tex0_tbw,
        cfg->tex0_psm,
        cfg->tex0_tw,
        cfg->tex0_th,
        1,
        0,
        0,
        0,
        0,
        0,
        0);
    EnbGsTex1Reg_Pack(&tex1_reg, 0, 0, cfg->tex1_mmag, cfg->tex1_mmin, 0, 0, 0);
    if (cfg->has_frame != 0) {
        EnbGsFrameReg_Pack(
            &frame_reg,
            cfg->frame_fbp,
            cfg->frame_fbw,
            cfg->frame_psm,
            (s32)cfg->frame_fbmsk);
    }

    DmaPacket_WriteRetTag(&ret_tag, qwc);
    DmaPacket_WriteCntTag(&cnt_tag, (u32)qwc);
    GifPacket_PushQuad(pkt, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(viewport->gif_cursor, 1U, cfg->ad_nloop);

    if (cfg->has_frame != 0) {
        EnbGsFrameReg_CopyWord(&frame_copy, &frame_reg);
        EnbGifStream_PushFrame1(viewport->gif_cursor, &frame_copy);
    }
    if (cfg->has_zbuf != 0) {
        EnbGsZbufReg_Copy(&zbuf_copy, &zbuf_reg);
        EnbGifStream_PushSceneZbuf1(viewport->gif_cursor, &zbuf_copy);
    }

    EnbGsTexFlushReg_Copy(&texflush_copy, &texflush_reg);
    EnbGifStream_PushSceneTexFlush(viewport->gif_cursor, &texflush_copy);
    EnbGsTex1Reg_Copy(&tex1_copy, &tex1_reg);
    EnbGifStream_PushSceneTex1_1(viewport->gif_cursor, &tex1_copy);
    EnbGsTex0Reg_Copy(&tex0_copy, &tex0_reg);
    EnbGifStream_PushSceneTex0_1(viewport->gif_cursor, &tex0_copy);
    EnbGsTestReg_Copy(&test_copy, &test_reg);
    EnbGifStream_PushSceneTest1(viewport->gif_cursor, &test_copy);
    EnbGsAlphaReg_Copy(&alpha_copy, &alpha_reg);
    EnbGifStream_PushSceneAlpha1(viewport->gif_cursor, &alpha_copy);
    EnbGsClampReg_Copy(&clamp_copy, &clamp_reg);
    EnbGifStream_PushSceneClamp1(viewport->gif_cursor, &clamp_copy);
}

static void EnbReflMap_PushTexturedSprite(
    EnbDrawViewport *viewport,
    const EnbRect4i *dst_rect,
    s32 u0,
    s32 v0,
    s32 u1,
    s32 v1,
    s32 prim) {
    EnbGifStreamCursor *cursor = EnbRenderContext_GetGifCursor((EnbRenderContext *)viewport);
    void *cursor_raw = cursor;
    EnbPacketCursor *pkt = cursor_raw;
    EnbQuadStreamWriter *quad_writer = cursor_raw;
    EnbQuadWriterCursor *triple_writer = cursor_raw;
    u32 rgba_packed = 0U;
    u32 rgba_word = 0U;
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    EnbGifTag gif_tag;
    EnbQuadWordBlock gif_quad;
    EnbRgbaByteColor rgba_color;
    s32 su0;
    s32 sv0;
    s32 sx0;
    s32 sy0;
    s32 su1;
    s32 sv1;
    s32 sx1;
    s32 sy1;

    EnbRgba32_Pack(&rgba_packed, 0x80U, 0x80U, 0x80U, 0x80U);
    DmaPacket_WriteRetTag(&ret_tag, 6U);
    DmaPacket_WriteCntTag(&cnt_tag, 6U);
    GifPacket_PushQuad(pkt, &ret_tag, &cnt_tag);

    EnbGifTag_Pack5RegPrim(&gif_tag, 1U, 1, prim, 1U, 3U, 5U, 3U, 5U);
    gif_quad.word_0 = (u32)(gif_tag.lo & 0xFFFFFFFFU);
    gif_quad.word_1 = (u32)(gif_tag.lo >> 32);
    gif_quad.word_2 = (u32)(gif_tag.hi & 0xFFFFFFFFU);
    gif_quad.word_3 = (u32)(gif_tag.hi >> 32);
    EnbGifStream_PushQuadword(quad_writer, &gif_quad);

    EnbWordValue_Assign(&rgba_word, &rgba_packed);
    rgba_color.red = (u8)(rgba_word & 0xFFU);
    rgba_color.green = (u8)((rgba_word >> 8) & 0xFFU);
    rgba_color.blue = (u8)((rgba_word >> 16) & 0xFFU);
    rgba_color.alpha = (u8)((rgba_word >> 24) & 0xFFU);
    EnbQuadStreamWriter_PushRgba(quad_writer, &rgba_color);

    su0 = EnbGs_PixelToSubpixel(u0);
    sv0 = EnbGs_PixelToSubpixel(v0);
    EnbGifStream_PushQuadPair32(cursor, su0, sv0);

    sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(dst_rect));
    sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(dst_rect));
    EnbQuadWriter_PushTriple(triple_writer, (u32)sx0, (u32)sy0, 0xFFFFFFFFU);

    su1 = EnbGs_PixelToSubpixel(u1);
    sv1 = EnbGs_PixelToSubpixel(v1);
    EnbGifStream_PushQuadPair32(cursor, su1, sv1);

    sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(dst_rect));
    sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(dst_rect));
    EnbQuadWriter_PushTriple(triple_writer, (u32)sx1, (u32)sy1, 0xFFFFFFFFU);
}

static void EnbReflMap_DrawTexturedGrid(
    EnbDrawViewport *viewport,
    const EnbRect4i *dst_rect,
    s32 u0,
    s32 v0,
    s32 u1,
    s32 v1,
    s32 strip_w,
    s32 strip_h) {
    EnbPoint2i uv_start;
    EnbPoint2i uv_end;
    u32 rgba_packed = 0U;
    u8 rgba_bytes[4];

    EnbRgba32_PackReturn(&rgba_packed, 0x80U, 0x80U, 0x80U, 0x80U);
    rgba_bytes[0] = (u8)(rgba_packed & 0xFFU);
    rgba_bytes[1] = (u8)((rgba_packed >> 8) & 0xFFU);
    rgba_bytes[2] = (u8)((rgba_packed >> 16) & 0xFFU);
    rgba_bytes[3] = (u8)((rgba_packed >> 24) & 0xFFU);

    uv_start.x = u0;
    uv_start.y = v0;
    uv_end.x = u1;
    uv_end.y = v1;

    EnbScreenQuad_DrawTexturedGridPixels(
        viewport,
        dst_rect,
        &uv_start,
        &uv_end,
        rgba_bytes,
        -1,
        0U,
        strip_w,
        strip_h);
}

static void EnbReflMap_DrawQuadOrGrid(
    EnbDrawViewport *viewport,
    s32 split_flag,
    const EnbRect4i *dst_rect,
    s32 u0,
    s32 v0,
    s32 u1,
    s32 v1,
    s32 prim,
    s32 strip_w,
    s32 strip_h) {
    if (split_flag == 0) {
        EnbReflMap_PushTexturedSprite(viewport, dst_rect, u0, v0, u1, v1, prim);
    } else {
        EnbReflMap_DrawTexturedGrid(viewport, dst_rect, u0, v0, u1, v1, strip_w, strip_h);
    }
}

static void EnbReflMap_EmitScissorClearQuad(
    EnbDrawViewport *viewport,
    const EnbRect4i *rect,
    s32 emit_zbuf) {
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    void *cursor_raw = cursor;
    EnbPacketCursor *pkt = cursor_raw;
    EnbQuadStreamWriter *quad_writer = cursor_raw;
    EnbQuadWriterCursor *triple_writer = cursor_raw;
    u64 alpha_reg = 0ULL;
    u64 test_reg = 0ULL;
    u64 frame_reg = 0ULL;
    u64 zbuf_reg = 1ULL << 32;
    u64 rgbaq_reg = 0ULL;
    u64 alpha_copy = 0ULL;
    u64 test_copy = 0ULL;
    u64 frame_copy = 0ULL;
    u64 zbuf_copy = 0ULL;
    u64 rgbaq_copy = 0ULL;
    u64 scissor_reg = 0ULL;
    u64 scissor_copy = 0ULL;
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    s32 ad_count = (emit_zbuf != 0) ? 4 : 3;
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    s32 sx0;
    s32 sx1;
    s32 sy0;
    s32 sy1;
    s32 strip_count;
    s32 strip_x;
    EnbGifTag gif_tag;
    EnbQuadWordBlock gif_quad;
    const void *cur_rect;
    EnbQuadWordBlock restored_rect_block;
    const EnbQuadWordBlock *cur_rect_block;

    EnbGsAlphaReg_Pack(&alpha_reg, 0, 1, 2, 1, 0x80);
    EnbGsTestReg_Pack(&test_reg, 1, 0, 0, 0, 0, 0, 1, 1);
    EnbGsFrameReg_Pack(
        &frame_reg,
        gEnbBss_Buffer_376,
        gEnbBss_Buffer_384,
        gEnbBss_Buffer_377,
        0xFFFFFF);

    DmaPacket_WriteRetTag(&ret_tag, (u16)(ad_count + 1));
    DmaPacket_WriteCntTag(&cnt_tag, (u32)(ad_count + 1));
    GifPacket_PushQuad(pkt, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(cursor, 1U, ad_count);

    EnbGsFrameReg_CopyWord(&frame_copy, &frame_reg);
    EnbGifStream_PushFrame1(cursor, &frame_copy);
    if (emit_zbuf != 0) {
        EnbGsZbufReg_Copy(&zbuf_copy, &zbuf_reg);
        EnbGifStream_PushSceneZbuf1(cursor, &zbuf_copy);
    }
    EnbGsTestReg_Copy(&test_copy, &test_reg);
    EnbGifStream_PushSceneTest1(cursor, &test_copy);
    EnbGsAlphaReg_Copy(&alpha_copy, &alpha_reg);
    EnbGifStream_PushSceneAlpha1(cursor, &alpha_copy);

    x0 = EnbRect4i_GetX0(rect);
    x1 = EnbRect4i_GetX1(rect);
    y0 = EnbRect4i_GetY0(rect);
    y1 = EnbRect4i_GetY1(rect);

    sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + x0);
    sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + x1);
    sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + y0);
    sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + y1);

    EnbGsRgbaqReg_Pack(&rgbaq_reg, 0, 0, 0, 0, 0);
    EnbGsRgbaqReg_Copy(&rgbaq_copy, &rgbaq_reg);
    EnbGifStream_PushRgbaqPacket(cursor, &rgbaq_copy);

    strip_count = (((x1 + 0x3F) & ~0x3F) - (x0 & ~0x3F)) >> 6;
    if (strip_count < 0) {
        strip_count = 0;
    }

    DmaPacket_WriteRetTag(&ret_tag, (u16)(strip_count * 3 + 1));
    DmaPacket_WriteCntTag(&cnt_tag, (u32)(strip_count * 3 + 1));
    GifPacket_PushQuad(pkt, &ret_tag, &cnt_tag);
    EnbGifTag_Pack3RegPrim(&gif_tag, 1U, strip_count, 0x46, 0xEU, 5U, 5U);
    gif_quad.word_0 = (u32)(gif_tag.lo & 0xFFFFFFFFU);
    gif_quad.word_1 = (u32)(gif_tag.lo >> 32);
    gif_quad.word_2 = (u32)(gif_tag.hi & 0xFFFFFFFFU);
    gif_quad.word_3 = (u32)(gif_tag.hi >> 32);
    EnbGifStream_PushQuadword(quad_writer, &gif_quad);

    strip_x = x0;
    while (strip_x < x1) {
        s32 next_x = ((strip_x + 0x40) & ~0x3F) - 1;
        u64 sc_val = (u64)(u32)strip_x
            | ((u64)(u32)next_x << 16)
            | ((u64)(u32)y0 << 32)
            | ((u64)(u32)(y1 - 1) << 48);

        EnbGifStream_PushRegAd(cursor, 0x40, sc_val);
        EnbQuadWriter_PushTriple(triple_writer, (u32)sx0, (u32)sy0, 0xFFFFFFFFU);
        EnbQuadWriter_PushTriple(triple_writer, (u32)sx1, (u32)sy1, 0xFFFFFFFFU);
        strip_x = next_x + 1;
    }

    cur_rect = EnbScreenTexDesc_GetViewportRect(EnbDrawViewport_GetCurrentTexDesc(viewport));
    cur_rect_block = cur_rect;
    EnbQuadWordBlock_Copy(&restored_rect_block, cur_rect_block);
    EnbGsScissorReg_Pack(
        &scissor_reg,
        EnbRect4i_GetX0(&restored_rect_block),
        EnbRect4i_GetX1(&restored_rect_block) - 1,
        EnbRect4i_GetY0(&restored_rect_block),
        EnbRect4i_GetY1(&restored_rect_block) - 1);
    scissor_copy = scissor_reg;
    EnbGifStream_PushScissor1Packet(cursor, &scissor_copy);
}

static void EnbReflMap_RunCopyFrameAlpha(EnbDrawViewport *viewport) {
    EnbReflGsPassConfig cfg;
    const EnbDrawDispEnv *disp_env;
    EnbRect4i dst_rect;
    const EnbRect4i *vp_rect;
    s32 fb_pages;

    EnbReflMap_BeginTargetPass(
        viewport,
        (u32)gEnbBss_Buffer_399,
        0,
        gEnbBss_Buffer_380,
        gEnbBss_Buffer_381);

    disp_env = (viewport->active_field_idx != 0)
        ? &viewport->disp_env_pair->field_odd
        : &viewport->disp_env_pair->field_even;
    fb_pages = (s32)((disp_env->frame_reg & 0x1FFU) << 11) / 64;

    cfg.clamp_max_u = 0x1FF;
    cfg.clamp_max_v = 0x1BF;
    cfg.alpha_b = 2;
    cfg.alpha_c = 1;
    cfg.alpha_fix = 0x80;
    cfg.test_ate = 1;
    cfg.test_atst = 0;
    cfg.test_aref = 0;
    cfg.test_afail = 1;
    cfg.test_date = 0;
    cfg.test_datm = 0;
    cfg.tex0_tbp_pages = fb_pages;
    cfg.tex0_tbw = 8;
    cfg.tex0_psm = 0;
    cfg.tex0_tw = 10;
    cfg.tex0_th = 9;
    cfg.tex1_mmag = 0;
    cfg.tex1_mmin = 0;
    cfg.has_frame = 1;
    cfg.frame_fbp = gEnbBss_Buffer_399;
    cfg.frame_fbw = gEnbBss_Buffer_384;
    cfg.frame_psm = gEnbBss_Buffer_377;
    cfg.frame_fbmsk = 0x00FFFFFFU;
    cfg.has_zbuf = 0;
    cfg.ad_nloop = 7;

    EnbReflMap_EmitGsSetup(viewport, &cfg);

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&dst_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);

    EnbReflMap_DrawQuadOrGrid(
        viewport,
        gEnbVmd_SpriteSplitFlag0,
        &dst_rect,
        0,
        0,
        0x1FF,
        0x1BF,
        0x116,
        0x10,
        gEnbBss_Buffer_381);

    EnbReflMap_EndTargetPass(viewport);
}

static void EnbReflMap_RunDownsampleBlur(
    EnbDrawViewport *viewport,
    s32 tap_offset,
    s32 alpha_fix) {
    EnbReflGsPassConfig cfg;
    const EnbRect4i *vp_rect;
    EnbRect4i tap_rects[4];
    s32 idx;

    EnbReflMap_BeginTargetPass(
        viewport,
        (u32)gEnbBss_Buffer_392,
        gEnbBss_Buffer_393,
        gEnbBss_Buffer_394,
        gEnbBss_Buffer_395);

    cfg.clamp_max_u = gEnbBss_Buffer_387 - 1;
    cfg.clamp_max_v = gEnbBss_Buffer_388 - 1;
    cfg.alpha_b = 1;
    cfg.alpha_c = 2;
    cfg.alpha_fix = alpha_fix;
    cfg.test_ate = 1;
    cfg.test_atst = 0;
    cfg.test_aref = 0;
    cfg.test_afail = 3;
    cfg.test_date = 0;
    cfg.test_datm = 0;
    cfg.tex0_tbp_pages = (gEnbBss_Buffer_385 << 11) / 64;
    cfg.tex0_tbw = gEnbBss_Buffer_391;
    cfg.tex0_psm = gEnbBss_Buffer_386;
    cfg.tex0_tw = gEnbBss_Buffer_389;
    cfg.tex0_th = gEnbBss_Buffer_390;
    cfg.tex1_mmag = 1;
    cfg.tex1_mmin = 1;
    cfg.has_frame = 0;
    cfg.frame_fbp = 0;
    cfg.frame_fbw = 0;
    cfg.frame_psm = 0;
    cfg.frame_fbmsk = 0U;
    cfg.has_zbuf = 0;
    cfg.ad_nloop = 6;

    EnbReflMap_EmitGsSetup(viewport, &cfg);

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    for (idx = 0; idx < 4; ++idx) {
        s32 dx = (idx >= 2) ? tap_offset : -tap_offset;
        s32 dy = ((idx & 1) != 0) ? tap_offset : -tap_offset;
        EnbRect2i_CombinePairs(
            (EnbRect2i *)&tap_rects[idx],
            (const EnbPoint2i *)&vp_rect->x0,
            (const EnbPoint2i *)&vp_rect->x1);
        tap_rects[idx].x0 += dx;
        tap_rects[idx].y0 += dy;
        tap_rects[idx].x1 += dx;
        tap_rects[idx].y1 += dy;
    }

    if (gEnbVmd_SpriteSplitFlag3 == 0) {
        for (idx = 0; idx < 4; ++idx) {
            EnbReflMap_PushTexturedSprite(
                viewport,
                &tap_rects[idx],
                0,
                0,
                gEnbBss_Buffer_387,
                gEnbBss_Buffer_388,
                0x156);
        }
    } else {
        for (idx = 0; idx < 4; ++idx) {
            EnbReflMap_DrawTexturedGrid(
                viewport,
                &tap_rects[idx],
                0,
                0,
                gEnbBss_Buffer_387,
                gEnbBss_Buffer_388,
                0x20,
                gEnbBss_Buffer_388);
        }
    }

    EnbReflMap_EndTargetPass(viewport);
}

static void EnbReflMap_RunCreateLowLevel(EnbDrawViewport *viewport) {
    EnbReflGsPassConfig cfg;
    const EnbRect4i *vp_rect;
    EnbRect4i dst_rect;

    EnbReflMap_BeginTargetPass(
        viewport,
        (u32)gEnbBss_Buffer_385,
        0,
        gEnbBss_Buffer_394,
        gEnbBss_Buffer_395);

    cfg.clamp_max_u = gEnbBss_Buffer_404 - 1;
    cfg.clamp_max_v = gEnbBss_Buffer_405 - 1;
    cfg.alpha_b = 0;
    cfg.alpha_c = 2;
    cfg.alpha_fix = 0x80;
    cfg.test_ate = 1;
    cfg.test_atst = 0;
    cfg.test_aref = 0;
    cfg.test_afail = 3;
    cfg.test_date = 0;
    cfg.test_datm = 0;
    cfg.tex0_tbp_pages = (gEnbBss_Buffer_400 << 11) / 64;
    cfg.tex0_tbw = gEnbBss_Buffer_408;
    cfg.tex0_psm = gEnbBss_Buffer_401;
    cfg.tex0_tw = gEnbBss_Buffer_406;
    cfg.tex0_th = gEnbBss_Buffer_407;
    cfg.tex1_mmag = 1;
    cfg.tex1_mmin = 1;
    cfg.has_frame = 0;
    cfg.frame_fbp = 0;
    cfg.frame_fbw = 0;
    cfg.frame_psm = 0;
    cfg.frame_fbmsk = 0U;
    cfg.has_zbuf = 0;
    cfg.ad_nloop = 6;

    EnbReflMap_EmitGsSetup(viewport, &cfg);
    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&dst_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);

    EnbReflMap_DrawQuadOrGrid(
        viewport,
        gEnbVmd_SpriteSplitFlag1,
        &dst_rect,
        gEnbVmd_LowLevelCopyTX,
        gEnbVmd_LowLevelCopyTY,
        gEnbBss_Buffer_404 + gEnbVmd_LowLevelCopyTX,
        gEnbBss_Buffer_405 + gEnbVmd_LowLevelCopyTY,
        0x116,
        0x20,
        gEnbBss_Buffer_395);

    EnbReflMap_EndTargetPass(viewport);

    /* Second sub-pass: downsample from 387..391 into 392..395. */
    EnbReflMap_BeginTargetPass(
        viewport,
        (u32)gEnbBss_Buffer_392,
        gEnbBss_Buffer_393,
        gEnbBss_Buffer_394,
        gEnbBss_Buffer_395);

    cfg.clamp_max_u = gEnbBss_Buffer_387 - 1;
    cfg.clamp_max_v = gEnbBss_Buffer_388 - 1;
    cfg.alpha_c = 2;
    cfg.tex0_tbp_pages = (gEnbBss_Buffer_385 << 11) / 64;
    cfg.tex0_tbw = gEnbBss_Buffer_391;
    cfg.tex0_psm = gEnbBss_Buffer_386;
    cfg.tex0_tw = gEnbBss_Buffer_389;
    cfg.tex0_th = gEnbBss_Buffer_390;
    EnbReflMap_EmitGsSetup(viewport, &cfg);

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&dst_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);

    EnbReflMap_DrawQuadOrGrid(
        viewport,
        gEnbVmd_SpriteSplitFlag2,
        &dst_rect,
        0,
        0,
        gEnbBss_Buffer_387,
        gEnbBss_Buffer_388,
        0x116,
        0x20,
        gEnbBss_Buffer_388);

    EnbReflMap_EndTargetPass(viewport);
}

static void EnbReflMap_RunAlphaPass(
    EnbDrawViewport *viewport,
    s32 test_aref,
    s32 use_split_grid) {
    EnbReflGsPassConfig cfg;
    const EnbRect4i *vp_rect;
    EnbRect4i clear_rect;
    EnbRect4i dst_rect;

    EnbReflMap_BeginTargetPass(
        viewport,
        (u32)gEnbBss_Buffer_376,
        gEnbBss_Buffer_377,
        gEnbBss_Buffer_380,
        gEnbBss_Buffer_381);

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&clear_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);
    EnbReflMap_EmitScissorClearQuad(viewport, &clear_rect, 1);

    cfg.clamp_max_u = gEnbBss_Buffer_380 - 1;
    cfg.clamp_max_v = gEnbBss_Buffer_381 - 1;
    cfg.alpha_b = 0;
    cfg.alpha_c = 2;
    cfg.alpha_fix = 0x80;
    cfg.test_ate = 1;
    cfg.test_atst = 5;
    cfg.test_aref = test_aref;
    cfg.test_afail = 0;
    cfg.test_date = 0;
    cfg.test_datm = 0;
    cfg.tex0_tbp_pages = (gEnbBss_Buffer_399 << 11) / 64;
    cfg.tex0_tbw = gEnbBss_Buffer_384;
    cfg.tex0_psm = gEnbBss_Buffer_377;
    cfg.tex0_tw = gEnbBss_Buffer_382;
    cfg.tex0_th = gEnbBss_Buffer_383;
    cfg.tex1_mmag = 0;
    cfg.tex1_mmin = 0;
    cfg.has_frame = 0;
    cfg.frame_fbp = 0;
    cfg.frame_fbw = 0;
    cfg.frame_psm = 0;
    cfg.frame_fbmsk = 0U;
    cfg.has_zbuf = 0;
    cfg.ad_nloop = 7;

    EnbReflMap_EmitGsSetup(viewport, &cfg);
    EnbReflMap_PushFba1(viewport, 1ULL);

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&dst_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);

    if (use_split_grid != 0) {
        EnbReflMap_DrawQuadOrGrid(
            viewport,
            gEnbVmd_SpriteSplitFlag4,
            &dst_rect,
            0,
            0,
            gEnbBss_Buffer_380,
            gEnbBss_Buffer_381,
            0x116,
            0x20,
            gEnbBss_Buffer_381);
    } else {
        EnbReflMap_PushTexturedSprite(
            viewport,
            &dst_rect,
            0,
            0,
            gEnbBss_Buffer_380 - 1,
            gEnbBss_Buffer_381 - 1,
            0x116);
    }

    EnbReflMap_PushFba1(viewport, 0ULL);
    EnbReflMap_EndTargetPass(viewport);
}

static void EnbReflMap_RunCopyLowLevelPass(
    EnbDrawViewport *viewport,
    s32 base_fb_bytes,
    s32 allow_split) {
    EnbReflGsPassConfig cfg;
    const EnbRect4i *vp_rect;
    EnbRect4i dst_rect;

    EnbReflMap_BeginTargetPass(
        viewport,
        (u32)EnbReflMap_DivPages(base_fb_bytes),
        gEnbBss_Buffer_377,
        gEnbBss_Buffer_380,
        gEnbBss_Buffer_381);

    cfg.clamp_max_u = gEnbBss_Buffer_394 - 1;
    cfg.clamp_max_v = gEnbBss_Buffer_395 - 1;
    cfg.alpha_b = 0;
    cfg.alpha_c = 2;
    cfg.alpha_fix = 0x80;
    cfg.test_ate = 0;
    cfg.test_atst = 0;
    cfg.test_aref = 0;
    cfg.test_afail = 0;
    cfg.test_date = 1;
    cfg.test_datm = 1;
    cfg.tex0_tbp_pages = (gEnbBss_Buffer_392 << 11) / 64;
    cfg.tex0_tbw = gEnbBss_Buffer_398;
    cfg.tex0_psm = gEnbBss_Buffer_393;
    cfg.tex0_tw = gEnbBss_Buffer_396;
    cfg.tex0_th = gEnbBss_Buffer_397;
    cfg.tex1_mmag = 1;
    cfg.tex1_mmin = 1;
    cfg.has_frame = 1;
    cfg.frame_fbp = gEnbBss_Buffer_376;
    cfg.frame_fbw = gEnbBss_Buffer_384;
    cfg.frame_psm = gEnbBss_Buffer_377;
    cfg.frame_fbmsk = 0xFF000000U;
    cfg.has_zbuf = 1;
    cfg.ad_nloop = 8;

    EnbReflMap_EmitGsSetup(viewport, &cfg);

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&dst_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);

    if (allow_split != 0) {
        EnbReflMap_DrawQuadOrGrid(
            viewport,
            gEnbVmd_SpriteSplitFlag5,
            &dst_rect,
            0,
            0,
            gEnbBss_Buffer_394,
            gEnbBss_Buffer_395,
            0x116,
            0x20,
            gEnbBss_Buffer_381);
    } else {
        EnbReflMap_PushTexturedSprite(
            viewport,
            &dst_rect,
            0,
            0,
            gEnbBss_Buffer_394 - 1,
            gEnbBss_Buffer_395 - 1,
            0x116);
    }

    EnbReflMap_EndTargetPass(viewport);
}

static void EnbReflMap_RunDrawReflMapPass(EnbDrawViewport *viewport) {
    EnbReflGsPassConfig cfg;
    const EnbRect4i *vp_rect;
    EnbRect4i clear_rect;
    EnbRect4i dst_rect;
    EnbVec4f origin_copy;

    EnbReflMap_BeginTargetPass(
        viewport,
        (u32)gEnbBss_Buffer_376,
        gEnbBss_Buffer_377,
        gEnbBss_Buffer_380,
        gEnbBss_Buffer_381);

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&clear_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);
    EnbReflMap_EmitScissorClearQuad(viewport, &clear_rect, 0);

    cfg.clamp_max_u = gEnbBss_Buffer_380 - 1;
    cfg.clamp_max_v = gEnbBss_Buffer_381 - 1;
    cfg.alpha_b = 1;
    cfg.alpha_c = 2;
    cfg.alpha_fix = 0x80;
    cfg.test_ate = 1;
    cfg.test_atst = 0;
    cfg.test_aref = 0;
    cfg.test_afail = 1;
    cfg.test_date = 0;
    cfg.test_datm = 0;
    cfg.tex0_tbp_pages = (gEnbBss_Buffer_399 << 11) / 64;
    cfg.tex0_tbw = gEnbBss_Buffer_384;
    cfg.tex0_psm = gEnbBss_Buffer_377;
    cfg.tex0_tw = gEnbBss_Buffer_382;
    cfg.tex0_th = gEnbBss_Buffer_383;
    cfg.tex1_mmag = 0;
    cfg.tex1_mmin = 0;
    cfg.has_frame = 1;
    cfg.frame_fbp = gEnbBss_Buffer_376;
    cfg.frame_fbw = gEnbBss_Buffer_384;
    cfg.frame_psm = gEnbBss_Buffer_377;
    cfg.frame_fbmsk = 0x80FFFFFFU;
    cfg.has_zbuf = 0;
    cfg.ad_nloop = 7;

    EnbReflMap_EmitGsSetup(viewport, &cfg);
    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbRect2i_CombinePairs(
        (EnbRect2i *)&dst_rect,
        (const EnbPoint2i *)&vp_rect->x0,
        (const EnbPoint2i *)&vp_rect->x1);

    EnbReflMap_DrawQuadOrGrid(
        viewport,
        gEnbVmd_SpriteSplitFlag6,
        &dst_rect,
        gEnbVmd_ReflAlphaCopyTX,
        gEnbVmd_ReflAlphaCopyTY,
        gEnbBss_Buffer_380 + gEnbVmd_ReflAlphaCopyTX,
        gEnbBss_Buffer_381 + gEnbVmd_ReflAlphaCopyTY,
        0x116,
        0x20,
        gEnbBss_Buffer_381);

    EnbReflMap_EndTargetPass(viewport);

    EnbVec4_CopyFromVec3(
        &origin_copy,
        (const EnbVec3f *)EnbScreenTexDesc_GetOriginPtr(viewport->tex_stack_top));
    EnbDrawViewport_UpdateProjVec(viewport, &origin_copy);

    cfg.clamp_max_u = gEnbBss_Buffer_380 - 1;
    cfg.clamp_max_v = gEnbBss_Buffer_381 - 1;
    cfg.alpha_b = 1;
    cfg.alpha_c = 0;
    cfg.alpha_fix = 0;
    cfg.test_ate = 1;
    cfg.test_atst = 0;
    cfg.test_aref = 0;
    cfg.test_afail = 3;
    cfg.test_date = 0;
    cfg.test_datm = 0;
    cfg.tex0_tbp_pages = (gEnbBss_Buffer_376 << 11) / 64;
    cfg.tex0_tbw = gEnbBss_Buffer_380 / 64;
    cfg.tex0_psm = gEnbBss_Buffer_377;
    cfg.tex0_tw = gEnbBss_Buffer_382;
    cfg.tex0_th = gEnbBss_Buffer_383;
    cfg.tex1_mmag = 1;
    cfg.tex1_mmin = 1;
    cfg.has_frame = 0;
    cfg.has_zbuf = 0;
    cfg.ad_nloop = 6;
    EnbReflMap_EmitGsSetup(viewport, &cfg);

    if (gEnbVmd_DebugShowReflMapFlag != 0) {
        void *cursor_raw = viewport->gif_cursor;
        EnbPacketCursor *pkt = cursor_raw;
        u64 dbg_alpha = 0ULL;
        u64 dbg_alpha_copy = 0ULL;
        u32 ret_tag = 0U;
        u64 cnt_tag = 0ULL;

        EnbGsAlphaReg_Pack(&dbg_alpha, 0, 1, 2, 1, 0x80);
        DmaPacket_WriteRetTag(&ret_tag, 2U);
        DmaPacket_WriteCntTag(&cnt_tag, 2U);
        GifPacket_PushQuad(pkt, &ret_tag, &cnt_tag);
        EnbGifStream_PushAdTag(viewport->gif_cursor, 1U, 1);
        EnbGsAlphaReg_Copy(&dbg_alpha_copy, &dbg_alpha);
        EnbGifStream_PushSceneAlpha1(viewport->gif_cursor, &dbg_alpha_copy);
    }

    vp_rect = &viewport->tex_stack_top->viewport_rect;
    EnbReflMap_DrawQuadOrGrid(
        viewport,
        gEnbVmd_SpriteSplitFlag7,
        vp_rect,
        0,
        0,
        gEnbBss_Buffer_380,
        gEnbBss_Buffer_381,
        0x156,
        0x40,
        0x1C0);
}

/* 0x001E9880 */
void EnbReflMapPass_Execute(void *node_raw, EnbDrawViewport *viewport) {
    EnbVec4f origin_copy;
    s32 depth_bytes;
    s32 main_fb_bytes;
    s32 base_fb_bytes;
    s32 buf380_bytes;
    s32 low_bytes;
    s32 total_bytes;

    (void)node_raw;
    if (gEnbVmd_ReflAllPassFlag == 0) {
        goto vram_viewer_check;
    }

    EnbReflMap_EndTargetPass(viewport);
    EnbVec4_CopyFromVec3(
        &origin_copy,
        (const EnbVec3f *)EnbScreenTexDesc_GetOriginPtr(viewport->tex_stack_top));
    EnbDrawViewport_UpdateProjVec(viewport, &origin_copy);

    gEnbBss_Buffer_389 = 7;
    gEnbBss_Buffer_390 = 7;
    gEnbBss_Buffer_387 = gEnbVmd_ReflMap2Width;
    gEnbBss_Buffer_388 = gEnbVmd_ReflMap2Height;
    gEnbBss_Buffer_391 = EnbReflMap_CeilDiv64(gEnbVmd_ReflMap2Width);
    gEnbBss_Buffer_398 = gEnbBss_Buffer_391;
    gEnbBss_Buffer_386 = 0;
    gEnbBss_Buffer_394 = gEnbVmd_ReflMap2Width;
    gEnbBss_Buffer_395 = gEnbVmd_ReflMap2Height;
    gEnbBss_Buffer_396 = 7;
    gEnbBss_Buffer_397 = 7;
    gEnbBss_Buffer_393 = 0;

    depth_bytes = (s32)EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
    main_fb_bytes = (s32)(EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U) * 2U);
    base_fb_bytes = depth_bytes + main_fb_bytes;
    buf380_bytes = (s32)EnbGs_CalcColorBufferSize((u32)gEnbBss_Buffer_380, (u32)gEnbBss_Buffer_381, 0U);
    low_bytes = (s32)EnbGs_CalcColorBufferSize((u32)gEnbBss_Buffer_387, (u32)gEnbBss_Buffer_388, 0U);

    total_bytes = base_fb_bytes + buf380_bytes;
    gEnbBss_Buffer_385 = EnbReflMap_DivPages(total_bytes);
    gEnbBss_Buffer_392 = EnbReflMap_DivPages(total_bytes + low_bytes);
    gEnbBss_Buffer_399 = EnbReflMap_DivPages(total_bytes);

    if (gEnbVmd_CopyFrameAlphaFlag != 0) {
        EnbReflMap_RunCopyFrameAlpha(viewport);
    }

    if (gEnbVmd_CreateLowLevelFlag != 0) {
        EnbReflMap_RunCreateLowLevel(viewport);
        if (gEnbVmd_CreateLowLevel1Flag != 0) {
            EnbReflMap_RunDownsampleBlur(viewport, 1, 0x20);
        }
        if (gEnbVmd_CreateLowLevelAlpha1Flag != 0) {
            EnbReflMap_RunAlphaPass(viewport, 0, 0);
        }
        if (gEnbVmd_CopyLowLevel1Flag != 0) {
            EnbReflMap_RunCopyLowLevelPass(viewport, base_fb_bytes, 0);
        }
        if (gEnbVmd_CreateLowLevel2Flag != 0) {
            EnbReflMap_RunDownsampleBlur(viewport, 2, 0x10);
        }
        if (gEnbVmd_CreateLowLevel3Flag != 0) {
            EnbReflMap_RunDownsampleBlur(viewport, 3, 0x10);
        }
        if (gEnbVmd_CreateLowLevelAlpha3Flag != 0) {
            EnbReflMap_RunAlphaPass(viewport, 0x80, 1);
        }
        if (gEnbVmd_CopyLowLevel3Flag != 0) {
            EnbReflMap_RunCopyLowLevelPass(viewport, base_fb_bytes, 1);
        }
    }

    if (gEnbVmd_DrawReflMapFlag != 0) {
        EnbReflMap_RunDrawReflMapPass(viewport);
    }

vram_viewer_check:
    if (gEnbVmd_ShowVramDebugFlag != 0) {
        EnbVramViewer_Render(gEnbGp_State_76, (EnbRenderContext *)viewport);
    }
}
