#include "player/pad_adapter_ops.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static const EnbPadAdapterVtable s_pad_adapter_vtable_a = {
    { 0U, 0U },
    EnbPadAdapterA_HasSprintOrRun,
    EnbPadAdapterA_HasPrevStep,
    EnbPadAdapterA_HasZoomOrBack,
    EnbPadAdapterA_HasCancelOrLook,
    EnbPadAdapterA_GetMoveZ,
    EnbPadAdapterA_GetMoveX,
    EnbPadAdapterA_GetLookX,
    EnbPadAdapterA_GetLookY,
    EnbPadAdapterA_GetActionButtonMask,
    EnbPadAdapterA_GetMaskBits,
};

static const EnbPadAdapterVtable s_pad_adapter_vtable_b = {
    { 0U, 0U },
    EnbPadAdapterB_HasSprintOrRun,
    EnbPadAdapterB_HasPrevStep,
    EnbPadAdapterB_HasZoomOrBack,
    EnbPadAdapterB_HasCancelOrLook,
    EnbPadAdapterB_GetMoveZ,
    EnbPadAdapterB_GetMoveX,
    EnbPadAdapterB_GetLookX,
    EnbPadAdapterB_GetLookY,
    EnbPadAdapterB_GetActionButtonMask,
    EnbPadAdapterB_GetMaskBits,
};

static const EnbPadAdapterVtable s_pad_adapter_vtable_c = {
    { 0U, 0U },
    EnbPadAdapterC_HasSprintOrRun,
    EnbPadAdapterC_HasPrevStep,
    EnbPadAdapterB_HasZoomOrBack,
    EnbPadAdapterB_HasCancelOrLook,
    EnbPadAdapterC_GetMoveZ,
    EnbPadAdapterC_GetMoveX,
    EnbPadAdapterC_GetLookX,
    EnbPadAdapterC_GetLookY,
    EnbPadAdapterC_GetActionButtonMask,
    EnbPadAdapterC_GetMaskBits,
};

/* 0x0020F390 */
s32 EnbPadAdapterA_GetMaskBits(const void *self_raw) {
    (void)self_raw;
    return 0x300;
}

/* 0x0020F3A0 */
s32 EnbPadAdapterA_GetActionButtonMask(const void *self_raw) {
    (void)self_raw;
    return 4;
}

/* 0x0020F3B0 */
f32 EnbPadAdapterA_GetLookY(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return -snap->stick_ly_cubic;
}

/* 0x0020F3C0 */
f32 EnbPadAdapterA_GetLookX(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return snap->stick_lx_cubic;
}

/* 0x0020F3D0 */
f32 EnbPadAdapterA_GetMoveX(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return snap->right_x + snap->stick_rx_cubic;
}

/* 0x0020F3E0 */
f32 EnbPadAdapterA_GetMoveZ(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return -snap->right_y - snap->stick_ry_cubic;
}

/* 0x0020F400 */
s32 EnbPadAdapterA_HasCancelOrLook(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->cur_buttons & 0x8100U) != 0U) ? 1 : 0;
}

/* 0x0020F420 */
s32 EnbPadAdapterA_HasZoomOrBack(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->cur_buttons & 0x1200U) != 0U) ? 1 : 0;
}

/* 0x0020F440 */
s32 EnbPadAdapterA_HasPrevStep(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->prev_buttons & 0x2400U) != 0U) ? 1 : 0;
}

/* 0x0020F460 */
s32 EnbPadAdapterA_HasSprintOrRun(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->cur_buttons & 0x4800U) != 0U) ? 1 : 0;
}

/* 0x0020F480 */
s32 EnbPadAdapterB_GetActionButtonMask(const void *self_raw) {
    (void)self_raw;
    return 2;
}

/* 0x0020F490 */
s32 EnbPadAdapterB_GetMaskBits(const void *self_raw) {
    (void)self_raw;
    return 0x300;
}

/* 0x0020F4A0 */
f32 EnbPadAdapterB_GetLookY(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return snap->left_y - snap->dpad_y;
}

/* 0x0020F4B0 */
f32 EnbPadAdapterB_GetLookX(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return snap->right_x + snap->stick_rx_cubic;
}

/* 0x0020F4C0 */
f32 EnbPadAdapterB_GetMoveZ(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return snap->dpad_x - snap->left_x;
}

/* 0x0020F4D0 */
f32 EnbPadAdapterB_GetMoveX(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return -snap->right_y - snap->stick_ry_cubic;
}

/* 0x0020F4F0 */
s32 EnbPadAdapterB_HasPrevStep(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->prev_buttons & 0x2000U) != 0U) ? 1 : 0;
}

/* 0x0020F510 */
s32 EnbPadAdapterB_HasSprintOrRun(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->cur_buttons & 0x4000U) != 0U) ? 1 : 0;
}

/* 0x0020F530 */
s32 EnbPadAdapterC_GetMaskBits(const void *self_raw) {
    (void)self_raw;
    return 0x300;
}

/* 0x0020F540 */
s32 EnbPadAdapterC_GetActionButtonMask(const void *self_raw) {
    (void)self_raw;
    return 4;
}

/* 0x0020F550 */
f32 EnbPadAdapterC_GetLookY(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return -snap->stick_ly_cubic;
}

/* 0x0020F560 */
f32 EnbPadAdapterC_GetLookX(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return snap->right_x + snap->stick_rx_cubic;
}

/* 0x0020F570 */
f32 EnbPadAdapterC_GetMoveZ(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return snap->dpad_x - snap->left_x;
}

/* 0x0020F580 */
f32 EnbPadAdapterC_GetMoveX(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return -snap->right_y - snap->stick_ry_cubic;
}

/* 0x0020F5A0 */
s32 EnbPadAdapterC_HasPrevStep(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->prev_buttons & 0x2200U) != 0U) ? 1 : 0;
}

/* 0x0020F5C0 */
s32 EnbPadAdapterC_HasSprintOrRun(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->cur_buttons & 0x4100U) != 0U) ? 1 : 0;
}

/* 0x0020F5E0 */
s32 EnbPadAdapterB_HasCancelOrLook(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->cur_buttons & 0x8000U) != 0U) ? 1 : 0;
}

/* 0x0020F600 */
s32 EnbPadAdapterB_HasZoomOrBack(const void *self_raw, const void *snap_raw) {
    const EnbPadReplaySnapshot *snap = snap_raw;

    (void)self_raw;
    return ((snap->cur_buttons & 0x1000U) != 0U) ? 1 : 0;
}

/* 0x0020F620 */
void EnbPadVec_ScaleMoveInput(void *out_vec_raw, const void *src_vec_raw) {
    EnbVec4f *out_vec = out_vec_raw;
    const EnbPadRawMoveVec *src = src_vec_raw;
    f32 scale = ((src->boost_flags_1c & 0x8000U) != 0U) ? 3.0f : 1.0f;

    out_vec->x = src->x * scale;
    out_vec->y = src->y * scale;
    out_vec->z = src->z * scale;
    out_vec->w = 1.0f;
}

/* 0x0020F680 */
void EnbPadVec_NormalizeXz(void *out_vec_raw, const void *src_vec_raw) {
    EnbVec4f *out_vec = out_vec_raw;
    const EnbVec3f *src = src_vec_raw;
    f32 x = src->x;
    f32 z = src->z;
    f32 y = 0.0f;
    f32 len = sqrtf((x * x) + (z * z));

    if (len > 0.0f) {
        x /= len;
        y /= len;
        z /= len;
    }

    out_vec->x = x;
    out_vec->y = y;
    out_vec->z = z;
    out_vec->w = 1.0f;
}

/* 0x0020F6E0 */
void *EnbPadAdapter_SampleAndDispatch(void *out_raw, s32 adapter_mode, const void *sample_raw) {
    u32 combo_filter = EnbPadSample_GetEdgeButtons(sample_raw);
    EnbPadDispatchOut *out = out_raw;
    const EnbPadInputSample *sample = sample_raw;
    const EnbPadAdapterVtable *vt;
    EnbPadReplaySnapshot snap = { 0 };
    u32 mode_idx;
    u32 prev_btns;
    u32 cur_btns;
    f32 stick_rx;
    f32 stick_ry;
    f32 stick_lx;
    f32 stick_ly;
    f32 move_y;
    s32 combo_mask;
    u32 combo_match;
    u8 flags;

    out->weight_0c = 1.0f;

    if ((gEnbBss_Buffer_511 & 0xFF) == 0) {
        gEnbBss_Buffer_512 = (s32)(uptr)gEnbData_Table_450;
        gEnbBss_Buffer_511 = 1;
    }
    if ((gEnbBss_Buffer_513 & 0xFF) == 0) {
        gEnbBss_Buffer_514 = (s32)(uptr)gEnbData_Table_449;
        gEnbBss_Buffer_513 = 1;
    }
    if ((gEnbBss_Buffer_515 & 0xFF) == 0) {
        gEnbBss_Buffer_516 = (s32)(uptr)gEnbData_Table_448;
        gEnbBss_Buffer_515 = 1;
    }

    out->move_x_00 = 0.0f;
    out->move_y_04 = 0.0f;
    out->move_z_08 = 0.0f;
    out->look_x_10 = 0.0f;
    out->look_y_14 = 0.0f;
    out->flags_18 = 0U;
    out->held_buttons_1c = 0U;

    mode_idx = (u32)adapter_mode & 0xFFU;
    (void)kEnbRoData_Table_830[mode_idx];
    if (mode_idx == 1U) {
        vt = &s_pad_adapter_vtable_b;
    } else if (mode_idx == 2U) {
        vt = &s_pad_adapter_vtable_c;
    } else {
        vt = &s_pad_adapter_vtable_a;
    }

    snap.right_x = EnbPadMask_EvalSignedAxis(&snap, EnbPadSample_GetHeldButtons(sample), 0x20U, 0x80U);
    snap.right_y = EnbPadMask_EvalSignedAxis(&snap, EnbPadSample_GetHeldButtons(sample), 0x40U, 0x10U);
    snap.left_x = EnbPadMask_TestDigitalAxis(&snap, EnbPadSample_GetHeldButtons(sample), 0x400U);
    snap.left_y = EnbPadMask_TestDigitalAxis(&snap, EnbPadSample_GetHeldButtons(sample), 0x100U);
    snap.dpad_x = EnbPadMask_TestDigitalAxis(&snap, EnbPadSample_GetHeldButtons(sample), 0x800U);
    snap.dpad_y = EnbPadMask_TestDigitalAxis(&snap, EnbPadSample_GetHeldButtons(sample), 0x200U);

    stick_rx = EnbPadSample_GetStickX(sample, 0);
    snap.stick_rx_cubic = stick_rx * (stick_rx * stick_rx);
    stick_ry = EnbPadSample_GetStickY(sample, 0);
    snap.stick_ry_cubic = stick_ry * (stick_ry * stick_ry);
    stick_lx = EnbPadSample_GetStickX(sample, 1);
    snap.stick_lx_cubic = stick_lx * (stick_lx * stick_lx);
    stick_ly = EnbPadSample_GetStickY(sample, 1);
    snap.stick_ly_cubic = stick_ly * (stick_ly * stick_ly);

    snap.prev_buttons = EnbPadSample_GetHeldButtons(sample);
    snap.cur_buttons = EnbPadSample_GetEdgeButtons(sample);

    prev_btns = sample->held_buttons;
    cur_btns = sample->edge_buttons;
    out->held_buttons_1c = prev_btns;

    flags = (u8)((out->flags_18 & 0xEFU) | ((((cur_btns & 0x01U) != 0U) ? 1U : 0U) << 4));
    flags = (u8)((flags & 0xDFU) | ((((cur_btns & 0x08U) != 0U) ? 1U : 0U) << 5));
    flags = (u8)((flags & 0xFEU) | ((u32)vt->has_sprint_or_run(&vt, &snap) & 1U));
    flags = (u8)((flags & 0xFDU) | (((u32)vt->has_prev_step(&vt, &snap) & 1U) << 1));
    flags = (u8)((flags & 0xFBU) | (((u32)vt->has_zoom_or_back(&vt, &snap) & 1U) << 2));
    flags = (u8)((flags & 0xF7U) | (((u32)vt->has_cancel_or_look(&vt, &snap) & 1U) << 3));
    out->flags_18 = flags;

    out->move_x_00 = vt->get_move_x(&vt, &snap);

    move_y = 0.0f;
    if ((cur_btns & 0x4000U) != 0U) {
        move_y += 1.0f;
    }
    if ((cur_btns & 0x1000U) != 0U) {
        move_y -= 1.0f;
    }
    out->move_y_04 = move_y;
    out->move_z_08 = vt->get_move_z(&vt, &snap);
    out->look_x_10 = vt->get_look_x(&vt, &snap);
    out->look_y_14 = vt->get_look_y(&vt, &snap);

    combo_mask = vt->get_combo_mask(&vt);
    combo_match = 0U;
    if ((combo_filter & (u32)combo_mask) != 0U) {
        combo_match = (((u32)combo_mask & cur_btns) == (u32)combo_mask) ? 1U : 0U;
    }
    out->flags_18 = (u8)((out->flags_18 & 0xBFU) | ((combo_match & 1U) << 6));
    return out;
}

/* 0x0020FB20 */
u32 EnbPadSample_GetEdgeButtons(const void *sample_raw) {
    const EnbPadInputSample *sample = sample_raw;

    return sample->edge_buttons;
}

/* 0x0020FB30 */
f32 EnbPadSample_GetStickY(const void *sample_raw, s32 stick_idx) {
    const EnbPadInputSample *sample = sample_raw;

    return sample->sticks[stick_idx].y;
}

/* 0x0020FB40 */
f32 EnbPadSample_GetStickX(const void *sample_raw, s32 stick_idx) {
    const EnbPadInputSample *sample = sample_raw;

    return sample->sticks[stick_idx].x;
}

/* 0x0020FB50 */
f32 EnbPadMask_TestDigitalAxis(const void *unused_raw, u32 buttons, u32 mask) {
    (void)unused_raw;
    return ((buttons & mask) != 0U) ? 1.0f : 0.0f;
}

/* 0x0020FB80 */
f32 EnbPadMask_EvalSignedAxis(const void *unused_raw, u32 buttons, u32 pos_mask, u32 neg_mask) {
    f32 result = 0.0f;

    (void)unused_raw;
    if ((buttons & pos_mask) != 0U) {
        result += 1.0f;
    }
    if ((buttons & neg_mask) != 0U) {
        result -= 1.0f;
    }
    return result;
}

/* 0x0020FBC0 */
u32 EnbPadSample_GetHeldButtons(const void *sample_raw) {
    const EnbPadInputSample *sample = sample_raw;

    return sample->held_buttons;
}
