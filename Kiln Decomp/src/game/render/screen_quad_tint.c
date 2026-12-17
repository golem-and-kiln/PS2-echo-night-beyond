#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/gif_stream_ops.h"
#include "render/screen_quad_tint.h"

static void enb_quad_tint_begin_ad(EnbGifStreamCursor *gif, u16 count) {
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

static s32 enb_quad_tint_log2_dim(s32 val) {
    s32 shift = 0;
    s32 p = 1;

    while (p < val) {
        p <<= 1;
        shift++;
    }
    return shift;
}

static void enb_quad_tint_emit_scissor_restore(EnbDrawViewport *viewport) {
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    EnbScreenTexDesc *cur_tex = EnbDrawViewport_GetCurrentTexDesc(viewport);
    const void *vp_src_raw = EnbScreenTexDesc_GetViewportRect(cur_tex);
    const EnbQuadWordBlock *vp_src = vp_src_raw;
    EnbRect4i sc_rect;
    void *sc_raw = &sc_rect;
    EnbQuadWordBlock *sc_dst = sc_raw;
    u64 sc_reg = 0ULL;

    EnbQuadWordBlock_Copy(sc_dst, vp_src);
    EnbGifStream_PushScissor1Packet(gif, EnbGsScissorReg_Pack(&sc_reg,
        EnbRect4i_GetX0(&sc_rect), EnbRect4i_GetX1(&sc_rect) - 1,
        EnbRect4i_GetY0(&sc_rect), EnbRect4i_GetY1(&sc_rect) - 1));
}

void EnbScreenQuad_SubmitFullTint(void *sret_out, void *viewport_raw) {
    EnbDrawViewport *viewport = viewport_raw;
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    EnbScreenTexDesc *top = viewport->tex_stack_top;
    s32 tw = enb_quad_tint_log2_dim(top->width);
    s32 th = enb_quad_tint_log2_dim(top->height);
    s32 tbw = (((s32)(top->tex0 & 0x1FFU) << 13) + 0xFF) >> 8;
    u64 tex0_reg = ((u64)(u32)(top->tex0 & 0x1FFU)) |
                   ((u64)(u32)((top->tex0 >> 24) & 0x3FULL) << 20) |
                   ((u64)(u32)tw << 26) |
                   ((u64)(u32)th << 30) |
                   ((u64)(u32)tbw << 0) |
                   ((u64)(u32)(top->clut_or_misc & 0xFULL) << 24) |
                   (1ULL << 32);
    u64 tex1_reg = 0x60ULL;
    u64 alpha_reg = (0x80ULL << 32) | 0x44ULL;
    u64 test_reg = 0x30000ULL;
    u64 flush_reg = 0ULL;
    u64 tmp_reg = 0ULL;
    const void *vp_raw = EnbDrawViewport_GetCurrentViewportRect(viewport);
    const EnbRect4i *vp_rect = vp_raw;
    s32 x0 = EnbRect4i_GetX0(vp_rect);
    s32 x1 = EnbRect4i_GetX1(vp_rect);
    s32 y0 = EnbRect4i_GetY0(vp_rect);
    s32 y1 = EnbRect4i_GetY1(vp_rect);
    s32 x0_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_x + x0);
    s32 y0_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_y + y0);
    s32 x1_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_x + x1);
    s32 y1_sub = EnbGs_PixelToSubpixel(viewport->gs_offset_y + y1);
    s32 n_strips = (((x1 + 0x3F) & ~0x3F) - (x0 & ~0x3F)) >> 6;
    u64 rgbaq_reg = 0ULL;
    EnbGifTag tag;
    void *gif_raw = gif;
    void *tag_raw = &tag;
    EnbQuadStreamWriter *qwriter = gif_raw;
    EnbQuadWriterCursor *twriter = gif_raw;
    const EnbQuadWordBlock *tag_quad = tag_raw;
    s32 x_cur = x0;

    (void)sret_out;
    enb_quad_tint_begin_ad(gif, 5U);
    EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
    EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &tex1_reg));
    EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &tex0_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));

    EnbGifStream_PushRgbaqPacket(gif, EnbGsRgbaqReg_Pack(&rgbaq_reg, 0x80, 0x80, 0x80, 0x80, 0));

    enb_quad_tint_begin_ad(gif, (u16)(n_strips * 3 + 1));
    EnbGifTag_Pack3RegPrim(&tag, 1U, n_strips, 0x06, 0x0EU, 0x05U, 0x05U);
    EnbGifStream_PushQuadword(qwriter, tag_quad);

    while (x_cur < x1) {
        s32 strip_end = ((x_cur + 64) & ~0x3F) - 1;
        u64 scax = ((u64)(u32)x_cur) | ((u64)(u32)strip_end << 16) |
                   ((u64)(u32)y0 << 32) | ((u64)(u32)(y1 - 1) << 48);

        EnbGifStream_PushRegAd(gif, 0x40, scax);
        EnbQuadWriter_PushTriple(twriter, (u32)x0_sub, (u32)y0_sub, ENB_SCREEN_QUAD_Z_MAX);
        EnbQuadWriter_PushTriple(twriter, (u32)x1_sub, (u32)y1_sub, ENB_SCREEN_QUAD_Z_MAX);
        x_cur = strip_end + 1;
    }

    enb_quad_tint_emit_scissor_restore(viewport);
}

void EnbScreenQuad_SubmitAlphaOverlay(void *sret_out, void *viewport_raw,
                                      const void *tex_desc_raw, s32 alpha_val) {
    s32 diff = alpha_val - 0x80;
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = tex_desc_raw;
    EnbGifStreamCursor *gif;
    EnbScreenTexDesc *top;
    u64 alpha_reg;
    u64 zbuf_reg;
    u64 tex0_reg;
    u64 tex1_reg = 0x60ULL;
    u64 flush_reg = 0ULL;
    u64 test_reg = 0x30000ULL;
    u64 tmp_reg = 0ULL;
    s32 tw;
    s32 th;
    s32 tbw;
    u32 rgba;
    EnbPoint2i uv0;
    EnbPoint2i uv1;
    void *rgba_raw = &rgba;
    const u8 *rgba_bytes = rgba_raw;

    (void)sret_out;
    if (diff == 0) {
        return;
    }

    gif = viewport->gif_cursor;
    top = viewport->tex_stack_top;
    if (diff > 0) {
        alpha_reg = (0x80ULL << 32) | 0x48ULL;
    } else {
        diff = -diff;
        alpha_reg = (0x80ULL << 32) | 0x42ULL;
    }

    zbuf_reg = ((u64)(top->tex0 & 0x1FFULL)) |
               (((u64)(u32)((top->tex0 >> 24) & 0xFULL)) << 24) |
               (1ULL << 32);
    tw = enb_quad_tint_log2_dim(top->width);
    th = enb_quad_tint_log2_dim(top->height);
    tbw = (((s32)(top->tex0 & 0x1FFU) << 13) + 0xFF) >> 8;
    tex0_reg = ((u64)(u32)tbw << 14) | ((u64)(u32)tw << 26) | ((u64)(u32)th << 30);

    enb_quad_tint_begin_ad(gif, 5U);
    EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
    EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &tex1_reg));
    EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &tex0_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));

    rgba = ENB_SCREEN_QUAD_RGBA_ALPHA0 | (((u32)diff & 0xFFU) << 24);
    uv0.x = rect->x0;
    uv0.y = rect->y0;
    uv1.x = rect->x1 + 1;
    uv1.y = rect->y1 + 1;
    EnbScreenQuad_DrawTexturedGridPixels(viewport, rect, &uv0, &uv1, rgba_bytes,
                                         (s32)(rect->y1 - rect->y0), 0U, 1, 0x40);

    enb_quad_tint_begin_ad(gif, 1U);
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
}

void EnbDraw_BlitScreenTex(void *out_res, EnbDrawViewport *viewport,
                           const void *src_rect, const void *dst_rect, s32 enable_flag) {
    const EnbRect4i *rect = dst_rect;
    EnbGifStreamCursor *gif;
    u32 *pkt_tail;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 strips;
    s32 y_cur;
    s32 color_alpha;
    u32 rgba;

    (void)out_res;
    (void)src_rect;
    if (enable_flag == 0) {
        return;
    }

    gif = viewport->gif_cursor;
    x0 = rect->x0;
    y0 = rect->y0;
    x1 = rect->x1;
    y1 = rect->y1;
    strips = (((y1 - y0) + 3) & ~3) >> 2;

    if (strips > 0) {
        void *wp_raw = gif->write_ptr;
        void *next_raw;

        pkt_tail = wp_raw;
        pkt_tail[0] = (u32)(strips * 2 + 5);
        pkt_tail[1] = 0U;
        pkt_tail[2] = 0U;
        pkt_tail[3] = 0x50000000U | (u32)((strips * 2 + 5) & 0xFFFF);
        next_raw = pkt_tail + 4;
        gif->write_ptr = next_raw;

        color_alpha = (enable_flag > 0) ? enable_flag : -enable_flag;
        rgba = ENB_SCREEN_QUAD_RGBA_ALPHA0 | (((u32)color_alpha & 0xFFU) << 24);
        y_cur = 0;

        while (y_cur < strips) {
            s32 y_sub0 = (viewport->gs_offset_y + y0 + y_cur) << 4;
            s32 y_sub1 = (viewport->gs_offset_y + y0 + y_cur + 2) << 4;
            s32 x_sub0 = (viewport->gs_offset_x + x0) << 4;
            s32 x_sub1 = (viewport->gs_offset_x + x1) << 4;
            void *vtx_raw = gif->write_ptr;
            u32 *vtx = vtx_raw;
            void *vtx_next;

            vtx[0] = (u32)x_sub0;
            vtx[1] = (u32)y_sub0;
            vtx[2] = rgba;
            vtx[3] = 0U;
            vtx[4] = (u32)x_sub1;
            vtx[5] = (u32)y_sub1;
            vtx[6] = 0x7FFFU;
            vtx[7] = 0U;
            vtx_next = vtx + 8;
            gif->write_ptr = vtx_next;
            y_cur += 4;
        }
    }
}
