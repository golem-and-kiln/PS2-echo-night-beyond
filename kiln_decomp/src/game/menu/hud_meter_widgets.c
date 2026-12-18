#include "menu/hud_meter_widgets.h"

#include "game_protos.h"
#include "globals.h"
#include "hw/ee_regs.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern s32 EnbHudText_Utf8ToUcs2(u16 *out_u16, const void *in_utf8_raw);
extern s32 EnbHudText_Ucs2ToUtf8(void *out_utf8_raw, const u16 *in_u16);
extern void EnbHudText_DrawFmt(const char *fmt, f32 x, f32 y, ...);
extern void EnbHudFont_CalcTextBounds(f32 *out_w, f32 *out_h, const void *text_ptr, s32 unused_flag);
extern void EnbHudFont_SyncCursorRange(void *min_ptr, void *max_ptr);
extern void EnbHudFont_ApplyAlignFlags(u32 flags);
extern void EnbHudFont_SetCharSpacing(f32 x_gap, f32 y_gap);
extern s32 EnbHudFont_SetColorRgba(u32 rgba);
extern s32 EnbHudFont_SetTexSlot(s32 slot, void *font_desc);
extern s32 EnbHudFont_SetFontTable(void *font_table_raw);
extern void *EnbHudFont_SelectContext(void *font_ctx_raw);
extern s32 EnbHudFont_InitContext(void *font_ctx_raw);
extern void EnbHudDma_UploadTim2(const void *tim2_raw);
extern void EnbHudDma_EmitClippedQuad( s32 tex_slot, const f32 *pos_rect4, const u32 *color_rgba, const f32 *uv_rect4, f32 slant_x );
extern void EnbHudDma_EmitSpriteQuad( s32 tex_slot, const f32 *pos_rect4, const u32 *color_rgba, const f32 *uv_rect4 );
extern void EnbHudDma_FlushChain(void);

static u8 *s_enb_hud_work_cursor = NULL;
static EnbHudWidgetNode *s_enb_hud_list_head = NULL;
static void *s_enb_hud_slot_a[3] = {NULL, NULL, NULL};
static void *s_enb_hud_slot_b[3] = {NULL, NULL, NULL};
static void *s_enb_hud_dma_buf_ptr = NULL;

static EnbHudDmaState *enb_hud_get_dma_state(void) {
    u8 *gp_base = (u8 *)gEnbGp_State_3;
    gEnbGp_State_2 = gp_base + 0x98;
    return (EnbHudDmaState *)gEnbGp_State_2;
}

static f32 enb_hud_read_f32(const void *src) {
    f32 val = 0.0f;
    CRT__memcpy(&val, src, sizeof(f32));
    return val;
}

static void enb_hud_write_f32(void *dst, f32 val) {
    CRT__memcpy(dst, &val, sizeof(f32));
}

static f32 enb_hud_u32_bits_to_f32(u32 bits) {
    f32 val = 0.0f;
    CRT__memcpy(&val, &bits, sizeof(f32));
    return val;
}

static u32 enb_hud_f32_to_u32_bits(f32 val) {
    u32 bits = 0U;
    CRT__memcpy(&bits, &val, sizeof(u32));
    return bits;
}

static EnbHudEaseFn enb_hud_lookup_ease_fn(u8 ease_mode) {
    static const EnbHudEaseFn k_ease_table[5] = {
        EnbHudEase_Linear,
        EnbHudEase_QuadOut,
        EnbHudEase_QuadIn,
        EnbHudEase_CubicOut,
        EnbHudEase_CubicIn
    };

    if (ease_mode < 5U) {
        return k_ease_table[ease_mode];
    }
    return NULL;
}

static void enb_hud_wait_gs_dma2(void) {
    while ((EE_D2_CHCR & 0x100U) != 0U || (EE_GIF_STAT & 0xC00U) != 0U) {
    }
}

static void enb_hud_upload_gs_image(
    s32 tbp, s32 tbw, s32 psm, s32 x, s32 y, s32 w, s32 h, const void *pixels) {
    u32 load_pkt[24];

    sceGsSetDefLoadImage(load_pkt, tbp, tbw, psm, x, y, w, h);
    FlushCache(0);
    sceGsExecLoadImage(load_pkt, pixels);
    enb_hud_wait_gs_dma2();
}

static void enb_hud_unpack_abgr_to_bytes(u32 abgr, u8 out_bytes[4]) {
    out_bytes[0] = (u8)(abgr & 0xFFU);
    out_bytes[1] = (u8)((abgr >> 8) & 0xFFU);
    out_bytes[2] = (u8)((abgr >> 16) & 0xFFU);
    out_bytes[3] = (u8)((abgr >> 24) & 0xFFU);
}

static u32 enb_hud_pack_rgba_u32(const u8 rgba[4]) {
    return ((u32)rgba[3] << 24) | ((u32)rgba[2] << 16) | ((u32)rgba[1] << 8) | (u32)rgba[0];
}

/* 0x00264050 */
void EnbHudDma_BeginTexturedSprite(void) {
    EnbHudDmaState *state = enb_hud_get_dma_state();
    u32 qwc = 4U;
    EnbHudDmaQword *pkt;
    u32 ctx2;

    if (state->buf_start_00 == NULL) {
        return;
    }

    if ((state->flags_22 & 1U) == 0U) {
        qwc = 5U;
    }

    pkt = (EnbHudDmaQword *)state->cur_ptr_08;
    state->pkt_start_0c = pkt;

    pkt->w[0] = 0x20000000U | (qwc & 0xFFFFU);
    pkt->w[1] = (u32)(uptr)&pkt[qwc + 1U];
    pkt->q.hi = 0ULL;
    pkt++;

    state = (EnbHudDmaState *)gEnbGp_State_2;
    if ((state->flags_22 & 1U) == 0U) {
        pkt->w[0] = 0U;
        pkt->w[1] = 0U;
        pkt->w[2] = 0U;
        pkt->w[3] = 0x51000004U;
        pkt++;
    }

    pkt[0].q.lo = (pkt[0].q.lo & 0x00000000FFFF0000ULL) | 0x1000000000008003ULL;
    pkt[0].q.hi = 0x0EULL;

    state = (EnbHudDmaState *)gEnbGp_State_2;
    ctx2 = ((u32)state->flags_22 >> 1) & 1U;

    pkt[1].q.lo = 5ULL;
    pkt[1].q.hi = (ctx2 != 0U) ? 9ULL : 8ULL;

    pkt[2].q.lo = 0x00031001ULL;
    pkt[2].q.hi = (ctx2 != 0U) ? 0x48ULL : 0x47ULL;

    pkt[3].q.lo = 0x48ULL;
    pkt[3].q.hi = (ctx2 != 0U) ? 0x43ULL : 0x42ULL;

    state->cur_ptr_08 = &pkt[4];
}

/* 0x002642B0 */
s32 EnbHudDma_FlushPacket(void) {
    EnbHudDmaState *state = enb_hud_get_dma_state();
    u16 depth = state->depth_3e;
    EnbHudDmaQword *pkt;

    if (depth == 0U) {
        return 0;
    }

    depth = (u16)(depth - 1U);
    state->depth_3e = depth;
    if ((s16)depth > 0) {
        return 0;
    }

    state = enb_hud_get_dma_state();
    pkt = (EnbHudDmaQword *)state->pkt_start_0c;
    pkt->w[0] = (pkt->w[0] & 0x8FFFFFFFU) | (((state->flags_22 & 1U) == 0U) ? 0x60000000U : 0x70000000U);
    pkt->w[1] = 0U;

    state = (EnbHudDmaState *)gEnbGp_State_2;
    if ((state->flags_22 & 1U) == 1U && (s16)state->count_1c > 0) {
        EnbHudDma_FlushChain();
    }
    return 0;
}

/* 0x002643B0 */
s32 EnbHudDma_BeginBatch(void) {
    EnbHudDmaState *state = enb_hud_get_dma_state();
    u16 prev_depth = state->depth_3e;
    EnbHudDmaQword *pkt;

    state->depth_3e = (u16)(prev_depth + 1U);
    if (prev_depth != 0U) {
        return 0;
    }

    state = enb_hud_get_dma_state();
    state->saved_18 = state->cur_state_10;
    state->state_flags = 0U;

    state = enb_hud_get_dma_state();
    state->cur_ptr_08 = state->buf_start_00;
    state->pkt_start_0c = state->buf_start_00;

    pkt = (EnbHudDmaQword *)state->cur_ptr_08;
    pkt->w[0] = 0x20000000U;
    pkt->w[1] = 0U;
    pkt->q.hi = 0ULL;

    state->count_1c = 0U;
    state->last_font_id_23 = 0xFFU;
    state->prim_count_1e = 0U;
    EnbHudDma_BeginTexturedSprite();
    return 0;
}

/* 0x00264480 */
void EnbHudFont_DrawString(s32 tex_slot, const f32 *pos_rect4, const u32 *color_rgba, const f32 *uv_rect4, f32 slant_x) {
    u8 font_idx = (u8)tex_slot;
    const u32 *gp_slots = (const u32 *)gEnbGp_State_3;
    void *font_table = (void *)(uptr)gp_slots[font_idx];
    EnbHudDmaState *state = enb_hud_get_dma_state();

    if (((state->flags_22 >> 4) & 1U) != 0U && state->last_font_id_23 != font_idx) {
        EnbHudDma_UploadTim2(font_table);
        state = (EnbHudDmaState *)gEnbGp_State_2;
        state->last_font_id_23 = font_idx;
    }

    if (slant_x == 0.0f) {
        EnbHudDma_EmitSpriteQuad(tex_slot, pos_rect4, color_rgba, uv_rect4);
    } else {
        EnbHudDma_EmitClippedQuad(tex_slot, pos_rect4, color_rgba, uv_rect4, slant_x);
    }
}

/* 0x00264570 */
void EnbHudDma_SetStateFlag(u8 bit_index, s32 value) {
    EnbHudDmaState *state = enb_hud_get_dma_state();
    u8 bit_val = (u8)((u32)value & 1U);
    u8 mask;

    if (bit_index > 4U) {
        return;
    }
    mask = (u8)(1U << bit_index);
    state->flags_22 = (u8)((state->flags_22 & (u8)(~mask)) | (u8)(bit_val << bit_index));
}

/* 0x00264690 */
void EnbHudDma_InitBuffer(void *buf_ptr, u32 buf_size) {
    EnbHudDmaState *state;
    u32 min_bytes;

    gEnbGp_State_2 = (u8 *)gEnbGp_State_3 + 0x98;
    min_bytes = EnbHudDma_CalcPacketSize(1, 0);
    if (buf_size < min_bytes) {
        buf_ptr = NULL;
        buf_size = 0U;
    }
    state = (EnbHudDmaState *)gEnbGp_State_2;
    state->buf_start_00 = buf_ptr;
    state->buf_size_04 = buf_size;
}

/* 0x00264700 */
u32 EnbHudDma_CalcPacketSize(s32 count, s32 has_header) {
    EnbHudDmaState *state = enb_hud_get_dma_state();
    u32 qwords_per_item = (has_header != 0) ? 9U : 7U;
    u32 header_qwords = 11U;

    if ((state->flags_22 & 1U) == 0U) {
        qwords_per_item += 1U;
        header_qwords += 2U;
    }
    if (((state->flags_22 >> 4) & 1U) != 0U) {
        qwords_per_item += header_qwords;
    }
    return ((u32)(qwords_per_item * (u32)count) + 5U) << 4;
}

/* 0x00264780 */
void EnbHudRect_Set(void *rect_raw, f32 x, f32 y, f32 w, f32 h) {
    EnbHudRect4f *rect = (EnbHudRect4f *)rect_raw;

    rect->x = x;
    rect->y = y;
    rect->w = w;
    rect->h = h;
}

/* 0x002647A0 */
s32 EnbHudFont_VPrintf(void *font_ctx, const char *fmt, void *va_args) {
    char fmt_utf8[0x300];
    char out_utf8[0x300];
    EnbHudVaSlot *slots = (EnbHudVaSlot *)va_args;
    char *tail_cursor;
    char *scan;
    s32 len_mod = 0;
    s32 in_spec = 0;
    s32 conv_len;
    s32 vs_ret;

    conv_len = EnbHudText_Ucs2ToUtf8(fmt_utf8, (const u16 *)fmt);
    if (conv_len < 0) {
        return -11;
    }
    tail_cursor = fmt_utf8 + conv_len;

    for (scan = fmt_utf8; *scan != '\0'; scan++) {
        s32 ch = (s32)(s8)*scan;

        if (ch == '%') {
            in_spec = (in_spec == 0) ? 1 : 0;
            len_mod = 0;
            continue;
        }
        if (in_spec == 0) {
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

            if ((len_mod & 2) != 0) {
                return -10;
            }
            arg_u16 = (const u16 *)(uptr)slots->ptr32;
            conv_len = EnbHudText_Ucs2ToUtf8(tail_cursor, arg_u16);
            if (conv_len < 0) {
                return -11;
            }
            slots->ptr32 = (u32)(uptr)tail_cursor;
            tail_cursor += conv_len;
            slots++;
            in_spec = 0;
            len_mod = 0;
            continue;
        }

        if (ch == 'C' || ch == 'c') {
            if ((len_mod & 2) != 0) {
                return -10;
            }
            *scan = 's';
            conv_len = EnbHudText_Ucs2ToUtf8(tail_cursor, (const u16 *)slots);
            if (conv_len < 0) {
                return -11;
            }
            slots->ptr32 = (u32)(uptr)tail_cursor;
            tail_cursor += conv_len;
            slots++;
            in_spec = 0;
            len_mod = 0;
            continue;
        }

        in_spec = 0;
        len_mod = 0;
    }

    vs_ret = (s32)CRT__vsprintf(out_utf8, fmt_utf8, va_args);
    if (vs_ret < 0) {
        return -9;
    }
    if (EnbHudText_Utf8ToUcs2((u16 *)font_ctx, out_utf8) < 0) {
        return -11;
    }
    return 0;
}

/* 0x00264A80 */
f32 EnbHudEase_CubicIn(const void *kf_raw, u32 tick) {
    const EnbHudKeyframe *kf = (const EnbHudKeyframe *)kf_raw;
    u32 start_tick = kf[0].tick;
    f32 span = (f32)(u32)(kf[1].tick - start_tick);
    f32 elapsed = (f32)(u32)(tick - start_tick);
    f32 t = elapsed / span;

    return t * (t * t);
}

/* 0x00264B10 */
f32 EnbHudEase_CubicOut(const void *kf_raw, u32 tick) {
    const EnbHudKeyframe *kf = (const EnbHudKeyframe *)kf_raw;
    u32 start_tick = kf[0].tick;
    f32 span = (f32)(u32)(kf[1].tick - start_tick);
    f32 elapsed = (f32)(u32)(tick - start_tick);
    f32 t = elapsed / span;

    return t * (3.0f + t * (t - 3.0f));
}

/* 0x00264BB0 */
f32 EnbHudEase_QuadIn(const void *kf_raw, u32 tick) {
    const EnbHudKeyframe *kf = (const EnbHudKeyframe *)kf_raw;
    u32 start_tick = kf[0].tick;
    f32 span = (f32)(u32)(kf[1].tick - start_tick);
    f32 elapsed = (f32)(u32)(tick - start_tick);
    f32 t = elapsed / span;

    return t * t;
}

/* 0x00264C40 */
f32 EnbHudEase_QuadOut(const void *kf_raw, u32 tick) {
    const EnbHudKeyframe *kf = (const EnbHudKeyframe *)kf_raw;
    u32 start_tick = kf[0].tick;
    f32 span = (f32)(u32)(kf[1].tick - start_tick);
    f32 elapsed = (f32)(u32)(tick - start_tick);
    f32 t = elapsed / span;

    return t * (2.0f - t);
}

/* 0x00264CD0 */
f32 EnbHudEase_Linear(const void *kf_raw, u32 tick) {
    const EnbHudKeyframe *kf = (const EnbHudKeyframe *)kf_raw;
    u32 start_tick = kf[0].tick;
    f32 span = (f32)(u32)(kf[1].tick - start_tick);
    f32 elapsed = (f32)(u32)(tick - start_tick);

    return elapsed / span;
}

/* 0x00264D60 */
void EnbHudTimeline_EvalQuad(u32 tick, const void *kf_raw, void *out_verts_raw, u8 align_flags) {
    const EnbHudKeyframe *kf = (const EnbHudKeyframe *)kf_raw;
    EnbHudQuadVerts *verts = (EnbHudQuadVerts *)out_verts_raw;
    EnbHudEaseFn ease_fn = enb_hud_lookup_ease_fn(kf[0].ease_mode);
    f32 rect[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    u32 h_align = (u32)align_flags & 0x0FU;
    u32 v_align = ((u32)align_flags >> 4) & 0x0FU;
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;

    if (ease_fn != NULL) {
        f32 t = ease_fn(kf, tick);
        s32 i;

        for (i = 0; i < 4; i++) {
            f32 v0 = kf[0].payload.rect[i];
            f32 v1 = kf[1].payload.rect[i];
            rect[i] = v0 + t * (v1 - v0);
        }
    }

    if (h_align == 2U) {
        rect[0] -= rect[2];
    } else if (h_align != 1U) {
        rect[0] -= rect[2] / 2.0f;
    }

    if (v_align == 2U) {
        rect[1] -= rect[3];
    } else if (v_align != 1U) {
        rect[1] -= rect[3] / 2.0f;
    }

    x0 = -0.5f + rect[0];
    x1 = -0.5f + (rect[0] + rect[2]);
    y0 = -0.5f + rect[1];
    y1 = -0.5f + (rect[1] + rect[3]);

    verts->v[0].x = x0;
    verts->v[0].y = y0;
    verts->v[0].z = 0.0f;
    verts->v[0].w = 1.0f;

    verts->v[1].x = x1;
    verts->v[1].y = y0;
    verts->v[1].z = 0.0f;
    verts->v[1].w = 1.0f;

    verts->v[2].x = x0;
    verts->v[2].y = y1;
    verts->v[2].z = 0.0f;
    verts->v[2].w = 1.0f;

    verts->v[3].x = x1;
    verts->v[3].y = y1;
    verts->v[3].z = 0.0f;
    verts->v[3].w = 1.0f;
}

/* 0x00264FD0 */
s32 EnbHudTimeline_EvalFrame(u32 tick, const void *tl_raw, void *out_verts_raw) {
    const EnbHudTimelineHeader *tl = (const EnbHudTimelineHeader *)tl_raw;
    EnbHudQuadVerts *verts = (EnbHudQuadVerts *)out_verts_raw;
    u32 local_tick;
    s32 track_idx;

    if (tick < tl->start_delay_14) {
        return 0;
    }
    local_tick = tick - tl->start_delay_14;

    for (track_idx = 0; track_idx < 2; track_idx++) {
        u32 off = tl->track_offsets[track_idx];
        const EnbHudKeyframe *kf;
        u32 rem;

        if (off == 0U) {
            continue;
        }

        kf = (const EnbHudKeyframe *)((const u8 *)tl + off);
        rem = (u32)tl->track_counts[track_idx] - 1U;
        while (rem != 0U && local_tick >= kf[1].tick) {
            kf++;
            rem--;
        }

        if (rem == 0U) {
            return 0;
        }
        if (kf[0].stop_flag == 1U) {
            return 0;
        }

        if (track_idx == 0) {
            EnbHudTimeline_EvalQuad(local_tick, kf, verts, tl->align_flags_05);
        } else {
            EnbHudEaseFn ease_fn = enb_hud_lookup_ease_fn(kf[0].ease_mode);
            u8 rgba[4] = {0U, 0U, 0U, 0U};
            u32 packed;

            if (ease_fn != NULL) {
                f32 t = ease_fn(kf, local_tick);
                s32 c;

                for (c = 0; c < 4; c++) {
                    f32 c0 = (f32)(u32)kf[0].payload.color.rgba[c];
                    f32 c1 = (f32)(u32)kf[1].payload.color.rgba[c];
                    rgba[c] = (u8)(u32)(c0 + t * (c1 - c0));
                }
            }

            packed = ((u32)rgba[3] << 24) | ((u32)rgba[0] << 16) | ((u32)rgba[1] << 8) | (u32)rgba[2];
            verts->v[0].color_abgr = packed;
            verts->v[1].color_abgr = packed;
            verts->v[2].color_abgr = packed;
            verts->v[3].color_abgr = packed;
        }
    }
    return 1;
}

/* 0x00265530 */
void EnbHudMeterTrail_Update(void *widget_raw) {
    EnbHudWidgetNode *node = (EnbHudWidgetNode *)widget_raw;
    const EnbHudWidgetDesc *desc = node->desc_04;
    EnbVec2f base_pos = node->body.trail.base_pos_20;
    u32 style_idx = desc->uv_u0_20 | ((u32)desc->uv_v0_22 << 16);
    u32 align_flags = 0U;
    u32 h_align;
    u32 v_align;
    const u16 *text_ptr;
    s32 i;

    if (style_idx >= 3U) {
        style_idx = 2U;
    }

    EnbHudFont_BeginBatch();
    EnbHudFont_SelectSlot(s_enb_hud_slot_a[style_idx], s_enb_hud_slot_b[style_idx]);

    h_align = (u32)desc->align_flags_05 & 0x0FU;
    if (h_align == 2U) {
        align_flags |= 0x10U;
    } else if (h_align == 0U) {
        align_flags |= 0x20U;
    }

    v_align = ((u32)desc->align_flags_05 >> 4) & 0x0FU;
    if (v_align == 0U) {
        align_flags |= 0x80U;
    }

    EnbHudFont_SetAlignFlags(align_flags);
    EnbHudFont_SetSpacing(0.0f, 5.0f);

    text_ptr = (const u16 *)node->tex_or_text_18;
    if (*text_ptr == 0x000AU) {
        EnbHudFont_DrawTextAt((s32)base_pos.x, (s32)base_pos.y, text_ptr);
        EnbHudFont_UpdateCursorBounds(gEnbBss_Buffer_851, gEnbBss_Buffer_852);
        enb_hud_write_f32(gEnbBss_Buffer_851, base_pos.x);
    } else {
        f32 text_w = 0.0f;
        f32 text_h = 0.0f;

        EnbHudFont_MeasureText(&text_w, &text_h, text_ptr);
        if (base_pos.x > 640.0f ||
            (base_pos.x + (f32)(s32)text_w) < 0.0f ||
            base_pos.y > 448.0f ||
            (base_pos.y + (f32)(s32)text_h) < 0.0f) {
            EnbHudFont_DrawTextAt((s32)base_pos.x, (s32)base_pos.y, kEnbRoData_Table_2814);
        } else {
            u8 rgba[4];
            s32 trail_count = gEnbBss_Buffer_853;

            rgba[0] = node->body.trail.rgba_30[0];
            rgba[1] = node->body.trail.rgba_30[1];
            rgba[2] = node->body.trail.rgba_30[2];
            rgba[3] = node->body.trail.rgba_30[3];

            if (trail_count != 0) {
                u8 orig_alpha = rgba[3];
                s32 idx;

                rgba[3] = (u8)((u32)orig_alpha / (u8)(trail_count + 1));
                EnbHudFont_SetColorRgba(enb_hud_pack_rgba_u32(rgba));

                for (idx = trail_count - 1; idx >= 0; idx--) {
                    EnbVec2f pt = node->body.trail.pts_40[idx];
                    s32 pair_step = (idx + 2) / 2;

                    if ((idx & 1) == 0) {
                        pt.y += 0.8f * (f32)pair_step;
                    } else {
                        pt.y -= 0.8f * (f32)pair_step;
                    }
                    EnbHudFont_DrawTextAt((s32)base_pos.x, (s32)pt.y, text_ptr);
                }

                rgba[3] = (u8)((s32)orig_alpha - (s32)rgba[3] * trail_count);
            }

            EnbHudFont_SetColorRgba(enb_hud_pack_rgba_u32(rgba));
            EnbHudFont_DrawTextAt((s32)base_pos.x, (s32)base_pos.y, text_ptr);
        }
    }

    for (i = gEnbBss_Buffer_853 - 1; i >= 0; i--) {
        if (i == 0) {
            node->body.trail.pts_40[0] = base_pos;
        } else {
            node->body.trail.pts_40[i] = node->body.trail.pts_40[i - 1];
        }
    }

    if (*text_ptr == 0x000AU) {
        EnbHudFont_DrawTextAt((s32)base_pos.x, (s32)base_pos.y, text_ptr);
        EnbHudFont_UpdateCursorBounds(gEnbBss_Buffer_851, gEnbBss_Buffer_852);
        enb_hud_write_f32(gEnbBss_Buffer_851, base_pos.x);
    } else {
        EnbHudFont_UpdateCursorBounds(gEnbBss_Buffer_851, gEnbBss_Buffer_852);
    }

    EnbHudFont_EndBatch();
}

/* 0x00265A20 */
void EnbHudQuad_SubmitSpr(const void *widget_raw) {
    const EnbHudWidgetNode *node = (const EnbHudWidgetNode *)widget_raw;
    f32 rect_xy[4];
    f32 uv_st[4];

    rect_xy[0] = node->body.quad.pos_20[0].x;
    rect_xy[1] = node->body.quad.pos_20[0].y;
    rect_xy[2] = node->body.quad.pos_20[3].x;
    rect_xy[3] = node->body.quad.pos_20[3].y;

    uv_st[0] = node->body.quad.uv_50[0].x;
    uv_st[1] = node->body.quad.uv_50[0].y;
    uv_st[2] = node->body.quad.uv_50[3].x;
    uv_st[3] = node->body.quad.uv_50[3].y;

    EnbHudSpr_DrawQuad(rect_xy, uv_st, node);
}

/* 0x00265AE0 */
void EnbHudMeterTrail_EvalTimeline(void *widget_raw) {
    EnbHudWidgetNode *node = (EnbHudWidgetNode *)widget_raw;
    EnbHudQuadVerts verts;
    u32 tick = (u32)enb_hud_read_f32(gEnbBss_Buffer_843);
    const u16 *text_ptr;

    if (EnbHudTimeline_EvalFrame(tick, node->timeline_10, &verts) == 0) {
        node->hidden_1c = 1;
        return;
    }

    node->hidden_1c = 0;
    if (node->desc_04->color_follow_2c != 0) {
        node->body.trail.base_pos_20.x = verts.v[0].x;
        node->body.trail.base_pos_20.y = verts.v[0].y;
    } else {
        text_ptr = (const u16 *)node->tex_or_text_18;
        if (*text_ptr == 0x000AU) {
            node->body.trail.base_pos_20.x = verts.v[0].x;
        } else {
            node->body.trail.base_pos_20.x = enb_hud_read_f32(gEnbBss_Buffer_851);
        }
        node->body.trail.base_pos_20.y = enb_hud_read_f32(gEnbBss_Buffer_852);
    }

    if ((node->body.trail.trail_init_34 & 1U) == 0U) {
        s32 i;
        node->body.trail.trail_init_34 |= 1U;
        for (i = 0; i < 8; i++) {
            node->body.trail.pts_40[i] = node->body.trail.base_pos_20;
        }
    }

    enb_hud_unpack_abgr_to_bytes(verts.v[0].color_abgr, node->body.trail.rgba_30);
}

/* 0x00265C50 */
void EnbHudQuadWidget_EvalTimeline(void *widget_raw) {
    EnbHudWidgetNode *node = (EnbHudWidgetNode *)widget_raw;
    EnbHudQuadVerts verts;
    u32 tick = (u32)enb_hud_read_f32(gEnbBss_Buffer_843);
    s32 i;

    if (EnbHudTimeline_EvalFrame(tick, node->timeline_10, &verts) == 0) {
        node->hidden_1c = 1;
        return;
    }

    node->hidden_1c = 0;
    for (i = 0; i < 4; i++) {
        node->body.quad.pos_20[i].x = verts.v[i].x;
        node->body.quad.pos_20[i].y = verts.v[i].y;
        enb_hud_unpack_abgr_to_bytes(verts.v[i].color_abgr, node->body.quad.rgba_40[i]);
    }
}

/* 0x00265DE0 */
void *EnbHudAnim_BuildWidgetList(void) {
    const EnbHudAnimHeader *hdr = (const EnbHudAnimHeader *)gEnbBss_Buffer_845;
    const EnbHudWidgetDesc *desc = (const EnbHudWidgetDesc *)((const u8 *)hdr + 0x20);
    s32 remaining = (s32)hdr->widget_count_08;

    gEnbBss_Buffer_846 = (void *)(uptr)desc;

    while (remaining != 0) {
        uptr raw_cursor = (uptr)s_enb_hud_work_cursor;
        uptr aligned_addr = (raw_cursor + 0x0FU) & ~(uptr)0x0FU;
        EnbHudWidgetNode *node = (EnbHudWidgetNode *)aligned_addr;

        remaining--;
        if (aligned_addr != 0U) {
            s_enb_hud_work_cursor = (u8 *)(aligned_addr + 0x80U);
            gEnbBss_Buffer_847 = (s32)(sptr)s_enb_hud_work_cursor;
            CRT__memset(node, 0, sizeof(EnbHudWidgetNode));
            node->desc_04 = desc;
        }

        if (node != NULL) {
            const EnbHudWidgetDesc *nd = node->desc_04;
            u8 kind = nd->kind_04;

            if (kind == 2U) {
                f32 u0 = (f32)nd->uv_u0_20 / 1000.0f;
                f32 v0 = (f32)nd->uv_v0_22 / 1000.0f;
                f32 u1 = (f32)((u32)nd->uv_u0_20 + (u32)nd->uv_w_24) / 1000.0f;
                f32 v1 = (f32)((u32)nd->uv_v0_22 + (u32)nd->uv_h_26) / 1000.0f;

                node->eval_08 = EnbHudQuadWidget_EvalTimeline;
                node->draw_0c = (EnbHudWidgetDrawFn)EnbHudQuad_SubmitSpr;
                node->hidden_1c = 1;
                node->timeline_10 = (const u8 *)nd + nd->timeline_off_08;
                node->tex_or_text_18 = (nd->tex_off_10 != 0U) ? ((const u8 *)nd + nd->tex_off_10) : NULL;

                node->body.uv_init.uv0_50.x = u0;
                node->body.uv_init.uv2_60.x = u0;
                node->body.uv_init.uv0_50.y = v0;
                node->body.uv_init.uv1_58.y = v0;
                node->body.uv_init.uv1_58.x = u1;
                node->body.uv_init.uv3_68.x = u1;
                node->body.uv_init.uv2_60.y = v1;
                node->body.uv_init.uv3_68.y = v1;
            } else if (kind == 0U || kind == 1U) {
                node->eval_08 = EnbHudMeterTrail_EvalTimeline;
                node->draw_0c = EnbHudMeterTrail_Update;
                node->hidden_1c = 1;
                node->timeline_10 = (const u8 *)nd + nd->timeline_off_08;
                node->trail_data_14 = (const u8 *)nd + nd->trail_off_0c;
                node->tex_or_text_18 = (const u8 *)nd + nd->tex_off_10;
            }

            if (s_enb_hud_list_head == NULL) {
                s_enb_hud_list_head = node;
                gEnbBss_Buffer_848 = (s32)(sptr)node;
            } else {
                EnbHudWidgetNode *tail = s_enb_hud_list_head;
                while (tail->next_00 != NULL) {
                    tail = tail->next_00;
                }
                tail->next_00 = node;
            }
        }

        desc++;
        gEnbBss_Buffer_846 = (void *)(uptr)desc;
    }

    return s_enb_hud_list_head;
}

/* 0x002660C0 */
void EnbHudTrail_SetCount(u32 count) {
    if (count >= 9U) {
        count = 8U;
    }
    gEnbBss_Buffer_853 = (s32)count;
}

/* 0x002660E0 */
s32 EnbHudAnim_StepAll(void) {
    const EnbHudAnimHeader *hdr = (const EnbHudAnimHeader *)gEnbBss_Buffer_845;
    EnbHudWidgetNode *node;
    f32 cur_tick;
    f32 frame_step;
    f32 next_tick;

    if (s_enb_hud_list_head == NULL || hdr == NULL) {
        return -1;
    }

    cur_tick = enb_hud_read_f32(gEnbBss_Buffer_843);
    frame_step = enb_hud_u32_bits_to_f32((u32)gEnbBss_Buffer_844);
    if (hdr->duration_04 < (u32)frame_step) {
        return -1;
    }

    CRT__memset(gEnbBss_Buffer_851, 0, 8U);

    for (node = s_enb_hud_list_head; node != NULL; node = node->next_00) {
        node->eval_08(node);
        if (node->hidden_1c == 0) {
            node->draw_0c(node);
        }
    }

    next_tick = cur_tick + frame_step;
    enb_hud_write_f32(gEnbBss_Buffer_843, next_tick);
    return (hdr->duration_04 < (u32)next_tick) ? 1 : 0;
}

/* 0x00266250 */
s32 EnbHudAnim_Open(const void *anim_raw, void *work_buf_raw) {
    const EnbHudAnimHeader *hdr = (const EnbHudAnimHeader *)anim_raw;
    u32 step_bits;

    CRT__memset(gEnbBss_Buffer_843, 0, 0x44U);
    gEnbBss_Buffer_844 = 0;
    gEnbBss_Buffer_845 = NULL;
    gEnbBss_Buffer_846 = NULL;
    gEnbBss_Buffer_847 = 0;
    gEnbBss_Buffer_848 = 0;
    CRT__memset(gEnbBss_Buffer_849, 0, 12U);
    CRT__memset(gEnbBss_Buffer_850, 0, 12U);
    CRT__memset(gEnbBss_Buffer_851, 0, 8U);
    gEnbBss_Buffer_853 = 0;
    s_enb_hud_work_cursor = NULL;
    s_enb_hud_list_head = NULL;
    s_enb_hud_slot_a[0] = NULL;
    s_enb_hud_slot_a[1] = NULL;
    s_enb_hud_slot_a[2] = NULL;
    s_enb_hud_slot_b[0] = NULL;
    s_enb_hud_slot_b[1] = NULL;
    s_enb_hud_slot_b[2] = NULL;

    if (hdr == NULL || work_buf_raw == NULL) {
        return -1;
    }

    gEnbBss_Buffer_845 = (void *)(uptr)hdr;
    s_enb_hud_work_cursor = (u8 *)work_buf_raw;
    gEnbBss_Buffer_847 = (s32)(sptr)work_buf_raw;

    switch (hdr->fps_mode_0b) {
    case 1U:
        step_bits = 0x419FFFFFU;
        break;
    case 2U:
        step_bits = 0x42055555U;
        break;
    case 3U:
        step_bits = 0x421FFFFFU;
        break;
    default:
        step_bits = 0x41855555U;
        break;
    }
    gEnbBss_Buffer_844 = (s32)step_bits;

    if (hdr->tex_table_off_0c != 0U) {
        const EnbHudAnimTexTable *tbl = (const EnbHudAnimTexTable *)((const u8 *)hdr + hdr->tex_table_off_0c);
        s32 i;

        for (i = 0; i < 3; i++) {
            if (tbl->slot_b_off[i] != 0U && tbl->slot_a_off[i] != 0U) {
                s_enb_hud_slot_a[i] = (void *)(uptr)((const u8 *)hdr + tbl->slot_a_off[i]);
                s_enb_hud_slot_b[i] = (void *)(uptr)((const u8 *)hdr + tbl->slot_b_off[i]);
            }
        }
        EnbHudFont_InitSystem();
    }

    gEnbBss_Buffer_853 = 0;
    return (EnbHudAnim_BuildWidgetList() != NULL) ? 1 : 0;
}

/* 0x002663F0 */
s32 EnbHudAnim_GetHeaderAllocSize(const void *hdr_raw) {
    const EnbHudAnimHeader *hdr = (const EnbHudAnimHeader *)hdr_raw;
    return (s32)(((u32)hdr->widget_count_08 * 9U) << 4);
}

/* 0x00266410 */
void EnbHudTex_UploadTm2(const void *tm2_raw, u64 *out_tex0, u64 *out_clut_tex0) {
    const EnbHudTim2Header *tm2 = (const EnbHudTim2Header *)tm2_raw;
    u64 tex0 = tm2->tex0_10;
    u32 tbp = (u32)(tex0 & 0x3FFFU);
    u32 tbw = (u32)((tex0 >> 14) & 0x3FU);
    u32 psm = (u32)((tex0 >> 20) & 0x3FU);
    u32 tw = (u32)((tex0 >> 26) & 0x0FU);
    u32 th = (u32)((tex0 >> 30) & 0x0FU);
    s32 w = (s32)(1U << tw);
    s32 h = (s32)(1U << th);
    s32 mult = 8;
    s32 size_scaled;

    if (psm == 0x13U || psm == 0x1BU) {
        mult = 2;
    } else if (psm == 0x14U || psm == 0x2CU || psm == 0x24U) {
        mult = 1;
    }

    size_scaled = mult * (w * h);
    if (size_scaled < 0x80000) {
        enb_hud_upload_gs_image((s32)tbp, (s32)tbw, (s32)psm, 0, 0, w, h, tm2->pixels_20);
    } else {
        s32 half_h = h >> 1;
        enb_hud_upload_gs_image((s32)tbp, (s32)tbw, (s32)psm, 0, 0, w, half_h, tm2->pixels_20);
        enb_hud_upload_gs_image(
            (s32)tbp, (s32)tbw, (s32)psm, 0, half_h, w, half_h,
            tm2->pixels_20 + (size_scaled / 4));
    }

    if (psm == 0x13U || psm == 0x1BU || psm == 0x14U || psm == 0x2CU || psm == 0x24U) {
        s32 cbp = (s32)((tex0 >> 37) & 0x3FFFU);
        s32 cpsm = (s32)((tex0 >> 51) & 0x0FU);
        s32 cw = (psm == 0x13U || psm == 0x1BU) ? 16 : 8;
        s32 ch = (psm == 0x13U || psm == 0x1BU) ? 16 : 2;
        enb_hud_upload_gs_image(cbp, 1, cpsm, 0, 0, cw, ch, tm2->pixels_20 + tm2->clut_offset_04);
    }

    if (out_tex0 != NULL) {
        *out_tex0 = tm2->tex0_10;
    }
    if (out_clut_tex0 != NULL) {
        *out_clut_tex0 = tm2->clut_tex0_18;
    }
}

/* 0x00266A10 */
void EnbHudSpr_DrawQuad(const void *rect_raw, const void *uv_raw, const void *widget_raw) {
    const f32 *rect = (const f32 *)rect_raw;
    const f32 *uv = (const f32 *)uv_raw;
    const EnbHudWidgetNode *node = (const EnbHudWidgetNode *)widget_raw;
    u64 tex0 = 0ULL;
    volatile EnbHudDmaQword *spr = (volatile EnbHudDmaQword *)EE_SPR_BUFFER;
    u32 x0_gs;
    u32 y0_gs;
    u32 x1_gs;
    u32 y1_gs;

    if (rect[0] > 640.0f || rect[1] > 448.0f || rect[2] < 0.0f || rect[3] < 0.0f) {
        return;
    }

    EnbHudTex_UploadTm2(node->tex_or_text_18, &tex0, NULL);

    spr[0].q.lo = 0x7000000AULL;
    spr[0].q.hi = 0ULL;

    spr[1].q.lo = (spr[1].q.lo & 0x00000000FFFF0000ULL) | 0x902F400000008001ULL;
    spr[1].q.hi = 0x000000052521EEEEULL;

    spr[2].q.lo = 5ULL;
    spr[2].q.hi = ENB_GS_REG_CLAMP_1;

    spr[3].q.lo = 0x71001ULL;
    spr[3].q.hi = ENB_GS_REG_TEST_1;

    spr[4].q.lo = 0x44ULL;
    spr[4].q.hi = ENB_GS_REG_ALPHA_1;

    spr[5].q.lo = tex0;
    spr[5].q.hi = ENB_GS_REG_TEX0_1;

    spr[6].w[0] = node->body.quad.rgba_40[0][0];
    spr[6].w[1] = node->body.quad.rgba_40[0][1];
    spr[6].w[2] = node->body.quad.rgba_40[0][2];
    spr[6].w[3] = node->body.quad.rgba_40[0][3];

    x0_gs = (u32)(s32)((1728.0f + rect[0]) * 16.0f);
    y0_gs = (u32)(s32)((1824.0f + rect[1]) * 16.0f);
    x1_gs = (u32)(s32)((1728.0f + rect[2]) * 16.0f);
    y1_gs = (u32)(s32)((1824.0f + rect[3]) * 16.0f);

    spr[7].w[0] = enb_hud_f32_to_u32_bits(uv[0]);
    spr[7].w[1] = enb_hud_f32_to_u32_bits(uv[1]);
    spr[7].w[2] = 0x3F800000U;
    spr[7].w[3] = 0U;

    spr[8].w[0] = x0_gs;
    spr[8].w[1] = y0_gs;
    spr[8].w[2] = 0x01000000U;
    spr[8].w[3] = 0U;

    spr[9].w[0] = enb_hud_f32_to_u32_bits(uv[2]);
    spr[9].w[1] = enb_hud_f32_to_u32_bits(uv[3]);
    spr[9].w[2] = 0x3F800000U;
    spr[9].w[3] = 0U;

    spr[10].w[0] = x1_gs;
    spr[10].w[1] = y1_gs;
    spr[10].w[2] = 0x01000000U;
    spr[10].w[3] = 0U;

    SCE__sceGsSyncPath(0, 0);
    FlushCache(0);
    EE_D2_QWC = 0U;
    EE_D2_MADR = 0U;
    EE_D2_TADR = 0xF0000000U;
    FlushCache(0);
    EE_D2_CHCR = 0x145U;
    SCE__sceGsSyncPath(0, 0);
}

/* 0x00266EB0 */
void EnbHudFont_UpdateCursorBounds(void *min_ptr, void *max_ptr) {
    EnbHudFont_SyncCursorRange(min_ptr, max_ptr);
}

/* 0x00266EC0 */
void EnbHudFont_MeasureText(f32 *out_w, f32 *out_h, const void *text_ptr) {
    EnbHudFont_CalcTextBounds(out_w, out_h, text_ptr, 0);
}

/* 0x00266ED0 */
void EnbHudFont_SetSpacing(f32 x_gap, f32 y_gap) {
    EnbHudFont_SetCharSpacing(x_gap, y_gap);
}

/* 0x00266EE0 */
void EnbHudFont_SetAlignFlags(u32 flags) {
    EnbHudFont_ApplyAlignFlags(flags);
}

/* 0x00266EF0 */
void EnbHudFont_DrawTextAt(s32 x, s32 y, const void *text_ptr) {
    if (gEnbBss_Buffer_854[0] != 0U && text_ptr != NULL) {
        EnbHudText_DrawFmt(text_ptr, (f32)x, (f32)y);
    }
}

/* 0x00266F40 */
void EnbHudFont_EndBatch(void) {
    if (gEnbBss_Buffer_854[0] != 0U) {
        EnbHudDma_FlushPacket();
        gEnbBss_Buffer_855 = 0;
    }
}

/* 0x00266F80 */
void EnbHudFont_BeginBatch(void) {
    if (gEnbBss_Buffer_854[0] != 0U) {
        EnbHudFont_SelectContext(gEnbBss_Buffer_856);
        EnbHudDma_BeginBatch();
        gEnbBss_Buffer_855 = 1;
    }
}

/* 0x00266FD0 */
void EnbHudFont_SelectSlot(void *slot_a, void *slot_b) {
    if (slot_a == NULL) {
        return;
    }
    if (gEnbBss_Buffer_857 != NULL) {
        u32 *hdr_words = (u32 *)gEnbBss_Buffer_857;
        u32 base_addr = (u32)(uptr)gEnbBss_Buffer_857;
        hdr_words[5] -= base_addr;
        hdr_words[6] -= base_addr;
        gEnbBss_Buffer_857 = NULL;
    }
    EnbHudFont_SetFontTable(slot_a);
    EnbHudFont_SetTexSlot(0, slot_b);
}

/* 0x00267040 */
void EnbHudFont_InitSystem(void) {
    u32 buf_size;

    if (EnbHudFont_InitContext(gEnbBss_Buffer_856) != 0) {
        if (gEnbBss_Buffer_854[0] != 0U) {
            CRT__memset(gEnbBss_Buffer_854, 0, 0xF4U);
            gEnbBss_Buffer_855 = 0;
        }
        return;
    }

    EnbHudDma_SetStateFlag(0U, 1);
    EnbHudDma_SetStateFlag(2U, 1);
    EnbHudDma_SetStateFlag(1U, 0);
    EnbHudDma_SetStateFlag(3U, 0);
    EnbHudDma_SetStateFlag(4U, 1);

    buf_size = EnbHudDma_CalcPacketSize(0x40, 0);
    gEnbBss_Buffer_858 = (s32)buf_size;
    s_enb_hud_dma_buf_ptr = gEnbBss_Buffer_860;
    gEnbBss_Buffer_859 = (s32)(sptr)gEnbBss_Buffer_860;

    if (buf_size >= 0x8001U) {
        if (gEnbBss_Buffer_854[0] != 0U) {
            CRT__memset(gEnbBss_Buffer_854, 0, 0xF4U);
            gEnbBss_Buffer_855 = 0;
        }
        return;
    }

    EnbHudDma_InitBuffer(s_enb_hud_dma_buf_ptr, buf_size);
    EnbHudFont_SetColorRgba(0x7F7F7F7FU);
    gEnbBss_Buffer_854[0] = 1U;
}
