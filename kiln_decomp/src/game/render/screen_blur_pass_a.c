#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/screen_blur_pass_a.h"

static void enb_blur_a_push_ad_qword(EnbGifStreamCursor *gif, u64 lo, u64 hi) {
    void *raw = gif->write_ptr;
    u64 *dst = raw;

    dst[0] = lo;
    dst[1] = hi;
    gif->write_ptr = dst + 2;
}

static void enb_blur_a_emit_cnt_header(EnbGifStreamCursor *gif, s32 ad_qwc, s32 tag_nloop) {
    void *wp_raw = gif->write_ptr;
    u32 *pkt = wp_raw;
    void *next_raw;
    u64 gif_tag = ((u64)(u32)(tag_nloop & 0xFFFF)) | (1ULL << 15) | (1ULL << 58) | (0xEULL << 60);

    pkt[0] = (u32)(ad_qwc & 0xFFFF);
    pkt[1] = 0U;
    pkt[2] = 0U;
    pkt[3] = 0x10000000U | (u32)(ad_qwc & 0xFFFF);
    next_raw = pkt + 4;
    gif->write_ptr = next_raw;
    enb_blur_a_push_ad_qword(gif, gif_tag, 0x0EULL);
}

static void enb_blur_a_emit_strip_quads(EnbDrawViewport *viewport, const EnbScreenTexDesc *tex_desc,
                                        s32 x_start, s32 x_end, s32 pass_idx,
                                        u64 frame_reg, u64 tex0_reg, u64 alpha_reg,
                                        s32 y_sub0, s32 y_sub1, s32 x_sub0, s32 x_sub1) {
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    s32 n_strips = (((x_end + 0x3F) & ~0x3F) - (x_start & ~0x3F)) >> 6;
    s32 y0 = tex_desc->viewport_rect.y0;
    s32 y1 = tex_desc->viewport_rect.y1;
    s32 x_cur = x_start;
    s32 i;
    u64 prim_tag = ((u64)(u32)(n_strips * 3 + 5)) | (1ULL << 15) | (1ULL << 58) | (0xEULL << 60);
    u64 sprite_tag = ((u64)(u32)(n_strips * 3)) | (0x0156ULL << 47) | (1ULL << 15) |
                     (0x55EULL << 58) * 0ULL;

    (void)sprite_tag;
    if (n_strips <= 0) {
        return;
    }

    enb_blur_a_emit_cnt_header(gif, n_strips * 3 + 6, n_strips * 3 + 5);
    enb_blur_a_push_ad_qword(gif, frame_reg, 0x4CULL);
    enb_blur_a_push_ad_qword(gif, tex0_reg, 0x47ULL);
    enb_blur_a_push_ad_qword(gif, 0x300340008000ULL, 0x42ULL);
    enb_blur_a_push_ad_qword(gif, alpha_reg, 0x42ULL);
    enb_blur_a_push_ad_qword(gif, (u64)ENB_SCREEN_BLUR_A_RGBA_WHITE, 0x01ULL);
    (void)prim_tag;
    enb_blur_a_push_ad_qword(gif, ((u64)(u32)n_strips) | (1ULL << 15) | (0x156ULL << 47) | (3ULL << 58), 0x55EULL);

    for (i = 0; i < n_strips; i++) {
        s32 next_x = (x_cur + 64) & ~0x3F;
        s32 clamp_x = (next_x < x_end) ? next_x : x_end;
        u64 scax = ((u64)(u32)x_cur) | ((u64)(u32)(clamp_x - 1) << 16) |
                   ((u64)(u32)y0 << 32) | ((u64)(u32)(y1 - 1) << 48);
        u64 uv0 = ((u64)(u32)EnbGs_PixelToSubpixel(x_cur) << 32) | (u64)(u32)y_sub0;
        u64 uv1 = ((u64)(u32)EnbGs_PixelToSubpixel(clamp_x) << 32) | (u64)(u32)y_sub1;

        enb_blur_a_push_ad_qword(gif, scax, 0x40ULL);
        if (pass_idx == 0) {
            enb_blur_a_push_ad_qword(gif, uv0, 0x05ULL);
            enb_blur_a_push_ad_qword(gif, ((u64)(u32)x_sub0 << 32) | (u64)(u32)y_sub0, 0x05ULL);
            enb_blur_a_push_ad_qword(gif, uv1, 0x05ULL);
            enb_blur_a_push_ad_qword(gif, ((u64)(u32)x_sub1 << 32) | (u64)(u32)y_sub1, 0x05ULL);
        } else {
            enb_blur_a_push_ad_qword(gif, uv0, 0x05ULL);
            enb_blur_a_push_ad_qword(gif, ((u64)(u32)x_sub0 << 32) | (u64)(u32)y_sub0, 0x05ULL);
            enb_blur_a_push_ad_qword(gif, uv1, 0x05ULL);
            enb_blur_a_push_ad_qword(gif, ((u64)(u32)x_sub1 << 32) | (u64)(u32)y_sub1, 0x05ULL);
        }
        x_cur = clamp_x;
    }
}

void EnbScreenBlur_SubmitQuadPass(void *out_res, EnbDrawViewport *viewport,
                                  const EnbScreenTexDesc *tex_desc, u8 alpha,
                                  s32 unused_mode, u8 enable_a, u8 enable_b) {
    s32 x0 = tex_desc->viewport_rect.x0;
    s32 y0 = tex_desc->viewport_rect.y0;
    s32 x1 = tex_desc->viewport_rect.x1;
    s32 y1 = tex_desc->viewport_rect.y1;
    s32 x_start = x0 & ~0x3F;
    s32 x_end = (x1 + 0x3F) & ~0x3F;
    u64 frame_base = (u64)(tex_desc->clear_rgba & 0xFFFFFFFFULL);
    u64 frame_reg;
    u64 tex0_reg;
    u64 zbuf_reg;
    u64 alpha_reg = ((u64)alpha << 32) | 0x44ULL;
    s32 x0_sub = EnbGs_PixelToSubpixel(x0 + 0x760);
    s32 y0_sub = EnbGs_PixelToSubpixel(y0 + 0x790);
    s32 x1_sub = EnbGs_PixelToSubpixel(x1 + 0x760);
    s32 y1_sub = EnbGs_PixelToSubpixel(y1 + 0x790);
    s32 pass;

    (void)out_res;
    (void)unused_mode;
    EnbDrawViewport_SetScissorRect(viewport, &tex_desc->viewport_rect);

    for (pass = 0; pass < 2; pass++) {
        if ((pass == 0 && enable_a == 0U) || (pass == 1 && enable_b == 0U)) {
            continue;
        }

        frame_reg = ((u64)(u32)x0 << 4) | 0x0AULL |
                    ((u64)(u32)(x1 - 1) << 14) |
                    ((u64)(u32)y0 << 24) |
                    ((u64)(u32)(y1 - 1) << 34) |
                    frame_base;
        tex0_reg = tex_desc->tex0 | ((u64)(u32)x_start << 16) | ((u64)(u32)(x_end - 1) << 32);
        zbuf_reg = ((u64)(((tex_desc->tex0 >> 24) & 0x3FULL) & 0x1FFULL)) | (1ULL << 32);
        (void)zbuf_reg;

        enb_blur_a_emit_strip_quads(viewport, tex_desc, x_start, x_end, pass,
                                    frame_reg, tex0_reg, alpha_reg,
                                    y0_sub, y1_sub, x0_sub, x1_sub);
    }

    EnbDrawViewport_SetScissorRect(viewport, &viewport->tex_stack_top->viewport_rect);
}
