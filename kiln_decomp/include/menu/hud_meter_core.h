#ifndef ENB_MENU_HUD_METER_CORE_H
#define ENB_MENU_HUD_METER_CORE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbHudFontRange {
    u32 start_code;         /* +0x00 */
    u32 end_code;           /* +0x04 */
    u32 first_glyph_index;  /* +0x08 */
} EnbHudFontRange;

typedef struct EnbHudGlyphEntry {
    f32 uv_rect[4];         /* +0x00 */
    s16 offset_x;           /* +0x10 */
    s16 width;              /* +0x12 */
    s16 advance_extra;      /* +0x14 */
    s16 tex_slot;           /* +0x16 */
} EnbHudGlyphEntry;

typedef struct EnbHudFontTableDesc {
    u8 header_00[0x08];     /* +0x00 */
    s16 glyph_height;       /* +0x08 */
    u8 pad_0a[0x06];        /* +0x0A */
    s16 range_count;        /* +0x10 */
    s16 pad_12;             /* +0x12 */
    u32 range_ptr;          /* +0x14 */
    u32 glyph_ptr;          /* +0x18 */
    u8 is_utf16;            /* +0x1C */
    u8 pad_1d[3];           /* +0x1D */
} EnbHudFontTableDesc;

typedef struct EnbHudFontCtx {
    u32 tex_slots[16];      /* +0x00..+0x3F */
    EnbHudFontTableDesc *font_desc; /* +0x40 */
    u32 base_colors[4];     /* +0x44..+0x53 */
    u32 active_colors[4];   /* +0x54..+0x63 */
    f32 scale_x_base;       /* +0x64 */
    f32 glyph_spacing[2];   /* +0x68..+0x6F */
    f32 gap_x;              /* +0x70 */
    f32 gap_y;              /* +0x74 */
    f32 width_scales[2];    /* +0x78..+0x7F */
    f32 raw_step_x;         /* +0x80 */
    f32 line_scale_x;       /* +0x84 */
    f32 line_scale_y;       /* +0x88 */
    f32 raw_step_y;         /* +0x8C */
    u32 pad_90;             /* +0x90 */
    u8 align_flags;         /* +0x94 */
    u8 pad_95[0x43];        /* +0x95..+0xD7 */
} EnbHudFontCtx;

typedef struct EnbHudDmaBatchState {
    u32 dma_start_ptr;      /* +0x00 */
    s32 buf_qwc_cap;        /* +0x04 */
    u32 dma_cur_ptr;        /* +0x08 */
    u32 last_tag_ptr;       /* +0x0C */
    u32 saved_head_ptr;     /* +0x10 */
    u32 pad_14;             /* +0x14 */
    u32 batch_head_ptr;     /* +0x18 */
    u16 batch_prim_count;   /* +0x1C */
    u16 frame_prim_count;   /* +0x1E */
    u16 state_flags_20;     /* +0x20 */
    u8 mode_flags;          /* +0x22 */
    u8 active_tex_slot;     /* +0x23 */
    u8 pad_24[0x1A];        /* +0x24..+0x3D */
    u16 batch_nest_depth;   /* +0x3E */
} EnbHudDmaBatchState;

typedef struct EnbHudFontBank {
    u32 tex_slots[38];      /* +0x00..+0x97 */
    EnbHudDmaBatchState batch; /* +0x98 */
} EnbHudFontBank;

typedef struct EnbHudTim2Desc {
    u32 magic_or_size;      /* +0x00 */
    u32 clut_offset;        /* +0x04 */
    u32 pad_08[2];          /* +0x08..+0x0F */
    u64 tex0_val;           /* +0x10 */
    u64 tex1_val;           /* +0x18 */
} EnbHudTim2Desc;

typedef struct EnbHudDmaTag {
    u32 tag_lo;             /* +0x00 */
    u32 next_addr;          /* +0x04 */
    u64 pad_qword;          /* +0x08 */
} EnbHudDmaTag;

typedef struct EnbHudVifDirect {
    u32 nop_words[3];       /* +0x00..+0x0B */
    u32 direct_cmd;         /* +0x0C */
} EnbHudVifDirect;

typedef struct EnbHudGifPair {
    u64 lo;
    u64 hi;
} EnbHudGifPair;

typedef struct EnbHudRgbaQ {
    u32 rgba;
    f32 q;
} EnbHudRgbaQ;

typedef struct EnbHudUvF32 {
    f32 u;
    f32 v;
} EnbHudUvF32;

typedef struct EnbHudScreenVtx {
    s16 gs_x;               /* +0x00 */
    s16 gs_y;               /* +0x02 */
    s32 gs_z;               /* +0x04 */
} EnbHudScreenVtx;

s32 EnbHudText_Utf8ToUcs2(u16 *out_u16, const void *in_utf8_raw);
s32 EnbHudText_Ucs2ToUtf8(void *out_utf8_raw, const u16 *in_u16);
void EnbHudFont_InitCharTables(void);
u16 EnbHudText_PeekSjis(const void *cursor_raw);
u16 EnbHudText_PeekU16(const void *cursor_raw);
u16 EnbHudText_ReadSjis(const void **cursor_io);
u16 EnbHudText_ReadU16(const void **cursor_io);
s32 EnbHudText_DrawGlyph(u16 char_code, const f32 *unused_line_widths);
s32 EnbHudText_RenderString(const f32 *rect4_f, const void *text_ptr, const f32 *line_widths);
void EnbHudText_DrawFmt(const char *fmt, f32 x, f32 y, ...);
s32 EnbHudText_ParseEscapeTag(const void **cursor_ptr, s32 save_color);
s32 EnbHudText_MeasureLayout(
    f32 *out_max_w,
    f32 *out_h,
    f32 *out_line_widths,
    const void *text_ptr,
    s32 stop_ch1,
    s32 stop_ch2,
    const void *clip_rect
);
s32 EnbHudFont_SetColorRgba(u32 rgba);
const void *EnbHudFont_FindGlyph(u16 char_code);
s32 EnbHudFont_SetTexSlot(s32 slot, void *font_desc);
s32 EnbHudFont_SetFontTable(void *font_table_raw);
void *EnbHudFont_SelectContext(void *font_ctx_raw);
s32 EnbHudFont_InitContext(void *font_ctx_raw);
void EnbHudDma_EmitTexRun(const void *tex_data_raw, s32 tbp, s32 tbw, s32 psm, s32 w, s32 h);
void EnbHudDma_UploadTim2(const void *tim2_raw);
void EnbHudFont_Noop(void *unused_arg);
void EnbHudFont_SetActiveBank(void *bank_raw);
void EnbHudDma_EmitClippedQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4,
    f32 slant_x
);
void EnbHudDma_EmitSpriteQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4
);
void EnbHudDma_FlushChain(void);

#endif /* ENB_MENU_HUD_METER_CORE_H */
