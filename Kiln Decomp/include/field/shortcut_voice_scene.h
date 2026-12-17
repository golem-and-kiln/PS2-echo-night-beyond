#ifndef ENB_FIELD_SHORTCUT_VOICE_SCENE_H
#define ENB_FIELD_SHORTCUT_VOICE_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbShortcutResListView {
    u8 pad_00[0x1C8];
} EnbShortcutResListView;

typedef struct EnbShortcutWidgetSubView {
    u8 pad_00[0x10];
    const void *tex_ptr_10;
} EnbShortcutWidgetSubView;

typedef struct EnbShortcutWidgetVtable {
    u32 pad_00[0x0A];
    s32 (*get_selected_slot)(void *self);
    void (*step_entry)(void *self, void *out_rect_or_pos);
    void *(*get_range_info)(void *self);
} EnbShortcutWidgetVtable;

typedef struct EnbShortcutWidgetView {
    const EnbShortcutWidgetVtable *vtable;
    u8 pad_04[0x04];
    EnbShortcutWidgetSubView *sub_08;
    s32 pos_x_0c;
    s32 pos_y_10;
    u8 pad_14[0x34];
    EnbVec3f tint_48;
    u8 pad_54[0x1C];
    const void *icon_res_70;
} EnbShortcutWidgetView;

typedef struct EnbShortcutRangeView {
    u8 pad_00[0x04];
    s32 max_slot_04;
    u8 pad_08[0x08];
    s32 scroll_10;
    s32 cur_cursor_14;
} EnbShortcutRangeView;

typedef struct EnbShortcutGridCursor {
    const EnbShortcutWidgetVtable *vtable;
    u8 pad_04[0x34];
    void *owner_38;
    u8 pad_3c[0x14];
    u8 storage_50[0x20];
    s32 cell_70;
    s32 cell_74;
    s32 cell_78;
    s32 cell_7c;
    s32 cell_80;
    s32 cell_84;
    s32 cell_88;
    s32 cell_8c;
    s32 slot_idx_90;
    s32 cursor_pos_x_94;
    s32 cursor_pos_y_98;
    u8 pad_9c[0x88];
    f32 step_rate_124;
    u8 pad_128[0x0C];
} EnbShortcutGridCursor;

typedef struct EnbShortcutScissorBox {
    const void *vtable;
    u8 pad_04[0x18];
    s32 order_1c;
    u8 pad_20[0x28];
    EnbVec3f tint_48;
    u8 pad_54[0x94];
    EnbRect4i bounds_e8;
} EnbShortcutScissorBox;

typedef struct EnbShortcutPadState {
    void *pad_ctrl_00;
    u32 held_04;
    u32 pressed_08;
    u8 pad_0c[0x2C];
    u32 mask_38;
    u8 pad_3c[0x04];
} EnbShortcutPadState;

typedef struct EnbShortcutMenuState {
    const void *vtable_00;
    const void *vtable_04;
    u8 pad_08[0x08];
    const void *vtable_10;
    const void *vtable_14;
    u8 slot_18[0x0C];
    void *widget_24;
    u8 vm_pushed_28;
    u8 pad_29[0x03];
    u8 file_handle_2c[0x14];
    u8 task_tag_40[0x0C];
    u8 panel_4c[0x7C];
    u8 ptr_arr_c8[0x100];
    u8 slot_arr_1c8[0x248];
    u8 fade_410[0x148];
    s32 fade_state_558;
    EnbShortcutPadState pad_input_55c;
    EnbShortcutGridCursor grid_cursor_59c;
    EnbShortcutScissorBox scissor_start_6d0;
    EnbShortcutScissorBox scissor_end_7c8;
    void *doc_item_bag_8c0;
    s32 selected_cmd_8c4;
    void *tex_slots_8c8[16];
} EnbShortcutMenuState;

typedef struct EnbVoiceDispatchTarget {
    void *target_00;
    EnbVec3f pos_04;
} EnbVoiceDispatchTarget;

typedef struct EnbVoiceLabelVector {
    u8 *data_00;
    s32 count_04;
} EnbVoiceLabelVector;

typedef struct EnbVoiceSceneVtable {
    u32 pad_00[0x17];
    void (*update_cursor)(void *self, void *grid_cursor);
} EnbVoiceSceneVtable;

/* Shortcut menu & ghost voice scene functions (0x00218A70..0x00219E90) */
void EnbShortcutMenu_DrawSubBox(void *menu_raw, void *viewport_raw);
void EnbShortcutMenu_InitRes(void *menu_raw);
void EnbShortcutMenu_ConfigureItem(void *menu_raw);
void EnbShortcutMenu_DrawEntries(void *menu_raw, void *pad_input, f32 dt);
void EnbShortcutMenu_CleanupRes(void *menu_raw);
void EnbShortcutMenu_UpdateItemRes(void *menu_raw, void *grid_raw);
void EnbShortcutMenu_InitLayout(void *menu_raw, void *grid_raw, s32 dir_flag);
void EnbShortcutMenu_StepUpdate(void *menu_raw);
void EnbSceneSlotBase_Cleanup(void *slot_raw);
void EnbShortcutMenu_Reset(void *menu_raw);
void *EnbShortcutMenu_Construct(void *menu_raw, void *doc_item_bag);
const void *EnbShortcutMenu_GetTypeName(void);
void EnbShortcutMenu_DrawSubBoxThunk(void *menu_sub_raw, void *viewport_raw);
void *EnbShortcutMenu_DestroyThunk(void *menu_sub_raw, s16 delete_flag);
void EnbShortcutMenu_UpdateItemResThunk(void *menu_sub_raw, void *grid_raw);
void EnbShortcutMenu_InitLayoutThunk(void *menu_sub_raw, void *grid_raw, s32 dir_flag);
s32 EnbVoiceScene_DispatchGhostCmd(void *target, void *ptmf_a, void *ptmf_b, const void *vec3_raw, void *extra_arg, s32 sig_type, void *out_target);
s32 EnbGhostActor_OnSpawnOrUpdateFlag(void *actor_raw, s32 flag_mask, s32 flag_value);
const void *EnbGhostFormat_GetNameA(void);
const void *EnbGhostVerify_GetName(void);
const void *EnbGhostFormat_GetNameB(void);
s32 EnbVoiceScene_BeginObjVision(void *voice_raw, void *spawn_entry, void *obj_raw);
char *EnbVoiceScene_CopyLabel(char *dst, const char *src);
void *EnbVoiceSpawnList_GetEntry(void *list_raw, s32 index);
void *EnbVoiceLabelList_GetEntry(void *list_raw, s32 index);
s32 EnbVoiceScene_AllocSlots(void *arr_raw, s32 count);
s32 EnbVoiceArray_GetCount(const void *arr_raw);
void EnbVoiceScene_FreeSlots(void *scene_raw);

#endif
