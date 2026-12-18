#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/gif_stream_ops.h"
#include "render/noise_lut_gen.h"
#include "render/ghost_noise_overlay.h"

static void enb_noise_begin_ad_packet(EnbGifStreamCursor *gif, u16 count) {
    u64 lo_qword = 0ULL;
    u64 cnt_tag = 0ULL;
    const void *cnt_raw = &cnt_tag;
    void *lo_raw = &lo_qword;
    void *gif_raw = gif;
    const u32 *hi_u32 = cnt_raw;
    u32 *lo_u32 = lo_raw;
    EnbPacketCursor *pkt = gif_raw;

    DmaPacket_WriteRetTag(lo_u32, count);
    DmaPacket_WriteCntTag(&cnt_tag, count);
    GifPacket_PushQuad(pkt, hi_u32, &lo_qword);
    EnbGifStream_PushAdTag(gif, 1U, (s32)count);
}

static s32 enb_noise_log2_dim(s32 val) {
    s32 shift = 0;
    s32 p = 1;

    while (p < val) {
        p <<= 1;
        shift++;
    }
    return shift;
}

static u64 enb_noise_build_tex0(const EnbScreenTexDesc *tex, u64 extra_hi) {
    s32 tw = enb_noise_log2_dim(tex->width);
    s32 th = enb_noise_log2_dim(tex->height);
    s32 tbw = (((s32)(tex->tex0 & 0x1FFU) << 13) + 0xFF) >> 8;

    return ((u64)(u32)(tex->tex0 & 0x1FFU)) |
           ((u64)(u32)tbw << 14) |
           ((u64)(u32)((tex->tex0 >> 24) & 0x3FULL) << 20) |
           ((u64)(u32)tw << 26) |
           ((u64)(u32)th << 30) |
           extra_hi;
}

static void enb_noise_pop_view_and_restore(EnbDrawViewport *viewport, const EnbScreenTexDesc *desc) {
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *top;
    EnbVec4f *origin;
    EnbVec4f copied_origin;
    void *viewer_raw = gEnbGp_State_76;
    void *vp_raw = viewport;
    EnbVramViewer *viewer = viewer_raw;
    EnbRenderContext *render_ctx = vp_raw;

    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    top = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, top, 0);
    top = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    origin = EnbScreenTexDesc_GetOriginPtr(top);
    {
        const void *origin_raw = origin;
        EnbVec4_CopyFromVec3(&copied_origin, origin_raw);
    }
    EnbDrawViewport_UpdateProjVec(viewport, &copied_origin);
    EnbVramViewer_Render(viewer, render_ctx);
    EnbDrawViewport_PushRenderTarget(desc, viewport, 0);
}

static void enb_noise_push_blit_regs(EnbGifStreamCursor *gif, u64 tex0_reg, u64 tex1_reg,
                                     u64 alpha_reg, u64 test_reg) {
    u64 flush_reg = 0ULL;
    u64 tmp_reg = 0ULL;

    enb_noise_begin_ad_packet(gif, 5U);
    EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
    EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &tex1_reg));
    EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &tex0_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));
}

static void enb_noise_emit_tile_strips(EnbDrawViewport *viewport, const EnbRect4i *dst_rect,
                                       const EnbRect4i *uv_rect, u32 rgba, s32 use_uv_flag) {
    EnbPoint2i uv0;
    EnbPoint2i uv1;
    u32 color_word = rgba;
    void *color_raw = &color_word;
    const u8 *color_bytes = color_raw;

    uv0.x = EnbRect4i_GetX0(uv_rect);
    uv0.y = EnbRect4i_GetY0(uv_rect);
    uv1.x = EnbRect4i_GetX1(uv_rect);
    uv1.y = EnbRect4i_GetY1(uv_rect);
    EnbScreenQuad_DrawTexturedGridPixels(viewport, dst_rect, &uv0, &uv1, color_bytes,
                                         0, (u8)use_uv_flag, 64,
                                         (s32)(uv_rect->y1 - uv_rect->y0));
}

static void enb_noise_emit_full_pass_quads(EnbDrawViewport *viewport, const EnbRect4i *rect,
                                           const EnbScreenTexDesc *cur_tex, s32 z_enable,
                                           u32 rgba, u64 alpha_reg) {
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    const void *vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport);
    const EnbRect4i *vp_rect = vp_raw;
    s32 rx0 = EnbRect4i_GetX0(rect);
    s32 vx0 = EnbRect4i_GetX0(vp_rect);
    s32 x_start = *EnbMath_MaxS32Ptr(&vx0, &rx0);
    s32 rx1 = EnbRect4i_GetX1(rect);
    s32 vx1 = EnbRect4i_GetX1(vp_rect);
    s32 x_end = *EnbMath_MinS32Ptr(&vx1, &rx1);
    s32 y0 = EnbRect4i_GetY0(vp_rect);
    s32 y1 = EnbRect4i_GetY1(vp_rect);
    s32 u_start = EnbGs_PixelToSubpixel(rect->x0 + x_start);
    s32 u_end = EnbGs_PixelToSubpixel(rect->x0 + x_end);
    s32 v_start = EnbGs_PixelToSubpixel(rect->y0 + y0);
    s32 v_end = EnbGs_PixelToSubpixel(rect->y0 + y1);
    s32 n_strips = (((x_end + 0x3F) & ~0x3F) - (x_start & ~0x3F)) >> 6;
    u64 rgbaq_reg = 0ULL;
    u64 tmp_reg = 0ULL;
    u64 zbuf_reg = ((u64)(cur_tex->tex0 & 0x1FFULL)) |
                   (((u64)(u32)((cur_tex->tex0 >> 24) & 0xFULL)) << 24) |
                   ((u64)(u32)z_enable << 32);
    EnbGifTag tag;
    void *gif_raw = gif;
    void *tag_raw = &tag;
    EnbQuadStreamWriter *qwriter = gif_raw;
    EnbQuadWriterCursor *twriter = gif_raw;
    const EnbQuadWordBlock *tag_quad = tag_raw;
    s32 x_cur = x_start;
    s32 prim_bits = ((rgba >> 24) < 0x80U) ? 0x46 : 0x06;
    EnbScreenTexDesc *pop_tex;
    EnbRect4i full_scissor;

    enb_noise_begin_ad_packet(gif, 2U);
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));

    EnbGifStream_PushRgbaqPacket(gif, EnbGsRgbaqReg_Pack(&rgbaq_reg,
        (s32)(rgba & 0xFFU), (s32)((rgba >> 8) & 0xFFU),
        (s32)((rgba >> 16) & 0xFFU), (s32)((rgba >> 24) & 0xFFU), 0));

    enb_noise_begin_ad_packet(gif, (u16)(n_strips * 3 + 1));
    EnbGifTag_Pack3RegPrim(&tag, 1U, n_strips, prim_bits, 0x0EU, 0x05U, 0x05U);
    EnbGifStream_PushQuadword(qwriter, tag_quad);

    while (x_cur < x_end) {
        s32 strip_end = ((x_cur + 64) & ~0x3F) - 1;
        u64 scax = ((u64)(u32)x_cur) | ((u64)(u32)strip_end << 16) |
                   ((u64)(u32)y0 << 32) | ((u64)(u32)(y1 - 1) << 48);

        EnbGifStream_PushRegAd(gif, 0x40, scax);
        EnbQuadWriter_PushTriple(twriter, (u32)u_start, (u32)v_start, ENB_NOISE_OVERLAY_Z_MAX);
        EnbQuadWriter_PushTriple(twriter, (u32)u_end, (u32)v_end, ENB_NOISE_OVERLAY_Z_MAX);
        x_cur = strip_end + 1;
    }
    (void)u_end;
    (void)v_end;

    pop_tex = EnbDrawViewport_GetCurrentTexDesc(viewport);
    {
        const void *vp_src_raw = EnbScreenTexDesc_GetViewportRect(pop_tex);
        const EnbQuadWordBlock *vp_src = vp_src_raw;
        void *sc_raw = &full_scissor;
        EnbQuadWordBlock *sc_dst = sc_raw;

        EnbQuadWordBlock_Copy(sc_dst, vp_src);
    }
    {
        u64 sc_reg = 0ULL;

        EnbGifStream_PushScissor1Packet(gif, EnbGsScissorReg_Pack(&sc_reg,
            EnbRect4i_GetX0(&full_scissor), EnbRect4i_GetX1(&full_scissor) - 1,
            EnbRect4i_GetY0(&full_scissor), EnbRect4i_GetY1(&full_scissor) - 1));
    }
}

static u32 enb_noise_pack_rgb_delta(s32 dr, s32 dg, s32 db, s32 sign_pick) {
    s32 r = (sign_pick >= 0) ? ((dr > 0) ? dr : 0) : ((dr < 0) ? -dr : 0);
    s32 g = (sign_pick >= 0) ? ((dg > 0) ? dg : 0) : ((dg < 0) ? -dg : 0);
    s32 b = (sign_pick >= 0) ? ((db > 0) ? db : 0) : ((db < 0) ? -db : 0);

    return ENB_NOISE_OVERLAY_RGBA_DELTA_A |
           ((u32)(b & 0xFF) << 16) |
           ((u32)(g & 0xFF) << 8) |
           (u32)(r & 0xFF);
}

void EnbGhostFilter_DrawNoiseOverlay(void *out_res, void *viewport_raw, const void *rect_raw,
                                     s32 r_val, s32 g_val, s32 b_val) {
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    EnbScreenTexDesc desc_noise;
    EnbScreenTexDesc desc_work;
    EnbRect4i uv_rect;
    EnbRect4i full_rect;
    EnbRect4i small_rect;
    EnbScreenTexDesc *src_tex;
    u64 tex0_reg;
    u64 tex1_reg;
    s32 g_off = g_val - 128;
    s32 b_off = b_val - 128;
    s32 dr = (g_off * 1402) / 1000;
    s32 dg = (-(b_off * 344) - (g_off * 714)) / 1000;
    s32 db = (b_off * 1772) / 1000;
    u32 pos_rgba;
    u32 neg_rgba;

    (void)out_res;
    (void)r_val;
    uv_rect.x0 = 0;
    uv_rect.y0 = 0;
    uv_rect.x1 = 256;
    uv_rect.y1 = 224;
    small_rect.x0 = 0;
    small_rect.y0 = 0;
    small_rect.x1 = 257;
    small_rect.y1 = 225;
    full_rect.x0 = 0;
    full_rect.y0 = 0;
    full_rect.x1 = 511;
    full_rect.y1 = 447;

    EnbScreenTexDesc_Init(&desc_noise, 0x134U, 0, 256, 224, (1ULL << 32) | 0x3A000000ULL);
    desc_noise.origin_pos.x = 0.0f;
    desc_noise.origin_pos.y = 0.0f;
    desc_noise.origin_pos.z = 0.0f;
    desc_noise.origin_pos.w = 1.0f;
    EnbDrawViewport_PushRenderTarget(&desc_noise, viewport, 1);
    enb_noise_pop_view_and_restore(viewport, &desc_noise);

    EnbScreenTexDesc_Init(&desc_work, 0x118U, 0, 256, 224, (1ULL << 32) | 0x3A000000ULL);
    desc_work.origin_pos.x = 0.0f;
    desc_work.origin_pos.y = 0.0f;
    desc_work.origin_pos.z = 0.0f;
    desc_work.origin_pos.w = 1.0f;
    EnbDrawViewport_PushRenderTarget(&desc_work, viewport, 0);

    src_tex = viewport->tex_stack_top;
    EnbNoiseLut_Generate(viewport);
    EnbGsTex_PushUploadPacket(gif, 0x2A00, 1, 0, 0, 0, 16, 16,
                              gEnbNoise_GrayLut, 0x400);

    tex1_reg = 0x60ULL;
    tex0_reg = enb_noise_build_tex0(&desc_noise, 0x30000ULL);
    enb_noise_push_blit_regs(gif, tex0_reg, tex1_reg, (0x80ULL << 32) | 0x68ULL, 0x30000ULL);
    enb_noise_emit_tile_strips(viewport, &uv_rect, &small_rect, ENB_NOISE_OVERLAY_RGBA_WHITE, 1);

    if (gEnbBss_Buffer_54 != 0U) {
        enb_noise_pop_view_and_restore(viewport, &desc_work);
    }

    tex0_reg = (1ULL << 30) | (1ULL << 26) | ((u64)0x2A00U) | (0x1B00000ULL) | 0x2005400CULL;
    enb_noise_push_blit_regs(gif, tex0_reg, tex1_reg, (0x80ULL << 32) | 0x68ULL, 0x30000ULL);
    enb_noise_emit_tile_strips(viewport, &uv_rect, &small_rect, ENB_NOISE_OVERLAY_RGBA_BLUE_HALF, 1);

    if (gEnbBss_Buffer_55 != 0U) {
        enb_noise_pop_view_and_restore(viewport, &desc_work);
    }

    tex0_reg = enb_noise_build_tex0(&desc_work, 0x30000ULL);
    enb_noise_push_blit_regs(gif, tex0_reg, tex1_reg, (0x80ULL << 32) | 0x68ULL, 0x30000ULL);
    enb_noise_emit_tile_strips(viewport, &uv_rect, &small_rect, ENB_NOISE_OVERLAY_RGBA_WHITE, 0);

    pos_rgba = enb_noise_pack_rgb_delta(dr, dg, db, 1);
    neg_rgba = enb_noise_pack_rgb_delta(dr, dg, db, -1);

    enb_noise_emit_full_pass_quads(viewport, rect, src_tex, 0, pos_rgba, (0x80ULL << 32) | 0x68ULL);
    enb_noise_emit_full_pass_quads(viewport, rect, src_tex, 1, neg_rgba, (0x80ULL << 32) | 0x62ULL);

    tex0_reg = enb_noise_build_tex0(&desc_noise, 0x30000ULL);
    enb_noise_push_blit_regs(gif, tex0_reg, tex1_reg, (0x80ULL << 32) | 0x62ULL, 0x30000ULL);
    enb_noise_emit_tile_strips(viewport, &full_rect, &uv_rect, ENB_NOISE_OVERLAY_RGBA_WHITE, 0);
}
