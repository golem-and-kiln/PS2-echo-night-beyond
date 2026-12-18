#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/screen_blur_pass_b.h"

static void enb_blur_b_push_ad_qword(EnbGifStreamCursor *gif, u64 lo, u64 hi) {
    void *raw = gif->write_ptr;
    u64 *dst = raw;

    dst[0] = lo;
    dst[1] = hi;
    gif->write_ptr = dst + 2;
}

static void enb_blur_b_emit_cnt_header(EnbGifStreamCursor *gif, s32 ad_qwc, s32 tag_nloop) {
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
    enb_blur_b_push_ad_qword(gif, gif_tag, 0x0EULL);
}

static void enb_blur_b_emit_pass(EnbDrawViewport *viewport, const EnbScreenTexDesc *tex_desc,
                                 s32 x0, s32 y0, s32 x1, s32 y1, s32 n_strips,
                                 u64 frame_reg, u64 tex0_reg, u64 alpha_reg,
                                 f32 uv_off_x, f32 uv_off_y, s32 center_x, s32 center_y,
                                 s32 tex_w_hi, s32 tex_h_hi) {
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    s32 x_cur = x0 & ~0x3F;
    s32 i;

    if (n_strips <= 0) {
        return;
    }

    enb_blur_b_emit_cnt_header(gif, n_strips * 5 + 13, n_strips * 5 + 12);
    enb_blur_b_push_ad_qword(gif, frame_reg, 0x4CULL);
    enb_blur_b_push_ad_qword(gif, tex0_reg, 0x47ULL);
    enb_blur_b_push_ad_qword(gif, 0ULL, 0x42ULL);
    enb_blur_b_push_ad_qword(gif, 0x60ULL, 0x14ULL);
    enb_blur_b_push_ad_qword(gif, alpha_reg, 0x06ULL);
    enb_blur_b_push_ad_qword(gif, (u64)ENB_SCREEN_BLUR_B_RGBA_WHITE, 0x01ULL);
    enb_blur_b_push_ad_qword(gif, ((u64)(u32)n_strips) | (0x508B4000ULL << 32), ENB_SCREEN_BLUR_B_Z_VAL);

    for (i = 0; i < n_strips; i++) {
        s32 next_x = (x_cur + 64) & ~0x3F;
        s32 clamp_x = (next_x < x1) ? next_x : x1;
        s32 u0_fx = (s32)(16.0f * (uv_off_x + (f32)tex_desc->viewport_rect.x0));
        s32 v0_fx = (s32)(16.0f * (uv_off_y + (f32)tex_desc->viewport_rect.y0));
        s32 u1_fx = (s32)(16.0f * (uv_off_x + (f32)tex_desc->viewport_rect.x1));
        s32 v1_fx = (s32)(16.0f * (uv_off_y + (f32)tex_desc->viewport_rect.y1));
        u64 scax = ((u64)(u32)x_cur) | ((u64)(u32)(clamp_x - 1) << 16) |
                   ((u64)(u32)y0 << 32) | ((u64)(u32)(y1 - 1) << 48);
        u64 xy0 = ((u64)(u32)((center_x + x_cur) << 4)) |
                  ((u64)(u32)((center_y + y0) << 4) << 32);
        u64 xy1 = ((u64)(u32)((center_x + clamp_x) << 4)) |
                  ((u64)(u32)((center_y + y1) << 4) << 32);

        (void)tex_w_hi;
        (void)tex_h_hi;
        enb_blur_b_push_ad_qword(gif, scax, 0x40ULL);
        enb_blur_b_push_ad_qword(gif, ((u64)(u32)u0_fx) | ((u64)(u32)v0_fx << 32), 0x03ULL);
        enb_blur_b_push_ad_qword(gif, xy0, 0x05ULL);
        enb_blur_b_push_ad_qword(gif, ((u64)(u32)u1_fx) | ((u64)(u32)v1_fx << 32), 0x03ULL);
        enb_blur_b_push_ad_qword(gif, xy1, 0x05ULL);
        x_cur = clamp_x;
    }
}

void EnbScreenBlur_SubmitStripPass(void *out_res, EnbDrawViewport *viewport,
                                   const EnbScreenTexDesc *tex_desc, s32 alpha,
                                   const EnbRect4i *bounds, s32 param_a, s32 param_b,
                                   f32 offset_x, f32 offset_y, f32 offset_z) {
    s32 vx0 = tex_desc->viewport_rect.x0;
    s32 vy0 = tex_desc->viewport_rect.y0;
    s32 vx1 = tex_desc->viewport_rect.x1;
    s32 vy1 = tex_desc->viewport_rect.y1;
    s32 center_x = 0x800 - ((vx1 - vx0) >> 1);
    s32 center_y = 0x800 - ((vy1 - vy0) >> 1);
    s32 n_strips = (((vx1 + 0x3F) & ~0x3F) - (vx0 & ~0x3F)) >> 6;
    u64 frame_reg = ((tex_desc->tex0 >> 24) & 0x3FULL) | ((u64)(u32)tex_desc->tex0 << 24) | (1ULL << 32);
    u64 tex0_reg = ((u64)(u32)param_b << 4) | 0x3000CULL;
    u64 alpha_reg = ((u64)(u32)param_a << 32) | 0x68ULL;
    EnbScreenTexDesc work_desc;
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *top;
    EnbVec4f *origin;
    EnbVec4f copied_origin;

    (void)out_res;
    (void)alpha;
    (void)bounds;
    (void)offset_z;
    EnbScreenTexDesc_Init(&work_desc, (u32)((tex_desc->tex0 & 0x1FFULL) << 5), (s32)((tex_desc->tex0 >> 24) & 0x3FULL),
                          (((vx1 - vx0) + 0x3F) & ~0x3F), vy1 - vy0,
                          ((tex_desc->tex0 >> 24) & 0x3FULL) | ((u64)(u32)tex_desc->tex0 << 24) | (1ULL << 32));
    work_desc.origin_pos.x = 0.0f;
    work_desc.origin_pos.y = 0.0f;
    work_desc.origin_pos.z = 0.0f;
    work_desc.origin_pos.w = 1.0f;
    EnbDrawViewport_PushRenderTarget(&work_desc, viewport, 0);
    EnbDrawViewport_SetScissorRect(viewport, &tex_desc->viewport_rect);

    enb_blur_b_emit_pass(viewport, tex_desc, vx0, vy0, vx1, vy1, n_strips,
                         frame_reg, tex0_reg, alpha_reg,
                         offset_x, offset_y, center_x, center_y, vx1, vy1);

    enb_blur_b_emit_pass(viewport, tex_desc, vx0, vy0, vx1, vy1, n_strips,
                         frame_reg, tex0_reg, ((u64)(u32)param_a << 32) | 0x68ULL,
                         -offset_x, offset_y, center_x, center_y, vx1, vy1);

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
}
