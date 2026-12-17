#ifndef ENB_MENU_OPTION_SUB_PANELS_H
#define ENB_MENU_OPTION_SUB_PANELS_H

#include "common.h"
#include "types/all_types.h"


typedef struct EnbOptionRegionEntry {
    u8 data[0x78];
} EnbOptionRegionEntry;

typedef struct EnbOptionSlotPair {
    const void *vtable;
    u32 reserved_04;
    EnbOptionRegionEntry entries[2];
    u8 pad_f8[0x08];
} EnbOptionSlotPair;

typedef struct EnbOptionCursorSubVtable {
    u32 reserved_00[2];
    void (*update)(void *sub_raw);
    void (*draw)(void *sub_raw, void *render_ctx, void *widget_raw, s32 draw_second);
} EnbOptionCursorSubVtable;

typedef struct EnbOptionSlotEntry {
    const void *vtable;
    u32 reserved_04;
    const EnbOptionCursorSubVtable *sub_vtable;
    u32 reserved_0c;
    EnbOptionRegionEntry entries[2];
    u8 pad_100[8];
    void *target_widget;
} EnbOptionSlotEntry;

typedef struct EnbOptionRowVtable {
    u32 reserved_00[7];
    void (*set_state)(void *self_raw, s32 state);
} EnbOptionRowVtable;

typedef struct EnbOptionRowWidget {
    const EnbOptionRowVtable *vtable;
    u8 reserved_04[0x04];
    s32 action_id;
    u8 reserved_0c[0x10];
    s32 item_count;
    u8 reserved_20[0x18];
    u32 state_38;
    u8 reserved_3c[0x14];
    u8 storage_50[0x20];
} EnbOptionRowWidget;

typedef struct EnbOptionResBlock {
    const void *vtable;
    u8 head_04[0x6C];
    EnbChannelDescriptor channel_desc;
    u8 ptr_array[0x230];
    EnbInlineByteStream byte_stream;
    u8 pad_2fc[0xC8];
    u8 fade_3c4[0x148];
    s32 selected_row;
} EnbOptionResBlock;

typedef struct EnbOptionPanelPadInput {
    u32 raw_00;
    u32 repeat_buttons;
    u32 pressed_buttons;
    u8 reserved_0c[0x2C];
    u32 enable_mask;
    u32 reserved_3c;
} EnbOptionPanelPadInput;

typedef struct EnbOptionConfirmBox {
    const void *vtable;
    const void *sub_vtable;
    u8 reserved_08[0x08];
    u8 stay_slots[0x100];
    u8 world_regions[0x550];
    u8 vmd_group[0x170];
} EnbOptionConfirmBox;

typedef struct EnbOptionLoadFlagObj {
    u8 active_00;
    u8 pad_01[0x17];
    u32 task_desc;
} EnbOptionLoadFlagObj;

typedef struct EnbOptionWidgetNode {
    u8 reserved_00[0x48];
    EnbVec3f scroll_pos;
} EnbOptionWidgetNode;

typedef struct EnbEcho3AppVoiceView {
    u8 reserved_00[0x2650];
    EnbStreamAudioPlayer voice_player;
} EnbEcho3AppVoiceView;

typedef struct EnbOptionSubB {
    const void *vtable;                 /* +0x0000 */
    const void *sub_vtable;             /* +0x0004 */
    u8 reserved_08[0x08];               /* +0x0008 */
    EnbOptionLoadFlagObj *flag_ptr;     /* +0x0010 */
    EnbDocument *doc_ptr;               /* +0x0014 */
    u8 saved_display;                   /* +0x0018 */
    s8 saved_screen_mode;               /* +0x0019 */
    u8 pad_1a[2];                       /* +0x001A */
    f32 saved_brightness;               /* +0x001C */
    EnbOptionSlotPair header_pair;      /* +0x0020 */
    EnbOptionSlotEntry slots[2];        /* +0x0120 */
    EnbSceneSlotAccessor slot_acc;      /* +0x0338 */
    EnbOptionResBlock res;              /* +0x034C */
    EnbOptionPanelPadInput pad_input;        /* +0x085C */
    EnbOptionRowWidget rows[4];         /* +0x089C */
    EnbOptionConfirmBox confirm;        /* +0x0A5C */
    s32 confirm_mode;                   /* +0x122C */
} EnbOptionSubB;

typedef struct EnbOptionSubA {
    const void *vtable;                 /* +0x0000 */
    const void *sub_vtable;             /* +0x0004 */
    u8 reserved_08[0x08];               /* +0x0008 */
    EnbOptionLoadFlagObj *flag_ptr;     /* +0x0010 */
    EnbDocument *doc_ptr;               /* +0x0014 */
    s8 saved_sound_mode;                /* +0x0018 */
    u8 pad_19[3];                       /* +0x0019 */
    EnbVec3f saved_volumes;             /* +0x001C */
    EnbOptionSlotPair header_pair;      /* +0x0028 */
    EnbOptionSlotEntry slot;            /* +0x0128 */
    EnbSceneSlotAccessor slot_acc;      /* +0x0234 */
    EnbOptionResBlock res;              /* +0x0248 */
    EnbOptionPanelPadInput pad_input;        /* +0x0758 */
    EnbOptionRowWidget rows[3];         /* +0x0798 */
    EnbOptionConfirmBox confirm;        /* +0x08E8 */
    s32 confirm_mode;                   /* +0x10B8 */
    u8 reserved_10bc[0x28];             /* +0x10BC */
    s32 cursor_row;                     /* +0x10E4 */
    s32 voice_state;                    /* +0x10E8 */
    EnbOwnedMemBuf voice_buf;           /* +0x10EC */
    s32 voice_ref_count;                /* +0x10FC */
} EnbOptionSubA;

typedef struct EnbOptionSubC {
    const void *vtable;                 /* +0x0000 */
    const void *sub_vtable;             /* +0x0004 */
    u8 reserved_08[0x08];               /* +0x0008 */
    EnbOptionLoadFlagObj *flag_ptr;     /* +0x0010 */
    EnbDocument *doc_ptr;               /* +0x0014 */
    u8 saved_vib;                       /* +0x0018 */
    s8 saved_pad_type;                  /* +0x0019 */
    u8 pad_1a[2];                       /* +0x001A */
    EnbOptionSlotPair header_pair;      /* +0x001C */
    EnbOptionSlotEntry slots[2];        /* +0x011C */
    EnbOptionResBlock res;              /* +0x0334 */
    EnbOptionPanelPadInput pad_input;        /* +0x0844 */
    EnbOptionRowWidget rows[3];         /* +0x0884 */
    EnbOptionConfirmBox confirm;        /* +0x09D4 */
    s32 confirm_mode;                   /* +0x11A4 */
} EnbOptionSubC;

/* Option menu sub-panels: Screen (SubB), Sound (SubA), Controller (SubC) (0x00245A60..0x00249530). */

void EnbOptionSubB_SubmitDraw(void *self_raw);
void *EnbOptionSubB_Destroy(void *self_raw, s16 delete_flag);
void *EnbOptionSlotEntry_Destroy(void *entry_raw, s16 delete_flag);
void EnbOptionSubB_DrawBox(void *self_raw, void *viewport_raw);
void EnbOptionSubB_Update(void *self_raw, void *pad_ctrl, f32 dt);
void EnbOptionSubB_CleanupRes(void *self_raw);
void EnbOptionSubB_Load(void *self_raw);
void *EnbOptionSubB_Construct(void *self_raw, void *doc_ptr, void *flag_ptr);
void *EnbOptionSlotEntry_Construct(void *entry_raw);
s32 EnbOptionSaveSlot_Step(void *slot_raw, void *render_ctx, void *widget_raw, s32 draw_second);
s32 EnbOptionCursor_UpdatePos(void *cursor_raw, void *widget_raw, s32 active_flag, f32 dt);
s32 EnbOptionCursor_StepAction(void *cursor_raw, void *render_ctx, void *widget_raw, s32 draw_second);
void EnbOptionSubB_DrawBoxSubThunk(void *sub_raw, void *viewport_raw);
void *EnbOptionSubB_DestroySubThunk(void *sub_raw, s16 delete_flag);

void EnbOptionSubA_SubmitDraw(void *self_raw);
void *EnbOptionSubA_Destroy(void *self_raw, s16 delete_flag);
void EnbOptionSubA_DrawBox(void *self_raw, void *viewport_raw);
void EnbOptionSubA_Update(void *self_raw, void *pad_ctrl, f32 dt);
void EnbOptionSubA_CleanupRes(void *self_raw);
void EnbOptionSubA_Load(void *self_raw);
void *EnbOptionSubA_Construct(void *self_raw, void *doc_ptr, void *flag_ptr);
void EnbOptionSubA_DrawBoxSubThunk(void *sub_raw, void *viewport_raw);
void *EnbOptionSubA_DestroySubThunk(void *sub_raw, s16 delete_flag);

void EnbOptionSubC_SubmitDraw(void *self_raw);
void *EnbOptionSubC_Destroy(void *self_raw, s16 delete_flag);
void EnbOptionSubC_DrawBox(void *self_raw, void *viewport_raw);
void EnbOptionSubC_Update(void *self_raw, void *pad_ctrl, f32 dt);
void EnbOptionSubC_CleanupRes(void *self_raw);
void EnbOptionSubC_Load(void *self_raw);
void *EnbOptionSubC_Construct(void *self_raw, void *doc_ptr, void *flag_ptr);
void EnbOptionSubC_DrawBoxSubThunk(void *sub_raw, void *viewport_raw);
void *EnbOptionSubC_DestroySubThunk(void *sub_raw, s16 delete_flag);

#endif /* ENB_MENU_OPTION_SUB_PANELS_H */
