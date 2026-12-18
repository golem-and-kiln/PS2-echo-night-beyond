#ifndef ITEM_MENU_LIST_H
#define ITEM_MENU_LIST_H

#include "common.h"
#include "types/all_types.h"

/* 8-byte key/kind entry stored in Data Menu tab entry arrays. */
typedef struct EnbDataMenuEntry {
    s32 key_00;
    s32 kind_04;
} EnbDataMenuEntry;

/* Allocated entry array node (0x0C bytes) managed by EnbDataMenuNode_AllocTag. */
typedef struct EnbDataMenuAllocNode {
    EnbDataMenuEntry *entries_00;
    s32 count_04;
    u8 owned_08;
    u8 pad_09[0x03];
} EnbDataMenuAllocNode;

/* Tab list descriptor (0x1C bytes) at +0xD60[3] in EnbDataMenuSceneView. */
typedef struct EnbDataMenuTabListSlot {
    const void *vtable;
    EnbDataMenuEntry *entries_04;
    s32 count_08;
    u8 pad_0C[0x04];
    EnbDataMenuAllocNode alloc_node_10;
} EnbDataMenuTabListSlot;

/* Texture bank wrapper at +0xD18 in EnbDataMenuSceneView. */
typedef struct EnbDataMenuTexSlotView {
    const void *vtable;
    u8 bank_04[0x24];
    void *arr_ptr_28;
    u32 arr_cap_2C;
    u8 arr_owned_30;
    u8 pad_31[0x03];
    u8 own_buf_34[0x10];
} EnbDataMenuTexSlotView;

/* VMD/scroll slot (0x134 bytes) at +0x5F8[3] in EnbDataMenuSceneView. */
typedef struct EnbDataMenuScrollSlot {
    const void *vtable;
    u8 pad_04[0x18];
    s32 active_flag_1C;
    u8 pad_20[0x7C];
    u8 pad_9C[0x04];
    s32 total_count_A0;
    u8 pad_A4[0x08];
    s32 page_size_AC;
    s32 cur_offset_B0;
    u8 pad_B4[0x0A];
    u8 flat_mode_BE;
    u8 pad_BF[0x75];
} EnbDataMenuScrollSlot;

/* Scrollbar widget geometry + label accessed via EnbPtrArray_IndexU32. */
typedef struct EnbDataMenuWidgetGeom {
    u8 pad_00[0x20];
    s32 width_20;
    s32 thumb_y_base_24;
} EnbDataMenuWidgetGeom;

typedef struct EnbDataMenuScrollGeom {
    u8 pad_00[0x18];
    s16 x_18;
    s16 track_h_1A;
} EnbDataMenuScrollGeom;

typedef struct EnbDataMenuWidgetView {
    const void *vtable;
    EnbDataMenuWidgetGeom *geom_04;
    EnbDataMenuScrollGeom *scroll_geom_08;
    s32 clip_x_0C;
    s32 clip_y_10;
    u8 pad_14[0x34];
    EnbVec3f pos_48;
    u8 pad_54[0x1C];
    const void *label_70;
    s32 icon_id_74;
} EnbDataMenuWidgetView;

/* Slot pair descriptor (0x10 bytes) used by EnbMenuSlotPair_SetBounds / GetAt. */
typedef struct EnbMenuSlotPairView {
    void *data_00;
    void *items_04;
    s32 cur_08;
    s32 max_0C;
} EnbMenuSlotPairView;

/* Data menu scene full layout (0xEE8 bytes). */
typedef struct EnbDataMenuSceneView {
    const void *vtable;
    const void *sub_vtable_04;
    u8 pad_08[0x08];
    const void *sub_vtable_10;
    u8 vm_pushed_14;
    u8 pad_15[0x03];
    u8 file_bind_18[0x20];
    u8 panel_38[0x7C];
    u8 panel_slots_B4[0x340];
    s32 cur_tab_3F4;
    u8 pad_3F8[0x200];
    EnbDataMenuScrollSlot vmd_slots_5F8[3];
    s32 sub_active_994;
    u8 pad_998[0x320];
    u8 text_bank_a_CB8[0x04];
    const void *extra_dir_CBC;
    s32 extra_count_CC0;
    u8 pad_CC4[0x24];
    u8 text_bank_b_CE8[0x04];
    const void *word_dir_CEC;
    s32 word_count_CF0;
    u8 pad_CF4[0x24];
    EnbDataMenuTexSlotView tex_bank_D18;
    s32 unlock_cd_D5C;
    EnbDataMenuTabListSlot tab_lists_D60[3];
    u8 count_table_DB4[0x1C];
    const void *pct_fmt_DD0;
    char pct_str_DD4[0x100];
    u8 layout_ED4[0x18];
} EnbDataMenuSceneView;

/* View aliasing sub_active_994 at exact offset 0x994 (avoiding padding mismatch). */
typedef struct EnbDataMenuSubStateView {
    u8 pad_00[0x38];
    u8 panel_38[0x7C];
    u8 panel_slots_B4[0x340];
    s32 cur_tab_3F4;
    u8 pad_3F8[0x200];
    EnbDataMenuScrollSlot vmd_slots_5F8[3];
    s32 sub_active_994;
} EnbDataMenuSubStateView;

void *EnbDataMenuTexSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbMenuSlotList_GetAt(void *list_raw, s32 index);
void EnbMainMenuScene_Draw_Thunk04(void *sub_raw, void *render_ctx_raw);
void *EnbStaySceneWrap_Destroy_Thunk04(void *sub_raw, s16 delete_flag);
void EnbMainMenuGrid_OnCursorMove_Thunk1B0(void *sub_raw, void *entry_raw);
void EnbDataMenuScene_EnqueueRender(void *scene_raw);
void EnbDataMenuScene_PopulateTab(void *scene_raw, s32 tab_idx);
void EnbDataMenuScene_UpdateTabSlots(void *scene_raw, s32 mode);
void EnbMainMenuSlotList_Cleanup(void *menu_raw);
void EnbMenuSlotPair_SetBounds(void *pair_raw, void *items_ptr, s32 max_val);
void *EnbMenuSlotPair_GetAt(void *pair_raw, s32 index);
s32 EnbDataMenuNode_Cleanup(void *node_raw, s32 count);
s32 EnbDataMenuNode_AllocTag(void *node_raw, s32 count, const char *fmt, ...);
void EnbDataMenuScene_Cleanup_Thunk(void *scene_raw);
void EnbDataMenuScene_Draw(void *scene_raw, void *render_ctx_raw);
void EnbDataMenuScene_UpdateScrollBar(void *scene_raw);

#endif
