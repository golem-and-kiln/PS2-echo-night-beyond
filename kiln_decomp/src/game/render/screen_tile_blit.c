#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/gif_stream_ops.h"
#include "render/screen_tile_blit.h"

static void enb_tile_begin_direct_ad(EnbGifStreamCursor *cursor, u16 ad_count) {
    u64 lo_qword = 0ULL;
    u64 cnt_tag = 0ULL;
    const void *cnt_raw = &cnt_tag;
    void *lo_raw = &lo_qword;
    void *cursor_raw = cursor;
    const u32 *hi_u32 = cnt_raw;
    u32 *lo_u32 = lo_raw;
    EnbPacketCursor *pkt = cursor_raw;

    DmaPacket_WriteRetTag(lo_u32, ad_count);
    DmaPacket_WriteCntTag(&cnt_tag, ad_count);
    GifPacket_PushQuad(pkt, hi_u32, &lo_qword);
    EnbGifStream_PushAdTag(cursor, 1U, (s32)ad_count);
}

static s32 enb_log2_dim(s32 val) {
    s32 shift = 0;
    s32 p = 1;

    while (p < val) {
        p <<= 1;
        shift++;
    }
    return shift;
}

static void enb_push_gif_tag_word(EnbGifStreamCursor *gif, u64 lo, u64 hi) {
    u64 *q = gif->write_ptr;

    gif->write_ptr = q + 2;
    q[0] = lo;
    q[1] = hi;
}

static void enb_push_xy_sub(EnbGifStreamCursor *gif, s32 x_sub, s32 y_sub) {
    void *raw_w = gif->write_ptr;
    u32 *w = raw_w;

    w[0] = (u32)x_sub;
    w[1] = (u32)y_sub;
    w[2] = 0U;
    w[3] = 0U;
    gif->write_ptr += 2;
}

static void enb_emit_downsample_strip8(EnbGifStreamCursor *gif, s32 u0_start, s32 v_row, s32 x0_px, s32 y0_px) {
    s32 u = u0_start;
    s32 x = x0_px << 4;
    s32 y = y0_px << 4;
    s32 i;

    enb_push_gif_tag_word(gif, ENB_TILE_BLIT_SPRITE_PRIM << 32 | 8ULL, ENB_TILE_BLIT_REGS_QUAD);
    for (i = 0; i < 8; i++) {
        enb_push_gif_tag_word(gif, ((u64)(u32)v_row << 32) | (u32)(u + 8), 0ULL);
        enb_push_xy_sub(gif, x, y);
        enb_push_gif_tag_word(gif, ((u64)(u32)(v_row + 32) << 32) | (u32)(u + 16), 0ULL);
        enb_push_xy_sub(gif, x + 0x80, y + 0x20);
        u += 16;
        x += 0x80;
    }
}

static void enb_emit_downsample_strip16(EnbGifStreamCursor *gif, s32 u0_start, s32 v_row, s32 x0_px, s32 y0_px) {
    s32 u = u0_start;
    s32 x = x0_px << 4;
    s32 y = y0_px << 4;
    s32 i;

    enb_push_gif_tag_word(gif, (ENB_TILE_BLIT_SPRITE_PRIM << 32) | 16ULL, ENB_TILE_BLIT_REGS_QUAD);
    for (i = 0; i < 8; i++) {
        s32 u_mid = u + 8;

        enb_push_gif_tag_word(gif, ((u64)(u32)v_row << 32) | (u32)u, 0ULL);
        enb_push_xy_sub(gif, x, y);
        enb_push_gif_tag_word(gif, ((u64)(u32)(v_row + 32) << 32) | (u32)u_mid, 0ULL);
        enb_push_xy_sub(gif, x + 0x40, y + 0x20);

        enb_push_gif_tag_word(gif, ((u64)(u32)v_row << 32) | (u32)u_mid, 0ULL);
        enb_push_xy_sub(gif, x + 0x40, y);
        enb_push_gif_tag_word(gif, ((u64)(u32)(v_row + 32) << 32) | (u32)(u + 16), 0ULL);
        enb_push_xy_sub(gif, x + 0x80, y + 0x20);
        u += 16;
        x += 0x80;
    }
}

void EnbScreenBlit_TileDownsample(void *unused_self, EnbDrawViewport *viewport, const EnbScreenTexDesc *dst_tex) {
    EnbScreenTexDesc *src_tex = viewport->tex_stack_top;
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    const void *src_raw = src_tex;
    const u8 *src_bytes = src_raw;
    const void *dst_raw = dst_tex;
    const u8 *dst_bytes = dst_raw;
    u64 frame_reg = (0xFFFFFFULL << 32) | ((u64)(dst_tex->tex0 & 0x1FFULL)) | (((u64)(dst_bytes[2] & 0x3FU)) << 16);
    u64 zbuf_reg = (1ULL << 32) | ((u64)(dst_tex->clut_or_misc & 0x1FFULL)) | (((dst_tex->clut_or_misc >> 24) & 0xFULL) << 24);
    u64 tex0_reg = (0x2005400EULL << 32) | 0x65300000ULL |
                   ((u64)(((src_tex->tex0 & 0x1FFULL) << 13) + 0xFF) >> 8) |
                   (((u64)(src_bytes[2] & 0x3FU)) << 15);
    u64 tex1_reg = 0ULL;
    u64 flush_reg = 0ULL;
    u64 test_reg = 0x30000ULL;
    u64 rgbaq_reg = (u64)ENB_TILE_BLIT_RGBA_MODULATE;
    u64 tmp_reg = 0ULL;
    s32 y;

    (void)unused_self;
    enb_tile_begin_direct_ad(gif, 6U);
    EnbGifStream_PushFrame1Reg(gif, EnbGsFrameReg_CopyWord(&tmp_reg, &frame_reg));
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
    EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &tex1_reg));
    EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &tex0_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));

    enb_tile_begin_direct_ad(gif, 1U);
    EnbScreenFilter_PushRgbaqReg(gif, EnbGsRgbaqReg_Copy(&tmp_reg, &rgbaq_reg));

    for (y = 0; y < dst_tex->height; y += 32) {
        s32 x;
        s32 u_base = 0;

        for (x = 0; x < dst_tex->width; x += 64) {
            u64 dma_cnt = 0x10000000ULL | ENB_TILE_BLIT_QWC_ROW4;
            u32 vif_direct = 0x50000000U | ENB_TILE_BLIT_QWC_ROW4;
            void *gif_raw = gif;
            EnbPacketCursor *pkt = gif_raw;
            s32 row;

            GifPacket_PushQuad(pkt, &vif_direct, &dma_cnt);
            for (row = 0; row < 4; row++) {
                s32 y_row = y + (row * 8);
                s32 v_base = (y_row + (row * 24)) * 2;
                s32 vx = viewport->gs_offset_x + x;
                s32 vy = viewport->gs_offset_y + y_row;

                enb_emit_downsample_strip8(gif, u_base + 0xC0, v_base, vx, vy);
                enb_emit_downsample_strip16(gif, u_base + 0xC0, v_base + 32, vx, vy + 2);
                enb_emit_downsample_strip8(gif, u_base + 0xC0, v_base + 32, vx, vy + 4);
                enb_emit_downsample_strip16(gif, u_base + 0xC0, v_base + 32, vx, vy + 6);
            }
            u_base += 0x80;
        }
    }

    frame_reg = ((u64)(src_tex->tex0 & 0x1FFULL)) | (((u64)(src_bytes[2] & 0x3FU)) << 16) |
                (((u64)(src_bytes[3] & 0x3FU)) << 24);
    zbuf_reg = ((u64)(src_tex->clut_or_misc & 0x1FFULL)) | (((src_tex->clut_or_misc >> 24) & 0xFULL) << 24);
    test_reg = 0x30000ULL;
    enb_tile_begin_direct_ad(gif, 3U);
    EnbGifStream_PushFrame1Reg(gif, EnbGsFrameReg_CopyWord(&tmp_reg, &frame_reg));
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));
}

void EnbScreenBlit_StripCopy(void *unused_self, EnbDrawViewport *viewport, const EnbScreenTexDesc *dst_tex, s32 clamp_zero_flag) {
    EnbScreenTexDesc *src_tex = viewport->tex_stack_top;
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    const void *src_raw = src_tex;
    const u8 *src_bytes = src_raw;
    const void *dst_raw = dst_tex;
    const u8 *dst_bytes = dst_raw;
    u64 frame_reg = ((u64)(dst_tex->tex0 & 0x1FFULL)) | (((u64)(dst_bytes[2] & 0x3FU)) << 16);
    u64 zbuf_reg = (1ULL << 32) | ((u64)(dst_tex->clut_or_misc & 0x1FFULL)) |
                   (((dst_tex->clut_or_misc >> 24) & 0xFULL) << 24) |
                   ((clamp_zero_flag == 0) ? (0x3FFFULL << 32) : 0ULL);
    s32 tw = enb_log2_dim(src_tex->width);
    s32 th = enb_log2_dim(src_tex->height * 2);
    u64 tex0_reg = ((u64)(((src_tex->tex0 & 0x1FFULL) << 13) + 0xFF) >> 8) |
                   (((u64)(src_bytes[2] & 0x3FU)) << 14) | 0x200000ULL |
                   ((u64)tw << 26) | ((u64)th << 30) | (0x0CULL << 32);
    u64 tex1_reg = 0ULL;
    u64 texa_reg = (0x80ULL << 32);
    u64 flush_reg = 0ULL;
    u64 test_reg = 0x30000ULL;
    u64 alpha_reg = 0x32000000ULL | (1ULL << 32);
    u64 clamp_reg = 0ULL;
    u64 tmp_reg = 0ULL;
    EnbRect4i sc_rect;
    EnbRect4i restore_rect;
    s32 y;
    s32 total_h = dst_tex->height * 2;

    (void)unused_self;
    enb_tile_begin_direct_ad(gif, 8U);
    EnbGifStream_PushFrame1Reg(gif, EnbGsFrameReg_CopyWord(&tmp_reg, &frame_reg));
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
    EnbGifStream_PushTexaReg(gif, EnbWord64_Copy(&tmp_reg, &texa_reg));
    EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &tex1_reg));
    EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &tex0_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));

    enb_tile_begin_direct_ad(gif, 1U);
    EnbScreenFilter_PushClamp1(gif, EnbGsClampReg_Copy(&tmp_reg, &clamp_reg));

    sc_rect.x0 = 0;
    sc_rect.y0 = 0;
    sc_rect.x1 = dst_tex->width;
    sc_rect.y1 = total_h;
    EnbDrawViewport_SetScissorRect(viewport, &sc_rect);

    for (y = 0; y < total_h; y += 64) {
        s32 x;

        for (x = 0; x < dst_tex->width; x += 16) {
            EnbGifTag tag;
            EnbRgbaByteColor col;
            void *gif_raw;
            EnbQuadStreamWriter *qwriter;
            EnbQuadWriterCursor *twriter;
            void *tag_raw = &tag;
            const EnbQuadWordBlock *tag_quad = tag_raw;
            u32 rgba_word = ENB_TILE_BLIT_RGBA_MODULATE;
            u32 unused_out;

            gif = viewport->gif_cursor;
            gif_raw = gif;
            qwriter = gif_raw;
            twriter = gif_raw;

            enb_tile_begin_direct_ad(gif, 5U);
            EnbGifTag_Pack5RegPrim(&tag, 1U, 1, 0x156, 0x01U, 0x03U, 0x05U, 0x03U, 0x05U);
            EnbGifStream_PushQuadword(qwriter, tag_quad);
            col.red = 0x80U;
            col.green = 0x80U;
            col.blue = 0x80U;
            col.alpha = 0x80U;
            (void)EnbWordValue_Assign(&unused_out, &rgba_word);
            EnbQuadStreamWriter_PushRgba(qwriter, &col);
            EnbGifStream_PushQuadPair32(gif, EnbGs_PixelToSubpixel(x + 8), EnbGs_PixelToSubpixel(y));
            EnbQuadWriter_PushTriple(twriter, (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_x + x),
                                     (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_y + y), ENB_TILE_BLIT_Z_MAX);
            EnbGifStream_PushQuadPair32(gif, EnbGs_PixelToSubpixel(x + 16), EnbGs_PixelToSubpixel(y + 64));
            EnbQuadWriter_PushTriple(twriter, (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_x + x + 16),
                                     (u32)EnbGs_PixelToSubpixel(viewport->gs_offset_y + y + 64), ENB_TILE_BLIT_Z_MAX);
        }
    }

    gif = viewport->gif_cursor;
    frame_reg = ((u64)(src_tex->tex0 & 0x1FFULL)) | (((u64)(src_bytes[2] & 0x3FU)) << 16);
    zbuf_reg = ((u64)(src_tex->clut_or_misc & 0x1FFULL)) | (((src_tex->clut_or_misc >> 24) & 0xFULL) << 24);
    test_reg = 0x30000ULL;
    enb_tile_begin_direct_ad(gif, 3U);
    EnbGifStream_PushFrame1Reg(gif, EnbGsFrameReg_CopyWord(&tmp_reg, &frame_reg));
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));

    restore_rect = viewport->tex_stack_top->viewport_rect;
    EnbDrawViewport_SetScissorRect(viewport, &restore_rect);
}
