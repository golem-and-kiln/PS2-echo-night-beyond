#ifndef ENB_MENU_ITEM_VIEW_TWEAKER_H
#define ENB_MENU_ITEM_VIEW_TWEAKER_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbItemViewPadVtable {
    u32 pad_00[4];
} EnbItemViewPadVtable;

typedef struct EnbItemViewPadState {
    u32 pad_00;
    u32 pressed_buttons;
} EnbItemViewPadState;

typedef struct EnbItemViewPadBox {
    u32 pad_00;
    const EnbItemViewPadState *pad_state;
} EnbItemViewPadBox;

typedef struct EnbItemMsgDisplay {
    const void *vtable;
    u8 owned_buf_04[0x30];
    s32 state_34;
    u8 active_flag_38;
    u8 pad_39;
    s16 anchor_x_3A;
    s16 anchor_y_3C;
    u8 pad_3E[2];
    u8 camera_40[0x810];
    f32 font_size_850;
    u8 pad_854[8];
    s32 max_chars_85C;
    u8 pad_860[0x428];
    u8 scan_done_C88;
    u8 pad_C89[3];
    const u8 *cur_text_C8C;
} EnbItemMsgDisplay;

typedef struct EnbItemTweakerFolderVtable {
    u32 pad_00[10];
    void (*add_item)(void *folder_raw, void *item_raw, s32 visible);
} EnbItemTweakerFolderVtable;

typedef struct EnbItemTweakerFolder {
    const EnbItemTweakerFolderVtable *vtable;
} EnbItemTweakerFolder;

typedef struct EnbItemTweakerCombo {
    const void *vtable;
    u8 pad_04[0x5C];
    s32 max_index_60;
    u32 pad_64;
    const s32 *target_ptr_68;
    s32 selected_idx_6C;
    const EnbTweakerOption *options_70;
} EnbItemTweakerCombo;

typedef struct EnbItemModelVtable {
    u32 pad_00[3];
    s32 (*load_mlt)(void *slot_raw, const char *path);
    void (*unload)(void *slot_raw);
    void (*update)(void *slot_raw);
} EnbItemModelVtable;

typedef struct EnbItemModelVmdBindVtable {
    u32 pad_00[3];
    s32 (*bind_holder)(void *slot_raw, void *holder_raw);
    void (*unload)(void *slot_raw);
    void (*update)(void *slot_raw);
} EnbItemModelVmdBindVtable;

typedef struct EnbItemModelScene {
    u8 pad_00[4];
    const EnbItemModelVtable **model_holder_04;
    u8 pad_08[0x44];
    u8 pose_src_4C[4];
    u32 direct_pose_flag_50;
    u8 pad_54[0x91C];
    const EnbItemModelVmdBindVtable *model_vtable_970;
    u8 pad_974[4];
    s32 vmd_count_978;
    EnbMat44 *vmd_matrices_97C;
    u8 pad_980[8];
    EnbAnimCtrl anim_ctrl_988;
    u8 pose_owner_998[0x28];
    u8 target_pool_9C0[0x1B0];
    u8 loaded_flag_1170;
    u8 pad_1171[0x5F];
    EnbDrawTargetNodeSlot node_slot_11D0;
} EnbItemModelScene;

typedef struct EnbItemPanelSlotNode {
    u8 pad_00[4];
    const s32 *layout_metrics_04;
    u8 pad_08[4];
    s32 anchor_x_0C;
    s32 anchor_y_10;
    u8 pad_14[0x34];
    EnbVec3f tint_vec_48;
} EnbItemPanelSlotNode;

typedef struct EnbItemMsgCallbackCtx {
    void *table_ptr;
    void *pad_ctrl;
} EnbItemMsgCallbackCtx;

typedef struct EnbItemMsgView {
    const void *vtable;
    const void *sub_vtable;
    u8 pad_08[8];
    u8 panel_10[0x7C];
    u8 slot_array_8C[0x348];
    u8 fade_ctrl_3D4[0x148];
    s32 view_mode_51C;
    u8 pad_input_520[0x40];
    u8 item_id_560;
    u8 pad_561[3];
    EnbItemMsgDisplay msg_display_564;
    u8 loaded_flag_11EC;
    u8 pad_11ED[3];
    u32 status_11F0;
} EnbItemMsgView;

typedef struct EnbItemModelPanel {
    u8 pad_00[0xB38];
    EnbAnimCtrl anim_ctrl_B38;
    u8 pad_B48[0x8C4];
    u8 slot_array_140C[0x4E4];
    s32 state_18F0;
    u8 hint_hidden_18F4;
} EnbItemModelPanel;

void EnbItemViewBase_NoOpSlot00(void *self_raw);
void EnbItemViewBase_NoOpSlot01(void *self_raw);
void EnbItemViewBase_NoOpSlot02(void *self_raw);
s32 EnbItemViewBase_ReturnZeroSlot03(void *self_raw);
void EnbItemViewBase_NoOpSlot05(void *self_raw);
void EnbItemViewBase_NoOpSlot06(void *self_raw);
void EnbItemViewBase_NoOpSlot07(void *self_raw);
s32 EnbItemViewBase_HandlePadClose(void *self_raw);
void EnbItemMsgDisplay_Reset(void *display_raw);
s32 EnbItemMsgDisplay_SetItemId(void *display_raw, u8 item_id);
void EnbItemViewerTweaker_InitWidgets(void *folder_raw);
void EnbItemModelScene_UpdatePose(void *scene_raw);
void EnbItemModelScene_SetupCameraAndDraw(void *scene_raw, void *viewport_raw);
void EnbItemModelScene_UnloadModel(void *scene_raw);
s32 EnbItemModelScene_LoadItemModel(void *scene_raw, s32 item_id);
void EnbItemMsgView_Draw(void *view_raw, void *render_ctx_raw);
void EnbItemMsgView_Update(void *view_raw, void *pad_ctrl_raw, f32 dt);
void EnbItemMsgView_Cleanup(void *view_raw);
void EnbItemMsgView_LoadAndOpen(void *view_raw, u8 item_id);
void *EnbItemMsgView_Construct(void *view_raw, void *item_id_ptr);
void *EnbItemMsgDisplay_Destroy(void *self_raw, s16 delete_flag);
void *EnbItemMsgTextSlot_GetSelf(void *slot_raw);
void *EnbItemMsgTextSlot_Construct(void *slot_raw);
void EnbItemModelPanel_OpenInspect(void *panel_raw);
void EnbItemModelPanel_SetHintVisible(void *panel_raw, s32 visible_flag);

#endif
