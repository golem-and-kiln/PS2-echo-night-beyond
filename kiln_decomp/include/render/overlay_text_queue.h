#ifndef ENB_RENDER_OVERLAY_TEXT_QUEUE_H
#define ENB_RENDER_OVERLAY_TEXT_QUEUE_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local internal structures (not used in exported prototypes) */

typedef struct EnbOverlayFontDesc {
    u8 reserved_00[0x08];
    s16 glyph_height;
    u8 reserved_0a[0x12];
    u8 is_utf16;
    u8 reserved_1d[3];
} EnbOverlayFontDesc;

typedef struct EnbOverlayFontCtx {
    u8 reserved_00[0x40];
    EnbOverlayFontDesc *font_desc;
    u32 base_colors[4];
    u32 active_colors[4];
    f32 scale_x_base;
    f32 glyph_spacing[2];
    f32 gap_x;
    f32 gap_y;
    f32 width_scales[2];
    f32 reserved_80;
    f32 glyph_scale_x;
    f32 glyph_scale_y;
    u8 reserved_8c[0x08];
    u8 align_flags;
    u8 pad_95[3];
} EnbOverlayFontCtx;

typedef struct EnbOverlayGlyphInfo {
    f32 uv_rect[4];
    s16 width;
    s16 bearing_x;
    s16 advance_extra;
    s16 height;
} EnbOverlayGlyphInfo;

/* Exported function prototypes */
void EnbOverlayFont_InitCharTables(void);
u16 EnbOverlayText_PeekSjis(const void *cursor_raw);
u16 EnbOverlayText_PeekU16(const void *cursor_raw);
u16 EnbOverlayText_ReadSjis(const void **cursor_io);
u16 EnbOverlayText_ReadU16(const void **cursor_io);
s32 EnbOverlayText_DrawGlyph(u16 char_code, f32 *cursor_x_io, f32 alpha);
s32 EnbOverlayText_RenderString(const void *rect4_f, const void *text_ptr, const f32 *line_widths);
s32 EnbOverlayText_EnqueueVec4fFmt(void *pos4_or_rect, const char *fmt, ...);
void EnbOverlayText_EnqueueFmt(const char *fmt, f32 x, f32 y, ...);
s32 EnbOverlayText_ParseEscapeTag(const void **cursor_ptr, s32 save_color);
s32 EnbOverlayText_MeasureLayout(
    f32 *out_max_w,
    f32 *out_h,
    f32 *out_line_widths,
    const void *text_ptr,
    s32 stop_ch1,
    s32 stop_ch2,
    const void *clip_rect
);
s32 EnbOverlayFont_MeasureTextWidth(const char *str);

#endif
