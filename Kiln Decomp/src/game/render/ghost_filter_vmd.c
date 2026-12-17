#include "render/ghost_filter_vmd.h"

#include "boot/memory_arena_core.h"
#include "game_protos.h"
#include "globals.h"
#include "render/ghost_draw_hook.h"

static inline void PushGsAdPair(void *cursor_raw, const u64 *val_ptr, u64 reg_addr) {
    EnbGifStreamCursor *cursor = (EnbGifStreamCursor *)cursor_raw;
    u64 reg_val = *val_ptr;
    u64 *slot = cursor->write_ptr;
    slot[0] = reg_val;
    slot[1] = reg_addr;
    cursor->write_ptr = slot + 2;
}

static s32 CeilLog2(s32 val) {
    s32 pow2 = 0;
    s32 cur = 1;
    while (cur < val) {
        cur <<= 1;
        pow2++;
    }
    return pow2;
}

static void EmitBlurFullscreenQuadPass(void *render_ctx_raw, const EnbRect4i *scissor_rect, s32 x_offset) {
    EnbDrawViewport *vp = (EnbDrawViewport *)render_ctx_raw;
    EnbGifStreamCursor *cursor;
    u32 dma_ret = 0;
    u64 dma_cnt = 0;
    EnbGifTag gif_tag;
    u32 color_word = 0x80808080U;
    u32 out_rgba = 0;
    s32 u0, v0, x0, y0, u1, v1, x1, y1;

    cursor = EnbRenderContext_GetGifCursor((EnbRenderContext *)render_ctx_raw);
    DmaPacket_WriteRetTag(&dma_ret, 6U);
    DmaPacket_WriteCntTag(&dma_cnt, 6U);
    GifPacket_PushQuad((EnbPacketCursor *)cursor, &dma_ret, &dma_cnt);

    EnbGifTag_Pack5RegPrim(&gif_tag, 1U, 1, 0x156, 1U, 3U, 5U, 3U, 5U);
    EnbGifStream_PushQuadword((EnbQuadStreamWriter *)cursor, (const EnbQuadWordBlock *)(const void *)&gif_tag);
    EnbWordValue_Assign(&out_rgba, &color_word);
    EnbQuadStreamWriter_PushRgba((EnbQuadStreamWriter *)cursor, (const EnbRgbaByteColor *)(const void *)&out_rgba);

    u0 = EnbGs_PixelToSubpixel(0);
    v0 = EnbGs_PixelToSubpixel(0);
    EnbGifStream_PushQuadPair32(cursor, u0, v0);
    x0 = EnbGs_PixelToSubpixel(vp->gs_offset_x + EnbRect4i_GetX0(scissor_rect));
    y0 = EnbGs_PixelToSubpixel(vp->gs_offset_y + EnbRect4i_GetY0(scissor_rect));
    EnbQuadWriter_PushTriple((EnbQuadWriterCursor *)cursor, (u32)x0, (u32)y0, 0x7FFF0U);

    u1 = EnbGs_PixelToSubpixel(0x200);
    v1 = EnbGs_PixelToSubpixel(0x1C0);
    EnbGifStream_PushQuadPair32(cursor, u1, v1);
    x1 = EnbGs_PixelToSubpixel(vp->gs_offset_x + EnbRect4i_GetX1(scissor_rect));
    y1 = EnbGs_PixelToSubpixel(vp->gs_offset_y + EnbRect4i_GetY1(scissor_rect));
    EnbQuadWriter_PushTriple((EnbQuadWriterCursor *)cursor, (u32)x1, (u32)y1, 0x7FFF0U);
    (void)x_offset;
}

/* 0x00250DC0 */
void *EnbGhostVmdFilter_Destroy(void *filter_raw, s16 delete_flag) {
    EnbGhostVmdFilterObj *filter = (EnbGhostVmdFilterObj *)filter_raw;
    if (filter == NULL) {
        return NULL;
    }

    filter->vtable = kEnbGhostVmdFilter_Vtable;
    if (filter->state.sub != NULL) {
        filter->state.sub->vtable->cleanup(filter->state.sub);
    }
    filter->vtable = kEnbGhostSubNodeA_Vtable;
    filter->vtable = kEnbDrawBase_Vtable;
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(filter);
    }
    return filter_raw;
}

/* 0x00250E60 */
void EnbGhostVmdFilter_EmitFullscreenBlurPass(void *filter_raw, void *render_ctx_raw, const void *tex_desc_raw) {
    EnbDrawViewport *vp = (EnbDrawViewport *)render_ctx_raw;
    const EnbScreenTexDesc *tex_desc = vp->tex_stack_top;
    EnbGifStreamCursor *cursor = vp->gif_cursor;
    s32 w = tex_desc->width;
    s32 h = tex_desc->height;
    s32 tw = CeilLog2(h * 2);
    s32 th = CeilLog2(w);
    u64 fbw = (u64)(((s32)((tex_desc->tex0 & 0x1FFULL) << 13)) / 256);
    u64 gs_frame1, gs_zbuf1, gs_texflush, gs_texa, gs_tex1, gs_tex0, gs_test1, gs_alpha1, gs_clamp1;
    u32 dma_ret = 0;
    u64 dma_cnt = 0;
    u64 copy_buf;
    EnbRect4i saved_scissor;
    EnbRect4i pass_scissor;
    s32 y;
    (void)filter_raw;
    (void)tex_desc_raw;

    gs_alpha1 = (tex_desc->tex0 & 0x1FFULL) | (((tex_desc->tex0 >> 16) & 0x3FULL) << 16) |
                (0x3FFFULL << 32) | 0x2000000ULL;
    gs_test1 = 0x32000000ULL | (1ULL << 32) | (tex_desc->clut_or_misc & 0x1FFULL);
    gs_tex0 = 0x80ULL << 32;
    gs_tex1 = 0ULL;
    gs_texa = 0x30000ULL;
    gs_texflush = 0ULL;
    gs_zbuf1 = 0ULL;
    gs_frame1 = (fbw & 0xFFFFFFFFULL) | (((tex_desc->tex0 >> 16) & 0x3FULL) << 14) | 0x200000ULL |
                ((u64)th << 26) | ((u64)tw << 30) | (0xCULL << 32);

    DmaPacket_WriteRetTag(&dma_ret, 9U);
    DmaPacket_WriteCntTag(&dma_cnt, 9U);
    GifPacket_PushQuad((EnbPacketCursor *)cursor, &dma_ret, &dma_cnt);
    EnbGifStream_PushAdTag(cursor, 1U, 8);

    EnbGhostVmdFilter_PushGsFrame1(cursor, EnbGsFrameReg_CopyWord(&copy_buf, &gs_frame1));
    EnbGhostVmdFilter_PushGsZbuf2(cursor, EnbGsZbufReg_Copy(&copy_buf, &gs_zbuf1));
    EnbGhostVmdFilter_PushGsTexFlush(cursor, EnbGsTexFlushReg_Copy(&copy_buf, &gs_texflush));
    EnbGhostVmdFilter_PushGsTexA(cursor, EnbWord64_Copy(&copy_buf, &gs_texa));
    EnbGhostVmdFilter_PushGsTex1_1(cursor, EnbGsTex1Reg_Copy(&copy_buf, &gs_tex1));
    EnbGhostVmdFilter_PushGsTex0_1(cursor, EnbGsTex0Reg_Copy(&copy_buf, &gs_tex0));
    EnbGhostDrawHook_PushGsTest1(cursor, EnbGsTestReg_Copy(&copy_buf, &gs_test1));
    EnbGhostDrawHook_PushGsAlpha1(cursor, EnbGsAlphaReg_Copy(&copy_buf, &gs_alpha1));

    gs_clamp1 = 0ULL;
    DmaPacket_WriteRetTag(&dma_ret, 2U);
    DmaPacket_WriteCntTag(&dma_cnt, 2U);
    GifPacket_PushQuad((EnbPacketCursor *)cursor, &dma_ret, &dma_cnt);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGhostVmdFilter_PushGsClamp1(cursor, EnbGsClampReg_Copy(&copy_buf, &gs_clamp1));

    saved_scissor = vp->tex_stack_top->viewport_rect;
    pass_scissor.x0 = 0;
    pass_scissor.y0 = 0;
    pass_scissor.x1 = w;
    pass_scissor.y1 = h * 2;
    EnbDrawViewport_SetScissorRect(vp, &pass_scissor);

    for (y = 0; y < (h * 2); y += 0x40) {
        s32 x;
        for (x = 0; x < w; x += 0x10) {
            EnbRect4i strip_rect;
            EnbGifStreamCursor *strip_cursor;
            EnbGifTag strip_tag;
            u32 color_word = 0x80808080U;
            u32 out_rgba = 0;
            s32 u0, v0, x0, y0, u1, v1, x1, y1;

            strip_rect.x0 = x + 8;
            strip_rect.y0 = y;
            strip_rect.x1 = x + 0x10;
            strip_rect.y1 = y + 0x40;

            strip_cursor = EnbRenderContext_GetGifCursor((EnbRenderContext *)render_ctx_raw);
            DmaPacket_WriteRetTag(&dma_ret, 6U);
            DmaPacket_WriteCntTag(&dma_cnt, 6U);
            GifPacket_PushQuad((EnbPacketCursor *)strip_cursor, &dma_ret, &dma_cnt);

            EnbGifTag_Pack5RegPrim(&strip_tag, 1U, 1, 0x116, 1U, 3U, 5U, 3U, 5U);
            EnbGifStream_PushQuadword((EnbQuadStreamWriter *)strip_cursor,
                                      (const EnbQuadWordBlock *)(const void *)&strip_tag);
            EnbWordValue_Assign(&out_rgba, &color_word);
            EnbQuadStreamWriter_PushRgba((EnbQuadStreamWriter *)strip_cursor,
                                         (const EnbRgbaByteColor *)(const void *)&out_rgba);

            u0 = EnbGs_PixelToSubpixel(x);
            v0 = EnbGs_PixelToSubpixel(y);
            EnbGifStream_PushQuadPair32(strip_cursor, u0, v0);
            x0 = EnbGs_PixelToSubpixel(vp->gs_offset_x + EnbRect4i_GetX0(&strip_rect));
            y0 = EnbGs_PixelToSubpixel(vp->gs_offset_y + EnbRect4i_GetY0(&strip_rect));
            EnbQuadWriter_PushTriple((EnbQuadWriterCursor *)strip_cursor, (u32)x0, (u32)y0, 0x7FFFU);

            u1 = EnbGs_PixelToSubpixel(x + 9);
            v1 = EnbGs_PixelToSubpixel(y + 0x41);
            EnbGifStream_PushQuadPair32(strip_cursor, u1, v1);
            x1 = EnbGs_PixelToSubpixel(vp->gs_offset_x + EnbRect4i_GetX1(&strip_rect));
            y1 = EnbGs_PixelToSubpixel(vp->gs_offset_y + EnbRect4i_GetY1(&strip_rect));
            EnbQuadWriter_PushTriple((EnbQuadWriterCursor *)strip_cursor, (u32)x1, (u32)y1, 0x7FFFU);
        }
    }

    {
        u64 end_frame1 = (tex_desc->tex0 & 0x1FFULL) | (((tex_desc->tex0 >> 16) & 0x3FULL) << 16);
        u64 end_zbuf1 = 0x3A000000ULL | (tex_desc->clut_or_misc & 0x1FFULL);
        u64 end_test1 = 0x50000ULL;

        DmaPacket_WriteRetTag(&dma_ret, 4U);
        DmaPacket_WriteCntTag(&dma_cnt, 4U);
        GifPacket_PushQuad((EnbPacketCursor *)cursor, &dma_ret, &dma_cnt);
        EnbGifStream_PushAdTag(cursor, 1U, 3);
        EnbGhostVmdFilter_PushGsFrame1(cursor, EnbGsFrameReg_CopyWord(&copy_buf, &end_frame1));
        EnbGhostVmdFilter_PushGsZbuf2(cursor, EnbGsZbufReg_Copy(&copy_buf, &end_zbuf1));
        EnbGhostDrawHook_PushGsTest1(cursor, EnbGsTestReg_Copy(&copy_buf, &end_test1));
    }

    EnbDrawViewport_SetScissorRect(vp, &saved_scissor);
}

/* 0x00251520 */
void EnbGhostVmdFilter_PushGsClamp1(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x08ULL);
}

/* 0x00251550 */
void EnbGhostVmdFilter_PushGsTex0_1(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x06ULL);
}

/* 0x00251580 */
void EnbGhostVmdFilter_PushGsTex1_1(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x14ULL);
}

/* 0x002515B0 */
void EnbGhostVmdFilter_PushGsTexA(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x3BULL);
}

/* 0x002515E0 */
void EnbGhostVmdFilter_PushGsTexFlush(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x3FULL);
}

/* 0x00251610 */
void EnbGhostVmdFilter_PushGsZbuf2(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x4EULL);
}

/* 0x00251640 */
void EnbGhostVmdFilter_PushGsFrame1(void *cursor_raw, const u64 *val_ptr) {
    PushGsAdPair(cursor_raw, val_ptr, 0x4CULL);
}

/* 0x00251670 */
void EnbGhostVmdFilter_Draw(void *filter_raw, void *render_ctx_raw) {
    EnbGhostVmdFilterObj *filter = (EnbGhostVmdFilterObj *)filter_raw;
    EnbDrawViewport *vp = (EnbDrawViewport *)render_ctx_raw;
    EnbScreenTexDesc **stack_top = &vp->tex_stack_top;
    EnbGifStreamCursor *cursor = vp->gif_cursor;
    u32 dma_ret = 0;
    u64 dma_cnt = 0;
    u64 gs_tex0_init = 1ULL;
    u64 gs_frame2_init = 1ULL;
    u64 copy_buf;
    EnbScreenTexDesc popped_desc;
    EnbVec4f proj_vec;

    DmaPacket_WriteRetTag(&dma_ret, 3U);
    DmaPacket_WriteCntTag(&dma_cnt, 3U);
    GifPacket_PushQuad((EnbPacketCursor *)cursor, &dma_ret, &dma_cnt);
    EnbGifStream_PushAdTag(cursor, 1U, 2);
    EnbGhostDrawHook_PushGsFrame2(cursor, EnbGhostDrawHook_CopyWord64B(&copy_buf, &gs_frame2_init));
    EnbGhostVmdFilter_PushGsClamp1(cursor, EnbGhostDrawHook_CopyWord64A(&copy_buf, &gs_tex0_init));

    EnbGsTex_PushUploadPacket(cursor, 0x3800, 1, 0, 0, 0, 0x10, 0x10, gEnbBss_Buffer_749, 0x400);

    if (gEnbBss_Buffer_748 == 0) {
        EnbScreenTexDesc_PopCopy(&popped_desc, stack_top);
        EnbDrawViewport_PushRenderTargetSwapped(vp, EnbScreenTexDescPtr_Deref(stack_top), 0);
        EnbVec4_CopyFromVec3(&proj_vec,
                             (const EnbVec3f *)EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(stack_top)));
        EnbDrawViewport_UpdateProjVec(vp, &proj_vec);
        return;
    }

    EnbGhostVmdFilter_EmitFullscreenBlurPass(filter, render_ctx_raw, *stack_top);

    EnbScreenTexDesc_PopCopy(&popped_desc, stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(vp, EnbScreenTexDescPtr_Deref(stack_top), 0);
    EnbVec4_CopyFromVec3(&proj_vec,
                         (const EnbVec3f *)EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(stack_top)));
    EnbDrawViewport_UpdateProjVec(vp, &proj_vec);

    {
        const EnbScreenTexDesc *tex_desc = *stack_top;
        s32 base_alpha = *(const s32 *)kEnbRoData_Table_1217 / 2;
        f32 scale = filter->state.blur_scale / 100.0f;
        s32 alpha_val = (s32)((f32)base_alpha + scale * (f32)(base_alpha - 0x1E));
        s32 tw = CeilLog2(*(const s32 *)kEnbRoData_Table_1214);
        s32 th = CeilLog2(*(const s32 *)kEnbRoData_Table_1213);
        u64 fbw = (u64)(((s32)((*(const u16 *)kEnbRoData_Table_1215 & 0x1FFU) << 13)) / 256);
        u64 gs_alpha1 = (tex_desc->tex0 & 0x1FFULL) | (((tex_desc->tex0 >> 16) & 0x3FULL) << 16) |
                        (((tex_desc->tex0 >> 24) & 0x3FULL) << 24) | (0xFF000000ULL << 32);
        u64 gs_test1 = 0x1ULL | (tex_desc->clut_or_misc & 0x1FFULL) |
                       (((tex_desc->clut_or_misc >> 24) & 0xFULL) << 24);
        u64 gs_tex0 = 0ULL;
        u64 gs_tex1 = 0ULL;
        u64 gs_texa = 0x3000FULL;
        u64 gs_texflush = 0x64ULL | ((u64)(u32)alpha_val << 32);
        u64 gs_zbuf1 = (fbw & 0xFFFFFFFFULL) | ((u64)(u32)gEnbBss_Buffer_741 << 14) | 0x1B00000ULL |
                       ((u64)th << 26) | ((u64)tw << 30) | (0x20070004ULL << 32);
        EnbGifStreamCursor *out_cursor = vp->gif_cursor;

        DmaPacket_WriteRetTag(&dma_ret, 8U);
        DmaPacket_WriteCntTag(&dma_cnt, 8U);
        GifPacket_PushQuad((EnbPacketCursor *)out_cursor, &dma_ret, &dma_cnt);
        EnbGifStream_PushAdTag(out_cursor, 1U, 7);

        EnbGhostVmdFilter_PushGsFrame1(out_cursor, EnbGsFrameReg_CopyWord(&copy_buf, &gs_zbuf1));
        EnbGhostVmdFilter_PushGsZbuf2(out_cursor, EnbGsZbufReg_Copy(&copy_buf, &gs_tex1));
        EnbGhostVmdFilter_PushGsTexFlush(out_cursor, EnbGsTexFlushReg_Copy(&copy_buf, &gs_tex0));
        EnbGhostVmdFilter_PushGsTex1_1(out_cursor, EnbGsTex1Reg_Copy(&copy_buf, &gs_texa));
        EnbGhostVmdFilter_PushGsTex0_1(out_cursor, EnbGsTex0Reg_Copy(&copy_buf, &gs_texflush));
        EnbGhostDrawHook_PushGsTest1(out_cursor, EnbGsTestReg_Copy(&copy_buf, &gs_test1));
        EnbGhostDrawHook_PushGsAlpha1(out_cursor, EnbGsAlphaReg_Copy(&copy_buf, &gs_alpha1));

        if (*(const s32 *)kEnbRoData_Table_1218 != 0) {
            EnbRect4i quad_rect;
            quad_rect.x0 = 0;
            quad_rect.y0 = 0;
            quad_rect.x1 = 0x200;
            quad_rect.y1 = 0x1C0;
            if ((alpha_val - 0x10) > 0) {
                u64 gs_pass_alpha = 0x64ULL | ((u64)(u32)(alpha_val - 0x10) << 32);
                DmaPacket_WriteRetTag(&dma_ret, 2U);
                DmaPacket_WriteCntTag(&dma_cnt, 2U);
                GifPacket_PushQuad((EnbPacketCursor *)out_cursor, &dma_ret, &dma_cnt);
                EnbGifStream_PushAdTag(out_cursor, 1U, 1);
                EnbGhostDrawHook_PushGsAlpha1(out_cursor, EnbGsAlphaReg_Copy(&copy_buf, &gs_pass_alpha));
                quad_rect.x0 = *(const s32 *)kEnbRoData_Table_1220;
                EmitBlurFullscreenQuadPass(render_ctx_raw, &quad_rect, quad_rect.x0);
                quad_rect.x0 = -(*(const s32 *)kEnbRoData_Table_1220);
                EmitBlurFullscreenQuadPass(render_ctx_raw, &quad_rect, quad_rect.x0);
            }
        }

        {
            u64 end_frame1 = (tex_desc->tex0 & 0x1FFULL) | (((tex_desc->tex0 >> 16) & 0x3FULL) << 16) |
                             (((tex_desc->tex0 >> 24) & 0x3FULL) << 24);
            u64 end_zbuf1 = (tex_desc->clut_or_misc & 0x1FFULL) | (((tex_desc->clut_or_misc >> 24) & 0xFULL) << 24);
            u64 end_test1 = 0x50000ULL;

            DmaPacket_WriteRetTag(&dma_ret, 4U);
            DmaPacket_WriteCntTag(&dma_cnt, 4U);
            GifPacket_PushQuad((EnbPacketCursor *)out_cursor, &dma_ret, &dma_cnt);
            EnbGifStream_PushAdTag(out_cursor, 1U, 3);
            EnbGhostVmdFilter_PushGsFrame1(out_cursor, EnbGsFrameReg_CopyWord(&copy_buf, &end_frame1));
            EnbGhostVmdFilter_PushGsZbuf2(out_cursor, EnbGsZbufReg_Copy(&copy_buf, &end_zbuf1));
            EnbGhostDrawHook_PushGsTest1(out_cursor, EnbGsTestReg_Copy(&copy_buf, &end_test1));
        }
    }

    if (*(const s32 *)gEnbBss_Buffer_745 != 0) {
        EnbVramViewer_Render((EnbVramViewer *)gEnbGp_State_76, (EnbRenderContext *)render_ctx_raw);
    }
}
