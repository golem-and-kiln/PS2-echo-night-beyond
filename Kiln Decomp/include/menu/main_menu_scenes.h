#ifndef MAIN_MENU_SCENES_H
#define MAIN_MENU_SCENES_H

#include "common.h"
#include "types/all_types.h"

/* Main menu save area name holder reached via gEnbWorld_ActiveInstance + 0x2388. */
typedef struct EnbMainMenuSaveNameHolder {
    u8 pad_00[0x4B68];
    const char area_name_4B68[64];
} EnbMainMenuSaveNameHolder;

/* World object fields accessed by main menu scene (+0x914 item bag, +0x964 play time, +0x2388 save). */
typedef struct EnbMainMenuWorldAccess {
    u8 pad_00[0x914];
    u8 item_bag_914[0x50];
    f32 play_time_sec_964;
    u8 pad_968[0x1A20];
    EnbMainMenuSaveNameHolder *save_holder_2388;
} EnbMainMenuWorldAccess;

/* Subscene exit state checked on return from item menu. */
typedef struct EnbMainMenuSubSceneBase {
    u8 pad_00[0x3EE0];
    u8 exit_flag_3EE0;
} EnbMainMenuSubSceneBase;

/* Panel widget slot geometry + clip bounds used in main menu transitions & draw. */
typedef struct EnbMainMenuWidgetGeom {
    u8 pad_00[0x20];
    s32 width_20;
    s32 height_24;
} EnbMainMenuWidgetGeom;

typedef struct EnbMainMenuWidgetView {
    const void *vtable;
    EnbMainMenuWidgetGeom *geom_04;
    u8 pad_08[0x04];
    s32 clip_x_0C;
    s32 clip_y_10;
    u8 pad_14[0x5C];
    const void *label_70;
} EnbMainMenuWidgetView;

/* Pad poll state embedded at +0x80C of EnbMainMenuSceneView. */
typedef struct EnbMainMenuPadPollState {
    u8 pad_00[0x08];
    u32 edge_08;
    u8 pad_0C[0x2C];
    u32 mask_38;
} EnbMainMenuPadPollState;

/* Cursor block embedded at +0x84C of EnbMainMenuSceneView. */
typedef struct EnbMainMenuCursorBlock {
    const void *vtable;
    u32 val_04;
    u32 val_08;
    u32 val_0C;
    u32 val_10;
    u8 dirty;
    u8 pad_15[0x03];
    const void *clamp_fn_18;
    u8 pad_1C[0x1C];
    void *owner_sub_38;
    u8 pad_3C[0x14];
    u8 storage_50[0x1C];
} EnbMainMenuCursorBlock;

/* Base scene resource array header at +0x10 and +0x60. */
typedef struct EnbMainMenuResHeader {
    const void *vtable;
    void *buf_ptr_04;
    u32 count_08;
    u32 capacity_0C;
} EnbMainMenuResHeader;

/* Main menu scene full object layout (0x8D4+ bytes). */
typedef struct EnbMainMenuSceneView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    EnbMainMenuResHeader res_list_10;
    u32 res_words_20[16];
    EnbMainMenuResHeader node_list_60;
    u32 node_words_70[32];
    u8 pad_F0[0xC0];
    const void *sub_vtable_1B0;
    EnbMainMenuWorldAccess *world_1B4;
    EnbMainMenuSubSceneBase *subscenes_1B8[4];
    void *slot_list_1C8[4];
    u8 vm_pushed_1D8;
    u8 pad_1D9[0x03];
    u8 file_bind_1DC[0x0C];
    const void *entry_pair_vtable_1E8;
    u8 pad_1EC[0x04];
    u8 task_arr_1F0[0x0C];
    const void *save_list_vtable_1FC;
    u8 save_list_pad_200[0x04];
    u8 save_list_arr_204[0xF0];
    u8 pad_2F4[0x08];
    u8 panel_2FC[0x70];
    u8 ch_desc_36C[0x0C];
    u8 panel_slots_378[0x230];
    u8 byte_stream_5A8[0x118];
    u8 fade_6C0[0x148];
    u32 cursor_cmd_808;
    EnbMainMenuPadPollState pad_input_80C;
    u8 pad_848[0x04];
    EnbMainMenuCursorBlock cursor_84C;
    s32 sub_active_idx_8BC;
    const void *area_fmt_8C0;
    const void *time_fmt_8C4;
    u8 heap_guard_8C8[0x10];
} EnbMainMenuSceneView;

/* Text pair slot layout (0x001F6F00). */
typedef struct EnbMainMenuTextPairView {
    const void *vtable;
    u8 text_bank_a_04[0x30];
    u8 text_bank_b_34[0x30];
} EnbMainMenuTextPairView;

void EnbMainMenuScene_RequestExitToTitle(void *menu_raw);
void EnbMainMenuScene_RequestResumeGame(void *menu_raw);
void EnbMainMenuScene_ReturnFromSubScene(void *menu_raw);
void EnbMainMenuScene_ReturnFromItemMenu(void *menu_raw);
void EnbMainMenuScene_Draw(void *menu_raw, void *render_ctx_raw);
void EnbMainMenuScene_Cleanup(void *menu_raw);
void EnbMainMenuScene_EnqueueRender(void *menu_raw);
void EnbMainMenuScene_Update(void *menu_raw, void *pad_ctrl_raw, f32 dt);
void EnbMainMenuScene_Open(void *menu_raw);
void *EnbMainMenuScene_Construct(void *menu_raw, void *world_raw);
const void *EnbMainMenuScene_GetTypeInfo(void *self_raw);
void *EnbMainMenuOption_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainMenuTextPair_Destroy(void *self_raw, s16 delete_flag);

#endif
