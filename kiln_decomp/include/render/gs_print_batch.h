#ifndef ENB_RENDER_GS_PRINT_BATCH_H
#define ENB_RENDER_GS_PRINT_BATCH_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGsPrintViewCtx {
    u8 pad_00[0x120];
    f32 width_120;          /* +0x120 */
    f32 height_124;         /* +0x124 */
    u8 pad_128[0x3C];
    f32 offset_x_164;       /* +0x164 */
    f32 offset_y_168;       /* +0x168 */
} EnbGsPrintViewCtx;

typedef struct EnbGsPrintBatchState {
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
} EnbGsPrintBatchState;

typedef struct EnbGsPrintFontBank {
    u32 tex_slots[38];      /* +0x00..+0x97 */
    EnbGsPrintBatchState batch; /* +0x98 */
} EnbGsPrintFontBank;

typedef struct EnbGsPrintTim2Header {
    u32 magic_or_size;      /* +0x00 */
    u32 clut_offset;        /* +0x04 */
    u32 pad_08[2];          /* +0x08..+0x0F */
    u64 tex0_val;           /* +0x10 */
    u64 clamp_val;          /* +0x18 */
} EnbGsPrintTim2Header;

typedef struct EnbGsPrintDmaTag {
    u32 tag_lo;             /* +0x00 */
    u32 next_addr;          /* +0x04 */
    u64 pad_qword;          /* +0x08 */
} EnbGsPrintDmaTag;

typedef struct EnbGsPrintVifDirect {
    u32 nop_words[3];       /* +0x00..+0x0B */
    u32 direct_cmd;         /* +0x0C */
} EnbGsPrintVifDirect;

typedef struct EnbGsPrintGifPair {
    u64 lo;
    u64 hi;
} EnbGsPrintGifPair;

typedef struct EnbGsPrintRgbaQ {
    u32 rgba;
    f32 q;
} EnbGsPrintRgbaQ;

typedef struct EnbGsPrintUvF32 {
    f32 u;
    f32 v;
} EnbGsPrintUvF32;

typedef struct EnbGsPrintScreenVtx {
    s16 gs_x;               /* +0x00 */
    s16 gs_y;               /* +0x02 */
    s32 gs_z;               /* +0x04 */
} EnbGsPrintScreenVtx;

void EnbGsPrint_SetActiveDrawView(void *view_ctx);
void EnbGsPrint_SetActiveTexBank(void *bank_ptr);
void EnbGsPrint_EmitClippedSpriteQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4,
    f32 slant_x
);
void EnbGsPrint_EmitOpaqueSpriteQuad(
    s32 tex_slot,
    const f32 *pos_rect4,
    const u32 *color_rgba,
    const f32 *uv_rect4
);
void EnbGsPrint_UploadTim2Slot(const void *tim2_slot, u64 *out_tex0, u64 *out_clamp);
void EnbGsPrint_FlushDmaChain(void);
void EnbGsPrint_EmitInitStateTag(void);
void *EnbGsPrint_WriteScreenVertex(void *out_vtx, f32 x, f32 y, f32 z);
void *EnbOverlayGs_EndBatch(void);
void EnbOverlayGs_BeginBatch(void);
void EnbOverlayFont_EmitGlyph(u16 char_code, void *pos2, void *color_rgba4, void *uv_rect4, f32 alpha);
void EnbGsPrint_ResetPaletteSlot(s32 slot_idx, s32 mode);
void EnbOverlayGs_SetFontBuffer(void *dma_start, s32 qwc_bytes);
u32 EnbGsPrint_CalcDrawListBytes(s32 char_capacity, s32 mode);

#endif /* ENB_RENDER_GS_PRINT_BATCH_H */
