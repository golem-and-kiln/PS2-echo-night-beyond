#ifndef ENB_MENU_ARCHIVE_VIEWER_SCENE_H
#define ENB_MENU_ARCHIVE_VIEWER_SCENE_H

#include "common.h"
#include "types/all_types.h"

#define ENB_ARCHIVE_TAB_COUNT 3

typedef struct EnbArchiveIdPair {
    s32 entry_id;
    s32 entry_arg;
} EnbArchiveIdPair;

typedef struct EnbArchiveCategoryList {
    const void *vtable;
    EnbArchiveIdPair *items;
    s32 count;
    s32 capacity;
    void *storage;
    s32 own_flag;
    s32 reserved_18;
} EnbArchiveCategoryList;

typedef struct EnbArchiveRect4i {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} EnbArchiveRect4i;

typedef struct EnbArchiveRect4f {
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
} EnbArchiveRect4f;

typedef struct EnbArchivePollPadState {
    void *pad_ctrl;
    u32 held_buttons;
    u32 pressed_buttons;
    u32 raw_buttons;
    u32 active_mask;
    u8 raw_tail[0x2C];
} EnbArchivePollPadState;

typedef struct EnbArchiveScissorSlot {
    u8 base_pad[0x04];
    const void *vtable;
    const char *name_ptr;
    u8 mid_pad[0x3C];
    EnbVec3f pos_48;
    u8 tail_pad[0xA4];
} EnbArchiveScissorSlot;

typedef struct EnbArchiveWidgetView {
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
    u8 tail_pad[0x1C];
    const void *data_ptr_70;
    const void *tex_desc_74;
} EnbArchiveWidgetView;

typedef struct EnbArchiveDataLoaderView {
    u8 pad_00[0x9DC];
    const EnbResourceDirectory *fmg_dir_9DC;
    s32 fmg_count_9E0;
} EnbArchiveDataLoaderView;

typedef struct EnbArchiveWorldDocView {
    u32 header_00;
    u32 doc_core_04;
} EnbArchiveWorldDocView;

typedef struct EnbArchiveWorldView {
    u8 pad_00[0x22F0];
    EnbArchiveWorldDocView *doc_22F0;
} EnbArchiveWorldView;

typedef struct EnbArchiveViewportView {
    u8 pad_00[0x120];
    EnbMat44 mat_120;
    EnbMat44 mat_160;
} EnbArchiveViewportView;

typedef struct EnbArchivePanelCtrlView {
    const void *vtable;
} EnbArchivePanelCtrlView;

typedef struct EnbArchiveSaveSlotListView {
    const void *vtable;
    u8 pad_04[0x14];
    const void *sub_vtable_18;
    u8 pad_1C[0x04];
    u8 entries_20[0xF0];
} EnbArchiveSaveSlotListView;

typedef struct EnbArchiveParamFileView {
    const void *vtable;
    u32 buf_data;
    u32 buf_size;
    u8 active_0C;
    u8 pad_0D[3];
    u32 data_ptr;
    u32 entry_count;
} EnbArchiveParamFileView;

typedef struct EnbArchiveListBoxExtraView {
    const void *vtable;
    u8 pad_04[0x6C];
    u8 slot_70[0x08];
    u8 slot_78[0x08];
    u8 slot_80[0x08];
    u8 slot_88[0x0C];
    u8 slot_94[0x08];
    u8 grid_9C[0x34];
    u8 quad_D0[0x5C];
    s32 mode_12C;
} EnbArchiveListBoxExtraView;

typedef struct EnbArchiveListBaseView {
    const void *vtable;
    u32 range_ptr;
    u32 cur_idx;
    u32 prev_idx;
    u32 max_idx;
    u8 dirty;
    u8 pad_15[3];
    u32 clamp_fn_18;
} EnbArchiveListBaseView;

typedef struct EnbArchiveRangeState {
    u8 pad_00[0x10];
    s32 base_idx;
    s32 cur_offset;
} EnbArchiveRangeState;

typedef struct EnbArchiveListBoxSlot {
    const void *vtable;
    u8 pad_04[0x20];
    s32 active_24;
    u8 pad_28[0x10];
    void *owner_38;
    u8 pad_3C[0x14];
    u8 storage_50[0x18];
    s32 cell_68;
    s32 cell_6C;
    s32 cell_70;
    s32 cell_74;
    s32 cell_78;
    s32 cell_7C;
    s32 cell_80;
    s32 cell_84;
    u8 pad_88[0x08];
    s32 slot_idx_90;
    s32 value_94;
    s32 value_98;
    s32 cur_idx_9C;
    u8 pad_A0[0x84];
    f32 scroll_rate_124;
    u8 pad_128[0x0C];
} EnbArchiveListBoxSlot;

typedef struct EnbArchiveListBoxGeom {
    u8 pad_00[0x4C];
    u8 vertical_mode;
    u8 pad_4D[0x23];
    s32 origin_x;
    s32 origin_y;
    s32 cell_w;
    s32 cell_h;
    s32 step_x;
    s32 step_y;
    u8 pad_88[0xA8];
    s32 item_index;
} EnbArchiveListBoxGeom;

typedef struct EnbArchivePanelHeader {
    u8 pad_00[0x7C];
    u8 widget_array[0x340];
    s32 active_tab;
    s32 list_limit;
} EnbArchivePanelHeader;

typedef struct EnbArchiveMainTabCursor {
    const void *vtable;
    s32 pad_04;
    s32 target_tab_08;
    s32 pad_0C;
    s32 pad_10;
    u8 pending_flag_14;
    u8 pad_15[3];
    s32 cursor_18;
    s32 step_val_1C;
    u8 pad_20[0x18];
    s32 zero_38;
    u8 pad_3C[0x14];
    u8 storage_50[0x20];
} EnbArchiveMainTabCursor;

typedef struct EnbArchiveTexSlot {
    const void *vtable;
    EnbTextureBank tex_bank;
    s32 page_count;
} EnbArchiveTexSlot;

typedef struct EnbArchiveSceneView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    const void *sub_vtable_10;
    u8 vm_active_flag_14;
    u8 pad_15[3];
    u8 file_handle_18[0x14];
    u32 vm_flag_2C;
    s32 pad_30;
    s32 pad_34;
    EnbArchivePanelHeader panel_38;
    u8 fade_3FC[0x148];
    s32 state_544;
    EnbArchivePollPadState pad_548;
    EnbArchiveMainTabCursor main_cursor_588;
    EnbArchiveListBoxSlot tabs[ENB_ARCHIVE_TAB_COUNT];
    s32 panel_mode_994;
    u8 tab_preview_998[0x14];
    u8 tab_preview_9AC[0x10];
    void *widget_32_ptr_9BC;
    s32 pad_9C0;
    u8 save_slot_list_9C4[0x100];
    EnbArchiveScissorSlot scissor_start_AC4;
    s32 pad_BAC[4];
    EnbArchiveScissorSlot scissor_end_BBC;
    const void *char_fmg_vtable_CB4;
    const void *char_fmg_sub_CB8;
    const EnbResourceDirectory *char_fmg_dir_CBC;
    s32 char_fmg_count_CC0;
    char char_fmg_name_CC4[36];
    const void *word_fmg_sub_CE8;
    const EnbResourceDirectory *word_fmg_dir_CEC;
    s32 word_fmg_count_CF0;
    u8 pad_CF4[0x24];
    EnbArchiveTexSlot tex_slot_D18;
    EnbArchiveCategoryList cat_lists[ENB_ARCHIVE_TAB_COUNT];
    s32 tab_counts_DB4[ENB_ARCHIVE_TAB_COUNT];
    s32 screen_w_DC0;
    s32 screen_h_DC4;
    s32 pad_DC8;
    s32 pad_DCC;
    s32 text_color_DD0;
    char path_buf_a_DD4[128];
    char path_buf_b_E54[128];
    u8 param_file_ED4[0x18];
} EnbArchiveSceneView;

typedef struct EnbArchivePreviewModelHead {
    EnbVec3f center_00;
    u8 tail_0c[0x54];
} EnbArchivePreviewModelHead;

typedef struct EnbArchivePreviewNode {
    const void *vtable;
    u8 order_node_04[0x3C];
    EnbArchivePreviewModelHead preview_model_40;
    EnbMat44 cam_basis_A0;
    u8 pad_E0[0xC0];
    EnbMat44 cam_world_1A0;
    u8 pad_1E0[0x70];
    EnbArchivePanelHeader panel_250;
    u8 pad_614[0x228];
    s32 cur_tab_83C;
    u8 pad_840[0x284];
    s32 preview_loaded_AC4;
    u8 pad_AC8[0x60];
    u8 b28_ready_flag;
} EnbArchivePreviewNode;

void EnbArchiveScene_OnFrame(void *scene_raw);
void EnbArchiveScene_UpdateSelection(void *scene_raw, void *list_slot_raw, s32 use_current_only);
void EnbArchiveScene_Update(void *scene_raw, void *pad_input, f32 dt);
void EnbArchiveScene_LoadResources(void *scene_raw);
void EnbArchiveListBox_GetItemRect(const void *box_raw, void *out_rect_raw);
void *EnbArchiveScene_Construct(void *scene_raw);
void *EnbArchiveFileHandle_Destroy(void *handle_raw, s16 delete_flag);
void *EnbArchiveSlotCursor_Construct(void *cursor_raw);
void *EnbArchiveListBox_Construct(void *box_raw);
void *EnbArchiveColorQuad_Construct(void *quad_raw);
void *EnbArchiveListBase_Construct(void *base_raw);
void EnbArchiveTexSlot_LoadImage(void *tex_slot_raw, s32 category, s32 entry_id, s32 sub_id);
const void *EnbArchiveScene_GetDebugName(void *scene_raw);
void *EnbArchiveCounts_GetSlotPtr(void *counts_raw, s32 index);
void EnbArchiveScene_SubDrawPreviewThunk(void *sub_raw, void *render_ctx);
void *EnbArchiveScene_SubDestroyThunk(void *sub_raw, s16 delete_flag);
void EnbArchiveScene_SubOnFrameThunk(void *sub_raw);
void EnbArchiveScene_SubUpdateSelectionThunk(void *sub_raw, void *slot_raw, s32 use_current_only);
void EnbArchivePreview_EnqueueRender(void *node_raw);
void EnbArchivePreview_DrawScene(void *node_raw, void *viewport_raw);
void EnbArchivePreview_DrawOverlay(void *node_raw, void *render_ctx);

#endif
