#ifndef ENB_PLAYER_PAD_ADAPTER_OPS_H
#define ENB_PLAYER_PAD_ADAPTER_OPS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPadReplaySnapshot {
    f32 right_x;           /* +0x00 */
    f32 right_y;           /* +0x04 */
    f32 left_x;            /* +0x08 */
    f32 left_y;            /* +0x0C */
    f32 dpad_x;            /* +0x10 */
    f32 dpad_y;            /* +0x14 */
    f32 stick_rx_cubic;    /* +0x18 */
    f32 stick_ry_cubic;    /* +0x1C */
    f32 stick_lx_cubic;    /* +0x20 */
    f32 stick_ly_cubic;    /* +0x24 */
    u32 prev_buttons;      /* +0x28 */
    u32 cur_buttons;       /* +0x2C */
} EnbPadReplaySnapshot;

typedef struct EnbPadStickPair {
    f32 x;
    f32 y;
} EnbPadStickPair;

typedef struct EnbPadInputSample {
    u32 held_buttons;          /* +0x00 */
    u32 edge_buttons;          /* +0x04 */
    u32 reserved_08;           /* +0x08 */
    EnbPadStickPair sticks[2]; /* +0x0C */
} EnbPadInputSample;

typedef struct EnbPadRawMoveVec {
    f32 x;                     /* +0x00 */
    f32 y;                     /* +0x04 */
    f32 z;                     /* +0x08 */
    u32 reserved_0c[4];        /* +0x0C */
    u32 boost_flags_1c;        /* +0x1C */
} EnbPadRawMoveVec;

typedef struct EnbPadDispatchOut {
    f32 move_x_00;             /* +0x00 */
    f32 move_y_04;             /* +0x04 */
    f32 move_z_08;             /* +0x08 */
    f32 weight_0c;             /* +0x0C */
    f32 look_x_10;             /* +0x10 */
    f32 look_y_14;             /* +0x14 */
    u8 flags_18;               /* +0x18 */
    u8 reserved_19[3];         /* +0x19 */
    u32 held_buttons_1c;       /* +0x1C */
} EnbPadDispatchOut;

typedef struct EnbPadAdapterVtable {
    u32 reserved_00[2];
    s32 (*has_sprint_or_run)(const void *self_raw, const void *snap_raw);
    s32 (*has_prev_step)(const void *self_raw, const void *snap_raw);
    s32 (*has_zoom_or_back)(const void *self_raw, const void *snap_raw);
    s32 (*has_cancel_or_look)(const void *self_raw, const void *snap_raw);
    f32 (*get_move_z)(const void *self_raw, const void *snap_raw);
    f32 (*get_move_x)(const void *self_raw, const void *snap_raw);
    f32 (*get_look_x)(const void *self_raw, const void *snap_raw);
    f32 (*get_look_y)(const void *self_raw, const void *snap_raw);
    s32 (*get_combo_mask)(const void *self_raw);
    s32 (*get_profile_flags)(const void *self_raw);
} EnbPadAdapterVtable;

s32 EnbPadAdapterA_GetMaskBits(const void *self_raw);
s32 EnbPadAdapterA_GetActionButtonMask(const void *self_raw);
f32 EnbPadAdapterA_GetLookY(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterA_GetLookX(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterA_GetMoveX(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterA_GetMoveZ(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterA_HasCancelOrLook(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterA_HasZoomOrBack(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterA_HasPrevStep(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterA_HasSprintOrRun(const void *self_raw, const void *snap_raw);

s32 EnbPadAdapterB_GetActionButtonMask(const void *self_raw);
s32 EnbPadAdapterB_GetMaskBits(const void *self_raw);
f32 EnbPadAdapterB_GetLookY(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterB_GetLookX(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterB_GetMoveZ(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterB_GetMoveX(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterB_HasPrevStep(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterB_HasSprintOrRun(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterB_HasCancelOrLook(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterB_HasZoomOrBack(const void *self_raw, const void *snap_raw);

s32 EnbPadAdapterC_GetMaskBits(const void *self_raw);
s32 EnbPadAdapterC_GetActionButtonMask(const void *self_raw);
f32 EnbPadAdapterC_GetLookY(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterC_GetLookX(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterC_GetMoveZ(const void *self_raw, const void *snap_raw);
f32 EnbPadAdapterC_GetMoveX(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterC_HasPrevStep(const void *self_raw, const void *snap_raw);
s32 EnbPadAdapterC_HasSprintOrRun(const void *self_raw, const void *snap_raw);

void EnbPadVec_ScaleMoveInput(void *out_vec_raw, const void *src_vec_raw);
void EnbPadVec_NormalizeXz(void *out_vec_raw, const void *src_vec_raw);
void *EnbPadAdapter_SampleAndDispatch(void *out_raw, s32 adapter_mode, const void *sample_raw);
u32 EnbPadSample_GetEdgeButtons(const void *sample_raw);
f32 EnbPadSample_GetStickY(const void *sample_raw, s32 stick_idx);
f32 EnbPadSample_GetStickX(const void *sample_raw, s32 stick_idx);
f32 EnbPadMask_TestDigitalAxis(const void *unused_raw, u32 buttons, u32 mask);
f32 EnbPadMask_EvalSignedAxis(const void *unused_raw, u32 buttons, u32 pos_mask, u32 neg_mask);
u32 EnbPadSample_GetHeldButtons(const void *sample_raw);

#endif /* ENB_PLAYER_PAD_ADAPTER_OPS_H */
