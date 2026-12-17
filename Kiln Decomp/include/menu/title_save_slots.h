#ifndef ENB_MENU_TITLE_SAVE_SLOTS_H
#define ENB_MENU_TITLE_SAVE_SLOTS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbTitleSlotSubVtable {
    u32 pad_00[2];
    void (*reset_slot)(void *self);
    void (*bind_slot)(void *self, void *ctx, void *widget, s32 active_flag);
    void (*draw_slot)(void *self, void *ctx);
    void (*read_aux)(void *self, void *out_val);
    u32 pad_18[4];
    void (*step_dt)(void *self, f32 dt);
} EnbTitleSlotSubVtable;

typedef struct EnbTitleSlotWidget {
    const EnbTitleSlotSubVtable *vtable;
    u8 pad_04[0x08];
    s32 pos_x_0c;
    s32 pos_y_10;
    f32 color_rgba;
    u8 pad_18[0x28];
    s32 size_40;
    s32 size_44;
    EnbVec3f tint_48;
    u8 pad_54[0x0C];
    s32 alpha_60;
} EnbTitleSlotWidget;

typedef struct EnbTitleSlotSubObj {
    const EnbTitleSlotSubVtable *vtable;
} EnbTitleSlotSubObj;

typedef struct EnbTitleSaveSlotPair {
    const void *vtable_00;
    u8 pad_04[0x04];
    EnbTitleSlotWidget *widget_08;
    u8 primary_active;
    u8 pad_0d[0x03];
    EnbTitleSlotWidget *widget_10;
    u8 pad_14[0x04];
    const EnbTitleSlotSubVtable *sub_vtable_18;
    u8 secondary_active;
    u8 pad_1d[0x63];
    EnbTitleSlotWidget widget_80;
} EnbTitleSaveSlotPair;

typedef struct EnbTitleSaveSlotList {
    u8 pad_00[0x1C];
    f32 val_1c;
    f32 val_20;
    f32 val_24;
    u8 pad_28[0x60];
    EnbTitleSlotWidget *sub_88;
    u8 pad_8c[0x6C];
    EnbTitleSlotSubObj *targets_f8[2];
} EnbTitleSaveSlotList;

/* Title save-slot UI widgets & layout handlers (0x0021BA70..0x0021C280) */
s32 EnbTitleSaveSlot_ResetSubCursor(void *slot_raw, void *unused, s32 should_reset);
s32 EnbTitleSaveSlot_BindItemIcon(void *slot_raw, void *ctx_raw, void *widget_raw, s32 should_draw);
s32 EnbTitleSaveSlot_SetupLayout(void *slot_raw, void *render_ctx, void *widget_raw, s32 active_flag);
void EnbTitleSaveSlot_ClearPendingIdx(void);
s32 EnbTitleSaveSlot_InitEntry(void *slot_raw, void *render_ctx, void *widget_raw, s32 active_flag);
void EnbTitleSaveSlot_AssignTargetNode(void *slot_raw, void *widget_raw);
s32 EnbTitleSaveSlot_SyncRegion(void *slot_raw, void *render_ctx, void *widget_raw);
s32 EnbTitleSaveSlot_StepPanel(void *slot_raw, void *render_ctx, void *widget_raw);
s32 EnbTitleSaveSlot_CenterWidgetPair(void *slot_raw, void *render_ctx, void *widget_raw);
s32 EnbTitleSaveSlot_SetPairVisible(void *slot_raw, void *render_ctx, void *widget_raw, s32 draw_flag);
s32 EnbTitleSaveSlot_ApplyTextLayout(void *slot_raw, void *render_ctx, void *widget_raw);
s32 EnbTitleSaveSlot_LoadText(void *slot_raw, void *render_ctx, void *widget_raw, s32 draw_second);
s32 EnbTitleSaveSlot_DestroyEntry(void *slot_list_raw, void *unused, s32 active_flag, f32 dt);
void EnbTitleSaveSlot_InitList(void *slot_list_raw);
s32 EnbTitleSaveSlot_DestroyList(void *slot_raw, void *unused, s32 active_flag);
s32 EnbTitleSaveSlot_CleanupListEntry(void *slot_raw, void *unused, s32 active_flag);

#endif
