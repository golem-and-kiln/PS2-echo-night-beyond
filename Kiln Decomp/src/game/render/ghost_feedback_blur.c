#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/gif_stream_ops.h"
#include "render/ghost_feedback_blur.h"

static void enb_blur_begin_direct_ad(EnbGifStreamCursor *cursor, u16 ad_count) {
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

static void enb_blur_push_tex0_state(EnbGifStreamCursor *gif, const EnbScreenTexDesc *tex_desc) {
    u64 zbuf = ((u64)(tex_desc->clut_or_misc & 0x1FFULL)) |
               (((tex_desc->clut_or_misc >> 24) & 0xFULL) << 24);
    u64 flush_reg = 0ULL;
    u64 tmp_reg = 0ULL;

    (void)zbuf;
    enb_blur_begin_direct_ad(gif, 3U);
    EnbScreenFilter_PushTexFlush(gif, EnbGsTexFlushReg_Copy(&tmp_reg, &flush_reg));
    EnbScreenFilter_PushTex1_1(gif, EnbGsTex1Reg_Copy(&tmp_reg, &tex_desc->clut_or_misc));
    EnbScreenFilter_PushTex0_1(gif, EnbGsTex0Reg_Copy(&tmp_reg, &tex_desc->tex0));
}

static void enb_blur_setup_pass_target(EnbDrawViewport *viewport, s32 vram_off, s32 w, s32 h, s32 z_enable) {
    s32 fbp = (vram_off + 0x1FFF) >> 13;
    EnbScreenTexDesc desc;
    EnbScreenTexDesc saved_desc;

    EnbDrawViewport_SetTex0Packet(viewport, viewport->tex_stack_top);
    EnbScreenTexDesc_Init(&desc, (u32)(fbp << 5), 0, w, h, (u64)z_enable << 32);
    desc.origin_pos.x = 0.0f;
    desc.origin_pos.y = 0.0f;
    desc.origin_pos.z = 0.0f;
    desc.origin_pos.w = 1.0f;
    EnbDrawViewport_PushRenderTarget(&desc, viewport, 0);
    (void)saved_desc;
}

static void enb_blur_pop_and_sync(EnbDrawViewport *viewport) {
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *top;
    EnbVec4f *orig;
    EnbVec4f copy_orig;

    EnbDrawViewport_SetTex0Packet(viewport, viewport->tex_stack_top);
    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    top = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, top, 0);
    top = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    orig = EnbScreenTexDesc_GetOriginPtr(top);
    {
        const void *orig_raw = orig;
        EnbVec4_CopyFromVec3(&copy_orig, orig_raw);
    }
    EnbDrawViewport_UpdateProjVec(viewport, &copy_orig);
}

void *EnbGhostBlur_Destroy(EnbGhostBlurState *blur, s16 delete_flag) {
    if (blur != NULL) {
        blur->vtable_mi = gEnbData_Table_261;
        blur->vtable_draw = kEnbDrawBase_Vtable;
        blur->vtable_mi = &kEnbMiBase_Vtable;

        if (delete_flag > 0) {
            if (!gEnbMemoryArena_Initialized) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, blur);
        }
    }
    return blur;
}

EnbGhostBlurState *EnbGhostBlur_Construct(EnbGhostBlurState *blur) {
    blur->vtable_mi = &kEnbMiBase_Vtable;
    blur->vtable_draw = kEnbDrawBase_Vtable;
    blur->vtable_mi = gEnbData_Table_261;
    blur->vtable_draw = gEnbData_Table_262;
    blur->remaining = 0.0f;
    blur->duration = 1.0f;
    blur->start_a = 128;
    blur->start_b = 0;
    blur->target_a = 128;
    blur->target_b = 0;
    blur->cur_a = 128;
    blur->cur_b = 0;
    blur->blur_enable_a = 1U;
    blur->blur_enable_b = 1U;
    return blur;
}

void EnbGhostBlur_Render(EnbGhostFeedbackPass *pass, EnbDrawViewport *viewport) {
    s32 alpha = 0;
    EnbGifStreamCursor *gif = viewport->gif_cursor;
    EnbScreenTexDesc *cur_tex = viewport->tex_stack_top;
    s32 vram_off;
    EnbRect4i dst_rect;
    EnbPoint2i uv0;
    EnbPoint2i uv1;
    u8 rgba[4];
    u64 test_reg = 0x30000ULL;
    u64 alpha_reg = 0x44ULL;
    u64 zbuf_reg = ((u64)(cur_tex->clut_or_misc & 0x1FFULL)) |
                   (((cur_tex->clut_or_misc >> 24) & 0xFULL) << 24) | (1ULL << 32);
    u64 tmp_reg = 0ULL;

    if (pass->duration > 0.0f) {
        f32 t = 1.0f - (pass->elapsed / pass->duration);
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
        alpha = (s32)(ENB_GHOST_BLUR_ALPHA_SCALE * t);
    }

    enb_blur_begin_direct_ad(gif, 3U);
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbGifStream_PushTest2(gif, EnbGsAlphaReg_Copy(&tmp_reg, &alpha_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));

    vram_off = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU) +
               ((s32)EnbGs_CalcColorBufferSize(512U, 448U, 0U) * 2) +
               (s32)EnbGs_CalcColorBufferSize(256U, 224U, 0U);
    enb_blur_setup_pass_target(viewport, vram_off, 256, 224, 1);

    dst_rect.x0 = 0;
    dst_rect.y0 = 0;
    dst_rect.x1 = 256;
    dst_rect.y1 = 224;
    uv0.x = 0;
    uv0.y = 0;
    uv1.x = 513;
    uv1.y = 449;
    rgba[0] = 0x80U;
    rgba[1] = 0x80U;
    rgba[2] = 0x80U;
    rgba[3] = 0x80U;
    EnbScreenQuad_DrawTexturedGridPixels(viewport, &dst_rect, &uv0, &uv1, rgba, 0, 0U, 64, 0);
    enb_blur_pop_and_sync(viewport);

    vram_off += (s32)EnbGs_CalcColorBufferSize(256U, 224U, 0U);
    enb_blur_setup_pass_target(viewport, vram_off, 128, 112, 1);
    dst_rect.x1 = 128;
    dst_rect.y1 = 112;
    uv1.x = 257;
    uv1.y = 225;
    EnbScreenQuad_DrawTexturedGridPixels(viewport, &dst_rect, &uv0, &uv1, rgba, 0, 0U, 64, 0);
    enb_blur_pop_and_sync(viewport);

    vram_off += (s32)EnbGs_CalcColorBufferSize(128U, 112U, 0U);
    enb_blur_setup_pass_target(viewport, vram_off, 64, 56, 1);
    dst_rect.x1 = 64;
    dst_rect.y1 = 56;
    uv1.x = 129;
    uv1.y = 113;
    EnbScreenQuad_DrawTexturedGridPixels(viewport, &dst_rect, &uv0, &uv1, rgba, 0, 0U, 64, 0);
    enb_blur_pop_and_sync(viewport);

    enb_blur_push_tex0_state(viewport->gif_cursor, viewport->tex_stack_top);

    dst_rect.x1 = 512;
    dst_rect.y1 = 448;
    uv1.x = 65;
    uv1.y = 57;
    if (pass->alpha_override != 0) {
        alpha = pass->alpha_override;
    }
    rgba[3] = (u8)(alpha & 0xFF);
    EnbScreenQuad_DrawTexturedGridPixels(viewport, &dst_rect, &uv0, &uv1, rgba, 0, 1U, 64, 448);

    cur_tex = viewport->tex_stack_top;
    gif = viewport->gif_cursor;
    zbuf_reg = ((u64)(cur_tex->clut_or_misc & 0x1FFULL)) | (((cur_tex->clut_or_misc >> 24) & 0xFULL) << 24);
    test_reg = 0x50000ULL;
    enb_blur_begin_direct_ad(gif, 2U);
    EnbGifStream_PushZbuf1Reg(gif, EnbGsZbufReg_Copy(&tmp_reg, &zbuf_reg));
    EnbScreenFilter_PushTest1(gif, EnbGsTestReg_Copy(&tmp_reg, &test_reg));

    if (pass->show_vram_flag != 0U) {
        EnbVramViewer *viewer = gEnbGp_State_76;
        void *vp_raw = viewport;
        EnbRenderContext *rctx = vp_raw;

        EnbVramViewer_Render(viewer, rctx);
    }
}
