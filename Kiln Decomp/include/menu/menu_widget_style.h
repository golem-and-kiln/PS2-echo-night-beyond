#ifndef ENB_MENU_WIDGET_STYLE_H
#define ENB_MENU_WIDGET_STYLE_H

#include "common.h"
#include "types/all_types.h"

/* Exported function prototypes */
void EnbMenuWidget_ApplyScrollOffset(
    void *widget_raw,
    s32 extent,
    s32 step,
    s32 div,
    s32 horiz_flag,
    f32 ratio
);
void EnbMenuWidget_SetPtmf48Mode(void *widget_raw, s32 mode);
void EnbMenuWidget_NoopDrawA(void *widget_raw, void *render_ctx_raw);
void EnbMenuWidget_NoopDrawB(void *widget_raw, void *render_ctx_raw);
void EnbMenuWidget_InitState(void *widget_raw, void *anim_state_raw, s32 is_disabled);
void EnbMenuWidget_ResetAppearance(void *widget_raw);
void EnbMenuTexEntry_BindSlot(void *widget_raw, void *tex_raw, void *meta_raw);
void EnbMenuWidget_InitDefaults(void *widget_raw);
void EnbMenuWidget_MeasureTextSize(const void *widget_raw, void *out_size2i);
void EnbMenuWidget_SetTileFrame(
    void *widget_raw,
    s32 frame_idx,
    const void *tile_wh2i,
    const s32 *cols_ptr
);
void EnbMenuWidget_SetUvRect(void *widget_raw, const EnbRect4i *uv_rect);
void EnbMenuWidget_SetPtmf48ModeB(void *widget_raw, s32 mode);
void EnbMenuWidget_SetPtmf54Mode(void *widget_raw, s32 mode);
void EnbMenuWidget_ResetTileDefault(void *widget_raw);
void EnbMenuWidget_ClearAnimTarget(void *widget_raw);
void EnbMenuWidget_BindAnimDirect(void *widget_raw, void *anim_state_raw);
void EnbMenuWidget_BindAnimStep(void *widget_raw, void *anim_state_raw);
void EnbMenuWidget_SetScale(void *widget_raw, const f32 *scale2);
void EnbMenuWidget_SetTintRgba(void *widget_raw, const u32 *rgba_ptr);
void EnbMenuWidget_SetPosFromCenter(void *widget_raw, const s32 *center2);
void EnbMenuWidget_OffsetFromAnchor(void *widget_raw, const s32 *delta2);
void EnbMenuWidget_SetPos(void *widget_raw, const s32 *pos2);
void EnbMenuWidget_SaveAnchorPos(void *widget_raw);
void EnbMenuWidget_SetPtmf48Zero(void *widget_raw);
void EnbMenuWidget_SetPtmf48Quad(void *widget_raw);
s32 EnbOverlayFont_Utf8ToUtf16(u16 *out_utf16, const char *utf8_str);
s32 EnbOverlayFont_Utf16ToUtf8(char *out_utf8, const u16 *utf16_str);

#endif
