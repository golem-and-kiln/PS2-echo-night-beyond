#ifndef ENB_MENU_ITEM_INSPECT_SCENES_H
#define ENB_MENU_ITEM_INSPECT_SCENES_H

#include "common.h"
#include "types/all_types.h"
#include "menu/item_view_tweaker.h"

typedef struct EnbItemModelVmdVtable {
    u32 pad_00[3];
    s32 (*bind_unit)(void *slot_raw, void *unit_raw);
    void (*release)(void *slot_raw);
} EnbItemModelVmdVtable;

typedef struct EnbItemModelUnitVtable {
    u32 pad_00[2];
    void *(*destroy)(void *self_raw, s16 delete_flag);
    s32 (*load_file)(void *self_raw, const char *path);
    void (*unload)(void *self_raw);
} EnbItemModelUnitVtable;

typedef struct EnbItemModelUnit {
    const EnbItemModelUnitVtable *vtable;
    const EnbItemModelVtable **model_holder_04;
    u8 pad_08[0x40];
    u8 pose_src_48[4];
    u32 direct_pose_flag_4C;
    u8 pad_50[0x920];
    const EnbItemModelVmdVtable *vmd_slot_vtable_970;
    u8 pad_974[4];
    s32 vmd_count_978;
    EnbMat44 *vmd_matrices_97C;
    u8 pad_980[8];
    EnbAnimCtrl anim_ctrl_988;
    u8 pose_owner_998[0x28];
    u8 target_pool_9C0[0x7B0];
    u8 loaded_flag_1170;
    u8 pad_1171[0x5F];
    EnbDrawTargetNodeSlot node_slot_11D0;
} EnbItemModelUnit;

typedef struct EnbItemInspectSceneObj {
    const void *vtable;
    const void *sub_vtable;
    u8 pad_08[0x10];
    s32 block_input_18;
    u8 pad_1C[0x194];
    EnbItemModelUnit model_unit_1B0;
    u8 pad_138C[4];
    u8 panel_1390[0x7C];
    u8 slot_array_140C[0x348];
    u8 fade_ctrl_1754[0x148];
    s32 view_mode_189C;
    u8 pad_input_18A0[0x40];
    u8 item_id_18E0;
    u8 pad_18E1[3];
    s32 closing_steps_18E4;
    EnbItemMsgView *msg_view_18E8;
    s32 result_code_18EC;
    s32 anim_state_18F0;
    u8 hint_hidden_18F4;
    u8 pad_18F5[3];
} EnbItemInspectSceneObj;

typedef struct EnbItemInspectGridVtable {
    u32 pad_00[7];
    void (*init_view)(void *grid_raw, s32 arg);
    u32 pad_20[2];
    s32 (*get_selected_index)(void *grid_raw);
    void (*get_view_rect)(void *grid_raw, void *out_rect_raw);
    void *(*get_layout_desc)(void *grid_raw);
} EnbItemInspectGridVtable;

typedef struct EnbItemInspectGrid {
    const EnbItemInspectGridVtable *vtable;
    u8 pad_04[0x8C];
    s32 row_stride_90;
    s32 base_x_94;
    s32 base_y_98;
    u8 pad_9C[0x8C];
    s32 cur_col_128;
    u8 pad_12C[0x0C];
    s32 scroll_offset_138;
    u8 pad_13C[0x10];
    s32 cols_per_row_14C;
} EnbItemInspectGrid;

typedef struct EnbItemInspectGridLayout {
    u8 pad_00[0x10];
    s32 page_offset_10;
    s32 cur_row_14;
} EnbItemInspectGridLayout;

typedef struct EnbItemSlotNode {
    u8 pad_00[4];
    u32 *part_a_04;
    u32 *part_b_08;
    s32 anchor_x_0C;
    s32 anchor_y_10;
    u8 pad_14[0x34];
    EnbVec3f tint_vec_48;
    u8 pad_54[0x14];
    void *parent_panel_68;
    u8 pad_6C[4];
    void *label_ptr_70;
    u8 pad_74[0x04];
    u8 sub_a_78[0x40];
    u8 sub_b_B8[0x30];
} EnbItemSlotNode;

typedef struct EnbItemMenuGlobalDesc {
    u8 pad_00[0x38];
    const EnbResourceDirectory *icon_dir_38;
    s32 icon_dir_size_3C;
} EnbItemMenuGlobalDesc;

typedef struct EnbItemInspectScreen {
    const void *vtable;
    const void *sub_vtable;
    u8 pad_08[0x10];
    s32 block_input_18;
    u8 pad_1C[0x194];
    EnbItemModelUnit model_unit_1B0;
    u8 pad_138C[4];
    u8 panel_1390[0x54];
} EnbItemInspectScreen;

typedef struct EnbItemScreenRoot {
    const void *vtable;
    const void *sub_vtable;
    u8 pad_08[0x10];
    s32 block_input_18;
    u8 pad_1C[0x194];
    u8 file_active_1B0;
    u8 pad_1B1[7];
    u8 file_handle_1B8[0x14];
    u8 file_tag_1CC[0x0C];
    u8 panel_1D8[0x7C];
    u8 slot_array_254[0x348];
    u8 fade_ctrl_59C[0x148];
    s32 view_mode_6E4;
    u8 pad_input_6E8[0x40];
    u8 title_slot_728[8];
    EnbItemSlotNode *title_node_730;
    u8 pad_734[4];
    EnbItemInspectGrid grid_738;
    u8 pad_888[0x20];
    s32 grid_anchor_7A8[2];
    s32 grid_cell_w_7B0;
    s32 grid_cell_h_7B4;
    s32 grid_step_x_7B8;
    s32 grid_step_y_7BC;
    s32 grid_pad_x_7C0;
    s32 grid_pad_y_7C4;
    u8 pad_7C8[0x94];
    f32 cursor_blink_85C;
    u8 pad_860[0x5C];
    EnbItemSlotNode grid_slots_8BC[30];
    u8 extra_slot_a_23EC[0xE8];
    s32 extra_slot_bounds_24D4[4];
    u8 extra_slot_b_24E4[0xF8];
    EnbDocItemBag *item_bag_25DC;
    EnbItemInspectSceneObj inspect_scene_25E0;
    u8 pad_3ED8[8];
    u8 selected_item_3EE0;
    u8 pad_3EE1[3];
    void *item_icon_table_3EE4[1];
} EnbItemScreenRoot;

typedef struct EnbItemScreenGridBounds {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} EnbItemScreenGridBounds;

typedef struct EnbItemSlotBounds {
    u32 pad_00[5];
    s32 blend_mode;
    u32 pad_18;
    s32 tag_1C;
    s32 x0_20;
    s32 y0_24;
    s32 x1_28;
    s32 y1_2C;
} EnbItemSlotBounds;

typedef struct EnbItemModelUnitInitView {
    const void *vtable;
    u32 val_04;
    u32 val_08;
    u8 owned;
    u8 pad_0D[0x03];
    const void *player_vtable_10;
    u8 player_pad_14[0x14];
    u32 val_28;
} EnbItemModelUnitInitView;

void EnbItemModelScene_DrawOverlay(void *scene_raw, void *render_ctx_raw);
void EnbItemModelScene_EnqueueRender(void *scene_raw);
void EnbItemModelScene_SyncCameraAndPose(void *scene_raw);
void EnbItemModelScene_Update(void *scene_raw, void *pad_ctrl_raw, f32 dt);
u32 EnbItemModel_GetFlagByte(void *state_raw);
void EnbItemModelScene_Cleanup(void *scene_raw);
void *EnbItemModelScene_Destroy(void *self_raw, s16 delete_flag);
void EnbItemModelScene_ResetAndCleanup(void *scene_raw);
void EnbItemModelScene_Open(void *scene_raw);
void *EnbItemModelScene_Construct(void *scene_raw);
void *EnbItemModelUnit_Destroy(void *self_raw, s16 delete_flag);
void *EnbItemModelUnit_Construct(void *unit_raw);
void EnbItemInspectScreen_RefreshPrompt(void *screen_raw);
void EnbItemInspectScreen_Close(void *screen_raw);
void EnbItemInspectScreen_PopulateGridPage(void *screen_raw, void *grid_raw, u8 prev_page_flag);
s32 EnbItemGrid_CalcFlatIndex(void *grid_raw);
void EnbItemInspectScreen_Draw(void *screen_raw, void *render_ctx_raw);
void EnbItemInspectScreen_EnqueueRender(void *screen_raw);
void EnbItemInspectScreen_Update(void *screen_raw, void *pad_ctrl_raw, f32 dt);
void EnbItemInspectScreen_Cleanup(void *screen_raw);
void EnbItemInspectScreen_Open(void *screen_raw);

#endif
