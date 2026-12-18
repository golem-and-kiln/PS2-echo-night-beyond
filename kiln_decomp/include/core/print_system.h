#ifndef CORE_PRINT_SYSTEM_H
#define CORE_PRINT_SYSTEM_H

#include <stdarg.h>
#include "common.h"
#include "types/all_types.h"

#define ENB_PRINT_DEFAULT_COLOR_RGBA 0x80FFFFFFU
#define ENB_PRINT_MAX_LINES          2
#define ENB_PRINT_LIST_BYTES         0x800
#define ENB_PRINT_GS_TEX0_CLD_MASK   (7ULL << 61)
#define ENB_PRINT_GS_TEX0_CLD_ONE    (1ULL << 61)
#define ENB_PRINT_GS_TEX0_CBP_MASK   (0x3FFFULL << 37)
#define ENB_PRINT_GS_TEX0_TBP_MASK   0x3FFFULL
#define ENB_PRINT_DMA_CALL_TAG       0x50000000ULL
#define ENB_PRINT_DMA_RET_TAG        0x60000000ULL

/* 0x0015B060 */
void EnbPrintSystem_DrawOverlay(void *print_sys_raw, EnbDrawViewport *viewport);
/* 0x0015B140 */
void EnbDrawCore_UpdateTimers(void *draw_core_raw);
/* 0x0015B1F0 */
void EnbPrintSystem_OpenFont(EnbDrawSystemBase *print_sys_base);
/* 0x0015B300 */
void *EnbDebugTextWriter_Destroy(void *writer_raw, s16 delete_flag);
/* 0x0015B380 */
void EnbDebugTextWriter_NoOpSlot2(void *self);
/* 0x0015B390 */
void EnbDebugTextWriter_NoOpSlot1(void *self, void *line);
/* 0x0015B3A0 */
void *EnbDebugTextWriter_Construct(void *writer_raw);
/* 0x0015B420 */
void EnbDebugTextScope_BeginPrint(void *scope_raw);
/* 0x0015B460 */
void EnbDebugTextScope_EndPrint(void *scope_raw, EnbDrawViewport *viewport);
/* 0x0015B480 */
void EnbDebugTextWriter_PrintLineV(void *writer_raw, const EnbVec4f *rect, const char *fmt, ...);
/* 0x0015B520 */
void EnbDraw2D_DrawFormattedText(void *scope, const char *fmt, va_list args, f32 x, f32 y);
/* 0x0015B5A0 */
void EnbDebugTextWriter_DrawFormatted(void *writer_raw, const char *fmt, f32 x, f32 y, ...);
/* 0x0015B650 */
void EnbPrintSlot_LoadFontTexture(void *slot_raw, const char *tex_name, const char *clut_name);
/* 0x0015B900 */
char *EnbStr_Advance1024(char *str, s32 offset);

#endif /* CORE_PRINT_SYSTEM_H */
