#ifndef ENB_MENU_HUD_METER_WIDGETS_H
#define ENB_MENU_HUD_METER_WIDGETS_H

#include "common.h"
#include "types/all_types.h"

typedef union EnbHudDmaQword {
    struct {
        u64 lo;
        u64 hi;
    } q;
    u32 w[4];
    u8 b[16];
} EnbHudDmaQword;

typedef struct EnbHudDmaState {
    void *buf_start_00;       /* +0x00 */
    u32 buf_size_04;          /* +0x04 */
    void *cur_ptr_08;         /* +0x08 */
    void *pkt_start_0c;       /* +0x0C */
    u32 cur_state_10;         /* +0x10 */
    u32 reserved_14;          /* +0x14 */
    u32 saved_18;             /* +0x18 */
    u16 count_1c;             /* +0x1C */
    u16 prim_count_1e;        /* +0x1E */
    u16 state_flags;          /* +0x20 */
    u8 flags_22;              /* +0x22 */
    u8 last_font_id_23;       /* +0x23 */
    u8 reserved_24[0x1A];     /* +0x24 */
    u16 depth_3e;             /* +0x3E */
} EnbHudDmaState;

typedef struct EnbHudRect4f {
    f32 x;
    f32 y;
    f32 w;
    f32 h;
} EnbHudRect4f;

typedef union EnbHudVaSlot {
    u64 raw;
    u32 ptr32;
} EnbHudVaSlot;

typedef struct EnbHudKeyframeColor {
    u8 reserved_10[0x0C];
    u8 rgba[4];
} EnbHudKeyframeColor;

typedef union EnbHudKeyframePayload {
    f32 rect[4];
    EnbHudKeyframeColor color;
} EnbHudKeyframePayload;

typedef struct EnbHudKeyframe {
    u32 tick;                 /* +0x00 */
    u32 reserved_04;          /* +0x04 */
    u8 stop_flag;             /* +0x08 */
    u8 ease_mode;             /* +0x09 */
    u8 reserved_0a[6];        /* +0x0A */
    EnbHudKeyframePayload payload;
} EnbHudKeyframe;

typedef f32 (*EnbHudEaseFn)(const void *kf_raw, u32 tick);

typedef struct EnbHudTimelineHeader {
    u16 track_counts[2];      /* +0x00 */
    u8 reserved_04;           /* +0x04 */
    u8 align_flags_05;        /* +0x05 */
    u16 reserved_06;          /* +0x06 */
    u32 track_offsets[2];     /* +0x08 */
    u32 reserved_10;          /* +0x10 */
    u32 start_delay_14;       /* +0x14 */
} EnbHudTimelineHeader;

typedef struct EnbHudQuadVert {
    f32 x;                    /* +0x00 */
    f32 y;                    /* +0x04 */
    f32 z;                    /* +0x08 */
    f32 w;                    /* +0x0C */
    u32 color_abgr;           /* +0x10 */
    f32 u;                    /* +0x14 */
    f32 v;                    /* +0x18 */
} EnbHudQuadVert;

typedef struct EnbHudQuadVerts {
    EnbHudQuadVert v[4];
} EnbHudQuadVerts;

typedef struct EnbHudWidgetDesc {
    u32 reserved_00;          /* +0x00 */
    u8 kind_04;               /* +0x04 */
    u8 align_flags_05;        /* +0x05 */
    u16 reserved_06;          /* +0x06 */
    u32 timeline_off_08;      /* +0x08 */
    u32 trail_off_0c;         /* +0x0C */
    u32 tex_off_10;           /* +0x10 */
    u8 reserved_14[0x0C];     /* +0x14 */
    u16 uv_u0_20;             /* +0x20 */
    u16 uv_v0_22;             /* +0x22 */
    u16 uv_w_24;              /* +0x24 */
    u16 uv_h_26;              /* +0x26 */
    u8 reserved_28[4];        /* +0x28 */
    s8 color_follow_2c;       /* +0x2C */
    u8 reserved_2d[0x13];     /* +0x2D */
} EnbHudWidgetDesc;

typedef void (*EnbHudWidgetEvalFn)(void *widget_raw);
typedef void (*EnbHudWidgetDrawFn)(void *widget_raw);

typedef struct EnbHudWidgetNode {
    struct EnbHudWidgetNode *next_00; /* +0x00 */
    const EnbHudWidgetDesc *desc_04;  /* +0x04 */
    EnbHudWidgetEvalFn eval_08;       /* +0x08 */
    EnbHudWidgetDrawFn draw_0c;       /* +0x0C */
    const void *timeline_10;          /* +0x10 */
    const void *trail_data_14;        /* +0x14 */
    const void *tex_or_text_18;       /* +0x18 */
    s32 hidden_1c;                    /* +0x1C */
    union {
        struct {
            EnbVec2f base_pos_20;     /* +0x20 */
            u8 reserved_28[8];        /* +0x28 */
            u8 rgba_30[4];            /* +0x30 */
            u8 trail_init_34;         /* +0x34 */
            u8 reserved_35[11];       /* +0x35 */
            EnbVec2f pts_40[8];       /* +0x40..+0x7F */
        } trail;
        struct {
            EnbVec2f pos_20[4];       /* +0x20..+0x3F */
            u8 rgba_40[4][4];         /* +0x40..+0x4F */
            EnbVec2f uv_50[4];        /* +0x50..+0x6F */
            u8 reserved_70[0x10];     /* +0x70..+0x7F */
        } quad;
        struct {
            u8 reserved_20[0x30];     /* +0x20..+0x4F */
            EnbVec2f uv0_50;          /* +0x50 */
            EnbVec2f uv1_58;          /* +0x58 */
            EnbVec2f uv2_60;          /* +0x60 */
            EnbVec2f uv3_68;          /* +0x68 */
            u8 reserved_70[0x10];     /* +0x70..+0x7F */
        } uv_init;
    } body;
} EnbHudWidgetNode;

typedef struct EnbHudAnimHeader {
    u32 reserved_00;          /* +0x00 */
    u32 duration_04;          /* +0x04 */
    u16 widget_count_08;      /* +0x08 */
    u8 reserved_0a;           /* +0x0A */
    u8 fps_mode_0b;           /* +0x0B */
    u32 tex_table_off_0c;     /* +0x0C */
} EnbHudAnimHeader;

typedef struct EnbHudAnimTexTable {
    u32 slot_a_off[3];        /* +0x00 */
    u32 reserved_0c;          /* +0x0C */
    u32 slot_b_off[3];        /* +0x10 */
} EnbHudAnimTexTable;

typedef struct EnbHudAnimRuntime {
    f32 cur_tick_00;          /* +0x00 (0x002BF770) */
    f32 frame_step_04;        /* +0x04 (0x002BF774) */
    const EnbHudAnimHeader *hdr_08;   /* +0x08 (0x002BF778) */
    const void *desc_cursor_0c;       /* +0x0C (0x002BF77C) */
    u8 reserved_10[4];        /* +0x10 */
    u8 *work_cursor_14;       /* +0x14 (0x002BF784) */
    EnbHudWidgetNode *list_head_18;   /* +0x18 (0x002BF788) */
    u32 slot_a_ptrs_1c[3];    /* +0x1C (0x002BF78C) */
    u32 slot_b_ptrs_28[3];    /* +0x28 (0x002BF798) */
    u8 reserved_34[4];        /* +0x34 */
    f32 anchor_x_38;          /* +0x38 (0x002BF7A8) */
    f32 anchor_y_3c;          /* +0x3C (0x002BF7AC) */
    s32 trail_count_40;       /* +0x40 (0x002BF7B0) */
} EnbHudAnimRuntime;

typedef struct EnbHudTim2Header {
    u32 reserved_00;          /* +0x00 */
    u32 clut_offset_04;       /* +0x04 */
    u8 reserved_08[8];        /* +0x08 */
    u64 tex0_10;              /* +0x10 */
    u64 clut_tex0_18;         /* +0x18 */
    u8 pixels_20[4];          /* +0x20 */
} EnbHudTim2Header;

void EnbHudDma_BeginTexturedSprite(void);
s32 EnbHudDma_FlushPacket(void);
s32 EnbHudDma_BeginBatch(void);
void EnbHudFont_DrawString(s32 tex_slot, const f32 *pos_rect4, const u32 *color_rgba, const f32 *uv_rect4, f32 slant_x);
void EnbHudDma_SetStateFlag(u8 bit_index, s32 value);
void EnbHudDma_InitBuffer(void *buf_ptr, u32 buf_size);
u32 EnbHudDma_CalcPacketSize(s32 count, s32 has_header);
void EnbHudRect_Set(void *rect_raw, f32 x, f32 y, f32 w, f32 h);
s32 EnbHudFont_VPrintf(void *font_ctx, const char *fmt, void *va_args);
f32 EnbHudEase_CubicIn(const void *kf_raw, u32 tick);
f32 EnbHudEase_CubicOut(const void *kf_raw, u32 tick);
f32 EnbHudEase_QuadIn(const void *kf_raw, u32 tick);
f32 EnbHudEase_QuadOut(const void *kf_raw, u32 tick);
f32 EnbHudEase_Linear(const void *kf_raw, u32 tick);
void EnbHudTimeline_EvalQuad(u32 tick, const void *kf_raw, void *out_verts_raw, u8 align_flags);
s32 EnbHudTimeline_EvalFrame(u32 tick, const void *tl_raw, void *out_verts_raw);
void EnbHudMeterTrail_Update(void *widget_raw);
void EnbHudQuad_SubmitSpr(const void *widget_raw);
void EnbHudMeterTrail_EvalTimeline(void *widget_raw);
void EnbHudQuadWidget_EvalTimeline(void *widget_raw);
void *EnbHudAnim_BuildWidgetList(void);
void EnbHudTrail_SetCount(u32 count);
s32 EnbHudAnim_StepAll(void);
s32 EnbHudAnim_Open(const void *anim_raw, void *work_buf_raw);
s32 EnbHudAnim_GetHeaderAllocSize(const void *hdr_raw);
void EnbHudTex_UploadTm2(const void *tm2_raw, u64 *out_tex0, u64 *out_clut_tex0);
void EnbHudSpr_DrawQuad(const void *rect_raw, const void *uv_raw, const void *widget_raw);
void EnbHudFont_UpdateCursorBounds(void *min_ptr, void *max_ptr);
void EnbHudFont_MeasureText(f32 *out_w, f32 *out_h, const void *text_ptr);
void EnbHudFont_SetSpacing(f32 x_gap, f32 y_gap);
void EnbHudFont_SetAlignFlags(u32 flags);
void EnbHudFont_DrawTextAt(s32 x, s32 y, const void *text_ptr);
void EnbHudFont_EndBatch(void);
void EnbHudFont_BeginBatch(void);
void EnbHudFont_SelectSlot(void *slot_a, void *slot_b);
void EnbHudFont_InitSystem(void);

#endif /* ENB_MENU_HUD_METER_WIDGETS_H */
