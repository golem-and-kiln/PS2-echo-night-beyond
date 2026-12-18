#include "render/overlay_font_state.h"
#include "render/gs_print_batch.h"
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

static void EnbOverlayFont_WriteBssF32(void *dst, f32 value) {
    CRT__memcpy(dst, &value, sizeof(value));
}

static f32 EnbOverlayFont_ReadBssF32(const void *src) {
    f32 value = 0.0f;
    CRT__memcpy(&value, src, sizeof(value));
    return value;
}

static void EnbOverlayFont_SetModeBits(EnbOverlayFontStateCtx *ctx, u8 mask, u8 value) {
    ctx->align_mode_flags = (u8)((ctx->align_mode_flags & (u8)(~mask)) | (value & mask));
}

/* 0x00208050 */
void EnbOverlayFont_MeasureTextBounds(f32 *out_w, f32 *out_h, const char *str, s32 max_len) {
    EnbOverlayText_MeasureLayout(out_w, out_h, NULL, str, max_len, 0, NULL);
}

/* 0x00208070 */
void EnbOverlayFont_GetCursor(f32 *out_x, f32 *out_y) {
    *out_x = EnbOverlayFont_ReadBssF32(gEnbBss_Buffer_459);
    *out_y = gEnbBss_Buffer_460;
}

/* 0x00208090 */
void EnbDebugViewport_SetScissorFloat(f32 x, f32 y, f32 w, f32 h) {
    gEnbBss_Buffer_497 = x;
    gEnbBss_Buffer_498 = y;
    EnbOverlayFont_WriteBssF32(&gEnbBss_Buffer_480, w);
    EnbOverlayFont_WriteBssF32(&gEnbBss_Buffer_481, h);
}

/* 0x002080C0 */
void EnbOverlayFont_SetAlignAndMode(s32 flags) {
    EnbOverlayFontStateCtx *ctx = (EnbOverlayFontStateCtx *)gEnbBss_Buffer_458;

    EnbOverlayFont_SetModeBits(ctx, 0x03U, (u8)((flags >> 4) & 0x03));
    EnbOverlayFont_SetModeBits(ctx, 0x0CU, (u8)(((flags >> 6) & 0x03) << 2));
    EnbOverlayFont_SetModeBits(ctx, 0x10U, (u8)(((flags >> 8) & 0x01) << 4));
}

/* 0x00208150 */
void EnbOverlayFont_SetScale(f32 sx, f32 sy) {
    EnbOverlayFontStateCtx *ctx = (EnbOverlayFontStateCtx *)gEnbBss_Buffer_458;

    ctx->scale_x = sx;
    ctx->scale_y = sy;
    ctx->scaled_step_x = sx * ctx->width_step_x;
    ctx->scaled_step_y = sy * ctx->width_step_y;
}

/* 0x002081C0 */
void EnbOverlayFont_SetRgbaU32(u32 rgba) {
    EnbOverlayFontStateCtx *ctx = (EnbOverlayFontStateCtx *)gEnbBss_Buffer_458;
    s32 i;

    for (i = 0; i < 4; i++) {
        ctx->base_colors[i] = rgba;
    }
}

/* 0x00208220 */
void EnbOverlayFont_AdvanceLine(f32 dy) {
    f32 frac = dy - (f32)(s32)dy;
    f32 scaled = 128.0f * frac;
    u32 packed;

    EnbOverlayFont_WriteBssF32(&gEnbBss_Buffer_492, dy);
    if (scaled >= 2147483648.0f) {
        packed = (u32)(s32)(scaled - 2147483648.0f) | (1U << 31);
    } else {
        packed = (u32)(s32)scaled;
    }
    gEnbBss_Buffer_495 = (u8)packed;
}

/* 0x00208290 */
const void *EnbOverlayFont_FindGlyph(u16 char_code) {
    const EnbOverlayFontStateCtx *ctx = (const EnbOverlayFontStateCtx *)gEnbBss_Buffer_458;
    const EnbOverlayFontTableDesc *desc = (const EnbOverlayFontTableDesc *)(uptr)ctx->active_font_ptr;
    const EnbOverlayFontRange *ranges = (const EnbOverlayFontRange *)(uptr)desc->range_ptr;
    const EnbOverlayGlyphEntry *glyphs = (const EnbOverlayGlyphEntry *)(uptr)desc->glyph_ptr;
    s32 lo = 0;
    s32 hi = (s32)desc->range_count - 1;
    u32 code = (u32)char_code;

    while (lo <= hi) {
        s32 sum = lo + hi;
        s32 mid = (sum >= 0) ? (sum >> 1) : ((sum + 1) >> 1);
        const EnbOverlayFontRange *range = &ranges[mid];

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

/* 0x00208360 */
void EnbOverlayFont_SetTexSlot(s32 slot, void *font_desc) {
    EnbOverlayFontStateCtx *ctx = (EnbOverlayFontStateCtx *)gEnbBss_Buffer_458;

    ctx->tex_slots[slot] = (u32)(uptr)font_desc;
}

/* 0x00208380 */
void EnbGsPrint_SetFontTexture(const void *tm2_data) {
    EnbOverlayFontStateCtx *ctx = (EnbOverlayFontStateCtx *)gEnbBss_Buffer_458;
    EnbOverlayFontTableDesc *desc;
    f32 height_f;

    ctx->active_font_ptr = (u32)(uptr)tm2_data;
    desc = (EnbOverlayFontTableDesc *)(uptr)ctx->active_font_ptr;
    desc->range_ptr += (u32)(uptr)desc;
    desc->glyph_ptr += (u32)(uptr)desc;

    height_f = (f32)desc->glyph_height;
    gEnbBss_Buffer_463 = height_f;
    gEnbBss_Buffer_461 = height_f;
}

/* 0x00208410 */
void EnbOverlayFont_SelectContext(void *font_ctx) {
    gEnbBss_Buffer_458 = font_ctx;
    EnbGsPrint_SetActiveTexBank(font_ctx);
}

/* 0x00208450 */
void EnbGsPrint_BuildFontTexCtx(void *draw_ctx) {
    EnbOverlayFontStateCtx *ctx = (EnbOverlayFontStateCtx *)draw_ctx;
    u32 default_rgba = (1U << 31) | 0x00808080U;
    s32 i;

    CRT__memset(draw_ctx, 0, 0xD8);
    gEnbBss_Buffer_458 = draw_ctx;
    EnbGsPrint_SetActiveTexBank(draw_ctx);

    for (i = 0; i < 4; i++) {
        ctx->base_colors[i] = default_rgba;
        ctx->active_colors[i] = default_rgba;
    }

    ctx->scale_x = 1.0f;
    ctx->scale_y = 1.0f;
    ctx->scaled_step_x = ctx->scale_x * ctx->width_step_x;
    ctx->scaled_step_y = ctx->scale_y * ctx->width_step_y;
    ctx->width_step_x = 0.0f;
    ctx->width_step_y = 0.0f;
    ctx->scaled_step_x = ctx->scale_x * ctx->width_step_x;
    ctx->scaled_step_y = ctx->scale_y * ctx->width_step_y;
    ctx->line_spacing = 3.0f;

    EnbOverlayFont_SetModeBits(ctx, 0x03U, 0x00U);
    EnbOverlayFont_SetModeBits(ctx, 0x0CU, 0x00U);
    EnbOverlayFont_SetModeBits(ctx, 0x10U, 0x10U);

    if ((gEnbBss_Buffer_483 & 0x40U) == 0U) {
        EnbOverlayFont_InitCharTables();
        gEnbBss_Buffer_493 = NULL;
        EnbOverlayFont_WriteBssF32(&gEnbBss_Buffer_480, 512.0f);
        EnbOverlayFont_WriteBssF32(&gEnbBss_Buffer_481, 448.0f);
        EnbOverlayFont_WriteBssF32(&gEnbBss_Buffer_492, 100000.0f);
        gEnbBss_Buffer_495 = 0x80U;
        gEnbBss_Buffer_483 = (u8)((gEnbBss_Buffer_483 & (u8)(~0x40U)) | 0x40U);
        gEnbBss_Buffer_496 = 0x3F;
        gEnbBss_Buffer_482 = 0x00FFFFFF;
        EnbGsPrint_SetActiveDrawView(gEnbBss_Buffer_459);
    }
}

/* 0x0020A0C0 */
void EnbVec4f_SetXYZW(void *out_vec4, f32 x, f32 y, f32 z, f32 w) {
    EnbOverlayVec4Guest32 *vec = (EnbOverlayVec4Guest32 *)out_vec4;

    vec->x = x;
    vec->y = y;
    vec->z = z;
    vec->w = w;
}

/* 0x0020A0E0 */
s32 EnbOverlayText_FormatVa(void *dst, const char *fmt, void *va_raw) {
    char fmt_utf8[0x300];
    char out_utf8[0x300];
    char *out_cursor = out_utf8;
    EnbOverlayVaSlot *slots = (EnbOverlayVaSlot *)va_raw;
    const char *scan;
    s32 fmt_len;
    s32 in_spec = 0;
    s32 len_mod = 0;
    s32 vs_ret;

    fmt_len = EnbOverlayFont_Utf16ToUtf8(fmt_utf8, (const u16 *)fmt);
    if (fmt_len < 0) {
        return -11;
    }
    out_cursor += fmt_len;

    for (scan = fmt_utf8; *scan != '\0'; scan++) {
        s32 ch = (s32)*scan;

        if (ch == '%') {
            in_spec = (in_spec == 0) ? 1 : 0;
            len_mod = 0;
            continue;
        }
        if (in_spec == 0) {
            len_mod = 0;
            continue;
        }

        if (ch == 'h') {
            len_mod = 1;
            continue;
        }
        if (ch == 'L' || ch == 'l') {
            len_mod = 2;
            continue;
        }

        if (ch == 'G' || ch == 'g' || ch == 'f' || ch == 'E' || ch == 'e' ||
            ch == 'X' || ch == 'x' || ch == 'o' || ch == 'i' || ch == 'd' ||
            ch == 'u') {
            slots++;
            in_spec = 0;
            len_mod = 0;
            continue;
        }

        if (ch == 'S' || ch == 's') {
            const u16 *arg_u16;
            s32 conv_len;

            if ((len_mod & 2) != 0) {
                return -10;
            }
            arg_u16 = (const u16 *)(uptr)slots->ptr32;
            conv_len = EnbOverlayFont_Utf16ToUtf8(out_cursor, arg_u16);
            if (conv_len < 0) {
                return -11;
            }
            slots->ptr32 = (u32)(uptr)out_cursor;
            out_cursor += conv_len;
            slots++;
            in_spec = 0;
            len_mod = 0;
            continue;
        }

        if (ch == 'C' || ch == 'c') {
            char *mut_spec;
            s32 conv_len;

            if ((len_mod & 2) != 0) {
                return -10;
            }
            mut_spec = &fmt_utf8[scan - fmt_utf8];
            *mut_spec = 's';
            conv_len = EnbOverlayFont_Utf16ToUtf8(out_cursor, (const u16 *)slots);
            if (conv_len < 0) {
                return -11;
            }
            slots->ptr32 = (u32)(uptr)out_cursor;
            out_cursor += conv_len;
            slots++;
            in_spec = 0;
            len_mod = 0;
            continue;
        }

        in_spec = 0;
        len_mod = 0;
    }

    vs_ret = (s32)CRT__vsprintf(out_utf8, fmt_utf8, va_raw);
    if (vs_ret < 0) {
        return -9;
    }
    if (EnbOverlayFont_Utf8ToUtf16((u16 *)dst, out_utf8) < 0) {
        return -11;
    }
    return 0;
}

/* 0x0020A4A0 */
void EnbOverlayFont_PushGhostCamPreset(void *view) {
    EnbGhostCamView_PushAltPreset(view);
}
