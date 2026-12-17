#ifndef MENU_OVERLAY_PRINT_SYS_H
#define MENU_OVERLAY_PRINT_SYS_H

#include <stdarg.h>

#include "common.h"
#include "types/all_types.h"

void EnbPrintSystem_SelectSlot(EnbDrawSystemBase *print_sys, s32 slot_idx);
void EnbPrintSystem_InitResources(EnbDrawSystemBase *print_sys);
void EnbPrintSystem_MeasureFormattedV(
    EnbVec2f *out_size,
    const EnbDrawSystemBase *print_sys,
    const char *fmt,
    va_list ap);
void EnbPrintSystem_MeasureFormatted(
    EnbVec2f *out_size,
    const EnbDrawSystemBase *print_sys,
    const char *fmt,
    ...);
void EnbPrintSystem_SetScreenOffset(EnbDrawSystemBase *print_sys, s32 ox, s32 oy);
s32 EnbPrintSystem_MeasureTextWidth(EnbDrawSystemBase *print_sys, const char *str);
void EnbDrawColor_SetRgba(void *print_sys, const u32 *rgba);
void EnbPrintSystem_SetFontSize(EnbDrawSystemBase *print_sys, s32 px_size);
void EnbPrintSystem_SetTabSize(void *print_sys, s32 tab_cols);
void EnbPrintSystem_SetFontSpacing(EnbDrawSystemBase *print_sys, f32 sx, f32 sy);
void EnbPrintSystem_DrawTextRectV(
    void *print_sys,
    const EnbVec4f *rect,
    const char *fmt,
    va_list ap);
void EnbPrintSystem_DrawStatusTextV(
    void *print_sys,
    const char *fmt,
    va_list ap,
    f32 x,
    f32 y);
void EnbPrintSystem_DrawAtCursorV(void *print_sys, const char *fmt, va_list ap);
s32 EnbPrintSystem_Printf(void *print_sys, const char *fmt, ...);
void EnbOverlay_DrawStatusText(void *print_sys, const char *fmt, f64 x, f64 y, ...);
void *EnbPrintSystem_BeginFrame(void *print_sys);
void EnbPrintSystem_BeginOverlayDraw(void *print_sys, void *cursor_raw, u8 upload_tex);

#endif /* MENU_OVERLAY_PRINT_SYS_H */
