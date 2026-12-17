#ifndef ENB_MENU_MENU_DEBUG_OVERLAY_H
#define ENB_MENU_MENU_DEBUG_OVERLAY_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbDebugOverlaySysView {
    const void *vtable_00;
    u8 pad_04[0x15C];
    u8 tex_desc_160[0x134];
    f32 scale_y_294;
} EnbDebugOverlaySysView;

typedef struct EnbDebugSlotPtrCell {
    void *ptr;
} EnbDebugSlotPtrCell;

typedef struct EnbDebugFsVtable {
    const void *slot_00;
    const void *slot_04;
    const void *slot_08;
    const void *slot_0C;
    const void *slot_10;
    const void *slot_14;
    s32 (*file_exists)(void *fs, const char *path);
} EnbDebugFsVtable;

typedef struct EnbDebugFsObj {
    const EnbDebugFsVtable *vtable;
} EnbDebugFsObj;

typedef struct EnbDebugTexPageSub {
    u8 pad_00[0x0C];
    s32 base_index_0C;
} EnbDebugTexPageSub;

typedef struct EnbDebugTexPageSlot {
    u8 pad_00[0x14];
    EnbDebugTexPageSub *sub_14;
    u8 pad_18[0x18];
    EnbTextureBank tex_bank_30;
} EnbDebugTexPageSlot;

typedef struct EnbDebugViewportView {
    u8 pad_00[0x110];
    EnbGifStreamCursor *gif_110;
    u8 pad_114[0xCC];
    s32 off_x_1E0;
    s32 off_y_1E4;
    u8 pad_1E8[0x18];
    void *tex_desc_200;
} EnbDebugViewportView;

typedef struct EnbDebugTexDescView {
    u8 pad_00[0x18];
    EnbQuadWordBlock rect_18;
} EnbDebugTexDescView;

typedef struct EnbDebugRectState {
    u32 words_00[5];
    u8 pad_14[0x10];
    u8 pad_24[0x14];
    s32 active_mask;
} EnbDebugRectState;

typedef struct EnbDebugPadCtrlView {
    u32 btn_00;
    u32 btn_04;
    u32 btn_08;
    f32 axis_x_0C;
    f32 axis_y_10;
} EnbDebugPadCtrlView;

typedef struct EnbDebugRepeatState {
    u32 held_00;
    u32 pressed_04;
    u32 repeat_08;
} EnbDebugRepeatState;

typedef struct EnbDebugOverlayInputView {
    void *pad_ctrl_00;
    u32 repeat_out_04;
    u32 pressed_out_08;
    u32 held_out_0C;
    u32 prev_held_10;
    u8 pad_14[0x10];
    EnbDebugRepeatState repeat_buf_24;
    s16 timers_30[4];
} EnbDebugOverlayInputView;

typedef struct EnbDebugSlotVtable {
    const void *reserved_00[4];
    void (*draw_slot)(void *self, void *viewport, u8 selected);
    const void *reserved_14[4];
    void (*draw_debug_info)(void *self, f32 x, f32 y);
} EnbDebugSlotVtable;

typedef struct EnbDebugSlotNodeView {
    const EnbDebugSlotVtable *vtable_00;
    u8 visible_04;
    u8 pad_05[3];
} EnbDebugSlotNodeView;

typedef struct EnbDebugWidgetSubView {
    u8 pad_00[0x1C];
    s32 priority_1C;
} EnbDebugWidgetSubView;

typedef struct EnbDebugOverlayWidgetVtable {
    const void *reserved_00[4];
    void (*draw)(void *self, void *viewport);
} EnbDebugOverlayWidgetVtable;

typedef struct EnbDebugWidgetNodeView {
    const EnbDebugOverlayWidgetVtable *vtable_00;
    EnbDebugWidgetSubView *sub_04;
} EnbDebugWidgetNodeView;

typedef struct EnbDebugPanelOverlayView {
    u8 pad_00[0x7C];
    u8 widget_array_7C[0x100];
    u8 slot_array_17C[0x100];
    u8 pad_27C[0x20];
    u8 alt_slot_array_29C[0x14];
    EnbDebugWidgetNodeView **sorted_2B0;
    s32 sorted_count_2B4;
    u8 pad_2B8[0x104];
    s32 mode_3BC;
    s32 count_3C0;
} EnbDebugPanelOverlayView;

typedef struct EnbDebugAddrWord {
    u32 addr;
} EnbDebugAddrWord;

void EnbDebugViewport_ResetDefaultScissor(void);
void EnbDebugViewport_UpdateFieldScissor(void);
void EnbDebugTexBank_LoadPagedImages(void *slot_raw, void *out_indices_raw);
void EnbDebugOverlay_BuildFrameList(void *viewport_raw);
void EnbGifStream_PushAlphaPacket(void *cursor_raw, const u64 *alpha_reg);
void EnbGifStream_PushTestPacket(void *cursor_raw, const u64 *test_reg);
void *EnbDebugRect_Reset(void *rect);
void EnbDebugInput_StepRepeatMask(const void *ctrl_raw, void *state_raw, u32 buttons, s16 *timers);
void *EnbDebugInput_PollPad(void *out_input, void *pad_ctrl, f32 dt);
void EnbTitlePanel_SetSlotsActive(void *panel_raw, u8 active_flag);
void EnbTitlePanel_DrawSlotDebugInfo(void *panel_raw, f32 x, f32 y);
void EnbTitlePanel_SetMode(void *panel_raw, s32 mode);
void EnbDebugQuad_DrawBox(void *node_raw, void *viewport_raw, s32 mode);
void EnbGifStream_PushClampPacket(void *cursor_raw, const u64 *clamp_reg);
void EnbTitleViewport_ApplyAttr(void *panel_raw, s32 attr_id, s32 slot_idx, void *attr_val_raw);
void EnbScrollList_UpdateRows(void *panel_raw, s32 attr_id, s32 start_idx, s32 end_idx, void *attr_val_raw);

#endif
