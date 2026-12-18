#ifndef ENB_FIELD_GHOST_FILTER_SUBSCENES_H
#define ENB_FIELD_GHOST_FILTER_SUBSCENES_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostFilterWidgetSub {
    u8 pad_00[0x10];
    s32 tile_u;
    s32 tile_v;
} EnbGhostFilterWidgetSub;

typedef struct EnbGhostFilterWidget {
    const void *vtable;
    u8 pad_04[0x04];
    EnbGhostFilterWidgetSub *sub_data;
    u8 pad_0c[0x3C];
    EnbVec3f pos;
    u8 pad_54[0x1C];
    const void *text_res;
} EnbGhostFilterWidget;

typedef struct EnbGhostFilterWorldDoc {
    u8 pad_00[0x04];
    EnbDocCore doc_core;
} EnbGhostFilterWorldDoc;

typedef struct EnbGhostFilterWorld {
    u8 pad_00[0x22F0];
    EnbGhostFilterWorldDoc *doc_holder;
} EnbGhostFilterWorld;

typedef struct EnbGhostFilterOwnerScene {
    u8 pad_00[0x10];
    void *dispatch_target;
} EnbGhostFilterOwnerScene;

typedef struct EnbGhostFilterWorldSceneVtable {
    u32 reserved_00[6];
    void (*render)(void *self, void *render_ctx);
} EnbGhostFilterWorldSceneVtable;

typedef struct EnbGhostFilterWorldScene {
    const EnbGhostFilterWorldSceneVtable *vtable;
} EnbGhostFilterWorldScene;

typedef struct EnbGhostFilterPadState {
    void *pad_ctrl;
    u32 held_buttons;
    u32 pressed_buttons;
    u32 released_buttons;
    u8 pad_10[0x28];
    u32 active_mask;
    u32 pad_3c;
} EnbGhostFilterPadState;

typedef struct EnbGhostFilterFocusTarget {
    u8 pad_00[0x68];
    s32 selected_cmd;
} EnbGhostFilterFocusTarget;

typedef struct EnbGhostFilterFocusOwner {
    u8 pad_00[0x58];
    EnbGhostFilterFocusTarget *target;
} EnbGhostFilterFocusOwner;

typedef struct EnbGhostFilterFadeBlock {
    u8 head_00[0x1C];
    EnbGhostFilterFocusOwner *focus_owner;
    u8 tail_20[0x128];
} EnbGhostFilterFadeBlock;

typedef struct EnbGhostFilterViewportBlock {
    const void *vtable;
    u8 header_04[0x6C];
    EnbChannelDescriptor channel;
    u8 widget_slots[0x230];
    EnbInlineByteStream byte_stream;
    u8 stream_tail[0xC4];
    EnbGhostFilterFadeBlock fade_ctrl;
    s32 list_mode;
    EnbGhostFilterPadState pad_state;
} EnbGhostFilterViewportBlock;

typedef struct EnbGhostFilterCursorVtable {
    u32 reserved_00[7];
    void (*refresh_mode)(void *self, s32 mode_arg);
} EnbGhostFilterCursorVtable;

typedef struct EnbGhostFilterCursorSlot {
    const EnbGhostFilterCursorVtable *vtable;
    void *range;
    s32 cur_idx;
    s32 prev_idx;
    s32 max_idx;
    u8 dirty;
    u8 pad_15[3];
    s32 (*clamp_fn)(s32 min_v, s32 val, s32 max_v);
    s32 target_slot;
    u8 pad_20[0x18];
    s32 owner;
    u8 tail_3c[0x14];
} EnbGhostFilterCursorSlot;

typedef struct EnbGhostFilterGridState {
    const s32 *table;
    s32 col;
    s32 row;
    s32 max_col;
    s32 max_row;
    s32 selected_cell;
} EnbGhostFilterGridState;

typedef struct EnbGhostFilterListSlot {
    const void *vtable;
    void *range;
    s32 cur_idx;
    s32 prev_idx;
    s32 max_idx;
    u8 dirty;
    u8 pad_15[0x5B];
    EnbGhostFilterGridState grid;
    u8 tail_88[0x04];
} EnbGhostFilterListSlot;

typedef struct EnbGhostFilterWidgetAccessor {
    const void *vtable;
    u8 active_flag;
    u8 pad_05[3];
    void *widget;
    u32 slot_record_pad;
} EnbGhostFilterWidgetAccessor;

typedef struct EnbGhostFilterBindHeader {
    EnbRenderChainBinding render_binding;
    EnbGhostFilterOwnerScene *owner_scene;
    EnbFromLogoBindSlot bind_slot;
    EnbTaggedTaskDescriptor task_desc;
} EnbGhostFilterBindHeader;

typedef struct EnbGhostFilterSubScene {
    EnbGhostFilterBindHeader core;
    EnbGhostFilterWorldScene *world_scene;
    EnbGhostFilterWidgetAccessor slot_accessor;
    EnbGhostFilterViewportBlock vp;
    EnbGhostFilterCursorSlot cursor_slot;
    u8 cursor_storage[0x20];
    u8 done_flag;
    u8 stepping_sub_flag;
    u8 pad_60e[2];
} EnbGhostFilterSubScene;

typedef struct EnbGhostFilterScene {
    EnbGhostFilterBindHeader core;
    EnbGhostFilterListSlot list_slot;
    EnbGhostFilterCursorSlot cursor_slot;
    u8 cursor_storage[0x20];
    EnbGhostFilterWidgetAccessor slot_accessor_a;
    EnbGhostFilterWidgetAccessor slot_accessor_b;
    EnbGhostFilterViewportBlock vp;
    u8 code_digits[8];
    f32 sfx_timer;
    s32 sfx_id;
    u8 sfx_pending;
    u8 pad_6b5[3];
    s32 active_state;
    f32 close_timer;
} EnbGhostFilterScene;

typedef struct EnbGhostFilterAltScene {
    EnbGhostFilterBindHeader core;
    EnbGhostFilterListSlot list_slot;
    EnbGhostFilterCursorSlot cursor_slot;
    u8 cursor_storage[0x20];
    EnbGhostFilterWidgetAccessor slot_accessor_a;
    EnbGhostFilterWidgetAccessor slot_accessor_b;
    EnbGhostFilterViewportBlock vp;
    char input_name[16];
    f32 sfx_timer;
    s32 sfx_id;
    u8 sfx_pending;
    u8 pad_6bd[3];
    s32 active_state;
    u8 locked_flag;
    u8 pad_6c5[3];
} EnbGhostFilterAltScene;

/* 0x0024C040..0x0024CE40: Ghost filter subscene (base transform / difficulty) */
void EnbGhostFilterSub_ResetFlag60d(void *scene_raw);
void EnbGhostFilterSub_InitDifficultyMarkers(void *scene_raw);
void EnbGhostFilterSub_Draw(void *scene_raw, void *render_ctx_raw);
void EnbGhostFilterSub_Step(void *scene_raw, void *pad_input_raw, f32 dt);
void EnbGhostFilterSub_Close(void *scene_raw);
void EnbGhostFilterSub_Open(void *scene_raw);
s32 EnbGhostFilterSub_StartTransition(void *scene_raw, void *owner_raw);
void *EnbGhostFilterSubScene_Construct(void *scene_raw);
const void *EnbGhostFilterSub_GetName(void);
void EnbGhostFilterSub_DrawThunk(void *scene_sub_raw, void *render_ctx_raw);
void *EnbGhostFilterSub_DestroyThunk(void *scene_sub_raw, s16 delete_flag);

/* 0x0024CE50..0x0024DBA0: Ghost filter entry scene */
void EnbGhostFilter_Draw(void *scene_raw, void *render_ctx_raw);
void EnbGhostFilter_Step(void *scene_raw, void *pad_input_raw, f32 dt);
void EnbGhostFilter_Close(void *scene_raw);
void EnbGhostFilter_Open(void *scene_raw);
void EnbGhostFilter_CleanupScene(void *scene_raw);
s32 EnbGhostFilter_StartTransition(void *scene_raw, void *owner_raw);
void *EnbGhostFilter_Construct(void *scene_raw);
void *EnbGhostFilter_CharAt(void *buf_raw, s32 index);
s32 EnbGhostFilter_BytesEqual8(const void *lhs_raw, const void *rhs_raw);
void EnbGhostFilter_DrawThunk(void *scene_sub_raw, void *render_ctx_raw);
void *EnbGhostFilter_DestroyThunk(void *scene_sub_raw, s16 delete_flag);

/* 0x0024DBB0..0x0024E7E0: Ghost filter alt scene */
void EnbGhostFilterAlt_EnqueueDraw(void *scene_raw);
void EnbGhostFilterAlt_ResetOrCancel(void *scene_raw);
void EnbGhostFilterAlt_Draw(void *scene_raw, void *render_ctx_raw);
void EnbGhostFilterAlt_Step(void *scene_raw, void *pad_input_raw, f32 dt);
void EnbGhostFilterAlt_Close(void *scene_raw);
void EnbGhostFilterAlt_Open(void *scene_raw);
void EnbGhostFilterAlt_CleanupScene(void *scene_raw);
s32 EnbGhostFilterAlt_StartTransition(void *scene_raw, void *owner_raw);
void *EnbGhostFilterAlt_Construct(void *scene_raw);
const void *EnbGhostFilterAlt_GetName(void);
void EnbGhostFilterAlt_DrawThunk(void *scene_sub_raw, void *render_ctx_raw);
void *EnbGhostFilterAlt_DestroyThunk(void *scene_sub_raw, s16 delete_flag);

#endif
