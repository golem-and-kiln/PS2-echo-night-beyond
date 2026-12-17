#include <stdarg.h>
#include "render/overlay_text_queue.h"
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

/* External callees not yet in game_protos.h */
extern const void *EnbOverlayFont_FindGlyph(u16 char_code);
extern void EnbOverlayFont_EmitGlyph(
    u16 char_code,
    void *pos2,
    void *color_rgba4,
    void *uv_rect4,
    f32 alpha
);
extern void EnbVec4f_SetXYZW(void *out_vec4, f32 x, f32 y, f32 z, f32 w);
extern s32 EnbOverlayText_FormatVa(void *dst, const char *fmt, void *va_raw);

static u16 (*s_overlay_read_char)(const void **cursor_io) = EnbOverlayText_ReadSjis;
static u16 (*s_overlay_peek_char)(const void *cursor_raw) = EnbOverlayText_PeekSjis;

static f32 EnbOverlay_GetCursorX(void) {
    f32 x = 0.0f;
    CRT__memcpy(&x, gEnbBss_Buffer_459, sizeof(x));
    return x;
}

static void EnbOverlay_SetCursorX(f32 x) {
    CRT__memcpy(gEnbBss_Buffer_459, &x, sizeof(x));
}

static f32 EnbOverlay_GetMaxCharsF32(void) {
    f32 val = 0.0f;
    CRT__memcpy(&val, &gEnbBss_Buffer_492, sizeof(val));
    return val;
}

static void EnbOverlay_SelectCharReaders(const EnbOverlayFontCtx *ctx) {
    if (ctx->font_desc->is_utf16 == 1U) {
        s_overlay_read_char = EnbOverlayText_ReadU16;
        s_overlay_peek_char = EnbOverlayText_PeekU16;
        gEnbBss_Buffer_488 = 1;
        gEnbBss_Buffer_489 = 1;
    } else {
        s_overlay_read_char = EnbOverlayText_ReadSjis;
        s_overlay_peek_char = EnbOverlayText_PeekSjis;
        gEnbBss_Buffer_488 = 0;
        gEnbBss_Buffer_489 = 0;
    }
}

static void EnbOverlay_SetupCharMetrics(const EnbOverlayFontCtx *ctx) {
    s32 h = (s32)ctx->font_desc->glyph_height;

    gEnbBss_Buffer_461 = (f32)h * ctx->glyph_scale_x;
    gEnbBss_Buffer_463 = gEnbBss_Buffer_461 + ctx->gap_x;
    gEnbBss_Buffer_462 = (f32)h * ctx->glyph_scale_y;
    gEnbBss_Buffer_464 = gEnbBss_Buffer_462 + ctx->gap_y;
    gEnbBss_Buffer_491 = 0;
    gEnbBss_Buffer_490 = gEnbBss_Buffer_463 + gEnbBss_Buffer_464;
}

static void EnbOverlay_ApplyColorMask(EnbOverlayFontCtx *ctx, u32 value, u32 mask, s32 from_saved) {
    u32 inv_mask = ~mask;
    u32 v_masked = value & mask;
    s32 i;

    for (i = 0; i < 4; i++) {
        u32 base_word = (from_saved != 0) ? ctx->base_colors[i] : ctx->active_colors[i];
        ctx->active_colors[i] = (base_word & inv_mask) | v_masked;
    }
}

static s32 EnbOverlay_ParseHexByte(const void **cursor_io, u8 *out_byte) {
    u32 accum = 0U;
    s32 i;

    for (i = 0; i < 2; i++) {
        u16 ch = s_overlay_read_char(cursor_io);
        u8 flags = gEnbBss_Buffer_466[ch & 0xFFU];
        if ((flags & 0x10U) == 0U) {
            return -6;
        }
        accum = (accum << 4) | (flags & 0x0FU);
    }

    *out_byte = (u8)accum;
    return 0;
}

static void EnbOverlay_SkipTagArgs(const void **cursor_io) {
    for (;;) {
        u16 ch = s_overlay_read_char(cursor_io);
        if (ch == 0U || ch == (u16)']') {
            break;
        }
    }
}

/* 0x00205F60 */
void EnbOverlayFont_InitCharTables(void) {
    s32 c;

    CRT__memset(gEnbBss_Buffer_466, 0x10, 0x100);
    for (c = 0x30; c < 0x3A; c++) {
        gEnbBss_Buffer_466[c] = (u8)(c - 0x30);
    }

    gEnbBss_Buffer_474 = 0x0AU;
    gEnbBss_Buffer_468 = 0x0AU;
    gEnbBss_Buffer_475 = 0x0BU;
    gEnbBss_Buffer_469 = 0x0BU;
    gEnbBss_Buffer_476 = 0x0CU;
    gEnbBss_Buffer_470 = 0x0CU;
    gEnbBss_Buffer_477 = 0x0DU;
    gEnbBss_Buffer_471 = 0x0DU;
    gEnbBss_Buffer_478 = 0x0EU;
    gEnbBss_Buffer_472 = 0x0EU;
    gEnbBss_Buffer_479 = 0x0FU;
    gEnbBss_Buffer_473 = 0x0FU;

    for (c = 0; c < 0x100; c++) {
        if ((c >= 0x80 && c < 0xA0) || c >= 0xE0) {
            gEnbBss_Buffer_459[0x20 + c] |= 0x20U;
        }
    }
}

/* 0x002060B0 */
u16 EnbOverlayText_PeekSjis(const void *cursor_raw) {
    const u8 *p = cursor_raw;
    u8 b0 = p[0];

    if ((gEnbBss_Buffer_466[b0] & 0x20U) != 0U) {
        return (u16)(((u16)b0 << 8) | p[1]);
    }
    return (u16)b0;
}

/* 0x00206100 */
u16 EnbOverlayText_PeekU16(const void *cursor_raw) {
    const u16 *p = cursor_raw;

    return p[0];
}

/* 0x00206110 */
u16 EnbOverlayText_ReadSjis(const void **cursor_io) {
    const u8 *p = *cursor_io;
    u8 b0 = p[0];

    *cursor_io = p + 1;
    if ((gEnbBss_Buffer_466[b0] & 0x20U) != 0U) {
        u8 b1 = p[1];
        *cursor_io = p + 2;
        return (u16)(((u16)b0 << 8) | b1);
    }
    return (u16)b0;
}

/* 0x00206180 */
u16 EnbOverlayText_ReadU16(const void **cursor_io) {
    const u16 *p = *cursor_io;
    u16 ch = p[0];

    *cursor_io = p + 1;
    return ch;
}

/* 0x002061A0 */
s32 EnbOverlayText_DrawGlyph(u16 char_code, f32 *cursor_x_io, f32 alpha) {
    const EnbOverlayGlyphInfo *glyph = EnbOverlayFont_FindGlyph(char_code);
    EnbOverlayFontCtx *ctx = gEnbBss_Buffer_458;
    u32 script_mode;
    u32 bold_bit;
    u32 italic_bit;
    s32 scale_slot;
    f32 shear;
    f32 advance_x;
    f32 uv_rect[4];
    f32 pos_rect[4];
    u32 colors[4];
    f32 cur_x;
    f32 next_x;
    u32 alpha_word = 0U;
    s32 i;

    if (glyph == NULL) {
        glyph = EnbOverlayFont_FindGlyph((u16)(s32)(s8)(u8)gEnbBss_Buffer_496);
        if (glyph == NULL) {
            return -4;
        }
    }

    uv_rect[0] = glyph->uv_rect[0];
    uv_rect[1] = glyph->uv_rect[1];
    uv_rect[2] = glyph->uv_rect[2];
    uv_rect[3] = glyph->uv_rect[3];

    script_mode = ((u32)gEnbBss_Buffer_483 >> 4) & 3U;
    italic_bit = ((u32)gEnbBss_Buffer_483 >> 3) & 1U;
    bold_bit = ((u32)gEnbBss_Buffer_483 >> 2) & 1U;
    scale_slot = (script_mode == 2U) ? 1 : 0;

    shear = ctx->width_scales[scale_slot] * (ctx->scale_x_base * (f32)italic_bit);
    advance_x = (ctx->width_scales[scale_slot] * (f32)(glyph->width + glyph->advance_extra)) + (f32)bold_bit;

    cur_x = EnbOverlay_GetCursorX();
    if (cur_x + advance_x > gEnbBss_Buffer_486 && (ctx->align_flags & 3U) == 0U) {
        EnbOverlay_SetCursorX(gEnbBss_Buffer_484);
        gEnbBss_Buffer_460 += gEnbBss_Buffer_490;
        if (gEnbBss_Buffer_460 + gEnbBss_Buffer_490 > gEnbBss_Buffer_487) {
            return -8;
        }
    }

    cur_x = EnbOverlay_GetCursorX();
    pos_rect[0] = (cur_x - 0.0625f) + ((f32)glyph->bearing_x * ctx->width_scales[scale_slot]);
    if (script_mode == 2U) {
        f32 base_y = gEnbBss_Buffer_460 - 0.0625f;
        pos_rect[1] = base_y;
        pos_rect[3] = base_y + gEnbBss_Buffer_464;
    } else {
        f32 base_y = gEnbBss_Buffer_460 - 0.0625f;
        pos_rect[1] = base_y + gEnbBss_Buffer_464;
        pos_rect[3] = base_y + gEnbBss_Buffer_461 + gEnbBss_Buffer_464;
    }
    pos_rect[2] = pos_rect[0] + ((f32)glyph->width * ctx->width_scales[scale_slot]);

    bold_bit = ((u32)gEnbBss_Buffer_483 >> 2) & 1U;
    *cursor_x_io += advance_x + (ctx->glyph_spacing[scale_slot] + (f32)bold_bit);
    next_x = cur_x + advance_x + (ctx->glyph_spacing[scale_slot] + (f32)bold_bit);
    EnbOverlay_SetCursorX(next_x);

    {
        u8 alpha_byte = (u8)(u32)(128.0f * alpha);
        alpha_word = ((u32)alpha_byte) << 24;
    }

    {
        u32 color_mask = (u32)gEnbBss_Buffer_482;
        u32 alpha_fill = alpha_word & (~color_mask);

        for (i = 0; i < 4; i++) {
            if (alpha == 1.0f) {
                colors[i] = ctx->active_colors[i];
            } else {
                colors[i] = (ctx->active_colors[i] & color_mask) | alpha_fill;
            }
        }
    }

    EnbOverlayFont_EmitGlyph(char_code, pos_rect, colors, uv_rect, shear);

    if ((((u32)gEnbBss_Buffer_483 >> 2) & 1U) != 0U) {
        pos_rect[0] += 1.0f;
        pos_rect[2] += 1.0f;
        EnbOverlayFont_EmitGlyph(char_code, pos_rect, colors, uv_rect, shear);
    }

    return 0;
}

/* 0x00206630 */
s32 EnbOverlayText_RenderString(const void *rect4_f, const void *text_ptr, const f32 *line_widths) {
    const f32 *rect = rect4_f;
    EnbOverlayFontCtx *ctx = gEnbBss_Buffer_458;
    const void *cursor = text_ptr;
    f32 line_span = rect[2] - rect[0];
    u32 h_align = (u32)(ctx->align_flags & 3U);
    f32 char_index = 0.0f;
    f32 max_chars = EnbOverlay_GetMaxCharsF32();
    s32 last_ret = 0;
    s32 i;

    gEnbBss_Buffer_484 = rect[0];
    gEnbBss_Buffer_485 = rect[1];
    gEnbBss_Buffer_486 = rect[2];
    gEnbBss_Buffer_487 = rect[3];

    if (h_align != 0U) {
        EnbOverlay_SetCursorX(rect[0] + ((line_span - line_widths[gEnbBss_Buffer_491]) / (f32)h_align));
    } else {
        EnbOverlay_SetCursorX(rect[0]);
    }

    gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xF2U) | 1U);
    for (i = 0; i < 4; i++) {
        ctx->active_colors[i] = ctx->base_colors[i];
    }

    while (char_index < max_chars) {
        u16 ch = s_overlay_read_char(&cursor);
        f32 glyph_advance = 0.0f;
        f32 char_alpha;
        s32 res;

        if (ch == 0U) {
            return last_ret;
        }

        if (ch == (u16)']' && (((u32)gEnbBss_Buffer_483 >> 4) & 3U) == 2U) {
            gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xCFU) | 0x10U);
            EnbOverlay_SetCursorX(gEnbBss_Buffer_465);
            continue;
        }

        if (ch == (u16)'#') {
            if (s_overlay_peek_char(cursor) == (u16)'#') {
                s_overlay_read_char(&cursor);
            } else {
                res = EnbOverlayText_ParseEscapeTag(&cursor, 1);
                if (res < 0) {
                    return res;
                }
                continue;
            }
        } else if (ch == (u16)'\n') {
            u32 line_align;
            gEnbBss_Buffer_491 += 1;
            line_align = (u32)(ctx->align_flags & 3U);
            if (line_align != 0U) {
                EnbOverlay_SetCursorX(rect[0] + ((line_span - line_widths[gEnbBss_Buffer_491]) / (f32)line_align));
            } else {
                EnbOverlay_SetCursorX(rect[0]);
            }
            if (gEnbBss_Buffer_460 + (gEnbBss_Buffer_490 * 2.0f) > gEnbBss_Buffer_487) {
                return -8;
            }
            gEnbBss_Buffer_460 += gEnbBss_Buffer_490;
            continue;
        } else if (ch == (u16)'\r') {
            continue;
        }

        if (gEnbBss_Buffer_493 != NULL) {
            const f32 *alpha_tbl = gEnbBss_Buffer_493;
            s32 idx = (s32)char_index;
            if (idx >= gEnbBss_Buffer_494) {
                idx = gEnbBss_Buffer_494 - 1;
            }
            char_alpha = alpha_tbl[idx];
        } else {
            char_alpha = max_chars - char_index;
        }

        if (char_alpha > 1.0f) {
            char_alpha = 1.0f;
        }

        res = EnbOverlayText_DrawGlyph(ch, &glyph_advance, char_alpha);
        if (res == -4) {
            last_ret = -4;
            continue;
        }
        if (res < 0) {
            return res;
        }
        char_index += 1.0f;
    }

    return 0;
}

/* 0x00206A80 */
s32 EnbOverlayText_EnqueueVec4fFmt(void *pos4_or_rect, const char *fmt, ...) {
    EnbOverlayFontCtx *ctx = gEnbBss_Buffer_458;
    f32 *rect_out = pos4_or_rect;
    char text_buf[1056];
    f32 line_widths[32];
    va_list ap;
    s32 fmt_ret;
    f32 measured_w = 0.0f;
    f32 measured_h = 0.0f;
    u32 h_align;
    u32 v_align;
    f32 y_start;

    va_start(ap, fmt);
    if (ctx->font_desc->is_utf16 != 0U) {
        fmt_ret = EnbOverlayText_FormatVa(text_buf, fmt, &ap);
    } else {
        fmt_ret = CRT__vsprintf(text_buf, fmt, ap);
        if (fmt_ret < 0) {
            fmt_ret = -9;
        }
    }
    va_end(ap);

    if (fmt_ret < 0) {
        return fmt_ret;
    }

    EnbOverlay_SelectCharReaders(ctx);
    EnbOverlay_SetupCharMetrics(ctx);

    if ((ctx->align_flags & 3U) != 0U || (((u32)ctx->align_flags >> 2) & 3U) != 0U) {
        s32 layout_ret = EnbOverlayText_MeasureLayout(
            &measured_w,
            &measured_h,
            line_widths,
            text_buf,
            0,
            0,
            pos4_or_rect);
        if (layout_ret < 0 && layout_ret != -8) {
            return layout_ret;
        }
    }

    h_align = (u32)(ctx->align_flags & 3U);
    v_align = ((u32)ctx->align_flags >> 2) & 3U;
    if (v_align != 0U) {
        f32 box_h = rect_out[3] - rect_out[1];
        y_start = rect_out[1] + ((box_h - measured_h) / (f32)v_align);
    } else {
        y_start = rect_out[1];
    }
    gEnbBss_Buffer_460 = y_start;

    (void)h_align;
    return EnbOverlayText_RenderString(pos4_or_rect, text_buf, line_widths);
}

/* 0x00206D40 */
void EnbOverlayText_EnqueueFmt(const char *fmt, f32 x, f32 y, ...) {
    EnbOverlayFontCtx *ctx = gEnbBss_Buffer_458;
    char text_buf[1056];
    f32 line_widths[32];
    f32 rect_box[4];
    f32 measured_w = 0.0f;
    f32 measured_h = 0.0f;
    va_list ap;
    s32 fmt_ret;
    u32 h_align;
    u32 v_align;
    f32 y_start;

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wvarargs"
#endif
    va_start(ap, y);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
    if (ctx->font_desc->is_utf16 != 0U) {
        fmt_ret = EnbOverlayText_FormatVa(text_buf, fmt, &ap);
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

    EnbOverlay_SelectCharReaders(ctx);
    EnbOverlay_SetupCharMetrics(ctx);

    if ((ctx->align_flags & 3U) != 0U) {
        s32 layout_ret = EnbOverlayText_MeasureLayout(
            &measured_w,
            &measured_h,
            line_widths,
            text_buf,
            0,
            0,
            NULL);
        if (layout_ret < 0 && layout_ret != -8) {
            return;
        }
    } else {
        measured_w = gEnbBss_Buffer_480;
        measured_h = gEnbBss_Buffer_481;
    }

    EnbVec4f_SetXYZW(rect_box, x, y, x + measured_w, y + measured_h);

    h_align = (u32)(ctx->align_flags & 3U);
    if (h_align != 0U) {
        rect_box[0] -= measured_w / (f32)h_align;
        rect_box[2] -= measured_w / (f32)h_align;
    }

    v_align = ((u32)ctx->align_flags >> 2) & 3U;
    if (v_align != 0U) {
        rect_box[1] -= measured_h / (f32)v_align;
        rect_box[3] -= measured_h / (f32)v_align;
        y_start = rect_box[1] - (measured_h / (f32)v_align);
    } else {
        y_start = rect_box[1];
    }

    gEnbBss_Buffer_460 = y_start;
    EnbOverlayText_RenderString(rect_box, text_buf, line_widths);
}

/* 0x00207170 */
s32 EnbOverlayText_ParseEscapeTag(const void **cursor_ptr, s32 save_color) {
    EnbOverlayFontCtx *ctx = gEnbBss_Buffer_458;
    const void *scan_cursor;
    u8 prefix_skip = (u8)(ctx->font_desc->is_utf16 + 1U);
    u16 tag_ch = s_overlay_read_char(cursor_ptr);
    u8 rgba_bytes[4];
    s32 err;

    if (tag_ch == (u16)'*') {
        const u8 *cur = *cursor_ptr;
        scan_cursor = cur + prefix_skip;
        EnbOverlay_SkipTagArgs(&scan_cursor);
        *cursor_ptr = scan_cursor;
        return 0;
    }

    if (tag_ch == (u16)'c') {
        if ((gEnbBss_Buffer_483 & 1U) != 0U) {
            EnbOverlay_ApplyColorMask(ctx, 0U, 0U, 1);
            {
                u32 mask = (u32)gEnbBss_Buffer_482;
                s32 i;
                for (i = 0; i < 4; i++) {
                    ctx->active_colors[i] = (ctx->base_colors[i] & mask) | (ctx->active_colors[i] & (~mask));
                }
            }
        } else {
            const u8 *cur = *cursor_ptr;
            u32 packed;

            scan_cursor = cur + prefix_skip;
            err = EnbOverlay_ParseHexByte(&scan_cursor, &rgba_bytes[0]);
            if (err < 0) {
                return err;
            }
            cur = scan_cursor;
            scan_cursor = cur + prefix_skip;
            err = EnbOverlay_ParseHexByte(&scan_cursor, &rgba_bytes[1]);
            if (err < 0) {
                return err;
            }
            cur = scan_cursor;
            scan_cursor = cur + prefix_skip;
            err = EnbOverlay_ParseHexByte(&scan_cursor, &rgba_bytes[2]);
            if (err < 0) {
                return err;
            }
            cur = scan_cursor;
            scan_cursor = cur + prefix_skip;
            rgba_bytes[3] = 0U;

            packed = (u32)rgba_bytes[0] | ((u32)rgba_bytes[1] << 8) |
                     ((u32)rgba_bytes[2] << 16) | ((u32)rgba_bytes[3] << 24);
            EnbOverlay_ApplyColorMask(ctx, packed, (u32)gEnbBss_Buffer_482, 0);
            EnbOverlay_SkipTagArgs(&scan_cursor);
            *cursor_ptr = scan_cursor;
        }
        gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xFEU) | (((gEnbBss_Buffer_483 & 1U) == 0U) ? 1U : 0U));
        return 0;
    }

    if (tag_ch == (u16)'a') {
        if ((((u32)gEnbBss_Buffer_483 >> 1) & 1U) != 0U) {
            u32 mask = (u32)gEnbBss_Buffer_482;
            s32 i;
            for (i = 0; i < 4; i++) {
                ctx->active_colors[i] = (ctx->base_colors[i] & (~mask)) | (ctx->active_colors[i] & mask);
            }
        } else {
            const u8 *cur = *cursor_ptr;
            u32 packed;

            rgba_bytes[0] = 0U;
            rgba_bytes[1] = 0U;
            rgba_bytes[2] = 0U;
            scan_cursor = cur + prefix_skip;
            err = EnbOverlay_ParseHexByte(&scan_cursor, &rgba_bytes[3]);
            if (err < 0) {
                return err;
            }
            packed = ((u32)rgba_bytes[3]) << 24;
            EnbOverlay_ApplyColorMask(ctx, packed, ~(u32)gEnbBss_Buffer_482, 0);
            EnbOverlay_SkipTagArgs(&scan_cursor);
            *cursor_ptr = scan_cursor;
        }
        gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xFDU) | (((((u32)gEnbBss_Buffer_483 >> 1) & 1U) == 0U) ? 2U : 0U));
        return 0;
    }

    if (tag_ch == (u16)'b') {
        u32 next_bold = ((((u32)gEnbBss_Buffer_483 >> 2) & 1U) == 0U) ? 1U : 0U;
        gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xFBU) | (next_bold << 2));
        return 0;
    }

    if (tag_ch == (u16)'i') {
        u32 next_italic = ((((u32)gEnbBss_Buffer_483 >> 3) & 1U) == 0U) ? 1U : 0U;
        gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xF7U) | (next_italic << 3));
        return 0;
    }

    if (tag_ch == (u16)'r') {
        if ((((u32)gEnbBss_Buffer_483 >> 4) & 3U) == 0U) {
            const u8 *cur = *cursor_ptr;
            gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xCFU) | 0x20U);
            *cursor_ptr = cur + prefix_skip;
            if (save_color != 0) {
                f32 main_w = 0.0f;
                f32 ruby_w = 0.0f;
                u32 saved_colors[4];
                u8 saved_flags;
                s32 i;

                gEnbBss_Buffer_465 = EnbOverlay_GetCursorX();
                err = EnbOverlayText_MeasureLayout(
                    &main_w,
                    &ruby_w,
                    NULL,
                    *cursor_ptr,
                    (s32)']',
                    0,
                    NULL);
                if (err < 0) {
                    return err;
                }

                saved_flags = gEnbBss_Buffer_483;
                for (i = 0; i < 4; i++) {
                    saved_colors[i] = ctx->active_colors[i];
                }
                gEnbBss_Buffer_483 = (u8)(gEnbBss_Buffer_483 & 0xCFU);
                {
                    const u8 *ruby_bytes = *cursor_ptr;
                    err = EnbOverlayText_MeasureLayout(
                        &ruby_w,
                        &ruby_w,
                        NULL,
                        ruby_bytes + prefix_skip,
                        (s32)'#',
                        (s32)'r',
                        NULL);
                }
                if (err < 0) {
                    return err;
                }

                for (i = 0; i < 4; i++) {
                    ctx->active_colors[i] = saved_colors[i];
                }
                gEnbBss_Buffer_483 = saved_flags;
                if ((ctx->align_flags & 8U) != 0U) {
                    EnbOverlay_SetCursorX(EnbOverlay_GetCursorX() + ((main_w - ruby_w) / 2.0f));
                }
            } else {
                scan_cursor = *cursor_ptr;
                EnbOverlay_SkipTagArgs(&scan_cursor);
                *cursor_ptr = scan_cursor;
                gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & 0xCFU) | 0x10U);
            }
        } else {
            gEnbBss_Buffer_483 = (u8)(gEnbBss_Buffer_483 & 0xCFU);
        }
        return 0;
    }

    return -3;
}

/* 0x00207AE0 */
s32 EnbOverlayText_MeasureLayout(
    f32 *out_max_w,
    f32 *out_h,
    f32 *out_line_widths,
    const void *text_ptr,
    s32 stop_ch1,
    s32 stop_ch2,
    const void *clip_rect
) {
    EnbOverlayFontCtx *ctx = gEnbBss_Buffer_458;
    const void *cursor = text_ptr;
    const f32 *clip = clip_rect;
    f32 line_w = 0.0f;
    f32 italic_overhang;
    f32 bold_add = (f32)(((u32)gEnbBss_Buffer_483 >> 2) & 1U);
    f32 prev_spacing;
    u16 stop1 = (u16)stop_ch1;
    u16 stop2 = (u16)stop_ch2;

    italic_overhang = ctx->width_scales[0] * (ctx->scale_x_base * (f32)(((u32)gEnbBss_Buffer_483 >> 3) & 1U));
    {
        s32 sp_slot = ((((u32)gEnbBss_Buffer_483 >> 4) & 3U) == 2U) ? 1 : 0;
        prev_spacing = ctx->glyph_spacing[sp_slot];
    }
    (void)bold_add;

    EnbOverlay_SelectCharReaders(ctx);
    EnbOverlay_SetupCharMetrics(ctx);
    *out_max_w = 0.0f;
    *out_h = gEnbBss_Buffer_490;

    for (;;) {
        u16 ch = s_overlay_read_char(&cursor);
        u16 peek_ch = s_overlay_peek_char(cursor);

        if (ch == stop1 && (stop_ch2 == 0 || peek_ch == stop2)) {
            const u8 *end_bytes = cursor;
            const u8 *start_bytes = text_ptr;
            f32 trimmed = line_w - prev_spacing;
            if (trimmed > *out_max_w) {
                *out_max_w = trimmed;
            }
            *out_max_w += italic_overhang;
            if (out_line_widths != NULL) {
                *out_line_widths = trimmed;
            }
            return (s32)(end_bytes - start_bytes);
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
            *out_h += gEnbBss_Buffer_490;
            continue;
        }

        if (ch == (u16)'#') {
            if (peek_ch == (u16)'#') {
                s_overlay_read_char(&cursor);
            } else {
                s32 tag_res = EnbOverlayText_ParseEscapeTag(&cursor, 0);
                if (tag_res < 0) {
                    return tag_res;
                }
                continue;
            }
        }

        {
            const EnbOverlayGlyphInfo *glyph = EnbOverlayFont_FindGlyph(ch);
            s32 sp_slot;
            f32 advance_x;
            f32 w_scale;

            if (glyph == NULL) {
                glyph = EnbOverlayFont_FindGlyph((u16)(s32)(s8)(u8)gEnbBss_Buffer_496);
                if (glyph == NULL) {
                    continue;
                }
            }

            sp_slot = ((((u32)gEnbBss_Buffer_483 >> 4) & 3U) == 2U) ? 1 : 0;
            w_scale = ctx->width_scales[sp_slot];
            bold_add = (f32)(((u32)gEnbBss_Buffer_483 >> 2) & 1U);
            advance_x = bold_add + (w_scale * (f32)(glyph->width + glyph->advance_extra));

            if (clip != NULL && (line_w + advance_x) > (clip[2] - clip[0])) {
                if ((ctx->align_flags & 3U) == 0U) {
                    return -8;
                }
                {
                    f32 trimmed = line_w - prev_spacing;
                    if (trimmed > *out_max_w) {
                        *out_max_w = trimmed;
                    }
                    if (out_line_widths != NULL) {
                        *out_line_widths = trimmed;
                        out_line_widths += 1;
                    }
                    line_w = 0.0f;
                    *out_h += gEnbBss_Buffer_490;
                    if ((*out_h + gEnbBss_Buffer_490) > (clip[3] - clip[1])) {
                        return -8;
                    }
                }
            }

            sp_slot = ((((u32)gEnbBss_Buffer_483 >> 4) & 3U) == 2U) ? 1 : 0;
            prev_spacing = ctx->glyph_spacing[sp_slot];
            line_w += advance_x + prev_spacing;
        }
    }
}

/* 0x00207F80 */
s32 EnbOverlayFont_MeasureTextWidth(const char *str) {
    const void *cursor = str;
    s32 count = 0;
    s32 cr_seen = 1;

    if (str == NULL) {
        return 0;
    }

    for (;;) {
        u16 ch = s_overlay_read_char(&cursor);
        if (ch == 0U) {
            return count;
        }
        if (ch == (u16)'#') {
            count += 1;
            continue;
        }
        if (ch == (u16)'\n') {
            if (cr_seen != 0) {
                count += 1;
                cr_seen = 0;
            }
            count += 1;
            continue;
        }
        if (cr_seen != 0) {
            count += 1;
        }
        cr_seen = 0;
    }
}
