/* Monitor camera picture-in-picture subwindow projection, GS/GIF quad emitters, and render pass. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "render/monitor_subwindow_draw.h"

static void enb_build_saved_tex_desc(EnbScreenTexDesc *out_desc, const EnbRect4i *tex_rect) {
    gEnbMonitor_SavedTexRect = *tex_rect;
    out_desc->tex0 = gEnbMonitor_SavedTex0;
    out_desc->clut_or_misc = gEnbMonitor_SavedTexClut;
    out_desc->width = gEnbMonitor_SavedTexWidth;
    out_desc->height = gEnbMonitor_SavedTexHeight;
    out_desc->viewport_rect = gEnbMonitor_SavedTexRect;
    out_desc->clear_rgba = gEnbMonitor_SavedClearRgba;
    out_desc->reserved_2c = 0U;
    out_desc->origin_pos.x = EnbBits_S32ToF32(gEnbGp_State_418);
    out_desc->origin_pos.y = gEnbMonitor_SavedOriginY;
    out_desc->origin_pos.z = gEnbMonitor_SavedOriginZ;
    out_desc->origin_pos.w = 1.0f;
}

static u64 enb_pack_gs_clamp_rect(const EnbRect4i *rect) {
    u64 max_v = ((u64)(u32)(rect->y1 - 1) << 34);
    u64 min_v = ((u64)(u32)rect->y0 << 24);
    u64 max_u = ((u64)(u32)(rect->x1 - 1) << 14);
    u64 min_u = ((u64)(u32)rect->x0 << 4);

    return max_v | min_v | max_u | min_u | 0x0AULL;
}

void EnbMonitorCamRef_ApplyProjection(void *ref_raw, void *viewport_raw, const void *rect_raw) {
    EnbMonitorCamRef *ref = ref_raw;
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    f32 proj_sx;
    f32 proj_sy;

    if (ref->slot_08 == NULL) {
        return;
    }
    proj_sx = (f32)(rect->x1 - rect->x0) / 512.0f;
    proj_sy = (f32)(rect->y1 - rect->y0) / 448.0f;
    EnbDrawViewport_UpdateProjection(viewport, proj_sx, proj_sy, 1.0f);
    EnbGhostCamCtrl_ApplyCamera(ref->slot_08, viewport);
}

void EnbMonitorCamRef_DrawPipFrame(void *ref_raw, void *viewport_raw, const void *rect_raw, u32 rgba_word) {
    EnbMonitorCamRef *ref = ref_raw;
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    const EnbMonitorPipTexSlot *pip_slot = &kEnbMonitor_PipTexSlots[ref->index_04];
    void *cursor_raw = viewport->gif_cursor;
    EnbScreenTexDesc tex_desc;
    u64 clamp_reg;
    u64 alpha_reg;
    u64 clamp_copy;
    u64 alpha_copy;
    u32 dma_ret_hi;
    u64 dma_ret_lo;
    u32 dma_cnt_hi;
    u64 dma_cnt_lo;
    u32 assigned_rgba;
    u32 src_rgba = rgba_word;
    const void *uv_min;
    const void *uv_max;

    clamp_reg = enb_pack_gs_clamp_rect(&pip_slot->tex_rect);
    alpha_reg = ((u64)((src_rgba >> 24) & 0xFFU) << 32) | 0x64ULL;

    DmaPacket_WriteRetTag(&dma_ret_hi, 3U);
    DmaPacket_WriteCntTag(&dma_ret_lo, 3U);
    GifPacket_PushQuad(cursor_raw, &dma_ret_hi, &dma_ret_lo);
    EnbGifStream_PushAdTag(viewport->gif_cursor, 1U, 2);

    EnbGsAlphaReg_Copy(&alpha_copy, &alpha_reg);
    EnbGifStream_PushAlphaReg(viewport->gif_cursor, &alpha_copy);

    EnbGsClampReg_Copy(&clamp_copy, &clamp_reg);
    EnbGifStream_PushClampReg(viewport->gif_cursor, &clamp_copy);

    enb_build_saved_tex_desc(&tex_desc, &pip_slot->tex_rect);
    EnbDrawViewport_SetTex0Packet(viewport, &tex_desc);

    EnbWordValue_Assign(&assigned_rgba, &src_rgba);
    uv_min = EnbMonitorTexSlot_GetUvMin(&pip_slot->uv_min);
    uv_max = EnbMonitorTexSlot_GetUvMax(&pip_slot->uv_min);
    EnbMonitorQuad_EmitTextured(viewport, rect, uv_min, uv_max, &assigned_rgba, 0x20U);

    dma_ret_lo = 0ULL;
    DmaPacket_WriteRetTag(&dma_cnt_hi, 2U);
    DmaPacket_WriteCntTag(&dma_cnt_lo, 2U);
    GifPacket_PushQuad(cursor_raw, &dma_cnt_hi, &dma_cnt_lo);
    EnbGifStream_PushAdTag(viewport->gif_cursor, 1U, 1);

    alpha_copy = 0ULL;
    EnbGsClampReg_Copy(&clamp_copy, &alpha_copy);
    EnbGifStream_PushClampReg(viewport->gif_cursor, &clamp_copy);
}

void EnbMonitorQuad_EmitTextured(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val) {
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    const EnbVec2f *uv_min = uv_min_raw;
    const EnbVec2f *uv_max = uv_max_raw;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    u64 *wp;
    u32 color = *rgba_word;
    u32 r = color & 0xFFU;
    u32 g = (color >> 8) & 0xFFU;
    u32 b = (color >> 16) & 0xFFU;
    u32 a = (color >> 24) & 0xFFU;
    u32 x0 = (u32)((viewport->gs_offset_x + rect->x0) << 4);
    u32 y0 = (u32)((viewport->gs_offset_y + rect->y0) << 4);
    u32 x1 = (u32)((viewport->gs_offset_x + rect->x1) << 4);
    u32 y1 = (u32)((viewport->gs_offset_y + rect->y1) << 4);

    wp = cursor->write_ptr;
    wp[0] = 0x10000006ULL;
    wp[1] = (0x50000006ULL << 32);
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    if (a < 0x80U) {
        wp[0] = (0x502B4000ULL << 32) | 0x8001ULL;
    } else {
        wp[0] = (0x500B4000ULL << 32) | 0x8001ULL;
    }
    wp[1] = 0x0000000000052521ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)g << 32) | (u64)r;
    wp[1] = ((u64)a << 32) | (u64)b;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)EnbBits_F32ToU32(uv_min->y) << 32) | (u64)EnbBits_F32ToU32(uv_min->x);
    wp[1] = (u64)0x3F800000U;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y0 << 32) | (u64)x0;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)EnbBits_F32ToU32(uv_max->y) << 32) | (u64)EnbBits_F32ToU32(uv_max->x);
    wp[1] = (u64)0x3F800000U;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y1 << 32) | (u64)x1;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;
}

const void *EnbMonitorTexSlot_GetUvMax(const void *uv_base) {
    const EnbVec2f *uv = uv_base;

    return &uv[1];
}

const void *EnbMonitorTexSlot_GetUvMin(const void *uv_base) {
    return uv_base;
}

void EnbGifStream_PushClampReg(void *cursor_raw, const u64 *reg_val) {
    EnbGifStreamCursor *cursor = cursor_raw;

    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x08ULL;
    cursor->write_ptr += 2;
}

void EnbGifStream_PushAlphaReg(void *cursor_raw, const u64 *reg_val) {
    EnbGifStreamCursor *cursor = cursor_raw;

    cursor->write_ptr[0] = *reg_val;
    cursor->write_ptr[1] = 0x42ULL;
    cursor->write_ptr += 2;
}

void EnbMonitorCam_DrawPreviewPip(void *ref_raw, void *viewport_raw) {
    EnbMonitorCamRef *ref = ref_raw;
    EnbDrawViewport *viewport = viewport_raw;
    const EnbMonitorPipTexSlot *pip_slot = &kEnbMonitor_PipTexSlots[ref->index_04];
    EnbScreenTexDesc saved_desc;
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *top_desc;
    EnbVec4f fog_vec;

    enb_build_saved_tex_desc(&saved_desc, &pip_slot->tex_rect);
    viewport->tex_stack_top--;
    *viewport->tex_stack_top = saved_desc;
    EnbDrawViewport_PushRenderTarget(&saved_desc, viewport, 1);

    EnbMonitorCamRef_ApplyProjection(ref, viewport, &pip_slot->tex_rect);

    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, top_desc, 0);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    {
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(top_desc);
        EnbDrawViewport_UpdateProjVec(viewport, EnbVec4_CopyFromVec3(&fog_vec, origin_raw));
    }
}

void EnbMonitorCam_DrawMainView(void *ref_raw, void *viewport_raw, const void *rect_raw, u32 rgba_word) {
    EnbMonitorCamRef *ref = ref_raw;
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    const EnbMonitorPipTexSlot *pip_slot = &kEnbMonitor_PipTexSlots[ref->index_04];
    void *cursor_raw = viewport->gif_cursor;
    EnbScreenTexDesc saved_desc;
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *top_desc;
    EnbVec4f fog_vec;
    u64 clamp_reg;
    u64 clamp_copy;
    u32 dma_hi;
    u64 dma_lo;
    u32 src_rgba = rgba_word;
    u32 assigned_rgba;
    const void *pt_min;
    const void *pt_max;

    EnbDrawViewport_SetScissorRect(viewport, rect);
    EnbMonitorCamRef_ApplyProjection(ref, viewport, rect);
    EnbDrawViewport_SetTex0Packet(viewport, viewport->tex_stack_top);

    enb_build_saved_tex_desc(&saved_desc, &pip_slot->tex_rect);
    viewport->tex_stack_top--;
    *viewport->tex_stack_top = saved_desc;
    EnbDrawViewport_PushRenderTarget(&saved_desc, viewport, 1);

    clamp_reg = enb_pack_gs_clamp_rect(rect);
    DmaPacket_WriteRetTag(&dma_hi, 2U);
    DmaPacket_WriteCntTag(&dma_lo, 2U);
    GifPacket_PushQuad(cursor_raw, &dma_hi, &dma_lo);
    EnbGifStream_PushAdTag(viewport->gif_cursor, 1U, 1);
    EnbGsClampReg_Copy(&clamp_copy, &clamp_reg);
    EnbGifStream_PushClampReg(viewport->gif_cursor, &clamp_copy);

    EnbWordValue_Assign(&assigned_rgba, &src_rgba);
    pt_min = EnbMonitorRect_GetMinCorner(rect);
    pt_max = EnbMonitorRect_GetMaxCorner(rect);
    EnbMonitorQuad_EmitClipped(viewport, rect, pt_min, pt_max, &assigned_rgba, 0x0007FFF0U);

    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, top_desc, 0);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    {
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(top_desc);
        EnbDrawViewport_UpdateProjVec(viewport, EnbVec4_CopyFromVec3(&fog_vec, origin_raw));
    }
}

void EnbMonitorQuad_EmitClipped(
    void *viewport_raw,
    const void *rect_raw,
    const void *uv_min_raw,
    const void *uv_max_raw,
    const u32 *rgba_word,
    u32 z_val) {
    EnbDrawViewport *viewport = viewport_raw;
    const EnbRect4i *rect = rect_raw;
    const EnbVec2i *uv_min = uv_min_raw;
    const EnbVec2i *uv_max = uv_max_raw;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    u64 *wp;
    u32 color = *rgba_word;
    u32 r = color & 0xFFU;
    u32 g = (color >> 8) & 0xFFU;
    u32 b = (color >> 16) & 0xFFU;
    u32 a = (color >> 24) & 0xFFU;
    u32 u0 = (u32)(uv_min->x << 4);
    u32 v0 = (u32)(uv_min->y << 4);
    u32 u1 = (u32)(uv_max->x << 4);
    u32 v1 = (u32)(uv_max->y << 4);
    u32 x0 = (u32)((viewport->gs_offset_x + rect->x0) << 4);
    u32 y0 = (u32)((viewport->gs_offset_y + rect->y0) << 4);
    u32 x1 = (u32)((viewport->gs_offset_x + rect->x1) << 4);
    u32 y1 = (u32)((viewport->gs_offset_y + rect->y1) << 4);

    wp = cursor->write_ptr;
    wp[0] = 0x10000006ULL;
    wp[1] = (0x50000006ULL << 32);
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    if (a < 0x80U) {
        wp[0] = (0x50AB4000ULL << 32) | 0x8001ULL;
    } else {
        wp[0] = (0x508B4000ULL << 32) | 0x8001ULL;
    }
    wp[1] = 0x0000000000053531ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)g << 32) | (u64)r;
    wp[1] = ((u64)a << 32) | (u64)b;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)v0 << 32) | (u64)u0;
    wp[1] = 0ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y0 << 32) | (u64)x0;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)v1 << 32) | (u64)u1;
    wp[1] = 0ULL;
    cursor->write_ptr += 2;

    wp = cursor->write_ptr;
    wp[0] = ((u64)y1 << 32) | (u64)x1;
    wp[1] = (u64)z_val;
    cursor->write_ptr += 2;
}

const void *EnbMonitorRect_GetMaxCorner(const void *rect_raw) {
    const EnbRect4i *rect = rect_raw;

    return &rect->x1;
}

const void *EnbMonitorRect_GetMinCorner(const void *rect_raw) {
    return rect_raw;
}
