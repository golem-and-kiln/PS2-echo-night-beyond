#ifndef RENDER_MONITOR_SUBWINDOW_DRAW_H
#define RENDER_MONITOR_SUBWINDOW_DRAW_H

#include "common.h"
#include "types/all_types.h"

void EnbMonitorCamRef_ApplyProjection(void *ref_raw, void *viewport_raw, const void *rect_raw);
void EnbMonitorCamRef_DrawPipFrame(void *ref_raw, void *viewport_raw, const void *rect_raw, u32 rgba_word);
void EnbMonitorQuad_EmitTextured(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val);
const void *EnbMonitorTexSlot_GetUvMax(const void *uv_base);
const void *EnbMonitorTexSlot_GetUvMin(const void *uv_base);
void EnbGifStream_PushClampReg(void *cursor_raw, const u64 *reg_val);
void EnbGifStream_PushAlphaReg(void *cursor_raw, const u64 *reg_val);
void EnbMonitorCam_DrawPreviewPip(void *ref_raw, void *viewport_raw);
void EnbMonitorCam_DrawMainView(void *ref_raw, void *viewport_raw, const void *rect_raw, u32 rgba_word);
void EnbMonitorQuad_EmitClipped(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val);
const void *EnbMonitorRect_GetMaxCorner(const void *rect_raw);
const void *EnbMonitorRect_GetMinCorner(const void *rect_raw);

#endif /* RENDER_MONITOR_SUBWINDOW_DRAW_H */
