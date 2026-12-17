#ifndef ENB_PLAYER_CTRL_SUB_H
#define ENB_PLAYER_CTRL_SUB_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPlayerCtrlSlotTableEntry {
    s16 hud_x;
    s16 hud_y;
    s8 align_mode;
    s8 skip_enable;
    s16 line_width;
} EnbPlayerCtrlSlotTableEntry;

typedef struct EnbPlayerCtrlGpRootView {
    u8 pad_00[0x104];
    const EnbPlayerCtrlSlotTableEntry *slot_table_base;
} EnbPlayerCtrlGpRootView;

typedef struct EnbPlayerCtrlDirSlotView {
    const void *vtable;
    const EnbResourceDirectory *directory;
    s32 entry_count;
    u8 tail[0x24];
} EnbPlayerCtrlDirSlotView;

typedef struct EnbPlayerCtrlDirArrayView {
    EnbPlayerCtrlDirSlotView *slots;
    s32 slot_count;
    u8 owned;
    u8 pad_09[3];
} EnbPlayerCtrlDirArrayView;

typedef struct EnbPlayerCtrlSubObjVtable {
    u32 reserved_00[9];
    void (*on_close)(void *self, s32 mode);
    u32 reserved_28[6];
    void (*on_open)(void *self);
} EnbPlayerCtrlSubObjVtable;

typedef struct EnbPlayerCtrlSubObjView {
    const EnbPlayerCtrlSubObjVtable *vtable;
    u8 pad_04[0x2C];
    u8 stream_param[4];
} EnbPlayerCtrlSubObjView;

typedef struct EnbPlayerCtrlInputObjVtable {
    u32 reserved_00[19];
    s32 (*get_cmd_id)(void *self);
    u32 reserved_50;
    EnbPlayerCtrlSubObjView *(*get_sub_obj)(void *self);
} EnbPlayerCtrlInputObjVtable;

typedef struct EnbPlayerCtrlInputObjView {
    const EnbPlayerCtrlInputObjVtable *vtable;
} EnbPlayerCtrlInputObjView;

typedef struct EnbPlayerCtrlPadInputView {
    u32 reserved_00;
    u32 pad_flags;
} EnbPlayerCtrlPadInputView;

typedef struct EnbPlayerCtrlStepCbCtx {
    const void *vtable;
    u8 skip_pressed;
    u8 pad_05[3];
    void *stream_slot;
    void *active_input_obj;
} EnbPlayerCtrlStepCbCtx;

typedef struct EnbPlayerCtrlDrawOrderView {
    const void *vtable;
    u32 payload_start;
} EnbPlayerCtrlDrawOrderView;

typedef struct EnbPlayerCtrlSubView {
    const void *vtable;
    EnbPlayerCtrlDirSlotView *slots;
    s32 slot_count;
    u8 slots_owned;
    u8 pad_0d[3];
    s32 active_slot_mode;
    u8 skip_allowed;
    u8 pad_15;
    s16 hud_x;
    s16 hud_y;
    u8 pad_1a[2];
    u8 camera_label[0x810];
    f32 label_width;
    u32 state_830;
    u8 menu_ready;
    u8 pad_835[3];
    s32 label_align;
    u32 state_83c;
    f32 label_duration;
    u8 camera_tail[0x420];
    void *active_input_obj;
    u8 sound_stream_slot[0x30];
    u8 doc_ptr_list[0x0C];
    void *current_msg_obj;
} EnbPlayerCtrlSubView;

void EnbStayDataFullSub_ResetTimers(void *sub_raw);
s32 EnbPlayerCtrlSub_ShowEntry(void *ctrl_sub_raw, s32 slot_mode, const void *entry_raw, f32 duration);
u8 EnbPlayerCtrlSub_IsMenuReady(const void *ctrl_sub_raw);
s32 EnbPlayerCtrlSub_CanPause(void *ctrl_sub_raw);
void EnbPlayerCtrlSub_ClearActive(void *ctrl_sub_raw);
s32 EnbPlayerCtrlSub_TryOpenShortcut(void *ctrl_sub_raw, s32 slot_cmd);
s32 EnbPlayerCtrlSub_OpenMenuByCmd(void *ctrl_sub_raw, s32 menu_cmd, void *input_raw);
s32 EnbPlayerCtrlSub_OpenSaveMenu(void *ctrl_sub_raw, void *arg_raw);
s32 EnbPlayerCtrlSub_OpenMainMenu(void *ctrl_sub_raw, void *arg_raw);
s32 EnbPlayerCtrlSub_OpenPauseMenu(void *ctrl_sub_raw, void *arg_raw);
void EnbPlayerCtrlSub_DrawHud(void *ctrl_sub_raw, void *viewport_raw);
void EnbPlayerCtrlSub_Step(void *ctrl_sub_raw, void *input_raw, f32 dt);
s32 EnbStayDataFullSub_LoadAll(void *sub_raw);
s32 EnbStayMsgFileArray_Alloc(void *array_raw, s32 count, const char *fmt, ...);
void EnbPlayerCtrlScene_DrawOrderNode(void *scene_raw);

#endif
