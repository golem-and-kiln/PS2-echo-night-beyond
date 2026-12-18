/* Debug font loading, print line buffering, and 2D text writer overlay utilities. */

#include <stdarg.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "core/print_system.h"

/* 0x0015B060 */
void EnbPrintSystem_DrawOverlay(void *print_sys_raw, EnbDrawViewport *viewport) {
    EnbPrintSystemView *print_sys = print_sys_raw;
    EnbGifCursorStateView *gif;
    EnbDrawPacketBuffer *line;

    if (print_sys->overlay_active != 0U) {
        return;
    }

    EnbGsTex_UploadImageAndClut(
        viewport->gif_cursor,
        &print_sys->slots[print_sys->active_font_idx],
        1U
    );

    {
        void *raw_gif = viewport->gif_cursor;
        gif = raw_gif;
    }
    line = &print_sys->lines[print_sys->active_line_idx];

    gif->write_ptr[0] = ENB_PRINT_DMA_CALL_TAG | ((u64)(uptr)line->base_ptr << 32);
    gif->write_ptr[1] = 0ULL;
    gif->write_ptr += 2;

    line->write_ptr[0] = ENB_PRINT_DMA_RET_TAG;
    line->write_ptr[1] = 0ULL;
    line->write_ptr += 2;

    print_sys->overlay_active = 1U;
}

/* 0x0015B140 */
void EnbDrawCore_UpdateTimers(void *draw_core_raw) {
    EnbPrintSystemView *print_sys = draw_core_raw;
    EnbDrawPacketBuffer *line;

    if (print_sys->overlay_active != 1U) {
        return;
    }

    print_sys->active_line_idx ^= 1U;
    line = &print_sys->lines[print_sys->active_line_idx];
    line->write_ptr = line->base_ptr;

    print_sys->cursor_x = 16.0f;
    print_sys->cursor_y = 16.0f;

    EnbOverlayText_EnqueueFmt(
        kEnbStr_PrintEmptyLine,
        12.8f,
        16.0f * print_sys->font_scale
    );

    print_sys->text_color_rgba = ENB_PRINT_DEFAULT_COLOR_RGBA;
    EnbOverlayFont_SetRgbaU32(ENB_PRINT_DEFAULT_COLOR_RGBA);
    EnbOverlayFont_SetAlignAndMode(0);
    print_sys->overlay_active = 0U;
}

/* 0x0015B1F0 */
void EnbPrintSystem_OpenFont(EnbDrawSystemBase *print_sys_base) {
    void *raw_sys = print_sys_base;
    EnbPrintSystemView *print_sys = raw_sys;
    const char *tex_paths[ENB_PRINT_MAX_LINES];
    const char *clut_paths[ENB_PRINT_MAX_LINES];
    u8 mem_tag_scope[4];
    s32 i;

    EnbMemTracker_TagPtr(mem_tag_scope, kEnbStr_PrintSystemTag);

    for (i = 0; i < ENB_PRINT_MAX_LINES; i++) {
        tex_paths[i] = kEnbPrint_FontTexPaths[i];
        clut_paths[i] = kEnbPrint_FontClutPaths[i];
    }

    for (i = 0; i < ENB_PRINT_MAX_LINES; i++) {
        EnbPrintSlot_LoadFontTexture(&print_sys->slots[i], tex_paths[i], clut_paths[i]);
    }

    EnbOverlayFont_SelectContext(print_sys->slots[0].draw_ctx_storage);

    print_sys->active_font_idx = 0;
    print_sys->overlay_active = 1U;
    print_sys->overlay_dirty = 1U;

    for (i = 0; i < ENB_PRINT_MAX_LINES; i++) {
        u32 list_bytes = EnbGsPrint_CalcDrawListBytes(ENB_PRINT_LIST_BYTES, 0);
        EnbDrawPacketBuffer_Alloc(&print_sys->lines[i], 0, (s32)(list_bytes >> 4));
    }

    print_sys->active_line_idx = 0U;
    EnbMemTracker_DetachScope(mem_tag_scope, -1);
}

/* 0x0015B300 */
void *EnbDebugTextWriter_Destroy(void *writer_raw, s16 delete_flag) {
    EnbDebugTextWriterView *writer = writer_raw;

    if (writer != NULL) {
        writer->vtable = &kEnbDebugTextWriter_Vtable;
        if (writer->gif_cursor != NULL) {
            const EnbDebugTextWriterVtable *vt = writer->vtable;
            vt->end(writer);
        }
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(writer);
        }
    }

    return writer;
}

/* 0x0015B380 */
void EnbDebugTextWriter_NoOpSlot2(void *self) {
    (void)self;
}

/* 0x0015B390 */
void EnbDebugTextWriter_NoOpSlot1(void *self, void *line) {
    (void)self;
    (void)line;
}

/* 0x0015B3A0 */
void *EnbDebugTextWriter_Construct(void *writer_raw) {
    EnbDebugTextWriterView *writer = writer_raw;

    writer->gif_cursor = NULL;
    writer->is_open = 1U;
    writer->scale = 1000000.0f;
    writer->vtable = &kEnbDebugTextWriter_Vtable;
    writer->is_open = 0U;

    if (writer->is_open != 0U) {
        void *raw_sys = gEnbDebug_OverlayDrawSysPtr;
        EnbPrintSystemView *print_sys = raw_sys;
        const EnbDebugTextWriterVtable *vt = writer->vtable;
        vt->begin(writer, &print_sys->lines[print_sys->active_line_idx]);
    }

    return writer;
}

/* 0x0015B420 */
void EnbDebugTextScope_BeginPrint(void *scope_raw) {
    EnbDebugTextScopeView *scope = scope_raw;
    void *write_ptr = EnbPrintSystem_BeginFrame(gEnbPrint_SystemPtr);

    scope->gif_cursor->write_ptr = write_ptr;
    scope->gif_cursor->active_flag = 0U;
}

/* 0x0015B460 */
void EnbDebugTextScope_EndPrint(void *scope_raw, EnbDrawViewport *viewport) {
    EnbDebugTextScopeView *scope = scope_raw;
    void *raw_gif = viewport->gif_cursor;
    EnbGifCursorStateView *gif = raw_gif;

    gif->active_flag = 1U;
    scope->gif_cursor = gif;
    EnbPrintSystem_BeginOverlayDraw(gEnbPrint_SystemPtr, gif, 1U);
}

/* 0x0015B480 */
void EnbDebugTextWriter_PrintLineV(void *writer_raw, const EnbVec4f *rect, const char *fmt, ...) {
    EnbDebugTextWriterView *writer = writer_raw;
    va_list args;

    if (writer->is_open == 0U) {
        return;
    }

    va_start(args, fmt);
    EnbOverlayFont_AdvanceLine(writer->scale);
    EnbPrintSystem_DrawTextRectV(gEnbDebug_OverlayDrawSysPtr, rect, fmt, args);
    va_end(args);
}

/* 0x0015B520 */
void EnbDraw2D_DrawFormattedText(void *scope, const char *fmt, va_list args, f32 x, f32 y) {
    EnbDebugTextWriterView *writer = scope;

    if (writer->is_open == 0U) {
        return;
    }

    EnbOverlayFont_AdvanceLine(writer->scale);
    EnbPrintSystem_DrawStatusTextV(gEnbDebug_OverlayDrawSysPtr, fmt, args, x, y);
}

/* 0x0015B5A0 */
void EnbDebugTextWriter_DrawFormatted(void *writer_raw, const char *fmt, f32 x, f32 y, ...) {
    EnbDebugTextWriterView *writer = writer_raw;
    va_list args;

    if (writer->is_open == 0U) {
        return;
    }

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wvarargs"
    va_start(args, y);
#pragma clang diagnostic pop
    EnbOverlayFont_AdvanceLine(writer->scale);
    EnbPrintSystem_DrawStatusTextV(gEnbDebug_OverlayDrawSysPtr, fmt, args, x, y);
    va_end(args);
}

/* 0x0015B650 */
void EnbPrintSlot_LoadFontTexture(void *slot_raw, const char *tex_name, const char *clut_name) {
    EnbPrintFontSlotView *slot = slot_raw;
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    const void *raw_fs_vt = fs->vtable;
    const EnbFileSystemEx2Vtable *fs_vt = raw_fs_vt;
    char tex_path_buf[0x110];
    char ccm_path_buf[0x110];
    const char *resolved_path;
    s32 vram_bytes;
    s32 block_bytes;
    s32 tbp0;
    s32 cbp;
    s32 tw;
    s32 th;
    s32 psm;
    s32 cpsm;
    EnbFontCcmHeader *ccm_hdr;

    resolved_path = EnbPathStatic_Format(tex_path_buf, 1, tex_name);
    fs_vt->load_file(fs, &slot->tex_buf, resolved_path, 1);

    resolved_path = EnbPathStatic_Format(ccm_path_buf, 1, clut_name);
    fs_vt->load_file(fs, &slot->font_data_buf, resolved_path, 1);

    EnbGsTex_ParseHeaderInfo(slot, slot->tex_buf.data);

    slot->tex_desc.tex0 =
        (slot->tex_desc.tex0 & ~ENB_PRINT_GS_TEX0_CLD_MASK) | ENB_PRINT_GS_TEX0_CLD_ONE;

    vram_bytes = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    vram_bytes += (s32)(EnbGs_CalcColorBufferSize(512U, 448U, 0U) * 2U);

    block_bytes = ((vram_bytes + 0xFF) / 256) << 8;
    tbp0 = (block_bytes + 0xFF) / 256;
    slot->tex_desc.tex0 =
        (slot->tex_desc.tex0 & ~ENB_PRINT_GS_TEX0_TBP_MASK) | ((u64)tbp0 & ENB_PRINT_GS_TEX0_TBP_MASK);

    tw = (s32)((slot->tex_desc.tex0 >> 26) & 0xFU);
    th = (s32)((slot->tex_desc.tex0 >> 30) & 0xFU);
    psm = (s32)((slot->tex_desc.tex0 >> 20) & 0x3FU);

    vram_bytes = block_bytes + EnbGsTex_CalcImageBytes(1 << tw, 1 << th, psm);
    block_bytes = ((vram_bytes + 0xFF) / 256) << 8;
    cbp = (block_bytes + 0xFF) / 256;

    slot->tex_desc.tex0 =
        (slot->tex_desc.tex0 & ~ENB_PRINT_GS_TEX0_CBP_MASK) |
        (((u64)cbp & ENB_PRINT_GS_TEX0_TBP_MASK) << 37);

    cpsm = (s32)((slot->tex_desc.tex0 >> 51) & 0xFU);
    EnbGsTex_CalcClutBytes(psm, cpsm);

    EnbGsPrint_BuildFontTexCtx(slot->draw_ctx_storage);
    EnbDebugViewport_SetScissorFloat(0.0f, 0.0f, 512.0f, 448.0f);
    EnbGsPrint_ResetPaletteSlot(0, 0);
    EnbGsPrint_ResetPaletteSlot(1, 0);
    EnbGsPrint_ResetPaletteSlot(2, 0);
    EnbGsPrint_ResetPaletteSlot(3, 0);
    EnbGsPrint_SetFontTexture(slot->tex_buf.data);

    ccm_hdr = slot->font_data_buf.data;
    ccm_hdr->tex0 =
        (ccm_hdr->tex0 & ~ENB_PRINT_GS_TEX0_TBP_MASK) | ((u64)tbp0 & ENB_PRINT_GS_TEX0_TBP_MASK);
    ccm_hdr->tex0 =
        (ccm_hdr->tex0 & ~ENB_PRINT_GS_TEX0_CBP_MASK) |
        (((u64)cbp & ENB_PRINT_GS_TEX0_TBP_MASK) << 37);

    EnbOverlayFont_SetTexSlot(0, slot->font_data_buf.data);
}

/* 0x0015B900 */
char *EnbStr_Advance1024(char *str, s32 offset) {
    return str + offset;
}
