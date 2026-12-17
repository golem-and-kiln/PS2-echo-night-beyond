#include "render/gs_print_batch.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static EnbGsPrintBatchState *EnbGsPrint_BindActiveBatch(void) {
    EnbGsPrintFontBank *bank = (EnbGsPrintFontBank *)gEnbBss_Buffer_500;
    EnbGsPrintBatchState *batch = &bank->batch;

    gEnbBss_Buffer_499 = batch;
    return batch;
}

static void EnbGsPrint_WaitDmaAndGifIdle(void) {
    while ((EE_D2_CHCR & 0x100U) != 0U || (EE_GIF_STAT & 0xC00U) != 0U) {
    }
}

static void EnbGsPrint_UploadImageSync(
    s32 tbp,
    s32 tbw,
    s32 psm,
    s32 x,
    s32 y,
    s32 w,
    s32 h,
    const void *pixel_data
) {
    u32 load_img_pkt[24];

    sceGsSetDefLoadImage(load_img_pkt, tbp, tbw, psm, x, y, w, h);
    FlushCache(0);
    sceGsExecLoadImage(load_img_pkt, pixel_data);
    EnbGsPrint_WaitDmaAndGifIdle();
}

static void EnbGsPrint_PatchBatchTagEnd(EnbGsPrintBatchState *batch) {
    u32 *tag = (u32 *)(uptr)batch->last_tag_ptr;
    u32 tag_id_bits = ((batch->mode_flags & 1U) != 0U) ? 0x70000000U : 0x60000000U;

    tag[0] = (tag[0] & ~0x70000000U) | tag_id_bits;
    tag[1] = 0U;
}

static u8 *EnbGsPrint_BeginDmaGifEntry(EnbGsPrintBatchState *batch, s32 qwc) {
    u8 *cur = (u8 *)(uptr)batch->dma_cur_ptr;
    EnbGsPrintDmaTag *tag = (EnbGsPrintDmaTag *)cur;

    batch->last_tag_ptr = (u32)(uptr)cur;
    tag->tag_lo = ((u32)qwc & 0xFFFFU) | 0x20000000U;
    tag->next_addr = (u32)(uptr)(cur + ((qwc + 1) << 4));
    tag->pad_qword = 0ULL;
    cur += sizeof(EnbGsPrintDmaTag);

    if ((batch->mode_flags & 1U) == 0U) {
        EnbGsPrintVifDirect *vif = (EnbGsPrintVifDirect *)cur;

        vif->nop_words[0] = 0U;
        vif->nop_words[1] = 0U;
        vif->nop_words[2] = 0U;
        vif->direct_cmd = 0x51000000U | ((u32)qwc & 0xFFFFU);
        cur += sizeof(EnbGsPrintVifDirect);
    }
    return cur;
}

static s32 EnbGsPrint_ReserveQwc(EnbGsPrintBatchState *batch, s32 qwc) {
    u32 used_bytes = batch->dma_cur_ptr - batch->dma_start_ptr;
    u32 free_bytes = (u32)batch->buf_qwc_cap - used_bytes;

    if (free_bytes < (u32)(qwc + 1)) {
        if ((batch->mode_flags & 1U) == 0U || ((batch->mode_flags >> 1) & 1U) == 0U) {
            return -1;
        }
        EnbGsPrint_PatchBatchTagEnd(batch);
        EnbGsPrint_FlushDmaChain();
    }
    return 0;
}

static u64 EnbGsPrint_BuildGifTagLo(
    u64 prev_lo,
    u32 nloop,
    u32 eop,
    u32 pre,
    u32 prim,
    u32 flg,
    u32 nreg
) {
    u64 lo = prev_lo;

    lo = (lo & ~0x7FFFULL) | ((u64)nloop & 0x7FFFULL);
    lo = (lo & ~(1ULL << 15)) | (((u64)eop & 1ULL) << 15);
    lo = (lo & ~(1ULL << 46)) | (((u64)pre & 1ULL) << 46);
    lo = (lo & ~(0x7FFULL << 47)) | (((u64)prim & 0x7FFULL) << 47);
    lo = (lo & ~(0x3ULL << 58)) | (((u64)flg & 0x3ULL) << 58);
    lo = (lo & ~(0xFULL << 60)) | (((u64)nreg & 0xFULL) << 60);
    return lo;
}

static void EnbGsPrint_EmitSpriteQuadCore(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4,
    f32 slant_x,
    s32 clipped_quad
) {
    EnbGsPrintFontBank *bank = (EnbGsPrintFontBank *)gEnbBss_Buffer_500;
    const EnbGsPrintTim2Header *tex = (const EnbGsPrintTim2Header *)(uptr)bank->tex_slots[tex_slot];
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();
    s32 qwc = (clipped_quad != 0) ? 8 : 6;
    u8 *pkt;
    EnbGsPrintGifPair *clamp_gif;
    EnbGsPrintGifPair *sprite_gif;
    EnbGsPrintRgbaQ *rgbaq;
    u8 *vtx_cursor;
    u32 ctx_sel;
    u64 regs_hi;

    if ((batch->mode_flags & 1U) == 0U) {
        qwc++;
    }
    if (EnbGsPrint_ReserveQwc(batch, qwc) < 0) {
        return;
    }

    pkt = EnbGsPrint_BeginDmaGifEntry(batch, qwc);
    ctx_sel = ((u32)batch->mode_flags >> 1) & 1U;

    clamp_gif = (EnbGsPrintGifPair *)pkt;
    clamp_gif[0].lo = EnbGsPrint_BuildGifTagLo(
        clamp_gif[0].lo, 1U, 1U, 1U, (clipped_quad != 0) ? 0x05CU : 0x05EU, 0U, 1U
    );
    clamp_gif[0].hi = 0x0EULL;
    clamp_gif[1].lo = tex->clamp_val;
    clamp_gif[1].hi = (ctx_sel != 0U) ? 0x15ULL : 0x14ULL;

    sprite_gif = &clamp_gif[2];
    regs_hi = (clipped_quad != 0) ? 0x0000005252525210ULL : 0x0000000000525210ULL;
    regs_hi |= (ctx_sel != 0U) ? 7ULL : 6ULL;
    sprite_gif[0].lo = EnbGsPrint_BuildGifTagLo(
        sprite_gif[0].lo, 1U, 1U, 0U, 0U, 1U, (clipped_quad != 0) ? 10U : 6U
    );
    sprite_gif[0].hi = regs_hi;
    sprite_gif[1].lo = tex->tex0_val;

    rgbaq = (EnbGsPrintRgbaQ *)&sprite_gif[1].hi;
    rgbaq->rgba = *color_rgba;
    rgbaq->q = 1.0f;

    vtx_cursor = (u8 *)(rgbaq + 1);
    if (clipped_quad != 0) {
        EnbGsPrintUvF32 *uv = (EnbGsPrintUvF32 *)vtx_cursor;
        uv->u = uv_rect4[0];
        uv->v = uv_rect4[1];
        vtx_cursor = (u8 *)EnbGsPrint_WriteScreenVertex(uv + 1, pos_rect4[0] + slant_x, pos_rect4[1], 16777216.0f);

        uv = (EnbGsPrintUvF32 *)vtx_cursor;
        uv->u = uv_rect4[2];
        uv->v = uv_rect4[1];
        vtx_cursor = (u8 *)EnbGsPrint_WriteScreenVertex(uv + 1, pos_rect4[2] + slant_x, pos_rect4[1], 16777216.0f);

        uv = (EnbGsPrintUvF32 *)vtx_cursor;
        uv->u = uv_rect4[0];
        uv->v = uv_rect4[3];
        vtx_cursor = (u8 *)EnbGsPrint_WriteScreenVertex(uv + 1, pos_rect4[0], pos_rect4[3], 16777216.0f);

        uv = (EnbGsPrintUvF32 *)vtx_cursor;
        uv->u = uv_rect4[2];
        uv->v = uv_rect4[3];
        vtx_cursor = (u8 *)EnbGsPrint_WriteScreenVertex(uv + 1, pos_rect4[2], pos_rect4[3], 16777216.0f);
    } else {
        EnbGsPrintUvF32 *uv = (EnbGsPrintUvF32 *)vtx_cursor;
        uv->u = uv_rect4[0];
        uv->v = uv_rect4[1];
        vtx_cursor = (u8 *)EnbGsPrint_WriteScreenVertex(uv + 1, pos_rect4[0], pos_rect4[1], 16777216.0f);

        uv = (EnbGsPrintUvF32 *)vtx_cursor;
        uv->u = uv_rect4[2];
        uv->v = uv_rect4[3];
        vtx_cursor = (u8 *)EnbGsPrint_WriteScreenVertex(uv + 1, pos_rect4[2], pos_rect4[3], 16777216.0f);
    }

    batch->dma_cur_ptr = (u32)(uptr)vtx_cursor;
    batch->frame_prim_count++;
    batch->batch_prim_count++;
}

/* 0x002086B0 */
void EnbGsPrint_SetActiveDrawView(void *view_ctx) {
    gEnbBss_Buffer_501 = view_ctx;
}

/* 0x002086C0 */
void EnbGsPrint_SetActiveTexBank(void *bank_ptr) {
    gEnbBss_Buffer_500 = bank_ptr;
}

/* 0x002086D0 */
void EnbGsPrint_EmitClippedSpriteQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4,
    f32 slant_x
) {
    EnbGsPrint_EmitSpriteQuadCore(tex_slot, pos_rect4, color_rgba, uv_rect4, slant_x, 1);
}

/* 0x00208C50 */
void EnbGsPrint_EmitOpaqueSpriteQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4
) {
    EnbGsPrint_EmitSpriteQuadCore(tex_slot, pos_rect4, color_rgba, uv_rect4, 0.0f, 0);
}

/* 0x00209150 */
void EnbGsPrint_UploadTim2Slot(const void *tim2_slot, u64 *out_tex0, u64 *out_clamp) {
    const EnbGsPrintTim2Header *hdr = (const EnbGsPrintTim2Header *)tim2_slot;
    const u8 *base_bytes = (const u8 *)tim2_slot;
    u64 tex0 = hdr->tex0_val;
    s32 tbp0 = (s32)(tex0 & 0x3FFFULL);
    s32 tbw = (s32)((tex0 >> 14) & 0x3FULL);
    s32 psm = (s32)((tex0 >> 20) & 0x3FULL);
    s32 width = 1 << ((s32)((tex0 >> 26) & 0x0FULL));
    s32 height = 1 << ((s32)((tex0 >> 30) & 0x0FULL));
    s32 bpp_factor;
    s32 cbp;
    s32 cpsm;

    EnbGsPrint_WaitDmaAndGifIdle();

    if (psm == 0x13 || psm == 0x1B) {
        bpp_factor = 2;
    } else if (psm == 0x14 || psm == 0x2C || psm == 0x24) {
        bpp_factor = 1;
    } else {
        bpp_factor = 8;
    }

    if (bpp_factor * width * height < 0x80000) {
        EnbGsPrint_UploadImageSync(tbp0, tbw, psm, 0, 0, width, height, base_bytes + 0x20);
    } else {
        s32 half_h = height >> 1;
        s32 half_bytes = (bpp_factor * width * height) >> 2;

        EnbGsPrint_UploadImageSync(tbp0, tbw, psm, 0, 0, width, half_h, base_bytes + 0x20);
        EnbGsPrint_UploadImageSync(
            tbp0, tbw, psm, 0, half_h, width, half_h, base_bytes + half_bytes + 0x20
        );
    }

    cbp = (s32)((tex0 >> 37) & 0x3FFFULL);
    cpsm = (s32)((tex0 >> 51) & 0x0FULL);
    if (psm == 0x13 || psm == 0x1B) {
        EnbGsPrint_UploadImageSync(
            cbp, 1, cpsm, 0, 0, 16, 16, base_bytes + hdr->clut_offset + 0x20
        );
    } else if (psm == 0x14 || psm == 0x2C || psm == 0x24) {
        EnbGsPrint_UploadImageSync(
            cbp, 1, cpsm, 0, 0, 8, 2, base_bytes + hdr->clut_offset + 0x20
        );
    }

    if (out_tex0 != NULL) {
        *out_tex0 = hdr->tex0_val;
    }
    if (out_clamp != NULL) {
        *out_clamp = hdr->clamp_val;
    }
}

/* 0x00209780 */
void EnbGsPrint_FlushDmaChain(void) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();

    EnbGsPrint_WaitDmaAndGifIdle();
    EE_D2_QWC = 0U;
    EE_D2_MADR = 0U;
    EE_D2_TADR = batch->dma_start_ptr;
    FlushCache(0);
    EE_D2_CHCR = 0x145U;
    EnbGsPrint_WaitDmaAndGifIdle();

    batch = EnbGsPrint_BindActiveBatch();
    batch->dma_cur_ptr = batch->dma_start_ptr;
    batch->last_tag_ptr = batch->dma_cur_ptr;
    batch->batch_prim_count = 0U;
}

/* 0x00209870 */
void EnbGsPrint_EmitInitStateTag(void) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();
    s32 qwc;
    u8 *pkt;
    EnbGsPrintGifPair *gif;
    u32 ctx_sel;

    if (batch->dma_start_ptr == 0U) {
        return;
    }

    qwc = ((batch->mode_flags & 1U) == 0U) ? 6 : 5;
    pkt = EnbGsPrint_BeginDmaGifEntry(batch, qwc);
    ctx_sel = ((u32)batch->mode_flags >> 1) & 1U;

    gif = (EnbGsPrintGifPair *)pkt;
    gif[0].lo = EnbGsPrint_BuildGifTagLo(gif[0].lo, 4U, 1U, 0U, 0U, 0U, 1U);
    gif[0].hi = 0x0EULL;
    gif[1].lo = 0ULL;
    gif[1].hi = 0x3FULL;
    gif[2].lo = 0ULL;
    gif[2].hi = (ctx_sel != 0U) ? 0x09ULL : 0x08ULL;
    gif[3].lo = 0x00031001ULL;
    gif[3].hi = (ctx_sel != 0U) ? 0x48ULL : 0x47ULL;
    gif[4].lo = 0x44ULL;
    gif[4].hi = (ctx_sel != 0U) ? 0x43ULL : 0x42ULL;

    batch->dma_cur_ptr = (u32)(uptr)&gif[5];
}

/* 0x00209B00 */
void *EnbGsPrint_WriteScreenVertex(void *out_vtx, f32 x, f32 y, f32 z) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();
    const EnbGsPrintViewCtx *view = (const EnbGsPrintViewCtx *)gEnbBss_Buffer_501;
    EnbGsPrintScreenVtx *vtx = (EnbGsPrintScreenVtx *)out_vtx;
    f32 w;
    f32 h;
    f32 off_x;
    f32 off_y;
    f32 screen_x;
    f32 screen_y;

    if (view != NULL) {
        w = view->width_120;
        h = view->height_124;
        off_x = view->offset_x_164;
        off_y = view->offset_y_168;
    } else {
        w = 512.0f;
        h = 448.0f;
        off_x = 0.0f;
        off_y = 0.0f;
    }

    screen_x = ((2048.0f - (w / 2.0f)) - off_x) + x;
    screen_y = off_y + ((h / 2.0f) - y);
    vtx->gs_x = (s16)(s32)(16.0f * screen_x);

    if (((batch->mode_flags >> 3) & 1U) == 1U) {
        screen_y = screen_y / 2.0f;
    }
    vtx->gs_y = (s16)(s32)(16.0f * (2048.0f - screen_y));
    vtx->gs_z = (s32)z;
    return vtx + 1;
}

/* 0x00209C10 */
void *EnbOverlayGs_EndBatch(void) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();

    if (batch->batch_nest_depth == 0U) {
        return NULL;
    }
    batch->batch_nest_depth--;
    if ((s16)batch->batch_nest_depth > 0) {
        return NULL;
    }

    EnbGsPrint_PatchBatchTagEnd(batch);
    if ((batch->mode_flags & 1U) == 1U && (s16)batch->batch_prim_count > 0) {
        EnbGsPrint_FlushDmaChain();
    }
    return (void *)(uptr)batch->dma_cur_ptr;
}

/* 0x00209D40 */
void EnbOverlayGs_BeginBatch(void) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();

    if (batch->batch_nest_depth++ != 0U) {
        return;
    }

    batch->batch_head_ptr = batch->saved_head_ptr;
    batch->state_flags_20 = 0U;

    batch = EnbGsPrint_BindActiveBatch();
    batch->dma_cur_ptr = batch->dma_start_ptr;
    batch->last_tag_ptr = batch->dma_cur_ptr;
    batch->batch_prim_count = 0U;
    batch->frame_prim_count = 0U;
    batch->active_tex_slot = 0xFFU;
    EnbGsPrint_EmitInitStateTag();
}

/* 0x00209E30 */
void EnbOverlayFont_EmitGlyph(
    u16 char_code,
    void *pos2,
    void *color_rgba4,
    void *uv_rect4,
    f32 alpha
) {
    EnbGsPrintFontBank *bank = (EnbGsPrintFontBank *)gEnbBss_Buffer_500;
    s32 slot = (s32)char_code;
    const void *tim2_slot = (const void *)(uptr)bank->tex_slots[slot];
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();

    if ((batch->mode_flags & 1U) == 1U) {
        if ((u32)batch->active_tex_slot != (u32)slot) {
            EnbGsPrint_UploadTim2Slot(tim2_slot, NULL, NULL);
        }
        batch->active_tex_slot = (u8)slot;
    }

    if (alpha == 0.0f) {
        EnbGsPrint_EmitOpaqueSpriteQuad(slot, (const f32 *)pos2, (const u32 *)color_rgba4, (const f32 *)uv_rect4);
    } else {
        EnbGsPrint_EmitClippedSpriteQuad(slot, (const f32 *)pos2, (const u32 *)color_rgba4, (const f32 *)uv_rect4, alpha);
    }
}

/* 0x00209F30 */
void EnbGsPrint_ResetPaletteSlot(s32 slot_idx, s32 mode) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();
    u8 bit = (u8)(mode & 1);
    u8 shift = (u8)(slot_idx & 0xFFU);

    if (shift <= 3U) {
        u8 mask = (u8)(1U << shift);
        batch->mode_flags = (u8)((batch->mode_flags & (u8)(~mask)) | (u8)(bit << shift));
    }
}

/* 0x0020A030 */
void EnbOverlayGs_SetFontBuffer(void *dma_start, s32 qwc_bytes) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();

    batch->dma_start_ptr = (u32)(uptr)dma_start;
    batch->buf_qwc_cap = qwc_bytes;
}

/* 0x0020A060 */
u32 EnbGsPrint_CalcDrawListBytes(s32 char_capacity, s32 mode) {
    EnbGsPrintBatchState *batch = EnbGsPrint_BindActiveBatch();
    s32 qwc_per_char = (mode != 0) ? 9 : 7;

    if ((batch->mode_flags & 1U) == 0U) {
        qwc_per_char++;
    }
    return (u32)((qwc_per_char * char_capacity + 6) << 4);
}
