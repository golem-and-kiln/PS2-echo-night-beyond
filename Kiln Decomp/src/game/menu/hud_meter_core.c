#include "menu/hud_meter_core.h"
#include "hw/ee_regs.h"
#include "game_protos.h"
#include "globals.h"
#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbHudFont_DrawString(s32 tex_slot, const f32 *pos_rect4, const u32 *color_rgba, const f32 *uv_rect4, f32 slant_x);
extern void EnbHudRect_Set(void *rect_raw, f32 x, f32 y, f32 w, f32 h);
extern s32 EnbHudFont_VPrintf(void *font_ctx, const char *fmt, void *va_args);

typedef u16 (*EnbHudReadCharFn)(const void **cursor_io);
typedef u16 (*EnbHudPeekCharFn)(const void *cursor_raw);

static void EnbHud_WriteCursorX(f32 x) {
    CRT__memcpy(gEnbBss_Buffer_811, &x, sizeof(x));
}

static f32 EnbHud_ReadCursorX(void) {
    f32 x = 0.0f;
    CRT__memcpy(&x, gEnbBss_Buffer_811, sizeof(x));
    return x;
}

static void EnbHud_WriteClipXY(f32 x, f32 y) {
    f32 pair[2];
    pair[0] = x;
    pair[1] = y;
    CRT__memcpy(gEnbBss_Buffer_836, pair, sizeof(pair));
}

static f32 EnbHud_ReadClipX0(void) {
    f32 x = 0.0f;
    CRT__memcpy(&x, gEnbBss_Buffer_836, sizeof(x));
    return x;
}

static void EnbHud_WriteBssF32(void *dst, f32 val) {
    CRT__memcpy(dst, &val, sizeof(val));
}

static f32 EnbHud_ReadBssF32(const void *src) {
    f32 val = 0.0f;
    CRT__memcpy(&val, src, sizeof(val));
    return val;
}

static EnbHudReadCharFn EnbHud_GetReadCharFn(void) {
    EnbHudReadCharFn fn = NULL;
    sptr addr_val = (sptr)gEnbBss_Buffer_839;
    CRT__memcpy(&fn, &addr_val, sizeof(fn));
    return fn;
}

static EnbHudPeekCharFn EnbHud_GetPeekCharFn(void) {
    EnbHudPeekCharFn fn = NULL;
    sptr addr_val = (sptr)gEnbBss_Buffer_840;
    CRT__memcpy(&fn, &addr_val, sizeof(fn));
    return fn;
}

static void EnbHud_SetCharReaderPair(EnbHudReadCharFn read_fn, EnbHudPeekCharFn peek_fn) {
    gEnbBss_Buffer_839 = (s32)(sptr)read_fn;
    gEnbBss_Buffer_840 = (s32)(sptr)peek_fn;
}

static void EnbHud_SelectCharReaders(const EnbHudFontCtx *ctx) {
    if (ctx->font_desc->is_utf16 == 1U) {
        EnbHud_SetCharReaderPair(EnbHudText_ReadU16, EnbHudText_PeekU16);
    } else {
        EnbHud_SetCharReaderPair(EnbHudText_ReadSjis, EnbHudText_PeekSjis);
    }
}

static void EnbHud_SetupCharMetrics(const EnbHudFontCtx *ctx) {
    s32 h = (s32)ctx->font_desc->glyph_height;

    gEnbBss_Buffer_813 = (f32)h * ctx->line_scale_x;
    gEnbBss_Buffer_815 = gEnbBss_Buffer_813 + ctx->gap_x;
    gEnbBss_Buffer_814 = (f32)h * ctx->line_scale_y;
    gEnbBss_Buffer_816 = gEnbBss_Buffer_814 + ctx->gap_y;
    gEnbBss_Buffer_842 = 0;
    gEnbBss_Buffer_841 = gEnbBss_Buffer_815 + gEnbBss_Buffer_816;
}

static void EnbHud_SetFlagBits(u8 mask, u8 value) {
    gEnbBss_Buffer_835[0] = (u8)((gEnbBss_Buffer_835[0] & (u8)(~mask)) | (value & mask));
}

static void EnbHud_SetCtxAlignBits(EnbHudFontCtx *ctx, u8 mask, u8 value) {
    ctx->align_flags = (u8)((ctx->align_flags & (u8)(~mask)) | (value & mask));
}

static void EnbHud_ApplyColorMask(EnbHudFontCtx *ctx, u32 value, u32 mask, s32 from_saved) {
    u32 inv_mask = ~mask;
    u32 masked_val = value & mask;
    s32 i;

    for (i = 0; i < 4; i++) {
        u32 base_word = (from_saved != 0) ? ctx->base_colors[i] : ctx->active_colors[i];
        ctx->active_colors[i] = (base_word & inv_mask) + masked_val;
    }
}

static s32 EnbHud_ParseHexByte(const void **cursor_io, u8 *out_byte) {
    EnbHudReadCharFn read_fn = EnbHud_GetReadCharFn();
    u32 accum = 0U;
    s32 i;

    for (i = 0; i < 2; i++) {
        u16 ch = read_fn(cursor_io);
        u8 flags = gEnbBss_Buffer_818[ch & 0xFFU];
        if ((flags & 0x10U) != 0U) {
            return -6;
        }
        accum = (accum << 4) | (flags & 0x0FU);
    }

    *out_byte = (u8)accum;
    return 0;
}

static void EnbHud_SkipTagArgs(const void **cursor_io) {
    EnbHudReadCharFn read_fn = EnbHud_GetReadCharFn();

    for (;;) {
        u16 ch = read_fn(cursor_io);
        if (ch == 0U || ch == (u16)']') {
            break;
        }
    }
}

static EnbHudDmaBatchState *EnbHudDma_BindBatch(void) {
    EnbHudFontBank *bank = (EnbHudFontBank *)gEnbGp_State_3;
    EnbHudDmaBatchState *batch = &bank->batch;

    gEnbGp_State_2 = batch;
    return batch;
}

static u64 EnbHudDma_PackGifTagLo(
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

static s32 EnbHudDma_ReserveOrFlush(EnbHudDmaBatchState *batch, u32 needed_bytes) {
    u32 used_bytes = batch->dma_cur_ptr - batch->dma_start_ptr;
    u32 free_bytes = (u32)batch->buf_qwc_cap - used_bytes;

    if (free_bytes < needed_bytes) {
        if ((batch->mode_flags & 1U) == 0U || ((batch->mode_flags >> 1) & 1U) == 0U) {
            return -1;
        }
        {
            u32 *last_tag = (u32 *)(uptr)batch->last_tag_ptr;
            u32 tag_id_bits = ((batch->mode_flags & 1U) != 0U) ? 0x70000000U : 0x60000000U;
            last_tag[0] = (last_tag[0] & 0x8FFFFFFFU) | tag_id_bits;
            last_tag[1] = 0U;
        }
        EnbHudDma_FlushChain();
    }
    return 0;
}

static u8 *EnbHudDma_BeginCntPacket(EnbHudDmaBatchState *batch, u32 qwc, u32 vif_qwc, s32 update_last_tag) {
    u8 *cur = (u8 *)(uptr)batch->dma_cur_ptr;
    EnbHudDmaTag *tag = (EnbHudDmaTag *)cur;

    if (update_last_tag != 0) {
        batch->last_tag_ptr = (u32)(uptr)cur;
    }
    tag->tag_lo = 0x20000000U | (qwc & 0xFFFFU);
    tag->next_addr = (u32)(uptr)(cur + ((qwc + 1U) << 4));
    tag->pad_qword = 0ULL;
    cur += sizeof(EnbHudDmaTag);

    if ((batch->mode_flags & 1U) == 0U) {
        EnbHudVifDirect *vif = (EnbHudVifDirect *)cur;
        vif->nop_words[0] = 0U;
        vif->nop_words[1] = 0U;
        vif->nop_words[2] = 0U;
        vif->direct_cmd = 0x51000000U | (vif_qwc & 0xFFFFU);
        cur += sizeof(EnbHudVifDirect);
    }
    return cur;
}

static EnbHudScreenVtx *EnbHudDma_WriteVertex(
    u8 *cursor,
    f32 u,
    f32 v,
    f32 x,
    f32 y,
    u8 mode_flags
) {
    EnbHudUvF32 *uv = (EnbHudUvF32 *)cursor;
    EnbHudScreenVtx *vtx = (EnbHudScreenVtx *)(uv + 1);
    f32 screen_x = 1728.0f + x;
    f32 screen_y = 224.0f - y;

    uv->u = u;
    uv->v = v;
    if (((mode_flags >> 3) & 1U) == 1U) {
        screen_y /= 2.0f;
    }
    vtx->gs_x = (s16)(s32)(16.0f * screen_x);
    vtx->gs_y = (s16)(s32)(16.0f * (2048.0f - screen_y));
    vtx->gs_z = 0x01000000;
    return vtx + 1;
}

static u8 *EnbHudDma_EmitQuadHeader(
    EnbHudDmaBatchState *batch,
    const EnbHudTim2Desc *tim2,
    u32 qwc_cnt,
    u32 vif_qwc,
    u32 prim_base,
    u32 nreg,
    u64 regs_hi,
    const u32 *color_rgba
) {
    u8 *pkt = EnbHudDma_BeginCntPacket(batch, qwc_cnt, vif_qwc, 1);
    u32 ctx_sel = ((u32)batch->mode_flags >> 1) & 1U;
    EnbHudGifPair *tex1_gif = (EnbHudGifPair *)pkt;
    EnbHudGifPair *sprite_gif = &tex1_gif[2];
    EnbHudRgbaQ *rgbaq;

    tex1_gif[0].lo = EnbHudDma_PackGifTagLo(
        tex1_gif[0].lo, 1U, 1U, 1U, prim_base | (ctx_sel << 9), 0U, 1U
    );
    tex1_gif[0].hi = 0x0EULL;
    tex1_gif[1].lo = tim2->tex1_val;
    tex1_gif[1].hi = (ctx_sel != 0U) ? 0x15ULL : 0x14ULL;

    sprite_gif[0].lo = EnbHudDma_PackGifTagLo(
        sprite_gif[0].lo, 1U, 1U, 0U, 0U, 1U, nreg
    );
    sprite_gif[0].hi = regs_hi | ((ctx_sel != 0U) ? 7ULL : 6ULL);
    sprite_gif[1].lo = tim2->tex0_val;

    rgbaq = (EnbHudRgbaQ *)&sprite_gif[1].hi;
    rgbaq->rgba = *color_rgba;
    rgbaq->q = 1.0f;
    return (u8 *)(rgbaq + 1);
}

/* 0x00260670 */
s32 EnbHudText_Utf8ToUcs2(u16 *out_u16, const void *in_utf8_raw) {
    const u8 *in_utf8 = (const u8 *)in_utf8_raw;
    u32 nibble_lut[16];
    const u8 *src = in_utf8;
    u16 *dst = out_u16;
    u8 ch;

    CRT__memcpy(nibble_lut, kEnbRoData_Table_1382, sizeof(nibble_lut));

    while ((ch = *src) != 0U) {
        u32 cls = nibble_lut[(ch >> 4) & 0x0FU];

        if (cls == 0U) {
            *dst++ = (u16)ch;
            src += 1;
        } else if (cls == 2U) {
            u16 code = (u16)(((u32)(ch & 0x1FU) << 6) + (u32)(src[1] & 0x3FU));
            *dst++ = code;
            src += 2;
        } else if (cls == 3U) {
            u16 code = (u16)((((u32)(ch & 0x0FU) << 12) + ((u32)(src[1] & 0x3FU) << 6)) +
                             (u32)(src[2] & 0x3FU));
            *dst++ = code;
            src += 3;
        } else if (cls == 1U || (s32)cls >= 7) {
            return -2;
        } else {
            return -3;
        }
    }

    *dst = 0U;
    return (s32)((dst - out_u16) + 1) * 2;
}

/* 0x002607D0 */
s32 EnbHudText_Ucs2ToUtf8(void *out_utf8_raw, const u16 *in_u16) {
    u8 *out_utf8 = (u8 *)out_utf8_raw;
    const u16 *src = in_u16;
    u8 *dst = out_utf8;
    u16 ch;

    while ((ch = *src) != 0U) {
        if ((ch & 0xF800U) != 0U) {
            *dst++ = (u8)(((ch >> 12) & 0x0FU) | 0xE0U);
            *dst++ = (u8)(((ch >> 6) & 0x3FU) | 0x80U);
            *dst++ = (u8)((ch & 0x3FU) | 0x80U);
        } else if ((ch & 0x0780U) != 0U) {
            *dst++ = (u8)(((ch >> 6) & 0x1FU) | 0xC0U);
            *dst++ = (u8)((ch & 0x3FU) | 0x80U);
        } else {
            *dst++ = (u8)ch;
        }
        src += 1;
    }

    *dst = 0U;
    return (s32)(dst - out_utf8) + 1;
}

/* 0x00260890 */
void EnbHudFont_InitCharTables(void) {
    s32 c;

    CRT__memset(gEnbBss_Buffer_818, 0x10, 0x100);
    for (c = 0x30; c < 0x3A; c++) {
        gEnbBss_Buffer_818[c] = (u8)(c - 0x30);
    }

    gEnbBss_Buffer_818[0x41] = 0x0AU;
    gEnbBss_Buffer_818[0x42] = 0x0BU;
    gEnbBss_Buffer_818[0x43] = 0x0CU;
    gEnbBss_Buffer_818[0x44] = 0x0DU;
    gEnbBss_Buffer_818[0x45] = 0x0EU;
    gEnbBss_Buffer_818[0x46] = 0x0FU;
    gEnbBss_Buffer_818[0x61] = 0x0AU;
    gEnbBss_Buffer_818[0x62] = 0x0BU;
    gEnbBss_Buffer_818[0x63] = 0x0CU;
    gEnbBss_Buffer_818[0x64] = 0x0DU;
    gEnbBss_Buffer_818[0x65] = 0x0EU;
    gEnbBss_Buffer_818[0x66] = 0x0FU;

    gEnbBss_Buffer_820 = 0x0AU;
    gEnbBss_Buffer_821 = 0x0BU;
    gEnbBss_Buffer_822 = 0x0CU;
    gEnbBss_Buffer_823 = 0x0DU;
    gEnbBss_Buffer_824 = 0x0EU;
    gEnbBss_Buffer_825 = 0x0FU;
    gEnbBss_Buffer_826 = 0x0AU;
    gEnbBss_Buffer_827 = 0x0BU;
    gEnbBss_Buffer_828 = 0x0CU;
    gEnbBss_Buffer_829 = 0x0DU;
    gEnbBss_Buffer_830 = 0x0EU;
    gEnbBss_Buffer_831 = 0x0FU;

    for (c = 0; c < 0x100; c++) {
        if ((c >= 0x80 && c < 0xA0) || c >= 0xE0) {
            gEnbBss_Buffer_818[c] |= 0x20U;
        }
    }
}

/* 0x002609E0 */
u16 EnbHudText_PeekSjis(const void *cursor_raw) {
    const u8 *p = (const u8 *)cursor_raw;
    u8 b0 = p[0];

    if ((gEnbBss_Buffer_818[b0] & 0x20U) != 0U) {
        return (u16)(((u16)b0 << 8) | p[1]);
    }
    return (u16)b0;
}

/* 0x00260A30 */
u16 EnbHudText_PeekU16(const void *cursor_raw) {
    const u16 *p = (const u16 *)cursor_raw;
    return p[0];
}

/* 0x00260A40 */
u16 EnbHudText_ReadSjis(const void **cursor_io) {
    const u8 *p = (const u8 *)(*cursor_io);
    u8 b0 = p[0];

    *cursor_io = p + 1;
    if ((gEnbBss_Buffer_818[b0] & 0x20U) != 0U) {
        u8 b1 = p[1];
        *cursor_io = p + 2;
        return (u16)(((u16)b0 << 8) | b1);
    }
    return (u16)b0;
}

/* 0x00260AB0 */
u16 EnbHudText_ReadU16(const void **cursor_io) {
    const u16 *p = (const u16 *)(*cursor_io);
    u16 ch = p[0];

    *cursor_io = p + 1;
    return ch;
}

/* 0x00260AD0 */
s32 EnbHudText_DrawGlyph(u16 char_code, const f32 *unused_line_widths) {
    const EnbHudGlyphEntry *glyph = (const EnbHudGlyphEntry *)EnbHudFont_FindGlyph(char_code);
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)gEnbGp_State;
    u8 flags;
    u32 script_mode;
    u32 italic_bit;
    u32 bold_bit;
    s32 scale_slot;
    f32 scale_x;
    f32 shear;
    f32 advance_x;
    f32 uv_rect[4];
    f32 pos_rect[4];
    f32 cur_x;
    f32 cur_y;

    (void)unused_line_widths;
    if (glyph == NULL) {
        return -4;
    }

    uv_rect[0] = glyph->uv_rect[0];
    uv_rect[1] = glyph->uv_rect[1];
    uv_rect[2] = glyph->uv_rect[2];
    uv_rect[3] = glyph->uv_rect[3];

    flags = gEnbBss_Buffer_835[0];
    script_mode = ((u32)flags >> 4) & 3U;
    italic_bit = ((u32)flags >> 3) & 1U;
    bold_bit = ((u32)flags >> 2) & 1U;
    scale_slot = (script_mode == 2U) ? 1 : 0;

    scale_x = ctx->width_scales[scale_slot];
    shear = scale_x * (ctx->scale_x_base * (f32)italic_bit);
    advance_x = (scale_x * (f32)(glyph->offset_x + glyph->advance_extra)) + (f32)bold_bit;

    cur_x = EnbHud_ReadCursorX();
    if (cur_x + advance_x > gEnbBss_Buffer_837) {
        if ((ctx->align_flags & 3U) != 0U) {
            return -8;
        }
        EnbHud_WriteCursorX(EnbHud_ReadClipX0());
        gEnbBss_Buffer_812 += gEnbBss_Buffer_841;
        if ((gEnbBss_Buffer_812 + gEnbBss_Buffer_841) > gEnbBss_Buffer_838) {
            return -8;
        }
    }

    cur_x = EnbHud_ReadCursorX() + ((f32)glyph->offset_x * scale_x);
    EnbHud_WriteCursorX(cur_x);
    cur_y = gEnbBss_Buffer_812;

    if (script_mode == 2U) {
        pos_rect[0] = cur_x - 0.0625f;
        pos_rect[1] = cur_y - 0.0625f;
        pos_rect[2] = pos_rect[0] + ((f32)glyph->width * scale_x);
        pos_rect[3] = pos_rect[1] + gEnbBss_Buffer_816;
    } else {
        f32 top_y = cur_y - 0.0625f;
        pos_rect[0] = cur_x - 0.0625f;
        pos_rect[1] = top_y + gEnbBss_Buffer_816;
        pos_rect[2] = pos_rect[0] + ((f32)glyph->width * scale_x);
        pos_rect[3] = top_y + gEnbBss_Buffer_813 + gEnbBss_Buffer_816;
    }

    cur_x = EnbHud_ReadCursorX();
    cur_x += (ctx->glyph_spacing[scale_slot] + ((f32)glyph->advance_extra * scale_x)) + (f32)bold_bit;
    EnbHud_WriteCursorX(cur_x);

    EnbHudFont_DrawString((s32)glyph->tex_slot, pos_rect, ctx->active_colors, uv_rect, shear);
    if (bold_bit != 0U) {
        pos_rect[0] += 1.0f;
        pos_rect[2] += 1.0f;
        EnbHudFont_DrawString((s32)glyph->tex_slot, pos_rect, ctx->active_colors, uv_rect, shear);
    }

    return 0;
}

/* 0x00260E90 */
s32 EnbHudText_RenderString(const f32 *rect4_f, const void *text_ptr, const f32 *line_widths) {
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)gEnbGp_State;
    EnbHudReadCharFn read_fn;
    EnbHudPeekCharFn peek_fn;
    const void *cursor = text_ptr;
    u32 h_align = (u32)(ctx->align_flags & 3U);
    s32 ret = 0;
    s32 i;

    EnbHud_WriteClipXY(rect4_f[0], rect4_f[1]);
    gEnbBss_Buffer_837 = rect4_f[2];
    gEnbBss_Buffer_838 = rect4_f[3];

    if (h_align != 0U) {
        EnbHud_WriteCursorX(rect4_f[0] - (line_widths[gEnbBss_Buffer_842] / (f32)h_align));
    } else {
        EnbHud_WriteCursorX(rect4_f[0]);
    }

    EnbHud_SetFlagBits(0x0DU, 0U);
    for (i = 0; i < 4; i++) {
        ctx->active_colors[i] = ctx->base_colors[i];
    }

    read_fn = EnbHud_GetReadCharFn();
    peek_fn = EnbHud_GetPeekCharFn();

    for (;;) {
        u16 ch = read_fn(&cursor);
        s32 res;

        if (ch == 0U) {
            return ret;
        }

        if (ch == (u16)']' && (((u32)gEnbBss_Buffer_835[0] >> 4) & 3U) == 2U) {
            EnbHud_SetFlagBits(0x30U, 0x10U);
            EnbHud_WriteCursorX(gEnbBss_Buffer_817);
            continue;
        }

        if (ch == (u16)'#') {
            if (peek_fn(cursor) == (u16)'#') {
                read_fn(&cursor);
            } else {
                res = EnbHudText_ParseEscapeTag(&cursor, 1);
                if (res < 0) {
                    return res;
                }
                continue;
            }
        } else if (ch == (u16)'\n') {
            u32 line_align = (u32)(ctx->align_flags & 3U);
            gEnbBss_Buffer_842 += 1;
            if (line_align != 0U) {
                EnbHud_WriteCursorX(rect4_f[0] - (line_widths[gEnbBss_Buffer_842] / (f32)line_align));
            } else {
                EnbHud_WriteCursorX(rect4_f[0]);
            }
            gEnbBss_Buffer_812 += gEnbBss_Buffer_841;
            if ((gEnbBss_Buffer_812 + gEnbBss_Buffer_841) > gEnbBss_Buffer_838) {
                return -8;
            }
            continue;
        } else if (ch == (u16)'\r') {
            continue;
        }

        res = EnbHudText_DrawGlyph(ch, line_widths);
        if (res == -4) {
            ret = -4;
            continue;
        }
        if (res < 0) {
            return res;
        }
    }
}

/* 0x002611E0 */
void EnbHudText_DrawFmt(const char *fmt, f32 x, f32 y, ...) {
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)gEnbGp_State;
    char text_buf[0x400];
    f32 line_widths[0x20];
    f32 rect_box[4];
    f32 measured_w = 0.0f;
    f32 measured_h = 0.0f;
    va_list ap;
    s32 fmt_ret;

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wvarargs"
#endif
    va_start(ap, y);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
    if (ctx->font_desc->is_utf16 != 0U) {
        fmt_ret = EnbHudFont_VPrintf(text_buf, fmt, &ap);
    } else {
        fmt_ret = CRT__vsprintf(text_buf, fmt, ap);
        if (fmt_ret < 0) {
            fmt_ret = -9;
        }
    }
    va_end(ap);

    if (fmt_ret < 0) {
        return;
    }

    EnbHud_SelectCharReaders(ctx);
    EnbHud_SetupCharMetrics(ctx);

    if ((ctx->align_flags & 3U) != 0U) {
        s32 layout_ret = EnbHudText_MeasureLayout(
            &measured_w, &measured_h, line_widths, text_buf, 0, 0, NULL
        );
        if (layout_ret < 0) {
            return;
        }
    } else {
        measured_w = EnbHud_ReadBssF32(&gEnbBss_Buffer_832);
        measured_h = EnbHud_ReadBssF32(&gEnbBss_Buffer_833);
    }

    gEnbBss_Buffer_812 = y;
    EnbHudRect_Set(rect_box, x, y, x + measured_w, y + measured_h);
    EnbHudText_RenderString(rect_box, text_buf, line_widths);
}

/* 0x00261440 */
s32 EnbHudText_ParseEscapeTag(const void **cursor_ptr, s32 save_color) {
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)gEnbGp_State;
    EnbHudReadCharFn read_fn = EnbHud_GetReadCharFn();
    u8 prefix_skip = (u8)(ctx->font_desc->is_utf16 + 1U);
    u16 tag_ch = read_fn(cursor_ptr);
    u8 rgba_bytes[4];
    const void *scan_cursor;
    s32 err;

    if (tag_ch == (u16)'c') {
        if ((gEnbBss_Buffer_835[0] & 1U) != 0U) {
            u32 mask = (u32)gEnbBss_Buffer_834;
            EnbHud_ApplyColorMask(ctx, 0U, mask, 1);
        } else {
            const u8 *cur = (const u8 *)(*cursor_ptr);
            u32 packed;
            u32 mask = (u32)gEnbBss_Buffer_834;

            scan_cursor = cur + prefix_skip;
            err = EnbHud_ParseHexByte(&scan_cursor, &rgba_bytes[0]);
            if (err < 0) {
                return err;
            }
            cur = (const u8 *)scan_cursor;
            scan_cursor = cur + prefix_skip;
            err = EnbHud_ParseHexByte(&scan_cursor, &rgba_bytes[1]);
            if (err < 0) {
                return err;
            }
            cur = (const u8 *)scan_cursor;
            scan_cursor = cur + prefix_skip;
            err = EnbHud_ParseHexByte(&scan_cursor, &rgba_bytes[2]);
            if (err < 0) {
                return err;
            }
            rgba_bytes[3] = 0U;

            packed = (u32)rgba_bytes[0] | ((u32)rgba_bytes[1] << 8) |
                     ((u32)rgba_bytes[2] << 16) | ((u32)rgba_bytes[3] << 24);
            EnbHud_ApplyColorMask(ctx, packed, mask, 0);
            EnbHud_SkipTagArgs(&scan_cursor);
            *cursor_ptr = scan_cursor;
        }
        EnbHud_SetFlagBits(1U, (u8)((gEnbBss_Buffer_835[0] & 1U) ^ 1U));
        return 0;
    }

    if (tag_ch == (u16)'a') {
        if ((((u32)gEnbBss_Buffer_835[0] >> 1) & 1U) != 0U) {
            u32 mask = (u32)gEnbBss_Buffer_834;
            EnbHud_ApplyColorMask(ctx, 0U, ~mask, 1);
        } else {
            const u8 *cur = (const u8 *)(*cursor_ptr);
            u32 mask = (u32)gEnbBss_Buffer_834;
            u32 packed;

            rgba_bytes[0] = 0U;
            rgba_bytes[1] = 0U;
            rgba_bytes[2] = 0U;
            scan_cursor = cur + prefix_skip;
            err = EnbHud_ParseHexByte(&scan_cursor, &rgba_bytes[3]);
            if (err < 0) {
                return err;
            }
            packed = ((u32)rgba_bytes[3]) << 24;
            EnbHud_ApplyColorMask(ctx, packed, ~mask, 0);
            EnbHud_SkipTagArgs(&scan_cursor);
            *cursor_ptr = scan_cursor;
        }
        EnbHud_SetFlagBits(2U, (u8)((gEnbBss_Buffer_835[0] & 2U) ^ 2U));
        return 0;
    }

    if (tag_ch == (u16)'b') {
        EnbHud_SetFlagBits(4U, (u8)((gEnbBss_Buffer_835[0] & 4U) ^ 4U));
        return 0;
    }

    if (tag_ch == (u16)'i') {
        EnbHud_SetFlagBits(8U, (u8)((gEnbBss_Buffer_835[0] & 8U) ^ 8U));
        return 0;
    }

    if (tag_ch == (u16)'r') {
        if ((((u32)gEnbBss_Buffer_835[0] >> 4) & 3U) == 0U) {
            const u8 *cur = (const u8 *)(*cursor_ptr);
            EnbHud_SetFlagBits(0x30U, 0x20U);
            *cursor_ptr = cur + prefix_skip;

            if (save_color != 0) {
                f32 main_w = 0.0f;
                f32 ruby_w = 0.0f;
                u32 saved_colors[4];
                u8 saved_flags;
                s32 i;

                gEnbBss_Buffer_817 = EnbHud_ReadCursorX();
                err = EnbHudText_MeasureLayout(
                    &main_w, &ruby_w, NULL, *cursor_ptr, (s32)']', 0, NULL
                );
                if (err < 0) {
                    return err;
                }

                saved_flags = gEnbBss_Buffer_835[0];
                for (i = 0; i < 4; i++) {
                    saved_colors[i] = ctx->active_colors[i];
                }
                EnbHud_SetFlagBits(0x30U, 0x30U);

                {
                    const u8 *ruby_bytes = (const u8 *)(*cursor_ptr);
                    err = EnbHudText_MeasureLayout(
                        &ruby_w, &ruby_w, NULL, ruby_bytes + err, (s32)'#', (s32)'r', NULL
                    );
                }
                if (err < 0) {
                    return err;
                }

                for (i = 0; i < 4; i++) {
                    ctx->active_colors[i] = saved_colors[i];
                }
                gEnbBss_Buffer_835[0] = saved_flags;
                if ((ctx->align_flags & 8U) != 0U) {
                    EnbHud_WriteCursorX(EnbHud_ReadCursorX() + ((main_w - ruby_w) / 2.0f));
                }
            } else {
                scan_cursor = *cursor_ptr;
                EnbHud_SkipTagArgs(&scan_cursor);
                *cursor_ptr = scan_cursor;
                EnbHud_SetFlagBits(0x30U, 0x10U);
            }
        } else {
            EnbHud_SetFlagBits(0x30U, 0U);
        }
        return 0;
    }

    return -3;
}

/* 0x00261D00 */
s32 EnbHudText_MeasureLayout(
    f32 *out_max_w,
    f32 *out_h,
    f32 *out_line_widths,
    const void *text_ptr,
    s32 stop_ch1,
    s32 stop_ch2,
    const void *clip_rect
) {
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)gEnbGp_State;
    const void *cursor = text_ptr;
    const f32 *clip = (const f32 *)clip_rect;
    EnbHudReadCharFn read_fn;
    EnbHudPeekCharFn peek_fn;
    f32 line_w = 0.0f;
    f32 prev_spacing = 0.0f;
    f32 italic_overhang;
    u16 stop1 = (u16)stop_ch1;
    u16 stop2 = (u16)stop_ch2;
    u32 italic_bit = ((u32)gEnbBss_Buffer_835[0] >> 3) & 1U;

    italic_overhang = ctx->width_scales[0] * (ctx->scale_x_base * (f32)italic_bit);
    EnbHud_SelectCharReaders(ctx);
    EnbHud_SetupCharMetrics(ctx);

    *out_max_w = 0.0f;
    *out_h = gEnbBss_Buffer_841;

    read_fn = EnbHud_GetReadCharFn();
    peek_fn = EnbHud_GetPeekCharFn();

    for (;;) {
        u16 ch = read_fn(&cursor);
        u16 peek_ch = peek_fn(cursor);

        if (ch == stop1 && (stop_ch2 == 0 || peek_ch == stop2)) {
            f32 trimmed = line_w - prev_spacing;
            if (trimmed > *out_max_w) {
                *out_max_w = trimmed;
            }
            *out_max_w += italic_overhang;
            if (out_line_widths != NULL) {
                *out_line_widths = trimmed;
            }
            return (s32)((const u8 *)cursor - (const u8 *)text_ptr);
        }

        if (ch == (u16)'\n') {
            f32 trimmed = line_w - prev_spacing;
            if (trimmed > *out_max_w) {
                *out_max_w = trimmed;
            }
            if (out_line_widths != NULL) {
                *out_line_widths = trimmed;
                out_line_widths += 1;
            }
            line_w = 0.0f;
            *out_h += gEnbBss_Buffer_841;
            continue;
        }

        if (ch == (u16)'#') {
            if (peek_ch == (u16)'#') {
                read_fn(&cursor);
            } else {
                s32 tag_res = EnbHudText_ParseEscapeTag(&cursor, 0);
                if (tag_res < 0) {
                    return tag_res;
                }
                continue;
            }
        }

        {
            const EnbHudGlyphEntry *glyph = (const EnbHudGlyphEntry *)EnbHudFont_FindGlyph(ch);
            u8 flags;
            u32 script_mode;
            u32 bold_bit;
            s32 scale_slot;
            f32 advance_x;

            if (glyph == NULL) {
                return -4;
            }

            flags = gEnbBss_Buffer_835[0];
            script_mode = ((u32)flags >> 4) & 3U;
            bold_bit = ((u32)flags >> 2) & 1U;
            scale_slot = (script_mode == 2U) ? 1 : 0;
            advance_x = (ctx->width_scales[scale_slot] * (f32)(glyph->offset_x + glyph->advance_extra)) +
                        (f32)bold_bit;

            if (clip != NULL && (line_w + advance_x) > clip[2]) {
                f32 trimmed;
                if ((ctx->align_flags & 3U) != 0U) {
                    return -8;
                }
                trimmed = line_w - prev_spacing;
                if (trimmed > *out_max_w) {
                    *out_max_w = trimmed;
                }
                if (out_line_widths != NULL) {
                    *out_line_widths = trimmed;
                    out_line_widths += 1;
                }
                line_w = 0.0f;
                *out_h += gEnbBss_Buffer_841;
                if ((*out_h + gEnbBss_Buffer_841) > gEnbBss_Buffer_838) {
                    return -8;
                }
            }

            prev_spacing = ctx->glyph_spacing[scale_slot];
            line_w += advance_x + prev_spacing;
        }
    }
}

/* 0x00262250 */
s32 EnbHudFont_SetColorRgba(u32 rgba) {
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)gEnbGp_State;
    s32 i;

    for (i = 0; i < 4; i++) {
        ctx->base_colors[i] = rgba;
    }
    return 0;
}

/* 0x00262280 */
const void *EnbHudFont_FindGlyph(u16 char_code) {
    const EnbHudFontCtx *ctx = (const EnbHudFontCtx *)gEnbGp_State;
    const EnbHudFontTableDesc *desc = ctx->font_desc;
    const EnbHudFontRange *ranges = (const EnbHudFontRange *)(uptr)desc->range_ptr;
    const EnbHudGlyphEntry *glyphs = (const EnbHudGlyphEntry *)(uptr)desc->glyph_ptr;
    s32 lo = 0;
    s32 hi = (s32)desc->range_count - 1;
    u32 code = (u32)char_code;

    while (lo <= hi) {
        s32 sum = lo + hi;
        s32 mid = (sum >= 0) ? (sum >> 1) : ((sum + 1) >> 1);
        const EnbHudFontRange *range = &ranges[mid];

        if (range->end_code < code) {
            lo = mid + 1;
        } else if (code < range->start_code) {
            hi = mid - 1;
        } else {
            u32 glyph_idx = range->first_glyph_index + (code - range->start_code);
            return &glyphs[glyph_idx];
        }
    }
    return NULL;
}

/* 0x00262340 */
s32 EnbHudFont_SetTexSlot(s32 slot, void *font_desc) {
    u32 *slots = (u32 *)gEnbGp_State;

    slots[slot] = (u32)(uptr)font_desc;
    return 0;
}

/* 0x00262360 */
s32 EnbHudFont_SetFontTable(void *font_table_raw) {
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)gEnbGp_State;
    EnbHudFontTableDesc *desc;
    f32 height_f;

    ctx->font_desc = (EnbHudFontTableDesc *)font_table_raw;
    desc = ctx->font_desc;
    desc->range_ptr += (u32)(uptr)desc;
    desc->glyph_ptr += (u32)(uptr)desc;

    height_f = (f32)desc->glyph_height;
    gEnbBss_Buffer_815 = height_f;
    gEnbBss_Buffer_813 = height_f;
    return 0;
}

/* 0x002623E0 */
void *EnbHudFont_SelectContext(void *font_ctx_raw) {
    void *prev = gEnbGp_State;

    gEnbGp_State = font_ctx_raw;
    EnbHudFont_SetActiveBank(font_ctx_raw);
    return prev;
}

/* 0x00262410 */
s32 EnbHudFont_InitContext(void *font_ctx_raw) {
    EnbHudFontCtx *ctx = (EnbHudFontCtx *)font_ctx_raw;
    u32 default_rgba = 0x7F7F7F7FU;
    s32 i;

    CRT__memset(font_ctx_raw, 0, sizeof(EnbHudFontCtx));
    gEnbGp_State = font_ctx_raw;
    EnbHudFont_SetActiveBank(font_ctx_raw);

    for (i = 0; i < 4; i++) {
        ctx->base_colors[i] = default_rgba;
        ctx->active_colors[i] = default_rgba;
    }

    ctx->width_scales[0] = 1.0f;
    ctx->line_scale_x = 1.0f;
    ctx->width_scales[1] = 1.0f * ctx->raw_step_x;
    ctx->line_scale_y = 1.0f * ctx->raw_step_y;
    ctx->raw_step_x = 0.0f;
    ctx->raw_step_y = 0.0f;
    ctx->width_scales[1] = ctx->width_scales[0] * 0.0f;
    ctx->line_scale_y = ctx->line_scale_x * 0.0f;
    ctx->scale_x_base = 3.0f;

    EnbHud_SetCtxAlignBits(ctx, 0x0FU, 0U);
    EnbHud_SetCtxAlignBits(ctx, 0x10U, 0x10U);

    if ((gEnbBss_Buffer_835[0] & 0x40U) == 0U) {
        EnbHudFont_InitCharTables();
        EnbHud_WriteBssF32(&gEnbBss_Buffer_832, 640.0f);
        EnbHud_WriteBssF32(&gEnbBss_Buffer_833, 448.0f);
        EnbHud_SetFlagBits(0x40U, 0x40U);
        gEnbBss_Buffer_834 = 0x00FFFFFF;
        EnbHudFont_Noop(gEnbBss_Buffer_811);
    }

    return 0;
}

/* 0x002625F0 */
void EnbHudDma_EmitTexRun(const void *tex_data_raw, s32 tbp, s32 tbw, s32 psm, s32 w, s32 h) {
    EnbHudDmaBatchState *batch = EnbHudDma_BindBatch();
    const u8 *src_ptr = (const u8 *)tex_data_raw;
    f32 bpp;
    u32 rem_bytes;
    u32 qwc_hdr;
    u32 qwc_tail;
    u32 needed_qwc;

    if (psm == 0x24 || psm == 0x2C || psm == 0x14) {
        bpp = 0.5f;
    } else if (psm == 0x1B || psm == 0x13) {
        bpp = 1.0f;
    } else if (psm == 0x02) {
        bpp = 2.0f;
    } else if (psm == 0x01) {
        bpp = 3.0f;
    } else if (psm == 0x00) {
        bpp = 4.0f;
    } else {
        return;
    }

    {
        f32 total_f = (f32)(w * h) * bpp;
        if (total_f >= 2147483648.0f) {
            rem_bytes = (u32)(s32)(total_f - 2147483648.0f) | (1U << 31);
        } else {
            rem_bytes = (u32)(s32)total_f;
        }
    }

    qwc_hdr = ((batch->mode_flags & 1U) == 0U) ? 7U : 6U;
    qwc_tail = ((batch->mode_flags & 1U) == 0U) ? 3U : 2U;
    needed_qwc = qwc_hdr + 3U + qwc_tail;

    while (rem_bytes != 0U) {
        u32 chunk_bytes = (rem_bytes < 0x7FFF0U) ? rem_bytes : 0x7FFF0U;
        u32 img_qwc = chunk_bytes >> 4;
        u32 chunk_rows;
        u8 *cur;
        EnbHudGifPair *gif;
        EnbHudDmaTag *ref_tag;

        rem_bytes -= chunk_bytes;
        {
            f32 rows_f = (f32)(chunk_bytes / (u32)w) / bpp;
            if (rows_f >= 2147483648.0f) {
                chunk_rows = (u32)(s32)(rows_f - 2147483648.0f) | (1U << 31);
            } else {
                chunk_rows = (u32)(s32)rows_f;
            }
        }

        batch = EnbHudDma_BindBatch();
        if (EnbHudDma_ReserveOrFlush(batch, needed_qwc << 4) < 0) {
            return;
        }

        cur = EnbHudDma_BeginCntPacket(batch, qwc_hdr, 6U, 0);
        gif = (EnbHudGifPair *)cur;
        gif[0].lo = EnbHudDma_PackGifTagLo(gif[0].lo, 4U, 0U, 0U, 0U, 0U, 1U);
        gif[0].hi = 0x0EULL;
        gif[1].lo = ((u64)(u32)tbp << 32) | ((u64)(u32)tbw << 48) | ((u64)(u32)psm << 56);
        gif[1].hi = 0x50ULL;
        gif[2].lo = 0ULL;
        gif[2].hi = 0x51ULL;
        gif[3].lo = ((u64)chunk_rows << 32) | (u64)(u32)w;
        gif[3].hi = 0x52ULL;
        gif[4].lo = 0ULL;
        gif[4].hi = 0x53ULL;
        gif[5].lo = EnbHudDma_PackGifTagLo(gif[5].lo, img_qwc, 1U, 0U, 0U, 2U, 0U);
        gif[5].hi = 0ULL;

        ref_tag = (EnbHudDmaTag *)&gif[6];
        ref_tag->tag_lo = 0x30000000U | (img_qwc & 0xFFFFU);
        ref_tag->next_addr = (u32)(uptr)src_ptr;
        ref_tag->pad_qword = 0ULL;

        batch->dma_cur_ptr = (u32)(uptr)(ref_tag + 1);
        cur = EnbHudDma_BeginCntPacket(batch, qwc_tail, 2U, 1);
        gif = (EnbHudGifPair *)cur;
        gif[0].lo = EnbHudDma_PackGifTagLo(gif[0].lo, 1U, 1U, 0U, 0U, 0U, 1U);
        gif[0].hi = 0x0EULL;
        gif[1].lo = 0ULL;
        gif[1].hi = 0x3FULL;

        batch->dma_cur_ptr = (u32)(uptr)(&gif[2]);
        batch->batch_prim_count++;
        tbp += (s32)(chunk_bytes >> 7);
        src_ptr += chunk_bytes;
    }
}

/* 0x00262DA0 */
void EnbHudDma_UploadTim2(const void *tim2_raw) {
    const EnbHudTim2Desc *tim2 = (const EnbHudTim2Desc *)tim2_raw;
    const u8 *base_bytes = (const u8 *)tim2_raw;
    u64 tex0;
    s32 tbp0;
    s32 tbw;
    s32 psm;
    s32 tw;
    s32 th;
    s32 cbp;
    s32 cpsm;

    if (tim2 == NULL) {
        return;
    }

    tex0 = tim2->tex0_val;
    tbp0 = (s32)(tex0 & 0x3FFFULL);
    tbw = (s32)((tex0 >> 14) & 0x3FULL);
    psm = (s32)((tex0 >> 20) & 0x3FULL);
    tw = 1 << ((s32)((tex0 >> 26) & 0x0FULL));
    th = 1 << ((s32)((tex0 >> 30) & 0x0FULL));

    EnbHudDma_EmitTexRun(base_bytes + 0x20, tbp0, tbw, psm, tw, th);

    cbp = (s32)((tex0 >> 37) & 0x3FFFULL);
    cpsm = (s32)((tex0 >> 51) & 0x0FULL);
    if (psm == 0x13 || psm == 0x1B) {
        EnbHudDma_EmitTexRun(base_bytes + tim2->clut_offset + 0x20, cbp, 1, cpsm, 16, 16);
    } else if (psm == 0x14 || psm == 0x2C || psm == 0x24) {
        EnbHudDma_EmitTexRun(base_bytes + tim2->clut_offset + 0x20, cbp, 1, cpsm, 8, 2);
    }
}

/* 0x00262EE0 */
void EnbHudFont_Noop(void *unused_arg) {
    (void)unused_arg;
}

/* 0x00262EF0 */
void EnbHudFont_SetActiveBank(void *bank_raw) {
    gEnbGp_State_3 = bank_raw;
}

/* 0x00262F00 */
void EnbHudDma_EmitClippedQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4,
    f32 slant_x
) {
    const EnbHudFontBank *bank = (const EnbHudFontBank *)gEnbGp_State_3;
    const EnbHudTim2Desc *tim2 = (const EnbHudTim2Desc *)(uptr)bank->tex_slots[tex_slot];
    EnbHudDmaBatchState *batch = EnbHudDma_BindBatch();
    u32 qwc = ((batch->mode_flags & 1U) == 0U) ? 9U : 8U;
    u8 *vtx_cursor;

    if (EnbHudDma_ReserveOrFlush(batch, (qwc + 1U) << 4) < 0) {
        return;
    }

    vtx_cursor = EnbHudDma_EmitQuadHeader(
        batch, tim2, qwc, 8U, 0x05CU, 10U, 0x0000005252525210ULL, color_rgba
    );
    vtx_cursor = (u8 *)EnbHudDma_WriteVertex(
        vtx_cursor, uv_rect4[0], uv_rect4[1], pos_rect4[0] + slant_x, pos_rect4[1], batch->mode_flags
    );
    vtx_cursor = (u8 *)EnbHudDma_WriteVertex(
        vtx_cursor, uv_rect4[2], uv_rect4[1], pos_rect4[2] + slant_x, pos_rect4[1], batch->mode_flags
    );
    vtx_cursor = (u8 *)EnbHudDma_WriteVertex(
        vtx_cursor, uv_rect4[0], uv_rect4[3], pos_rect4[0], pos_rect4[3], batch->mode_flags
    );
    vtx_cursor = (u8 *)EnbHudDma_WriteVertex(
        vtx_cursor, uv_rect4[2], uv_rect4[3], pos_rect4[2], pos_rect4[3], batch->mode_flags
    );

    batch->dma_cur_ptr = (u32)(uptr)vtx_cursor;
    batch->frame_prim_count++;
    batch->batch_prim_count++;
}

/* 0x00263820 */
void EnbHudDma_EmitSpriteQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4
) {
    const EnbHudFontBank *bank = (const EnbHudFontBank *)gEnbGp_State_3;
    const EnbHudTim2Desc *tim2 = (const EnbHudTim2Desc *)(uptr)bank->tex_slots[tex_slot];
    EnbHudDmaBatchState *batch = EnbHudDma_BindBatch();
    u32 qwc;
    u8 *vtx_cursor;

    if (pos_rect4[0] > 1280.0f || pos_rect4[2] < -640.0f ||
        pos_rect4[1] < -100.0f || pos_rect4[3] > 548.0f) {
        return;
    }

    qwc = ((batch->mode_flags & 1U) == 0U) ? 7U : 6U;
    if (EnbHudDma_ReserveOrFlush(batch, (qwc + 1U) << 4) < 0) {
        return;
    }

    vtx_cursor = EnbHudDma_EmitQuadHeader(
        batch, tim2, qwc, 6U, 0x05EU, 6U, 0x0000000000525210ULL, color_rgba
    );
    vtx_cursor = (u8 *)EnbHudDma_WriteVertex(
        vtx_cursor, uv_rect4[0], uv_rect4[1], pos_rect4[0], pos_rect4[1], batch->mode_flags
    );
    vtx_cursor = (u8 *)EnbHudDma_WriteVertex(
        vtx_cursor, uv_rect4[2], uv_rect4[3], pos_rect4[2], pos_rect4[3], batch->mode_flags
    );

    batch->dma_cur_ptr = (u32)(uptr)vtx_cursor;
    batch->frame_prim_count++;
    batch->batch_prim_count++;
}

/* 0x00263F50 */
void EnbHudDma_FlushChain(void) {
    EnbHudDmaBatchState *batch = EnbHudDma_BindBatch();
    EnbHudDmaTag *cur_tag;

    while ((EE_D2_CHCR & 0x100U) != 0U || (EE_GIF_STAT & 0xC00U) != 0U) {
    }

    EE_D2_QWC = 0U;
    EE_D2_MADR = 0U;
    EE_D2_TADR = batch->dma_start_ptr;
    FlushCache(0);
    EE_D2_CHCR = 0x145U;

    while ((EE_D2_CHCR & 0x100U) != 0U || (EE_GIF_STAT & 0xC00U) != 0U) {
    }

    batch = EnbHudDma_BindBatch();
    batch->dma_cur_ptr = batch->dma_start_ptr;
    batch->last_tag_ptr = batch->dma_start_ptr;
    cur_tag = (EnbHudDmaTag *)(uptr)batch->dma_cur_ptr;
    cur_tag->tag_lo = 0x20000000U;
    cur_tag->next_addr = 0U;
    cur_tag->pad_qword = 0ULL;
    batch->batch_prim_count = 0U;
    batch->active_tex_slot = 0xFFU;
}
