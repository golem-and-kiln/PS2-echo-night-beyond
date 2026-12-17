/* Debug overlay print system formatting, font state setters, and GS/GIF text batching. */

#include <stdarg.h>
#include <stdint.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "menu/overlay_print_sys.h"

static void enb_format_print_buf(char *buf, const char *fmt, va_list ap) {
    const char *default_str = kEnbStr_PrintEmptyLine;
    char *term;

    if (default_str != NULL) {
        CRT__strncpy(buf, default_str, 0x3FF);
        term = EnbStr_Advance1024(buf, 0x3FF);
        *term = '\0';
    } else {
        term = EnbStr_Advance1024(buf, 0);
        *term = '\0';
    }
    if (fmt != NULL) {
        SCE__vsnprintf(buf, 0x400, fmt, ap);
        term = EnbStr_Advance1024(buf, 0x3FF);
        *term = '\0';
    } else {
        term = EnbStr_Advance1024(buf, 0);
        *term = '\0';
    }
}

void EnbPrintSystem_SelectSlot(EnbDrawSystemBase *print_sys, s32 slot_idx) {
    void *sys_raw = print_sys;
    EnbPrintSystemExt *sys = sys_raw;

    EnbOverlayFont_SelectContext(&sys->slots[slot_idx].font_ctx_58);
    sys->active_slot_290 = slot_idx;
}

void EnbPrintSystem_InitResources(EnbDrawSystemBase *print_sys) {
    void *sys_raw = print_sys;
    EnbPrintSystemExt *sys = sys_raw;

    sys->disable_draw_14 = 1U;
    sys->frame_pending_15 = 1U;
    sys->line_idx_28 = 0U;
    sys->overlay_enabled = 1U;
    sys->active_slot_290 = 0;
    sys->font_scale_294 = 1.0f;
}

void EnbPrintSystem_MeasureFormattedV(
    EnbVec2f *out_size,
    const EnbDrawSystemBase *print_sys,
    const char *fmt,
    va_list ap) {
    char buf[0x400];
    f32 w;
    f32 h;

    (void)print_sys;
    enb_format_print_buf(buf, fmt, ap);
    EnbOverlayFont_MeasureTextBounds(&w, &h, buf, 0);
    out_size->x = w;
    out_size->y = h;
}

void EnbPrintSystem_MeasureFormatted(
    EnbVec2f *out_size,
    const EnbDrawSystemBase *print_sys,
    const char *fmt,
    ...) {
    va_list ap;

    va_start(ap, fmt);
    EnbPrintSystem_MeasureFormattedV(out_size, print_sys, fmt, ap);
    va_end(ap);
}

void EnbPrintSystem_SetScreenOffset(EnbDrawSystemBase *print_sys, s32 ox, s32 oy) {
    (void)print_sys;
    EnbOverlayFont_SetScreenOffset(ox, oy);
}

s32 EnbPrintSystem_MeasureTextWidth(EnbDrawSystemBase *print_sys, const char *str) {
    (void)print_sys;
    return EnbOverlayFont_MeasureTextWidth(str);
}

void EnbDrawColor_SetRgba(void *print_sys, const u32 *rgba) {
    EnbPrintSystemExt *sys = print_sys;

    sys->color_rgba_0c = *rgba;
    EnbOverlayFont_SetRgbaU32(*rgba);
}

void EnbPrintSystem_SetFontSize(EnbDrawSystemBase *print_sys, s32 px_size) {
    void *sys_raw = print_sys;
    EnbPrintSystemExt *sys = sys_raw;
    const EnbPrintFontTexInfo *tex_info = sys->slots[sys->active_slot_290].tex_info_98;
    f32 scale = (f32)px_size / (f32)tex_info->glyph_h_08;

    EnbOverlayFont_SetScale(0.8f * scale, scale * sys->font_scale_294);
}

void EnbPrintSystem_SetTabSize(void *print_sys, s32 tab_cols) {
    (void)print_sys;
    EnbOverlayFont_SetAlignAndMode(tab_cols);
}

void EnbPrintSystem_SetFontSpacing(EnbDrawSystemBase *print_sys, f32 sx, f32 sy) {
    (void)print_sys;
    EnbOverlayFont_SetSpacing(sx, sy);
}

void EnbPrintSystem_DrawTextRectV(
    void *print_sys,
    const EnbVec4f *rect,
    const char *fmt,
    va_list ap) {
    EnbPrintSystemExt *sys = print_sys;
    char buf[0x400];
    EnbVec4f scaled_rect;

    if (sys->disable_draw_14 != 0U) {
        return;
    }
    enb_format_print_buf(buf, fmt, ap);

    scaled_rect.x = 0.8f * rect->x;
    scaled_rect.y = sys->font_scale_294 * rect->y;
    scaled_rect.z = 0.8f * rect->z;
    scaled_rect.w = sys->font_scale_294 * rect->w;
    EnbOverlayText_EnqueueVec4fFmt(&scaled_rect, "%s", buf);
}

void EnbPrintSystem_DrawStatusTextV(
    void *print_sys,
    const char *fmt,
    va_list ap,
    f32 x,
    f32 y) {
    EnbPrintSystemExt *sys = print_sys;
    char buf[0x400];

    if (sys->disable_draw_14 != 0U) {
        return;
    }
    enb_format_print_buf(buf, fmt, ap);
    EnbOverlayText_EnqueueFmt("%s", 0.8f * x, y * sys->font_scale_294, buf);
}

void EnbPrintSystem_DrawAtCursorV(void *print_sys, const char *fmt, va_list ap) {
    EnbPrintSystemExt *sys = print_sys;
    char buf[0x400];
    f32 cx;
    f32 cy;

    if (sys->disable_draw_14 != 0U) {
        return;
    }
    enb_format_print_buf(buf, fmt, ap);
    EnbOverlayFont_GetCursor(&cx, &cy);
    EnbOverlayText_EnqueueFmt("%s", cx, cy, buf);
}

s32 EnbPrintSystem_Printf(void *print_sys, const char *fmt, ...) {
    void *overlay_raw = gEnbDebug_OverlayDrawSysPtr;
    EnbPrintSystemExt *overlay_sys = overlay_raw;
    EnbPrintScopeGuard scope;
    va_list ap;

    (void)print_sys;
    scope.owner_00 = NULL;
    scope.active_04 = 0U;
    scope.line_step_08 = 1000000.0f;
    {
        const void *vt_raw = &kEnbDebugTextWriter_Vtable;
        scope.vtable_0c = vt_raw;
    }

    if (scope.active_04 != 0U) {
        scope.vtable_0c->begin_scope(&scope, &overlay_sys->lines[overlay_sys->line_idx_28]);
    }
    va_start(ap, fmt);
    if (scope.active_04 != 0U) {
        EnbOverlayFont_AdvanceLine(scope.line_step_08);
        EnbPrintSystem_DrawAtCursorV(gEnbDebug_OverlayDrawSysPtr, fmt, ap);
    }
    va_end(ap);

    if (scope.owner_00 != NULL) {
        scope.vtable_0c->end_scope(&scope);
    }
    return 0;
}

void EnbOverlay_DrawStatusText(void *print_sys, const char *fmt, f64 x, f64 y, ...) {
    void *overlay_raw = gEnbDebug_OverlayDrawSysPtr;
    EnbPrintSystemExt *overlay_sys = overlay_raw;
    EnbPrintScopeGuard scope;
    va_list ap;

    (void)print_sys;
    scope.owner_00 = NULL;
    scope.active_04 = 0U;
    scope.line_step_08 = 1000000.0f;
    {
        const void *vt_raw = &kEnbDebugTextWriter_Vtable;
        scope.vtable_0c = vt_raw;
    }

    if (scope.active_04 != 0U) {
        scope.vtable_0c->begin_scope(&scope, &overlay_sys->lines[overlay_sys->line_idx_28]);
    }
    va_start(ap, y);
    if (scope.active_04 != 0U) {
        EnbOverlayFont_AdvanceLine(scope.line_step_08);
        EnbPrintSystem_DrawStatusTextV(gEnbDebug_OverlayDrawSysPtr, fmt, ap, (f32)x, (f32)y);
    }
    va_end(ap);

    if (scope.owner_00 != NULL) {
        scope.vtable_0c->end_scope(&scope);
    }
}

void *EnbPrintSystem_BeginFrame(void *print_sys) {
    EnbPrintSystemExt *sys = print_sys;
    EnbPrintSlotExt *slot = &sys->slots[sys->active_slot_290];
    u64 *dma_buf;
    u64 *cur;
    u64 *call_tag_slot;
    u64 *prev_slot;
    u64 tex0_val;
    u32 tex0_alpha_byte;

    if (sys->frame_pending_15 != 0U) {
        return NULL;
    }

    dma_buf = EnbOverlayGs_EndBatch();
    dma_buf[0] = 0x10000004ULL;
    dma_buf[1] = (0x50000004ULL << 32);

    cur = dma_buf + 2;
    cur[0] = (0x10000004ULL << 32) | 0x8003ULL;
    cur[1] = 0x0EULL;
    cur += 2;

    cur[0] = 0ULL;
    cur[1] = 0x3FULL;
    cur += 2;

    tex0_val = slot->tex0_reg_18;
    tex0_alpha_byte = (u32)(((tex0_val >> 56) & ~0xE0ULL) | 0x20ULL);
    tex0_val = (tex0_val & 0x00FFFFFFFFFFFFFFULL) | ((u64)tex0_alpha_byte << 56);

    cur[0] = slot->tex1_reg_20;
    cur[1] = 0x14ULL;
    cur += 2;

    cur[0] = tex0_val;
    cur[1] = 0x06ULL;
    cur += 2;

    call_tag_slot = cur + 2;
    cur[0] = 0x60000000ULL;
    cur[1] = 0ULL;
    cur[2] = ((u64)(uintptr_t)dma_buf << 32) | 0x50000004ULL;
    cur[3] = 0ULL;
    cur[4] = ((u64)(uintptr_t)sys->dma_prev_10 << 32) | 0x50000004ULL;
    cur[5] = 0ULL;

    sys->frame_pending_15 = 1U;

    prev_slot = sys->dma_prev_10;
    prev_slot[-2] = ((u64)(uintptr_t)call_tag_slot << 32) | 0x20000000ULL;
    prev_slot[-1] = 0ULL;
    return cur + 6;
}

void EnbPrintSystem_BeginOverlayDraw(void *print_sys, void *cursor_raw, u8 upload_tex) {
    EnbPrintSystemExt *sys = print_sys;
    EnbPrintSlotExt *slot = &sys->slots[sys->active_slot_290];
    EnbPrintDmaCursor *dma_cur = cursor_raw;
    EnbPrintFontDesc *font_desc;
    const void *empty_raw = kEnbStr_PrintEmptyLine;
    const char *empty_str = empty_raw;
    u64 cbp_bits;
    s32 qwc;
    u32 rgba;

    if (sys->frame_pending_15 != 1U) {
        return;
    }

    if (upload_tex == 1U) {
        EnbGsTex_UploadImageAndClut(cursor_raw, slot, 1);
    }

    font_desc = slot->font_desc_4c;
    font_desc->tex0_10 = (font_desc->tex0_10 & ~0x3FFFULL) | (slot->tex0_reg_18 & 0x3FFFULL);
    cbp_bits = ((slot->tex0_reg_18 >> 37) & 0x3FFFULL) << 37;
    font_desc->tex0_10 = (font_desc->tex0_10 & ~(0x3FFFULL << 37)) | cbp_bits;

    EnbOverlayFont_SetTexSlot(0, slot->font_desc_4c);

    sys->dma_prev_10 = dma_cur->write_ptr_04 + 2;
    qwc = (s32)(dma_cur->end_ptr_08 - dma_cur->write_ptr_04) >> 1;
    EnbOverlayGs_SetFontBuffer(sys->dma_prev_10, qwc << 4);
    EnbOverlayGs_BeginBatch();

    EnbOverlayFont_SetScale(1.2f, 1.5f * sys->font_scale_294);
    EnbOverlayText_EnqueueFmt(
        "%s",
        0.8f * sys->origin_x_04,
        sys->origin_y_08 * sys->font_scale_294,
        empty_str);

    rgba = ((u32)sys->color_a_0f << 24) |
           ((u32)sys->color_r_0c << 16) |
           ((u32)sys->color_g_0d << 8) |
           (u32)sys->color_b_0e;
    EnbOverlayFont_SetRgbaU32(rgba);
    sys->frame_pending_15 = 0U;
}
