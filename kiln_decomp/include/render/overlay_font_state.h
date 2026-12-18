#ifndef ENB_RENDER_OVERLAY_FONT_STATE_H
#define ENB_RENDER_OVERLAY_FONT_STATE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbOverlayFontRange {
    u32 start_code;         /* +0x00 */
    u32 end_code;           /* +0x04 */
    u32 first_glyph_index;  /* +0x08 */
} EnbOverlayFontRange;

typedef struct EnbOverlayGlyphEntry {
    f32 uv_rect[4];         /* +0x00 */
    s16 width;              /* +0x10 */
    s16 bearing_x;          /* +0x12 */
    s16 advance_extra;      /* +0x14 */
    s16 height;             /* +0x16 */
} EnbOverlayGlyphEntry;

typedef struct EnbOverlayFontTableDesc {
    u8 header_00[0x08];     /* +0x00 */
    s16 glyph_height;       /* +0x08 */
    u8 pad_0a[0x06];        /* +0x0A */
    s16 range_count;        /* +0x10 */
    s16 pad_12;             /* +0x12 */
    u32 range_ptr;          /* +0x14 (relocated in place on guest) */
    u32 glyph_ptr;          /* +0x18 (relocated in place on guest) */
    u8 is_utf16;            /* +0x1C */
    u8 pad_1d[3];           /* +0x1D */
} EnbOverlayFontTableDesc;

typedef struct EnbOverlayFontStateCtx {
    u32 tex_slots[16];      /* +0x00..+0x3C */
    u32 active_font_ptr;    /* +0x40 */
    u32 base_colors[4];     /* +0x44..+0x50 */
    u32 active_colors[4];   /* +0x54..+0x60 */
    f32 line_spacing;       /* +0x64 */
    u8 pad_68[0x10];        /* +0x68..+0x74 */
    f32 scale_x;            /* +0x78 */
    f32 scaled_step_x;      /* +0x7C */
    f32 width_step_x;       /* +0x80 */
    f32 scale_y;            /* +0x84 */
    f32 scaled_step_y;      /* +0x88 */
    f32 width_step_y;       /* +0x8C */
    u32 pad_90;             /* +0x90 */
    u8 align_mode_flags;    /* +0x94 */
    u8 pad_95[0x43];        /* +0x95..+0xD7 */
} EnbOverlayFontStateCtx;

typedef union EnbOverlayVaSlot {
    u64 raw;
    u32 ptr32;
} EnbOverlayVaSlot;

typedef struct EnbOverlayVec4Guest32 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} EnbOverlayVec4Guest32;

void EnbOverlayFont_MeasureTextBounds(f32 *out_w, f32 *out_h, const char *str, s32 max_len);
void EnbOverlayFont_GetCursor(f32 *out_x, f32 *out_y);
void EnbDebugViewport_SetScissorFloat(f32 x, f32 y, f32 w, f32 h);
void EnbOverlayFont_SetAlignAndMode(s32 flags);
void EnbOverlayFont_SetScale(f32 sx, f32 sy);
void EnbOverlayFont_SetRgbaU32(u32 rgba);
void EnbOverlayFont_AdvanceLine(f32 dy);
const void *EnbOverlayFont_FindGlyph(u16 char_code);
void EnbOverlayFont_SetTexSlot(s32 slot, void *font_desc);
void EnbGsPrint_SetFontTexture(const void *tm2_data);
void EnbOverlayFont_SelectContext(void *font_ctx);
void EnbGsPrint_BuildFontTexCtx(void *draw_ctx);
void EnbVec4f_SetXYZW(void *out_vec4, f32 x, f32 y, f32 z, f32 w);
s32 EnbOverlayText_FormatVa(void *dst, const char *fmt, void *va_raw);
void EnbOverlayFont_PushGhostCamPreset(void *view);

#endif /* ENB_RENDER_OVERLAY_FONT_STATE_H */
