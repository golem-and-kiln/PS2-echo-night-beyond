#include "menu/menu_widget_style.h"
#include "menu/menu_render_ops.h"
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

static const f32 kMenuStyleZeroF = 0.0f;
static const f32 kMenuStyleOneF = 1.0f;

static EnbMenuPtmfVoid EnbMenuStyle_MakeNullPtmf(void) {
    EnbMenuPtmfVoid ptmf;

    ptmf.delta = 0;
    ptmf.vtable_offset = 0;
    ptmf.fn = NULL;
    return ptmf;
}

static EnbMenuPtmfVoid EnbMenuStyle_MakeDrawPtmf(void (*fn)(void *, void *)) {
    EnbMenuPtmfVoid ptmf;
    void *fn_raw = fn;

    ptmf.delta = 0;
    ptmf.vtable_offset = -1;
    ptmf.fn = fn_raw;
    return ptmf;
}

static EnbMenuPtmfVoid EnbMenuStyle_MakeStepPtmf(void (*fn)(void *)) {
    EnbMenuPtmfVoid ptmf;
    void *fn_raw = fn;

    ptmf.delta = 0;
    ptmf.vtable_offset = -1;
    ptmf.fn = fn_raw;
    return ptmf;
}

static void EnbMenuStyle_AssignDrawPtmfByMode(EnbMenuWidget *widget, s32 mode) {
    EnbMenuPtmfVoid modes[6];

    modes[0] = EnbMenuStyle_MakeNullPtmf();
    modes[1] = EnbMenuStyle_MakeDrawPtmf(EnbMenuWidget_DrawQuadThunk);
    modes[2] = EnbMenuStyle_MakeDrawPtmf(EnbMenuWidget_NoopDrawB);
    modes[3] = EnbMenuStyle_MakeDrawPtmf(EnbMenuWidget_NoopDrawA);
    modes[4] = EnbMenuStyle_MakeDrawPtmf(EnbMenuWidget_DrawTexturedQuad);
    modes[5] = EnbMenuStyle_MakeDrawPtmf(EnbMenuWidget_DrawRotatedQuad);
    widget->draw_cb = modes[mode];
}

static void EnbMenuStyle_AssignStepPtmfByMode(EnbMenuWidget *widget, s32 mode) {
    EnbMenuPtmfVoid modes[3];

    modes[0] = EnbMenuStyle_MakeNullPtmf();
    modes[1] = EnbMenuStyle_MakeStepPtmf(EnbMenuWidget_StepAnimDirect);
    modes[2] = EnbMenuStyle_MakeStepPtmf(EnbMenuWidget_StepAnimAndUpdate);
    widget->step_cb = modes[mode];
}

/* 0x00204F70 */
void EnbMenuWidget_ApplyScrollOffset(
    void *widget_raw,
    s32 extent,
    s32 step,
    s32 div,
    s32 horiz_flag,
    f32 ratio
) {
    EnbMenuWidget *widget = widget_raw;
    f32 local_ratio = ratio;
    const f32 *clamped_ptr = EnbMath_ClampF32Ptr(&kMenuStyleZeroF, &local_ratio, &kMenuStyleOneF);
    f32 clamped = *clamped_ptr;
    s32 scaled_extent = (s32)((f32)extent * clamped);
    s32 aligned_extent = (scaled_extent / div) * div;
    s32 base_step = (step == -1) ? aligned_extent : step;
    s32 pixel_offset = (s32)((f32)base_step * clamped);

    if (horiz_flag != 0) {
        widget->w = aligned_extent;
        widget->u1 = (f32)(pixel_offset + widget->tex->uv_left);
    } else {
        widget->h = aligned_extent;
        widget->v1 = (f32)(pixel_offset + widget->tex->uv_top);
    }
}

/* 0x00205080 */
void EnbMenuWidget_SetPtmf48Mode(void *widget_raw, s32 mode) {
    EnbMenuWidget *widget = widget_raw;

    EnbMenuStyle_AssignDrawPtmfByMode(widget, mode);
}

/* 0x002051C0 */
void EnbMenuWidget_NoopDrawA(void *widget_raw, void *render_ctx_raw) {
    (void)widget_raw;
    (void)render_ctx_raw;
}

/* 0x002051D0 */
void EnbMenuWidget_NoopDrawB(void *widget_raw, void *render_ctx_raw) {
    (void)widget_raw;
    (void)render_ctx_raw;
}

/* 0x002051E0 */
void EnbMenuWidget_InitState(void *widget_raw, void *anim_state_raw, s32 is_disabled) {
    EnbMenuWidget *widget = widget_raw;
    u8 *anim_bytes;

    widget->anim_state = anim_state_raw;
    if (is_disabled != 0) {
        EnbMenuStyle_AssignStepPtmfByMode(widget, 1);
    } else {
        EnbMenuStyle_AssignStepPtmfByMode(widget, 2);
        widget->anchor_x = widget->x;
        widget->anchor_y = widget->y;
    }

    anim_bytes = anim_state_raw;
    anim_bytes[5] = 1U;
}

/* 0x00205380 */
void EnbMenuWidget_ResetAppearance(void *widget_raw) {
    EnbMenuWidget *widget = widget_raw;
    EnbMenuTexMeta *tex;
    s32 uv_w;
    s32 uv_h;

    widget->rgba = 0x80808080U;
    widget->text_rgba = 0x80808080U;
    widget->scale_x = 1.0f;
    widget->scale_y = 1.0f;
    widget->x = widget->meta->default_x;
    widget->y = widget->meta->default_y;

    tex = widget->tex;
    widget->w = (s32)tex->default_w;
    widget->h = (s32)tex->default_h;

    uv_w = tex->uv_right - tex->uv_left;
    uv_h = tex->uv_bottom - tex->uv_top;
    widget->u0 = (f32)tex->uv_left;
    widget->v0 = (f32)tex->uv_top;
    widget->u1 = widget->u0 + (f32)uv_w;
    widget->v1 = widget->v0 + (f32)uv_h;
    widget->anchor_x = widget->x;
    widget->anchor_y = widget->y;

    if (widget->meta->text_id > 0) {
        void *world_mgr_raw = gEnbWorld_ManagerPtr;
        EnbMenuWorldMgrView *world_mgr = world_mgr_raw;
        const void *str_out = NULL;
        if (world_mgr->entry_count_18 > 0) {
            EnbResourceDirectory_Lookup(&str_out, &world_mgr->dir, widget->meta->text_id);
        }
        widget->text = str_out;
    }
}

/* 0x002054B0 */
void EnbMenuTexEntry_BindSlot(void *widget_raw, void *tex_raw, void *meta_raw) {
    EnbMenuWidget *widget = widget_raw;

    EnbMenuWidget_InitDefaults(widget_raw);
    widget->tex = tex_raw;
    widget->meta = meta_raw;
    EnbMenuWidget_ResetAppearance(widget_raw);
}

/* 0x00205500 */
void EnbMenuWidget_InitDefaults(void *widget_raw) {
    EnbMenuWidget *widget = widget_raw;

    widget->x = 0;
    widget->y = 0;
    widget->rgba = 0x80808080U;
    widget->text_rgba = 0x80808080U;
    widget->scale_x = 1.0f;
    widget->scale_y = 1.0f;
    widget->u0 = 0.0f;
    widget->v0 = 0.0f;
    widget->u1 = 0.0f;
    widget->v1 = 0.0f;
    widget->rot = 0.0f;
    widget->w = 0;
    widget->h = 0;
    widget->anchor_x = 0;
    widget->anchor_y = 0;
    EnbMenuStyle_AssignDrawPtmfByMode(widget, 1);
    EnbMenuStyle_AssignStepPtmfByMode(widget, 0);
    widget->anim_time = 0.0f;
    widget->anim_state = NULL;
    widget->camera = NULL;
    widget->tex = NULL;
    widget->meta = NULL;
    widget->text = NULL;
    widget->direct_tex = NULL;
}

/* 0x002055C0 */
void EnbMenuWidget_MeasureTextSize(const void *widget_raw, void *out_size2i) {
    const EnbMenuWidget *widget = widget_raw;
    EnbMenuPoint2i *out_sz = out_size2i;
    EnbVec2f measured;

    EnbPrintSystem_SetFontSize(gEnbDebug_OverlayDrawSysPtr, widget->meta->font_size);
    EnbPrintSystem_MeasureFormatted(&measured, gEnbDebug_OverlayDrawSysPtr, widget->text);
    out_sz->x = (s32)((f32)(s32)measured.x / 0.8f);
    out_sz->y = (s32)measured.y;
}

/* 0x00205650 */
void EnbMenuWidget_SetTileFrame(
    void *widget_raw,
    s32 frame_idx,
    const void *tile_wh2i,
    const s32 *cols_ptr
) {
    EnbMenuWidget *widget = widget_raw;
    const EnbMenuPoint2i *tile_wh = tile_wh2i;
    s32 cols = *cols_ptr;
    s32 col = frame_idx % cols;
    s32 row = frame_idx / cols;
    f32 u0 = (f32)(col * tile_wh->x);
    f32 v0 = (f32)(row * tile_wh->y);

    widget->u0 = u0;
    widget->v0 = v0;
    widget->u1 = u0 + (f32)tile_wh->x;
    widget->v1 = v0 + (f32)tile_wh->y;
}

/* 0x002056C0 */
void EnbMenuWidget_SetUvRect(void *widget_raw, const EnbRect4i *uv_rect) {
    EnbMenuWidget *widget = widget_raw;
    f32 u0 = (f32)uv_rect->x0;
    f32 v0 = (f32)uv_rect->y0;
    f32 uw = (f32)(uv_rect->x1 - uv_rect->x0);
    f32 vh = (f32)(uv_rect->y1 - uv_rect->y0);

    widget->u0 = u0;
    widget->v0 = v0;
    widget->u1 = u0 + uw;
    widget->v1 = v0 + vh;
}

/* 0x00205720 */
void EnbMenuWidget_SetPtmf48ModeB(void *widget_raw, s32 mode) {
    EnbMenuWidget *widget = widget_raw;

    EnbMenuStyle_AssignDrawPtmfByMode(widget, mode);
}

/* 0x00205860 */
void EnbMenuWidget_SetPtmf54Mode(void *widget_raw, s32 mode) {
    EnbMenuWidget *widget = widget_raw;

    EnbMenuStyle_AssignStepPtmfByMode(widget, mode);
}

/* 0x00205930 */
void EnbMenuWidget_ResetTileDefault(void *widget_raw) {
    EnbMenuPoint2i tile_wh;
    s32 grid_cols_rows[2];

    grid_cols_rows[0] = 8;
    grid_cols_rows[1] = 9;
    tile_wh.x = 64;
    tile_wh.y = 56;
    EnbMenuWidget_SetTileFrame(widget_raw, 0, &tile_wh, grid_cols_rows);
}

/* 0x00205970 */
void EnbMenuWidget_ClearAnimTarget(void *widget_raw) {
    EnbMenuWidget *widget = widget_raw;

    EnbMenuStyle_AssignStepPtmfByMode(widget, 0);
    widget->anim_time = 0.0f;
    widget->anim_state = NULL;
}

/* 0x00205A30 */
void EnbMenuWidget_BindAnimDirect(void *widget_raw, void *anim_state_raw) {
    EnbMenuWidget *widget = widget_raw;
    u8 *anim_bytes = anim_state_raw;

    widget->anim_state = anim_state_raw;
    EnbMenuStyle_AssignStepPtmfByMode(widget, 1);
    widget->anchor_x = widget->x;
    widget->anchor_y = widget->y;
    anim_bytes[5] = 1U;
}

/* 0x00205B10 */
void EnbMenuWidget_BindAnimStep(void *widget_raw, void *anim_state_raw) {
    EnbMenuWidget *widget = widget_raw;
    u8 *anim_bytes = anim_state_raw;

    widget->anim_state = anim_state_raw;
    EnbMenuStyle_AssignStepPtmfByMode(widget, 2);
    anim_bytes[5] = 1U;
}

/* 0x00205BE0 */
void EnbMenuWidget_SetScale(void *widget_raw, const f32 *scale2) {
    EnbMenuWidget *widget = widget_raw;

    widget->scale_x = scale2[0];
    widget->scale_y = scale2[1];
}

/* 0x00205C00 */
void EnbMenuWidget_SetTintRgba(void *widget_raw, const u32 *rgba_ptr) {
    EnbMenuWidget *widget = widget_raw;

    widget->rgba = *rgba_ptr;
}

/* 0x00205C20 */
void EnbMenuWidget_SetPosFromCenter(void *widget_raw, const s32 *center2) {
    EnbMenuWidget *widget = widget_raw;

    widget->x = center2[0] - (widget->w / 2);
    widget->y = center2[1] - (widget->h / 2);
}

/* 0x00205C70 */
void EnbMenuWidget_OffsetFromAnchor(void *widget_raw, const s32 *delta2) {
    EnbMenuWidget *widget = widget_raw;

    widget->x = widget->anchor_x + delta2[0];
    widget->y = widget->anchor_y + delta2[1];
}

/* 0x00205CA0 */
void EnbMenuWidget_SetPos(void *widget_raw, const s32 *pos2) {
    EnbMenuWidget *widget = widget_raw;

    widget->x = pos2[0];
    widget->y = pos2[1];
}

/* 0x00205CC0 */
void EnbMenuWidget_SaveAnchorPos(void *widget_raw) {
    EnbMenuWidget *widget = widget_raw;

    widget->anchor_x = widget->x;
    widget->anchor_y = widget->y;
}

/* 0x00205CE0 */
void EnbMenuWidget_SetPtmf48Zero(void *widget_raw) {
    EnbMenuWidget *widget = widget_raw;

    widget->draw_cb = EnbMenuStyle_MakeNullPtmf();
}

/* 0x00205D10 */
void EnbMenuWidget_SetPtmf48Quad(void *widget_raw) {
    EnbMenuWidget *widget = widget_raw;

    widget->draw_cb = EnbMenuStyle_MakeDrawPtmf(EnbMenuWidget_DrawQuadThunk);
}

/* 0x00205D40 */
s32 EnbOverlayFont_Utf8ToUtf16(u16 *out_utf16, const char *utf8_str) {
    static const u32 kUtf8Class[16] = {
        0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
        1U, 1U, 1U, 1U, 2U, 2U, 3U, 4U
    };
    const void *utf8_raw = utf8_str;
    const u8 *src = utf8_raw;
    u16 *dst = out_utf16;
    u32 b;
    s32 word_count;

    while ((b = *src) != 0U) {
        u32 cls = kUtf8Class[(b >> 4) & 0xFU];
        if (cls == 0U) {
            *dst = (u16)b;
            src += 1;
        } else if (cls == 2U) {
            u16 ch = (u16)((b & 0x1FU) << 6);
            ch = (u16)(ch + (src[1] & 0x3FU));
            *dst = ch;
            src += 2;
        } else if (cls == 3U) {
            u16 ch = (u16)((b & 0x0FU) << 12);
            ch = (u16)(ch + (((u32)(src[1] & 0x3FU) << 6) & 0xFFFFU));
            ch = (u16)(ch + (src[2] & 0x3FU));
            *dst = ch;
            src += 3;
        } else if (cls == 1U || cls < 7U) {
            return -2;
        } else {
            return -3;
        }
        dst += 1;
    }

    word_count = (s32)(dst - out_utf16);
    *dst = 0U;
    return (word_count + 1) * 2;
}

/* 0x00205EA0 */
s32 EnbOverlayFont_Utf16ToUtf8(char *out_utf8, const u16 *utf16_str) {
    const u16 *src = utf16_str;
    char *dst = out_utf8;
    u16 ch;

    while ((ch = *src) != 0U) {
        if ((ch & 0xF800U) != 0U) {
            dst[0] = (char)(((ch >> 12) & 0x0FU) | 0xE0U);
            dst[1] = (char)(((ch >> 6) & 0x3FU) | 0x80U);
            dst[2] = (char)((ch & 0x3FU) | 0x80U);
            dst += 3;
        } else if ((ch & 0x0780U) != 0U) {
            dst[0] = (char)(((ch >> 6) & 0x1FU) | 0xC0U);
            dst[1] = (char)((ch & 0x3FU) | 0x80U);
            dst += 2;
        } else {
            *dst = (char)ch;
            dst += 1;
        }
        src += 1;
    }

    *dst = '\0';
    return (s32)(dst - out_utf8) + 1;
}
