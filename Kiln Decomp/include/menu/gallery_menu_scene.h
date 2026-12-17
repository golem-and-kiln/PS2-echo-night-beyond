#ifndef ENB_MENU_GALLERY_MENU_SCENE_H
#define ENB_MENU_GALLERY_MENU_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGalleryRangeState {
    u8 pad_00[0x04];
    s32 visible_count_04;
    u8 pad_08[0x08];
    s32 base_idx_10;
    s32 cur_offset_14;
} EnbGalleryRangeState;

typedef struct EnbGalleryPollPadState {
    void *pad_ctrl;
    u32 held_buttons;
    u32 pressed_buttons;
    u32 raw_buttons;
    u8 pad_10[0x28];
    u32 active_mask;
    u32 tail_3C;
} EnbGalleryPollPadState;

typedef struct EnbGalleryCoordView {
    u8 pad_00[0x06];
    u8 active_flag_06;
    u8 pad_07[0x29];
    s32 pos_x_30;
    s32 pos_y_34;
} EnbGalleryCoordView;

typedef struct EnbGalleryCoordPairOut {
    s32 pos_x;
    s32 pos_y;
} EnbGalleryCoordPairOut;

typedef struct EnbGalleryColorInterpView {
    const void *vtable;
    u8 pad_04;
    u8 active_05;
    u8 bit_flags_06;
    u8 pad_07;
    s32 cur_x_08;
    s32 cur_y_0C;
    u8 pad_10[0x0C];
    s32 limit_x_1C;
    s32 limit_y_20;
    u8 pad_24[0x30];
    u32 scroll_step_54;
} EnbGalleryColorInterpView;

typedef struct EnbGalleryWidgetView {
    const void *vtable;
    void *sub_04;
    void *sub_08;
    s32 text_id_0C;
    s32 text_arg_10;
    s32 reserved_14;
    s32 reserved_18;
    s32 child_priority_1C;
    u8 mid_pad[0x28];
    EnbVec3f pos_48;
    u8 pad_54[0x10];
    f32 scale_64;
    s32 cell_val_68;
    u8 tail_pad[0x04];
    const void *data_ptr_70;
    const void *aux_ptr_74;
} EnbGalleryWidgetView;

typedef struct EnbGalleryBoxArgSub {
    u8 pad_00[0x10];
    s32 base_10;
} EnbGalleryBoxArgSub;

typedef struct EnbGalleryBoxArg {
    const void *vtable;
    EnbGalleryBoxArgSub *sub_04;
    s32 idx_08;
    s32 alt_idx_0C;
    u8 pad_10[0x04];
    u8 active_14;
} EnbGalleryBoxArg;

typedef struct EnbGalleryFadeWidgetSlots {
    u8 pad_00[0x58];
    EnbGalleryWidgetView *slot_58;
    u8 pad_5C[0x74];
    EnbGalleryWidgetView *slot_D0;
} EnbGalleryFadeWidgetSlots;

typedef struct EnbGalleryScissorWidgetView {
    const void *vtable;
    EnbGalleryWidgetView *sub_04;
    u8 pad_08[0x40];
    EnbVec3f pos_48;
    u8 pad_54[0x94];
    EnbRect4i rect_E8;
} EnbGalleryScissorWidgetView;

typedef struct EnbGalleryPreviewModelView {
    const void *vtable;
    u8 link_node_04[0x28];
    const void *file_slot_vt_2C;
    u8 file_slot_pad_30[0x04];
    s32 slot_count_34;
    u8 file_slot_tail_38[0x18];
    u8 vec_50[0x10];
    u8 vec_60[0x10];
    u8 vec_70[0x10];
    char str_80[0x90];
} EnbGalleryPreviewModelView;

typedef struct EnbGalleryPanelView {
    const void *vtable;
    u8 pad_04[0x6C];
    u8 channel_desc_70[0x0C];
    u8 widget_array_7C[0x230];
    u8 inline_stream_2AC[0x118];
} EnbGalleryPanelView;

typedef struct EnbGalleryPanelSubView {
    u8 pad_00[0x7C];
    u8 widget_array[0x348];
} EnbGalleryPanelSubView;

typedef struct EnbGallerySaveListView {
    const void *vtable;
    u8 pad_04[0x04];
    u8 entries_08[0x10];
    const void *sub_vtable_18;
    u8 tail_1C[0xE4];
} EnbGallerySaveListView;

typedef struct EnbGalleryListBaseView {
    const void *vtable;
    u8 pad_04[0x44];
    s32 se_id_48;
    u8 pad_4C[0x38];
    s32 cur_idx_84;
    s32 prev_idx_88;
} EnbGalleryListBaseView;

typedef struct EnbGalleryListBoxView {
    const void *vtable;
    u8 pad_04[0x8C];
    s32 slot_idx_90;
    s32 value_94;
    s32 value_98;
    s32 cur_idx_9C;
} EnbGalleryListBoxView;

typedef struct EnbExtraCursorView {
    const void *vtable;
    u8 pad_04[0x34];
    void *owner_38;
    u8 pad_3C[0x34];
    s32 grid_70;
    s32 grid_74;
    s32 grid_78;
    s32 grid_7C;
    s32 grid_80;
    s32 grid_84;
    s32 grid_88;
    s32 grid_8C;
    u8 pad_90[0x0C];
    s32 cur_idx_9C;
    u8 pad_A0[0x0C];
    s32 col_idx_AC;
    s32 row_idx_B0;
    u8 pad_B4[0x70];
    u32 scroll_rate_124;
    u8 pad_128[0x04];
    s32 mode_12C;
} EnbExtraCursorView;

typedef struct EnbGalleryFileHandleView {
    u8 vm_pushed;
    u8 pad_01[0x03];
    const void *vtable_04;
    u32 buf_vtable;
    u32 buf_data;
    u8 active_10;
    u8 pad_11[0x03];
    u32 vm_word_14;
} EnbGalleryFileHandleView;

typedef struct EnbGallerySlotArrayView {
    const void *vtable;
    void *data_04;
    s32 count_08;
    s32 cap_0C;
    u32 inline_data_10[16];
} EnbGallerySlotArrayView;

typedef struct EnbGallerySubCursorView {
    const void *vtable;
    s32 col_idx_04;
    s32 row_idx_08;
    s32 min_idx_0C;
    s32 max_idx_10;
    u8 dirty_14;
    u8 pad_15[3];
    u32 clamp_fn_18;
    u8 pad_1C[0x1C];
    void *owner_38;
    u8 pad_3C[0x14];
    u8 storage_50[0x3C];
} EnbGallerySubCursorView;

typedef struct EnbGalleryLinkNodeView {
    const void *vtable;
    u32 buf_data;
    u32 buf_size;
    u8 buf_owned;
    u8 pad_0D[3];
    u32 count_ptr;
    u32 entries_ptr;
    u32 area_ids_ptr;
} EnbGalleryLinkNodeView;

typedef struct EnbGalleryFileSlotView {
    const void *vtable;
    u32 bounds_ptr;
    u32 target_count;
    u32 target_capacity;
    u32 entries_data;
    u32 entries_count;
    u8 entries_owned;
    u8 pad_19[3];
} EnbGalleryFileSlotView;

typedef struct EnbExtraSceneView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    const void *sub_vtable_10;
    u8 vm_active_flag_14;
    u8 pad_15[3];
    EnbGalleryFileHandleView file_handle_18;
    u8 pad_30[0x10];
    EnbGalleryPreviewModelView preview_40;
    EnbGallerySaveListView save_slots_150;
    EnbGalleryPanelSubView panel_250;
    u8 fade_614[0x148];
    s32 state_75C;
    EnbGalleryPollPadState pad_760;
    EnbExtraCursorView cursor_7A0;
    EnbGalleryScissorWidgetView scissor_start_8D4;
    EnbGalleryScissorWidgetView scissor_end_9CC;
    s32 preview_loaded_AC4;
    EnbGalleryColorInterpView color_interp_AC8;
    s32 scroll_base_x_B20;
    s32 scroll_base_y_B24;
    u8 ready_flag_B28;
    u8 pad_B29[3];
} EnbExtraSceneView;

typedef struct EnbGallerySubSceneView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    EnbGallerySlotArrayView slot_array_a_10;
    EnbGallerySlotArrayView slot_array_b_60;
    u8 pad_B0[0x100];
    const void *sub_vtable_1B0;
    void *sub_modes_1B4[3];
    void *owner_arg_1C0;
    EnbGalleryFileHandleView file_handle_1C4;
    u8 pad_1DC[0x0C];
    EnbGallerySaveListView save_slots_1E8;
    EnbGalleryPanelSubView panel_2E8;
    u8 fade_head_6AC[0x1C];
    EnbGalleryFadeWidgetSlots *fade_slots_6C8;
    u8 fade_tail_6CC[0x128];
    s32 state_7F4;
    EnbGalleryPollPadState pad_7F8;
    EnbGallerySubCursorView cursor_838;
} EnbGallerySubSceneView;

void EnbExtraScene_Update(void *scene_raw, void *pad_input, f32 dt);
s32 EnbGalleryCoord_ReadActive(const void *coord_raw, void *out_xy_raw);
void EnbExtraScene_CleanupResources(void *scene_raw);
void EnbExtraScene_SuspendResources(void *scene_raw);
void EnbExtraScene_LoadPreviewSlot(void *scene_raw);
void EnbExtraScene_SelectPreviewItem(void *scene_raw, void *box_raw, s32 select_cur);
void EnbExtraScene_RefreshThumbnails(void *scene_raw);
void EnbExtraScene_Enter(void *scene_raw);
void *EnbExtraScene_Construct(void *scene_raw);
void EnbExtraGridCursor_ResetMode(void *cursor_raw);
void *EnbGalleryFileSlot_Construct(void *slot_raw);
void *EnbGalleryLinkNode_Construct(void *node_raw);
const void *EnbExtraScene_GetDebugName(void *scene_raw);
void EnbExtraScene_SubDrawOverlayThunk(void *sub_raw, void *render_ctx);
void *EnbExtraScene_SubDestroyThunk(void *sub_raw, s16 delete_flag);
void EnbExtraScene_SubLoadSlotThunk(void *sub_raw);
void EnbExtraScene_SubSelectItemThunk(void *sub_raw, void *box_raw, s32 select_cur);
void EnbGallerySub_OnItemSelected(void *scene_raw, void *box_raw);
void EnbGallerySub_ResetPresetA(void *scene_raw);
void EnbGallerySub_ResetPresetB(void *scene_raw);
void EnbGallerySub_PushPreset(void *scene_raw);
void EnbGallerySub_DrawOverlay(void *scene_raw, void *render_ctx);
void EnbGallerySub_CleanupResources(void *scene_raw);
void EnbGallerySub_ResetAndCleanup(void *scene_raw);
void EnbGallerySub_EnqueueRender(void *scene_raw);
void EnbGallerySub_Update(void *scene_raw, void *pad_input, f32 dt);
void EnbGallerySub_Enter(void *scene_raw);
void *EnbGallerySub_Construct(void *scene_raw, void *owner_arg);
const void *EnbGallerySub_GetDebugName(void *scene_raw);
void EnbGallerySub_SubDrawOverlayThunk(void *sub_raw, void *render_ctx);
void *EnbGallerySub_SubDestroyThunk(void *sub_raw, s16 delete_flag);
void EnbGallerySub_SubItemSelectedThunk(void *sub_raw, void *box_raw);
s32 EnbGalleryListBase_HasChanged(const void *box_raw);
void EnbGalleryListBase_PlayMoveSe(void *box_raw);

#endif
