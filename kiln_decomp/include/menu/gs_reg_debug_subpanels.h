#ifndef MENU_GS_REG_DEBUG_SUBPANELS_H
#define MENU_GS_REG_DEBUG_SUBPANELS_H

/* Debug GS register sub-panels (CLAMP, TEST, ALPHA, SCISSOR), combo-u8 widgets, and GIF stream writers. */

#include "common.h"
#include "types/all_types.h"

#define ENB_GS_REG_CLAMP_2 0x09ULL
#define ENB_GS_REG_ALPHA_2 0x43ULL
#define ENB_GS_REG_TEST_2  0x48ULL

typedef struct EnbDebugGsPanelBaseView {
    const EnbDebugWidgetVtable *vtable; /* +0x000 */
    u8 reserved_04[0x464];              /* +0x004 */
    s32 draw_mode;                      /* +0x468 */
    char title[16];                     /* +0x46C */
} EnbDebugGsPanelBaseView;

typedef struct EnbDebugGsClampPanel {
    const EnbDebugWidgetVtable *vtable; /* +0x000 */
    u8 reserved_04[0x478];              /* +0x004 */
    s8 wms;                             /* +0x47C */
    s8 wmt;                             /* +0x47D */
    s16 minu;                           /* +0x47E */
    s16 maxu;                           /* +0x480 */
    s16 minv;                           /* +0x482 */
    s16 maxv;                           /* +0x484 */
} EnbDebugGsClampPanel;

typedef struct EnbDebugGsTestPanel {
    const EnbDebugWidgetVtable *vtable; /* +0x000 */
    u8 reserved_04[0x478];              /* +0x004 */
    s8 ate;                             /* +0x47C */
    s8 atst;                            /* +0x47D */
    u8 aref;                            /* +0x47E */
    s8 afail;                           /* +0x47F */
    s8 date;                            /* +0x480 */
    s8 datm;                            /* +0x481 */
    s8 zte;                             /* +0x482 */
    s8 ztst;                            /* +0x483 */
} EnbDebugGsTestPanel;

typedef struct EnbDebugGsAlphaPanel {
    const EnbDebugWidgetVtable *vtable; /* +0x000 */
    u8 reserved_04[0x478];              /* +0x004 */
    s8 a;                               /* +0x47C */
    s8 b;                               /* +0x47D */
    s8 c;                               /* +0x47E */
    s8 d;                               /* +0x47F */
    u8 fix;                             /* +0x480 */
    u8 pad_481[3];                      /* +0x481 */
} EnbDebugGsAlphaPanel;

void EnbDebugGsClampPanel_Init(void *panel_raw);
void EnbDebugGsClampPanel_BuildTweaker(void *panel_raw);
void EnbDebugGsTestPanel_Init(void *panel_raw);
void EnbDebugGsTestPanel_BuildTweaker(void *panel_raw);
void EnbDebugGsAlphaPanel_Init(void *panel_raw);
void EnbDebugGsAlphaPanel_BuildTweaker(void *panel_raw);
s32 EnbDebugGsPanel_InitWidgets(void *panel_raw);
EnbDebugPanel *EnbDebugPanel_ConstructNamed(void *panel_raw, const char *name);
void *EnbDebugGsComboU8_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugGsScissorPanel_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugGsClampPanel_Destroy(void *self_raw, s16 delete_flag);
void EnbDebugGsClampPanel_ApplyDraw(void *panel_raw, void *render_ctx_raw);
void EnbDebugGs_PushClamp1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbDebugGsClampPanel_ApplyPreview(void *panel_raw, void *render_ctx_raw);
void EnbDebugGs_PushClamp2Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
u64 *EnbGsClamp2Reg_Copy(u64 *dest, const u64 *src);
void *EnbDebugGsTestPanel_Destroy(void *self_raw, s16 delete_flag);
void EnbDebugGsTestPanel_ApplyDraw(void *panel_raw, void *render_ctx_raw);
void EnbDebugGs_PushTest1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbDebugGsTestPanel_ApplyPreview(void *panel_raw, void *render_ctx_raw);
void EnbDebugGs_PushTest2Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
u64 *EnbGsTest2Reg_Copy(u64 *dest, const u64 *src);
void *EnbDebugGsAlphaPanel_Destroy(void *self_raw, s16 delete_flag);
void EnbDebugGsAlphaPanel_ApplyDraw(void *panel_raw, void *render_ctx_raw);
void EnbDebugGs_PushAlpha1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbDebugGsAlphaPanel_ApplyPreview(void *panel_raw, void *render_ctx_raw);
void EnbDebugGs_PushAlpha2Reg(EnbGifStreamCursor *cursor, const u64 *reg_val);
u64 *EnbGsAlpha2Reg_Copy(u64 *dest, const u64 *src);
void EnbDebugGsSubPanelList_EraseAt(void *subpanel_list, s32 index);
void EnbDebugGsComboU8_FormatValue(void *widget_raw, char *out_buf, s32 buf_size);
void EnbDebugGsComboU8_StepValue(void *widget_raw, s32 delta, s32 wrap_flag, s32 step_scale);

#endif /* MENU_GS_REG_DEBUG_SUBPANELS_H */
