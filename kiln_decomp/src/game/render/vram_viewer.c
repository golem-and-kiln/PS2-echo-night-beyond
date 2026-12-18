/* VRAM debug viewer widget, GS sprite/border rendering, and combo-byte tweaker methods. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "render/vram_viewer.h"

#define ENB_GS_REG_TEXA       0x3BULL
#define ENB_GS_REG_NOP        0x0EULL
#define ENB_GS_REG_ST         2U
#define ENB_GS_REG_XYZ2_ID    5U
#define ENB_GS_REG_RGBAQ_ID   1U
#define ENB_GS_FIXED_Z_MAX    0x7FFF0U
#define ENB_STRIP_WIDTH_PX    64

static void enb_vram_viewer_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(
            &gEnbMemoryArena,
            &EnbMemoryArena_Destroy,
            &gEnbVramViewer_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static s32 enb_vram_pow2_log2(s32 dim) {
    s32 pow2 = 1;
    s32 shift = 0;

    if (dim < 2) {
        return 0;
    }
    while (pow2 < dim) {
        pow2 <<= 1;
        shift++;
    }
    return shift;
}

static void enb_vram_push_qword(EnbGifStreamCursor *cursor, u64 lo, u64 hi) {
    *cursor->write_ptr++ = lo;
    *cursor->write_ptr++ = hi;
}

static void enb_vram_push_dword(EnbGifStreamCursor *cursor, u64 val) {
    *cursor->write_ptr++ = val;
}

static u64 enb_vram_pack_rgbaq_u32(u32 rgba_word) {
    u8 r = (u8)(rgba_word & 0xFFU);
    u8 g = (u8)((rgba_word >> 8) & 0xFFU);
    u8 b = (u8)((rgba_word >> 16) & 0xFFU);
    u8 a = (u8)((rgba_word >> 24) & 0xFFU);
    u64 reg_val = 0ULL;

    EnbGsRgbaqReg_Pack(&reg_val, (s32)r, (s32)g, (s32)b, (s32)a, 0);
    return reg_val;
}

/* 0x00170AD0 */
void *EnbVramViewer_Create(void) {
    EnbVramViewer *viewer;

    enb_vram_viewer_ensure_arena();
    /* 0x4AC bytes on 32-bit PS2; sizeof(EnbVramViewer) guarantees safe capacity on 64-bit host. */
    viewer = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena,
        3U,
        (s32)sizeof(EnbVramViewer),
        kEnbStr_VRAMVIEWER);
    if (viewer != NULL) {
        const void *vt_raw = kEnbVramViewer_Vtable;

        EnbDebugPanel_ConstructFormatted(viewer, kEnbStr_VramViewerTitle);
        viewer->vtable = vt_raw;
        EnbMenu_TexPreview_InitDefaults(viewer);
    }
    EnbMenu_TexPreview_BuildTweaker(viewer);
    return viewer;
}

/* 0x00170B90 */
void EnbVramViewer_Render(EnbVramViewer *viewer, EnbRenderContext *render_ctx) {
    void *raw_ctx = render_ctx;
    const EnbVramRenderCtxView *ctx_view = raw_ctx;
    EnbGifStreamCursor *cursor;
    void *raw_cursor;
    EnbPacketCursor *pkt_cursor;
    EnbQuadWriterCursor *quad_writer;
    EnbQuadStreamWriter *quad_stream;
    s32 tw_log2;
    s32 th_log2;
    s32 tbw;
    s32 effective_tbp;
    u64 tex0_reg;
    EnbRect2i dst_rect;
    EnbRect2i clip_rect;
    const EnbRect2i *vp_rect;
    s32 min_x;
    s32 max_x;
    s32 vp_y0;
    s32 vp_y1;
    s32 strip_count;
    s32 cur_x;
    s32 sx0;
    s32 sx1;
    s32 sy0;
    s32 sy1;
    EnbGifTag tag;
    EnbVec2f uv0;
    EnbVec2f uv1;
    EnbRgbaByteColor tint;
    EnbRgbaByteColor border_col;
    u32 backdrop_rgba = ENB_VRAM_BACKDROP_RGBA;
    u32 border_rgba = 0x80FFFFFFU;
    u32 sprite_rgba;
    u32 dma_ret_words[1];
    u64 dma_cnt_tag;
    u64 rgbaq_reg;
    s32 i;

    if (viewer->visible == 0U) {
        return;
    }

    dst_rect.x = viewer->pos_x;
    dst_rect.y = viewer->pos_y;
    dst_rect.width = viewer->pos_x + viewer->disp_w;
    dst_rect.height = viewer->pos_y + viewer->disp_h;

    tw_log2 = enb_vram_pow2_log2(viewer->tex_w);
    th_log2 = enb_vram_pow2_log2(viewer->tex_h);

    cursor = ctx_view->gif_cursor;
    raw_cursor = cursor;
    pkt_cursor = raw_cursor;
    quad_writer = raw_cursor;
    quad_stream = raw_cursor;

    /* Header DMA CNT packet: 7 qwords (RET=7, CNT=7). */
    DmaPacket_WriteRetTag(dma_ret_words, 7U);
    DmaPacket_WriteCntTag(&dma_cnt_tag, 7U);
    {
        EnbGifQuad *q = pkt_cursor->write_ptr;
        q->lo_qword = dma_cnt_tag;
        q->zero_word = 0U;
        q->hi_word = dma_ret_words[0];
        pkt_cursor->write_ptr = q + 1;
    }

    /* GIF A+D header tag: nloop=6, eop=0, nreg=1, reg0=0x0E (A+D). */
    enb_vram_push_qword(cursor, ((u64)0x10000007U << 32) | 6ULL, ENB_GS_REG_NOP);

    enb_vram_push_dword(cursor, 0ULL);
    enb_vram_push_dword(cursor, ENB_GS_REG_TEXFLUSH);

    tbw = (viewer->tex_w + 63) >> 6;
    enb_vram_push_dword(cursor, 0x60ULL);
    enb_vram_push_dword(cursor, ENB_GS_REG_TEX1_1);

    effective_tbp = viewer->tbp;
    if (viewer->tbp_mode == 1) {
        u16 fbp = ctx_view->fb_regs->slots[ctx_view->active_fb_idx].fbp_word;
        effective_tbp += (s32)((((u32)(fbp & 0x1FFU) << 13) + 255U) >> 8);
    } else if (viewer->tbp_mode == 2) {
        u16 zbp = (ctx_view->active_fb_idx == 0)
            ? ctx_view->fb_regs->zbp_primary
            : ctx_view->fb_regs->zbp_secondary;
        effective_tbp += (s32)((((u32)(zbp & 0x1FFU) << 13) + 255U) >> 8);
    }

    tex0_reg = ((u64)(u32)effective_tbp)
        | (((u64)(s64)tbw) << 14)
        | (((u64)(u32)viewer->psm) << 20)
        | (((u64)(u32)tw_log2) << 26)
        | (((u64)(u32)th_log2) << 30)
        | (((u64)viewer->color_comp) << 34)
        | (((u64)viewer->tex_func) << 35)
        | (((u64)(u32)viewer->cbp) << 37)
        | (((u64)(u32)viewer->cpsm) << 51)
        | (((u64)viewer->clut_mode) << 55)
        | (((u64)viewer->csa) << 56)
        | (((u64)viewer->clut_load_ctrl) << 61);

    enb_vram_push_dword(cursor, tex0_reg);
    enb_vram_push_dword(cursor, ENB_GS_REG_TEX0_1);
    enb_vram_push_dword(cursor, 0x48ULL);
    enb_vram_push_dword(cursor, ENB_GS_REG_ALPHA_1);
    enb_vram_push_dword(cursor, 0x31001ULL);
    enb_vram_push_dword(cursor, ENB_GS_REG_TEST_1);
    enb_vram_push_dword(cursor, 0x400000ULL);
    enb_vram_push_dword(cursor, ENB_GS_REG_TEXA);

    cursor = ctx_view->gif_cursor;
    vp_rect = EnbDrawViewport_GetCurrentViewportRect(render_ctx);
    min_x = *EnbMath_MaxS32Ptr(&vp_rect->x, &dst_rect.x);
    max_x = *EnbMath_MinS32Ptr(&vp_rect->width, &dst_rect.width);
    vp_y0 = EnbRect4i_GetY0(vp_rect);
    vp_y1 = EnbRect4i_GetY1(vp_rect);

    sx0 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_x + dst_rect.x);
    sx1 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_x + dst_rect.width);
    sy0 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_y + dst_rect.y);
    sy1 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_y + dst_rect.height);

    rgbaq_reg = enb_vram_pack_rgbaq_u32(backdrop_rgba);
    EnbGifStream_PushRgbaqPacket(cursor, &rgbaq_reg);

    strip_count = (((max_x + 63) & ~63) - (min_x & ~63)) >> 6;
    {
        u16 qwc = (u16)(strip_count * 3 + 1);
        DmaPacket_WriteRetTag(dma_ret_words, qwc);
        DmaPacket_WriteCntTag(&dma_cnt_tag, (u32)qwc);
        GifPacket_PushQuad(pkt_cursor, dma_ret_words, &dma_cnt_tag);
    }

    EnbGifTag_Pack3RegPrim(
        &tag,
        1U,
        strip_count,
        ((backdrop_rgba >> 24) < 0x80U) ? 0x46 : 0x06,
        (u32)ENB_GS_REG_NOP,
        ENB_GS_REG_XYZ2_ID,
        ENB_GS_REG_XYZ2_ID);
    {
        const void *tag_raw = &tag;
        EnbGifStream_PushQuadword(quad_stream, tag_raw);
    }

    cur_x = min_x;
    for (i = 0; i < strip_count; i++) {
        s32 next_x = ((cur_x + ENB_STRIP_WIDTH_PX) & ~63) - 1;
        u64 sc_val = (((u64)(u32)cur_x) & 0xFFFFULL)
            | ((((u64)(u32)next_x) & 0xFFFFULL) << 16)
            | ((((u64)(u32)vp_y0) & 0xFFFFULL) << 32)
            | ((((u64)(u32)(vp_y1 - 1)) & 0xFFFFULL) << 48);

        EnbGifStream_PushRegAd(cursor, (s32)ENB_GS_REG_SCISSOR_1, sc_val);
        EnbQuadWriter_PushTriple(quad_writer, (u32)sx0, (u32)sy0, ENB_GS_FIXED_Z_MAX);
        EnbQuadWriter_PushTriple(quad_writer, (u32)sx1, (u32)sy1, ENB_GS_FIXED_Z_MAX);
        cur_x = next_x + 1;
    }

    /* Restore viewport scissor and draw textured sprite quad. */
    {
        const EnbRect2i *disp_rect = EnbScreenTexDesc_GetViewportRect(EnbDrawViewport_GetCurrentTexDesc(render_ctx));
        u64 restore_scissor = 0ULL;

        EnbGsScissorReg_Pack(
            &restore_scissor,
            disp_rect->x,
            disp_rect->width - 1,
            disp_rect->y,
            disp_rect->height - 1);
        EnbGifStream_PushScissor1Packet(cursor, &restore_scissor);
    }

    uv0.x = 0.0f;
    uv0.y = 0.0f;
    uv1.x = (f32)viewer->tex_w / (f32)(1 << tw_log2);
    uv1.y = (f32)viewer->tex_h / (f32)(1 << th_log2);

    sprite_rgba = ((u32)viewer->color_r)
        | (((u32)viewer->color_g) << 8)
        | (((u32)viewer->color_b) << 16)
        | (((u32)viewer->color_alpha) << 24);
    tint.red = viewer->color_r;
    tint.green = viewer->color_g;
    tint.blue = viewer->color_b;
    tint.alpha = viewer->color_alpha;

    cursor = EnbRenderContext_GetGifCursor(render_ctx);
    raw_cursor = cursor;
    pkt_cursor = raw_cursor;
    quad_writer = raw_cursor;
    quad_stream = raw_cursor;

    DmaPacket_WriteRetTag(dma_ret_words, 6U);
    DmaPacket_WriteCntTag(&dma_cnt_tag, 6U);
    GifPacket_PushQuad(pkt_cursor, dma_ret_words, &dma_cnt_tag);

    EnbGifTag_Pack5RegPrim(
        &tag,
        1U,
        1,
        ((sprite_rgba >> 24) < 0x80U) ? 0x56 : 0x16,
        ENB_GS_REG_RGBAQ_ID,
        ENB_GS_REG_ST,
        ENB_GS_REG_XYZ2_ID,
        ENB_GS_REG_ST,
        ENB_GS_REG_XYZ2_ID);
    {
        const void *tag_raw = &tag;
        EnbGifStream_PushQuadword(quad_stream, tag_raw);
    }
    EnbQuadStreamWriter_PushRgba(quad_stream, &tint);
    EnbQuadStreamWriter_PushStq(quad_stream, &uv0, 1.0f);
    EnbQuadWriter_PushTriple(
        quad_writer,
        (u32)EnbGs_PixelToSubpixel(ctx_view->gs_offset_x + dst_rect.x),
        (u32)EnbGs_PixelToSubpixel(ctx_view->gs_offset_y + dst_rect.y),
        1U);
    EnbQuadStreamWriter_PushStq(quad_stream, &uv1, 1.0f);
    EnbQuadWriter_PushTriple(
        quad_writer,
        (u32)EnbGs_PixelToSubpixel(ctx_view->gs_offset_x + dst_rect.width),
        (u32)EnbGs_PixelToSubpixel(ctx_view->gs_offset_y + dst_rect.height),
        1U);

    /* Draw 1px white border LINE_STRIP around the viewer box. */
    clip_rect.x = dst_rect.x - 1;
    clip_rect.y = dst_rect.y - 1;
    clip_rect.width = dst_rect.width + 1;
    clip_rect.height = dst_rect.height + 1;

    DmaPacket_WriteRetTag(dma_ret_words, 7U);
    DmaPacket_WriteCntTag(&dma_cnt_tag, 7U);
    GifPacket_PushQuad(pkt_cursor, dma_ret_words, &dma_cnt_tag);

    EnbGifTag_Pack6RegPrim(
        &tag,
        1U,
        1,
        ((border_rgba >> 24) < 0x80U) ? 0x42 : 0x02,
        ENB_GS_REG_RGBAQ_ID,
        ENB_GS_REG_XYZ2_ID,
        ENB_GS_REG_XYZ2_ID,
        ENB_GS_REG_XYZ2_ID,
        ENB_GS_REG_XYZ2_ID,
        ENB_GS_REG_XYZ2_ID);
    {
        const void *tag_raw = &tag;
        EnbGifStream_PushQuadword(quad_stream, tag_raw);
    }

    {
        s32 bx0 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_x + clip_rect.x);
        s32 bx1 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_x + clip_rect.width);
        s32 by0 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_y + clip_rect.y);
        s32 by1 = EnbGs_PixelToSubpixel(ctx_view->gs_offset_y + clip_rect.height);

        border_col.red = 0xFFU;
        border_col.green = 0xFFU;
        border_col.blue = 0xFFU;
        border_col.alpha = 0x80U;
        EnbQuadStreamWriter_PushRgba(quad_stream, &border_col);
        EnbQuadWriter_PushTriple(quad_writer, (u32)bx0, (u32)by0, ENB_GS_FIXED_Z_MAX);
        EnbQuadWriter_PushTriple(quad_writer, (u32)bx1, (u32)by0, ENB_GS_FIXED_Z_MAX);
        EnbQuadWriter_PushTriple(quad_writer, (u32)bx1, (u32)by1, ENB_GS_FIXED_Z_MAX);
        EnbQuadWriter_PushTriple(quad_writer, (u32)bx0, (u32)by1, ENB_GS_FIXED_Z_MAX);
        EnbQuadWriter_PushTriple(quad_writer, (u32)bx0, (u32)by0, ENB_GS_FIXED_Z_MAX);
    }
}

/* 0x00171630 */
void EnbGifTag_Pack6RegPrim(
    EnbGifTag *out,
    u32 eop,
    s32 nloop,
    s32 prim,
    u32 reg0,
    u32 reg1,
    u32 reg2,
    u32 reg3,
    u32 reg4,
    u32 reg5) {
    s32 regs_packed = (s32)(reg0
        | (reg1 << 4)
        | (reg2 << 8)
        | (reg3 << 12)
        | (reg4 << 16)
        | (reg5 << 20));
    u64 lo = (u64)(s64)nloop
        | (((u64)(eop & 0xFFU)) << 15)
        | 0x6000400000000000ULL
        | (((u64)(s64)prim) << 47);

    out->lo = lo;
    out->hi = (u64)(s64)regs_packed;
}

/* 0x001716B0 */
void EnbQuadStreamWriter_PushStq(EnbQuadStreamWriter *writer, const EnbVec2f *uv, f32 q) {
    EnbQuadWordBlock *dst = writer->write_cursor;
    u32 u_bits = EnbBits_F32ToU32(uv->x);
    u32 v_bits = EnbBits_F32ToU32(uv->y);
    u32 q_bits = EnbBits_F32ToU32(q);

    dst->word_0 = u_bits;
    dst->word_1 = v_bits;
    dst->word_2 = q_bits;
    writer->write_cursor = dst + 1;
}

/* 0x00171720 */
void EnbGifTag_Pack5RegPrim(
    EnbGifTag *out,
    u32 eop,
    s32 nloop,
    s32 prim,
    u32 reg0,
    u32 reg1,
    u32 reg2,
    u32 reg3,
    u32 reg4) {
    s32 regs_packed = (s32)(reg0
        | (reg1 << 4)
        | (reg2 << 8)
        | (reg3 << 12)
        | (reg4 << 16));
    u64 lo = (u64)(s64)nloop
        | (((u64)(eop & 0xFFU)) << 15)
        | 0x5000400000000000ULL
        | (((u64)(s64)prim) << 47);

    out->lo = lo;
    out->hi = (u64)(s64)regs_packed;
}

/* 0x00171790 */
EnbGifStreamCursor *EnbRenderContext_GetGifCursor(EnbRenderContext *render_ctx) {
    return render_ctx->gif_cursor;
}

/* 0x001717A0 */
void *EnbVramViewer_Destroy(void *self_raw, s16 delete_flag) {
    EnbVramViewer *viewer = self_raw;

    if (viewer != NULL) {
        const void *vt_panel = &kEnbDebugSubPanel_Vtable;
        const void *vt_folder = &kEnbDebugCommandItemBase_Vtable;
        const void *vt_slot = &kEnbDebugMenuItem_Vtable;
        const void *vt_sub_a = kEnbDebugPanelChildBase_Vtable;

        viewer->vtable = vt_panel;
        viewer->vtable->cleanup(viewer);
        viewer->folder_vtable = vt_sub_a;
        viewer->vtable = vt_folder;
        viewer->vtable = vt_slot;

        if (delete_flag > 0) {
            enb_vram_viewer_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, viewer);
        }
        (void)kEnbVramViewer_Vtable;
        (void)kEnbDebugPanelChildSub_Vtable;
    }
    return viewer;
}

/* 0x001718B0 */
void *EnbTweakerComboByte_Destroy(void *self_raw, s16 delete_flag) {
    EnbTweakerComboByte *widget = self_raw;

    if (widget != NULL) {
        const void *vt_slot = &kEnbDebugMenuItem_Vtable;

        widget->vtable = vt_slot;
        if (delete_flag > 0) {
            enb_vram_viewer_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, widget);
        }
        (void)kEnbTweakerComboU8_Vtable;
        (void)kEnbDebugPanel_ExtVtable;
        (void)&kEnbDebugPanelBase_Vtable;
        (void)&kEnbDebugCommandItemBase_Vtable;
    }
    return widget;
}

/* 0x00171990 */
void EnbTweakerComboByte_FormatValue(EnbTweakerComboByte *widget, char *out_buf, s32 buf_size) {
    s32 idx = widget->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)widget->max_val) {
        s32 opt_idx = *widget->display_val_ptr;
        CRT__snprintf(
            out_buf,
            buf_size - 1,
            widget->fmt_buf,
            widget->options[opt_idx].label);
    } else {
        CRT__strncpy(out_buf, kEnbStr_InvalidTweakerValue, buf_size - 1);
    }
}

/* 0x00171A30 */
s32 EnbTweakerComboByte_StepValue(
    EnbTweakerComboByte *widget,
    s32 delta,
    s32 wrap_flag,
    s32 step_scale) {
    s32 ret = EnbTweakerWidget_StepValue(widget, delta, wrap_flag, step_scale);
    s32 idx = widget->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)widget->max_val) {
        *widget->target_val_ptr = (u8)widget->options[idx].value;
    }
    return ret;
}
