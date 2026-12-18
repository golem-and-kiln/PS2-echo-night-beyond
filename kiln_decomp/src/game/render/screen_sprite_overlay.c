#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/screen_sprite_overlay.h"

static void enb_sprite_overlay_push_ad_qword(EnbGifStreamCursor *gif, u64 lo, u64 hi) {
    void *raw = gif->write_ptr;
    u64 *dst = raw;

    dst[0] = lo;
    dst[1] = hi;
    gif->write_ptr = dst + 2;
}

static void enb_sprite_overlay_emit_cnt(EnbGifStreamCursor *gif, s32 ad_qwc, s32 tag_nloop) {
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
    enb_sprite_overlay_push_ad_qword(gif, gif_tag, 0x0EULL);
}

static s32 enb_sprite_overlay_log2(s32 val) {
    s32 shift = 0;
    s32 p = 1;

    while (p < val) {
        p <<= 1;
        shift++;
    }
    return shift;
}

void EnbFilter_RenderOverlayPass01(void *param_a, EnbDrawViewport *viewport, void *bounds_raw,
                                   const EnbRect4i *view_rect, u8 mono_flag, u64 color_reg) {
    const EnbRect4i *bounds = bounds_raw;
    EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    s32 tw = enb_sprite_overlay_log2(cur_tex->width);
    s32 th = enb_sprite_overlay_log2(cur_tex->height);
    u32 depth_sz = EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    u32 color_sz = EnbGs_CalcColorBufferSize(512U, 448U, 0U);
    s32 fbp = ((s32)(depth_sz + (color_sz * 2)) + 0x1FFF) >> 13;
    s32 tbw = (((s32)(cur_tex->tex0 & 0x1FFU) << 13) + 0xFF) >> 8;
    EnbStripOverlayDesc desc;

    desc.tex0_low = (u32)(cur_tex->tex0 & 0x1FFU);
    desc.tex_psm = (u32)((cur_tex->tex0 >> 24) & 0x3FULL);
    desc.mode = 10;
    desc.test_reg = 0x31003ULL;
    desc.tex1_reg = 0x60ULL;
    desc.tex0_reg = ((u64)(u32)tbw << 14) | ((u64)(u32)tw << 26) | ((u64)(u32)th << 30) |
                    0x24000000ULL | (2ULL << 32) | 0x14000ULL | (u64)desc.tex_psm;
    desc.alpha_reg = (mono_flag == 2U) ? 0x10000000AULL : 0ULL;
    desc.frame_reg = (u64)(u32)fbp;
    desc.mono_flag = 0U;
    desc.color_word = ENB_SPRITE_OVERLAY_RGBA_WHITE;
    desc.color_reg = color_reg;
    desc.z_val = ENB_SPRITE_OVERLAY_Z_MAX;
    desc.tex_rect = *bounds;
    desc.uv_rect = *view_rect;
    desc.dst_rect.x0 = 0;
    desc.dst_rect.y0 = 0;
    desc.dst_rect.x1 = 320;
    desc.dst_rect.y1 = 224;
    EnbScreenQuad_DrawStripOverlay(param_a, viewport, &desc);
}

void EnbScreenQuad_DrawStripOverlay(void *param_a, void *viewport_raw,
                                    const void *desc_raw) {
    EnbDrawViewport *viewport = viewport_raw;
    const EnbStripOverlayDesc *desc = desc_raw;
    EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    EnbRect4i scissor = cur_tex->viewport_rect;
    s32 dst_x0 = desc->dst_rect.x0;
    s32 dst_y0 = desc->dst_rect.y0;
    s32 dst_x1 = desc->dst_rect.x1;
    s32 dst_y1 = desc->dst_rect.y1;
    s32 center_x = 0x800 - ((dst_x1 - dst_x0) >> 1) - dst_x0;
    s32 center_y = 0x800 - ((dst_y1 - dst_y0) >> 1) - dst_y0;
    s32 n_strips = (((dst_x1 + 0x3F) & ~0x3F) - (dst_x0 & ~0x3F)) >> 6;
    s32 x_cur = dst_x0 & ~0x3F;
    s32 i;
    u64 xy_start;

    (void)param_a;
    if (desc->mode == 10 && desc->mono_flag == 1U) {
        enb_sprite_overlay_emit_cnt(gif, 3, 2);
        enb_sprite_overlay_push_ad_qword(gif, 1ULL, 0x45ULL);
        enb_sprite_overlay_push_ad_qword(gif, desc->frame_reg, 0x44ULL);
    } else {
        enb_sprite_overlay_emit_cnt(gif, 2, 1);
        enb_sprite_overlay_push_ad_qword(gif, 0ULL, 0x45ULL);
    }

    enb_sprite_overlay_emit_cnt(gif, 10, 9);
    enb_sprite_overlay_push_ad_qword(gif, desc->color_reg, 0x4CULL);
    enb_sprite_overlay_push_ad_qword(gif, desc->tex0_reg, 0x47ULL);
    enb_sprite_overlay_push_ad_qword(gif, 0ULL, 0x3FULL);
    enb_sprite_overlay_push_ad_qword(gif, desc->tex1_reg, 0x14ULL);
    enb_sprite_overlay_push_ad_qword(gif, desc->test_reg, 0x06ULL);
    enb_sprite_overlay_push_ad_qword(gif, ((u64)(u32)desc->uv_rect.x0 << 4) | 0x0AULL |
                                          ((u64)(u32)(desc->uv_rect.x1 - 1) << 14) |
                                          ((u64)(u32)desc->uv_rect.y0 << 24) |
                                          ((u64)(u32)(desc->uv_rect.y1 - 1) << 34), 0x08ULL);
    enb_sprite_overlay_push_ad_qword(gif, desc->alpha_reg, 0x42ULL);

    xy_start = ((u64)(u32)((center_x + dst_x0) << 4)) |
               ((u64)(u32)((center_y + dst_y0) << 4) << 32);
    enb_sprite_overlay_push_ad_qword(gif, xy_start, 0x18ULL);

    if (n_strips > 0) {
        enb_sprite_overlay_emit_cnt(gif, n_strips * 5 + 1, n_strips * 5);
        for (i = 0; i < n_strips; i++) {
            s32 next_x = (x_cur + 64) & ~0x3F;
            s32 clamp_x = (next_x < dst_x1) ? next_x : dst_x1;
            u64 scax = ((u64)(u32)x_cur) | ((u64)(u32)(clamp_x - 1) << 16) |
                       ((u64)(u32)dst_y0 << 32) | ((u64)(u32)(dst_y1 - 1) << 48);
            s32 u0 = (s32)(16.0f * (f32)desc->tex_rect.x0);
            s32 v0 = (s32)(16.0f * (f32)desc->tex_rect.y0);
            s32 u1 = (s32)(16.0f * (f32)desc->tex_rect.x1);
            s32 v1 = (s32)(16.0f * (f32)desc->tex_rect.y1);

            enb_sprite_overlay_push_ad_qword(gif, scax, 0x40ULL);
            enb_sprite_overlay_push_ad_qword(gif, ((u64)(u32)u0) | ((u64)(u32)v0 << 32), 0x03ULL);
            enb_sprite_overlay_push_ad_qword(gif, ((u64)(u32)((center_x + x_cur) << 4)) |
                                                  ((u64)(u32)((center_y + dst_y0) << 4) << 32), 0x05ULL);
            enb_sprite_overlay_push_ad_qword(gif, ((u64)(u32)u1) | ((u64)(u32)v1 << 32), 0x03ULL);
            enb_sprite_overlay_push_ad_qword(gif, ((u64)(u32)((center_x + clamp_x) << 4)) |
                                                  ((u64)(u32)((center_y + dst_y1) << 4) << 32), 0x05ULL);
            x_cur = clamp_x;
        }
    }

    (void)scissor;
    EnbDrawViewport_SetScissorRect(viewport, &cur_tex->viewport_rect);
}
