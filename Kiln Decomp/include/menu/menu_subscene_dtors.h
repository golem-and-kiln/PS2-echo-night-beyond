#ifndef MENU_SUBSCENE_DTORS_H
#define MENU_SUBSCENE_DTORS_H

#include "common.h"
#include "types/all_types.h"

/* Item menu grid cursor bounds layout (0x130 / 304 bytes). */
typedef struct EnbItemMenuGrid {
    u8 pad_00[0x70];
    s32 origin_x_70;
    s32 origin_y_74;
    u8 pad_78[0x08];
    s32 margin_x_80;
    s32 margin_y_84;
    s32 cell_w_88;
    s32 cell_h_8C;
    u8 pad_90[0x0C];
    u8 nav_ctrl_9C[0x34];
    u8 scissor_D0[0x58];
    s32 col_count_128;
    s32 row_count_12C;
} EnbItemMenuGrid;

/* Grid cursor item descriptor passed to EnbMainMenuGrid_OnCursorMove. */
typedef struct EnbMenuGridEntryGeom {
    u8 pad_00[0x10];
    s32 base_x_10;
} EnbMenuGridEntryGeom;

typedef struct EnbMenuGridEntry {
    u8 pad_00[0x04];
    EnbMenuGridEntryGeom *geom_04;
    s32 offset_x_08;
    s32 offset_y_0C;
    u8 pad_10[0x04];
    u8 active_14;
    u8 pad_15[0x03];
} EnbMenuGridEntry;

/* Menu text / scissor widget box (0xF8 / 248 bytes). */
typedef struct EnbMenuBoxView {
    const void *vtable;
    u8 pad_04[0x04];
    char *name_buf_08;
    u8 pad_0C[0x3C];
    EnbVec3f pos_48;
    u8 pad_54[0x1C];
    const void *label_70;
    u8 pad_74[0x04];
    u8 tex_part_a_78[0x40];
    u8 tex_part_b_B8[0x30];
    u32 rect_E8[4];
} EnbMenuBoxView;

/* Pad clamp helper (0x14 bytes). */
typedef struct EnbMenuPadClampView {
    u32 min_00;
    u32 val_04;
    u32 max_08;
    u8 dirty;
    u8 pad_0D[0x03];
    const void *clamp_fn_10;
} EnbMenuPadClampView;

/* Grid cursor state (0x160 bytes). */
typedef struct EnbMenuGridCursorView {
    const void *vtable;
    u32 val_04;
    u32 val_08;
    u32 val_0C;
    u32 val_10;
    u8 dirty;
    u8 pad_15[0x03];
    const void *clamp_fn_18;
    u8 pad_1C[0x80];
    u8 nav_ctrl_9C[0x34];
    const void *scissor_vtable_D0;
    u8 scissor_D4[0x64];
    u8 pad_clamp_138[0x14];
    u8 nav_ctrl_sub_14C[0x14];
} EnbMenuGridCursorView;

/* Embedded message box view inside ItemMenuScene / ItemModelSubScene. */
typedef struct EnbItemMsgSubView {
    const void *vtable;
    const void *sub_vtable_04;
} EnbItemMsgSubView;

/* Embedded region loader inside ItemMenuScene (+0x1D8). */
typedef struct EnbMenuRegionBlock {
    const void *vtable;
    u8 pad_04[0x6C];
    u8 ch_desc_70[0x23C];
    u8 byte_stream_2AC[0x118];
    u8 table7c_3C4[0x14C];
    u8 aux_rect_510[0x40];
} EnbMenuRegionBlock;

/* Base scene resource lists embedded at +0x10 and +0x60 of scene objects. */
typedef struct EnbMenuResArrayHeader {
    const void *vtable;
    void *buf_ptr_04;
    u32 count_08;
    u32 capacity_0C;
} EnbMenuResArrayHeader;

/* Item menu scene layout up to +0x3EE4. */
typedef struct EnbItemMenuSceneView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    EnbMenuResArrayHeader res_list_10;
    u32 res_words_20[16];
    EnbMenuResArrayHeader node_list_60;
    u32 node_words_70[32];
    u8 pad_F0[0xC0];
    const void *sub_vtable_1B0;
    u8 open_flag_1B4;
    u8 pad_1B5[0x03];
    u8 file_mgr_1B8[0x14];
    u8 task_1CC[0x0C];
    EnbMenuRegionBlock region_1D8;
    u8 slot_acc_728[0x10];
    EnbMenuGridCursorView cursor_738;
    u8 pad_898[0x24];
    u8 slots_8BC[0x1B30];
    EnbMenuBoxView extra_slot_23EC;
    EnbMenuBoxView extra_slot_24E4;
    void *item_bag_25DC;
    u8 inspect_scene_25E0[0x1900];
    u8 exit_flag_3EE0;
    u8 pad_3EE1[0x03];
} EnbItemMenuSceneView;

/* Destructor view for EnbItemModelSubScene (0x001F4A10). */
typedef struct EnbItemModelSubSceneDtorView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    EnbMenuResArrayHeader res_list_10;
    u8 pad_20[0x40];
    EnbMenuResArrayHeader node_list_60;
    u8 pad_70[0x140];
    const void *sub_vtable_1B0;
    u8 viewport_1B4[0x96C];
    u8 anim_B20[0x18];
    u8 anim_extra_B38[0x38];
    u8 target_pool_B70[0x810];
    u8 mi3_arr_1380[0x10];
    EnbMenuRegionBlock region_1390;
    u8 pad_18E0[0x08];
    void *model_unit_18E8;
} EnbItemModelSubSceneDtorView;

/* Menu scissor region wrapper (0x001F4C50). */
typedef struct EnbMenuScissorRegionView {
    const void *vtable;
    u8 pad_04[0xCC];
    const void *sub_vtable_D0;
} EnbMenuScissorRegionView;

/* Main menu cursor bar element referenced from EnbMainMenuGrid_OnCursorMove. */
typedef struct EnbMainMenuCursorBar {
    u8 pad_00[0x68];
    s32 x_68;
} EnbMainMenuCursorBar;

typedef struct EnbMainMenuBarGroup {
    u8 pad_00[0x58];
    EnbMainMenuCursorBar *top_bar_58;
    u8 pad_5C[0x74];
    EnbMainMenuCursorBar *bot_bar_D0;
} EnbMainMenuBarGroup;

/* Main menu scene destructor & cursor helper view (0x001F5410, 0x001F54B0, 0x001F55E0). */
typedef struct EnbMainMenuSceneDtorView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    EnbMenuResArrayHeader res_list_10;
    u8 pad_20[0x40];
    EnbMenuResArrayHeader node_list_60;
    u8 pad_70[0x140];
    const void *sub_vtable_1B0;
    u8 pad_1B4[0x04];
    void *subscenes_1B8[4];
    u8 bind_pad_1C8[0x10];
    u8 vm_pushed_1D8;
    u8 pad_1D9[0x03];
    u8 file_bind_1DC[0x0C];
    const void *entry_pair_vtable_1E8;
    u8 pad_1EC[0x04];
    u8 entry_pair_arr_1F0[0xF8];
    EnbMenuRegionBlock region_2E8;
    u8 panel_2FC[0x3C4];
    u8 fade_6C0[0x1C];
    EnbMainMenuBarGroup *bar_group_6DC;
    u8 pad_6E0[0x158];
    const void *cursor_vtable_838;
} EnbMainMenuSceneDtorView;

/* Data menu texture bank slot at +0xD18. */
typedef struct EnbDataMenuTexBankWrap {
    const void *vtable;
    u8 bank_04[0x24];
    void *arr_ptr_28;
    u32 arr_cap_2C;
    u8 arr_owned_30;
    u8 pad_31[0x03];
    u8 own_buf_34[0x10];
} EnbDataMenuTexBankWrap;

/* Data menu scene destructor view (0x001F5810). */
typedef struct EnbDataMenuSceneDtorView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    const void *sub_vtable_10;
    u8 bind_slot_14[0x04];
    u8 stay_entry_18[0x14];
    u8 fs_handle_2C[0x0C];
    EnbMenuRegionBlock region_38;
    u8 pad_588_gap[0x38];
    const void *cursor_vtable_588;
    u8 pad_58C[0x6C];
    u8 vmd_slots_5F8[0x3B4];
    const void *arr_vtable_9AC;
    u8 pad_9B0[0x14];
    const void *pair_vtable_9C4;
    u8 pad_9C8[0x04];
    u8 pair_arr_9CC[0xF8];
    const void *box_vtable_AC4;
    u8 pad_AC8[0xF4];
    const void *box_vtable_BBC;
    u8 pad_BC0[0xF4];
    const void *text_pair_vtable_CB4;
    u8 text_bank_a_CB8[0x30];
    u8 text_bank_b_CE8[0x30];
    EnbDataMenuTexBankWrap tex_bank_D18;
    u8 icon_slots_D60[0x54];
    u8 pad_DB4[0x120];
    const void *layout_vtable_ED4;
    u8 pad_ED8[0x10];
} EnbDataMenuSceneDtorView;

/* System menu scene destructor view (0x001F5D50). */
typedef struct EnbSystemMenuSceneDtorView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    const void *sub_vtable_10;
    u8 bind_slot_14[0x04];
    u8 stay_entry_18[0x14];
    u8 fs_handle_2C[0x0C];
    u8 holder_40[0x04];
    u8 save_text_44[0x28];
    u8 owned_buf_6C[0xE4];
    const void *pair_vtable_150;
    u8 pad_154[0x04];
    u8 pair_arr_158[0xF8];
    EnbMenuRegionBlock region_250;
    u8 pad_7A0_gap[0x220];
    const void *cursor_vtable_7A0;
    u8 pad_7A4[0x130];
    const void *box_vtable_8D4;
    u8 pad_8D8[0xF4];
    const void *box_vtable_9CC;
    u8 pad_9D0[0xF8];
    const void *scissor_vtable_AC8;
} EnbSystemMenuSceneDtorView;

/* Icon slot owned buffer destructor view (0x001F5CA0). */
typedef struct EnbMenuIconSlotView {
    const void *vtable;
    u8 pad_04[0x0C];
    void *buf_ptr_10;
    u32 buf_size_14;
    u8 owned_18;
    u8 pad_19[0x03];
} EnbMenuIconSlotView;

/* Save text slot destructor view (0x001F5FF0). */
typedef struct EnbMenuSaveTextSlotView {
    const void *vtable;
    u8 pad_04[0x0C];
    u32 data_10;
    u32 size_14;
    u32 cap_18;
} EnbMenuSaveTextSlotView;

void EnbItemGrid_CalcCellBounds(void *grid_raw, void *out_rect_raw);
void *EnbItemMenuScene_Construct(void *scene_raw, void *item_bag_raw);
void *EnbItemModelSubScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbMenuScissorRegion_Destroy(void *self_raw, s16 delete_flag);
void *EnbMenuScissorSub_Destroy(void *self_raw, s16 delete_flag);
void EnbMenuBox_SetLabelPtr(void *box_raw, const void *label_ptr);
void *EnbMenuBox_SetName15(void *box_raw, const char *name);
void EnbMenuBox_NoOp(void *box_raw);
void EnbMenuBox_ResetRectBounds(void *box_raw);
void *EnbMenuBox_Construct(void *box_raw);
void *EnbMenuNavCtrl_Construct(void *ctrl_raw);
void *EnbMenuPadClamp_Construct(void *obj_raw);
void *EnbMenuGridCursor_Construct(void *cursor_raw);
const void *EnbItemModelSubScene_GetTypeInfo(void *self_raw);
const void *EnbItemMenuScene_GetTypeInfo(void *self_raw);
s32 EnbItemMsgView_ReturnOneSlot04(void *self_raw);
void EnbItemMsgView_EnqueueRender(void *self_raw);
void EnbItemModelScene_NoOpSlot01(void *self_raw);
void *EnbItemMenuScene_Destroy(void *self_raw, s16 delete_flag);
f32 EnbMenu_WrapFloatRange(const void *min_ptr, const void *val_ptr, const void *max_ptr);
void EnbItemInspectScreen_Draw_Thunk04(void *sub_raw, void *render_ctx_raw);
void *EnbItemMenuScene_Destroy_Thunk04(void *sub_raw, s16 delete_flag);
void EnbItemInspectScreen_PopulateGridPage_Thunk1B0(void *sub_raw, void *grid_raw, s32 prev_page_flag);
void EnbItemModelScene_DrawOverlay_Thunk04(void *sub_raw, void *render_ctx_raw);
void *EnbItemModelSubScene_Destroy_Thunk04(void *sub_raw, s16 delete_flag);
void EnbItemMsgView_Draw_Thunk04(void *sub_raw, void *render_ctx_raw);
void *EnbItemModelScene_Destroy_Thunk04(void *sub_raw, s16 delete_flag);
void EnbItemMenuGrid_NoOpSlot00(void *self_raw);
void EnbMainMenuGrid_OnCursorMove(void *menu_raw, void *entry_raw);
void EnbMainMenuScene_CleanupSubScenes(void *menu_raw);
void *EnbMainMenuScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbDataMenuScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbMenuVmdSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbMenuIconSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbSystemMenuScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbMenuSaveTextSlot_Destroy(void *self_raw, s16 delete_flag);

#endif
