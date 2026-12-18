#include "menu/menu_debug_overlay.h"

#include "game_protos.h"
#include "globals.h"
#include "menu/menu_grid_cursor.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void *EnbTitleViewport_IndexPtrSlot(void *slots_raw, s32 idx);
extern void EnbMenuWidget_DrawText(void *widget_raw, void *render_ctx_raw);

static void EnbGifStream_PushReg64Pair(void *cursor_raw, const u64 *reg_val, u64 reg_addr) {
    EnbGifStreamCursor *cursor = (EnbGifStreamCursor *)cursor_raw;
    u64 *dst = cursor->write_ptr;

    dst[0] = *reg_val;
    dst[1] = reg_addr;
    cursor->write_ptr = dst + 2;
}

static void EnbTitleViewport_DispatchAttrSlot(
    void *panel_raw, s32 attr_id, s32 slot_idx, void *attr_val_raw) {
    EnbDebugPanelOverlayView *panel = (EnbDebugPanelOverlayView *)panel_raw;
    s32 high_bits = attr_id & (-0x10000);

    if (high_bits == 0x40000) {
        s32 ptmf_idx = attr_id & 0xFFFF;
        (void)CRT____ptmf_scall(
            panel_raw,
            kEnbRoData_Table_2346[ptmf_idx],
            kEnbRoData_Table_2346[ptmf_idx + 1],
            kEnbRoData_Table_2346[ptmf_idx + 2],
            attr_val_raw);
    } else if (high_bits == 0x20000) {
        EnbDebugSlotPtrCell *cell = (EnbDebugSlotPtrCell *)EnbTitleViewport_IndexPtrSlot(
            panel->slot_array_17C, panel->mode_3BC);
        s32 ptmf_idx = attr_id & 0xFFFF;
        (void)CRT____ptmf_scall(
            cell->ptr,
            kEnbRoData_Table_2337[ptmf_idx],
            kEnbRoData_Table_2337[ptmf_idx + 1],
            kEnbRoData_Table_2337[ptmf_idx + 2],
            attr_val_raw);
    } else {
        EnbDebugSlotPtrCell *cell = (EnbDebugSlotPtrCell *)EnbPtrArray_IndexU32(
            panel->widget_array_7C, slot_idx);
        (void)CRT____ptmf_scall(
            cell->ptr,
            kEnbRoData_Table_2352[attr_id],
            kEnbRoData_Table_2352[attr_id + 1],
            kEnbRoData_Table_2352[attr_id + 2],
            attr_val_raw);
    }
}

/* 0x001FF0B0 */
void EnbDebugViewport_ResetDefaultScissor(void) {
    EnbDebugOverlaySysView *sys = (EnbDebugOverlaySysView *)(void *)gEnbDebug_OverlayDrawSysPtr;

    gEnbCam_HudScreenTop = 0;
    gEnbCam_HudScaleY = 1.0f;
    sys->scale_y_294 = 1.0f;
    EnbDebugViewport_SetScissorFloat(0.0f, 0.0f, 512.0f, 448.0f);
}

/* 0x001FF0F0 */
void EnbDebugViewport_UpdateFieldScissor(void) {
    EnbDebugOverlaySysView *sys = (EnbDebugOverlaySysView *)(void *)gEnbDebug_OverlayDrawSysPtr;
    u8 field_mode = gEnbDraw_VideoFieldMode;
    f32 scale_y = (field_mode == 1U) ? (4.0f / 3.0f) : 1.0f;
    s32 height_px;

    gEnbCam_HudScaleY = scale_y;
    if (field_mode != 0U) {
        gEnbCam_HudScreenTop = (s32)((-(448.0f * scale_y - 448.0f)) / 2.0f);
    }
    sys->scale_y_294 = gEnbCam_HudScaleY;
    height_px = (s32)(448.0f * gEnbCam_HudScaleY);
    EnbDebugViewport_SetScissorFloat(0.0f, (f32)gEnbCam_HudScreenTop, 512.0f, (f32)height_px);
}

/* 0x001FF1C0 */
void EnbDebugTexBank_LoadPagedImages(void *slot_raw, void *out_indices_raw) {
    s32 *out_indices = out_indices_raw;
    EnbDebugTexPageSlot *slot = (EnbDebugTexPageSlot *)slot_raw;
    const EnbDebugAddrWord *fmt_ptr_word = (const EnbDebugAddrWord *)(const void *)kEnbStr_S_1;
    const char *fmt = (const char *)(uptr)fmt_ptr_word->addr;
    s32 base_idx = slot->sub_14->base_index_0C;
    s32 cur_idx = 0;
    s32 i;
    char path[256];

    for (i = 0; i < 0x64; ++i) {
        EnbDebugFsObj *fs = (EnbDebugFsObj *)(void *)(*gEnbFileSystem_ActivePtr);
        const char *formatted = EnbPathStatic_Format(path, 1, fmt, i);

        if (fs->vtable->file_exists(fs, formatted) == 0) {
            break;
        }
        if ((u8)EnbTextureBank_RegisterFile(&slot->tex_bank_30, path) != 0U) {
            *out_indices = cur_idx;
            ++cur_idx;
        } else {
            *out_indices = base_idx;
        }
        ++out_indices;
    }
}

/* 0x001FF290 */
void EnbDebugOverlay_BuildFrameList(void *viewport_raw) {
    EnbDebugViewportView *viewport = (EnbDebugViewportView *)viewport_raw;
    EnbDebugTexDescView *tex_desc = (EnbDebugTexDescView *)viewport->tex_desc_200;
    EnbGifStreamCursor *gif = viewport->gif_110;
    u32 ret_hi;
    u64 cnt_lo;
    u64 test_val = 0x32001ULL;
    u64 alpha_val = (((u64)0x80U) << 32) | 0x64ULL;
    u64 test_reg;
    u64 alpha_reg;
    const void *vp_rect;
    s32 x0_a;
    s32 x0_b;
    s32 x1_a;
    s32 x1_b;
    s32 x_min;
    s32 x_max;
    s32 y0;
    s32 y1;
    s32 sx0;
    s32 sx1;
    s32 sy0;
    s32 sy1;
    u8 rgba[4] = { 0U, 0U, 0U, 0U };
    u8 alpha;
    u64 rgbaq_reg;
    s32 strip_count;
    u32 strip_ret_hi;
    u64 strip_cnt_lo;
    EnbGifTag prim_tag;
    s32 cur_x;
    EnbQuadWordBlock cur_quad;
    u64 scissor_reg;

    DmaPacket_WriteRetTag(&ret_hi, 3U);
    DmaPacket_WriteCntTag(&cnt_lo, 3U);
    GifPacket_PushQuad((EnbPacketCursor *)(void *)gif, &ret_hi, &cnt_lo);
    EnbGifStream_PushAdTag(gif, 1U, 2);
    EnbGifStream_PushTestPacket(gif, EnbGsTestReg_Copy(&test_reg, &test_val));
    EnbGifStream_PushAlphaPacket(gif, EnbGsAlphaReg_Copy(&alpha_reg, &alpha_val));

    x0_a = EnbRect4i_GetX0(&tex_desc->rect_18);
    vp_rect = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    x0_b = EnbRect4i_GetX0(vp_rect);
    x_min = *EnbMath_MaxS32Ptr(&x0_a, &x0_b);

    x1_a = EnbRect4i_GetX1(&tex_desc->rect_18);
    vp_rect = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    x1_b = EnbRect4i_GetX1(vp_rect);
    x_max = *EnbMath_MinS32Ptr(&x1_a, &x1_b);

    vp_rect = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    y0 = EnbRect4i_GetY0(vp_rect);
    vp_rect = EnbDrawViewport_GetCurrentViewportRect(viewport_raw);
    y1 = EnbRect4i_GetY1(vp_rect);

    sx0 = EnbGs_PixelToSubpixel(viewport->off_x_1E0 + EnbRect4i_GetX0(&tex_desc->rect_18));
    sx1 = EnbGs_PixelToSubpixel(viewport->off_x_1E0 + EnbRect4i_GetX1(&tex_desc->rect_18));
    sy0 = EnbGs_PixelToSubpixel(viewport->off_y_1E4 + EnbRect4i_GetY0(&tex_desc->rect_18));
    sy1 = EnbGs_PixelToSubpixel(viewport->off_y_1E4 + EnbRect4i_GetY1(&tex_desc->rect_18));

    alpha = rgba[3];
    EnbGifStream_PushRgbaqPacket(
        gif, EnbGsRgbaqReg_Pack(&rgbaq_reg, rgba[0], rgba[1], rgba[2], alpha, 0));

    strip_count = ((x_max + 0x3F) >> 6) - (x_min >> 6);
    {
        s32 qwc = strip_count * 3 + 1;
        DmaPacket_WriteRetTag(&strip_ret_hi, (u16)qwc);
        DmaPacket_WriteCntTag(&strip_cnt_lo, (u32)qwc);
    }
    GifPacket_PushQuad((EnbPacketCursor *)(void *)gif, &strip_ret_hi, &strip_cnt_lo);
    EnbGifTag_Pack3RegPrim(&prim_tag, 1U, strip_count, (alpha < 0x80U) ? (6 | 0x40) : 6, 0xEU, 5U, 5U);
    EnbGifStream_PushQuadword((EnbQuadStreamWriter *)(void *)gif, (const EnbQuadWordBlock *)(const void *)&prim_tag);

    if (x_min < x_max) {
        u64 y0_bits = ((u64)(s64)y0) << 32;
        u64 y1_bits = ((u64)(s64)(y1 - 1)) << 48;

        for (cur_x = x_min; cur_x < x_max;) {
            s32 col_end = ((cur_x + 0x40) & (-0x40)) - 1;
            u64 reg40_val =
                y1_bits | y0_bits | (u64)(s64)cur_x | (((u64)(s64)col_end) << 16);

            EnbGifStream_PushRegAd(gif, 0x40, reg40_val);
            EnbQuadWriter_PushTriple((EnbQuadWriterCursor *)(void *)gif, (u32)sx0, (u32)sy0, 0U);
            EnbQuadWriter_PushTriple((EnbQuadWriterCursor *)(void *)gif, (u32)sx1, (u32)sy1, 0U);
            cur_x = col_end + 1;
        }
    }

    EnbQuadWordBlock_Copy(
        &cur_quad,
        (const EnbQuadWordBlock *)EnbScreenTexDesc_GetViewportRect(
            EnbDrawViewport_GetCurrentTexDesc(viewport_raw)));
    {
        s32 sc_x0 = EnbRect4i_GetX0(&cur_quad);
        s32 sc_x1 = EnbRect4i_GetX1(&cur_quad) - 1;
        s32 sc_y0 = EnbRect4i_GetY0(&cur_quad);
        s32 sc_y1 = EnbRect4i_GetY1(&cur_quad) - 1;

        EnbGifStream_PushScissor1Packet(
            gif, EnbGsScissorReg_Pack(&scissor_reg, sc_x0, sc_x1, sc_y0, sc_y1));
    }
}

/* 0x001FF680 */
void EnbGifStream_PushAlphaPacket(void *cursor_raw, const u64 *alpha_reg) {
    EnbGifStream_PushReg64Pair(cursor_raw, alpha_reg, 0x42ULL);
}

/* 0x001FF6B0 */
void EnbGifStream_PushTestPacket(void *cursor_raw, const u64 *test_reg) {
    EnbGifStream_PushReg64Pair(cursor_raw, test_reg, 0x47ULL);
}

/* 0x001FF6E0 */
void *EnbDebugRect_Reset(void *rect) {
    EnbDebugRectState *r = (EnbDebugRectState *)rect;

    r->words_00[0] = 0U;
    r->words_00[1] = 0U;
    r->words_00[2] = 0U;
    r->words_00[3] = 0U;
    r->words_00[4] = 0U;
    r->active_mask = -1;
    CRT__memset(r->pad_14, 0, sizeof(r->pad_14));
    return rect;
}

/* 0x001FF710 */
void EnbDebugInput_StepRepeatMask(const void *ctrl_raw, void *state_raw, u32 buttons, s16 *timers) {
    const EnbDebugOverlayInputView *ctrl = (const EnbDebugOverlayInputView *)ctrl_raw;
    EnbDebugRepeatState *state = (EnbDebugRepeatState *)state_raw;
    u32 newly_pressed;
    s32 i;

    state->held_00 = buttons;
    newly_pressed = buttons & (ctrl->prev_held_10 ^ buttons);
    state->pressed_04 = newly_pressed;
    state->repeat_08 = newly_pressed;

    for (i = 0; i < 4; ++i) {
        u32 mask = kEnbRoData_Table_749[i];

        if ((buttons & mask) != 0U) {
            if ((newly_pressed & mask) != 0U) {
                timers[i] = 0x0F;
            } else {
                s16 next_timer = (s16)(timers[i] - 1);
                timers[i] = next_timer;
                if (next_timer < 0) {
                    timers[i] = 1;
                    state->repeat_08 |= mask;
                }
            }
        }
    }
}

/* 0x001FF7D0 */
void *EnbDebugInput_PollPad(void *out_input, void *pad_ctrl, f32 dt) {
    EnbDebugOverlayInputView *out = (EnbDebugOverlayInputView *)out_input;
    const EnbDebugPadCtrlView *pad = (const EnbDebugPadCtrlView *)pad_ctrl;
    u32 stick_bits = 0U;
    f32 axis_x;
    f32 axis_y;

    (void)dt;
    out->pad_ctrl_00 = pad_ctrl;
    out->held_out_0C = pad->btn_00;
    out->repeat_out_04 = pad->btn_08;
    out->pressed_out_08 = pad->btn_04;
    axis_x = pad->axis_x_0C;
    axis_y = pad->axis_y_10;

    if (axis_x > 0.0f) {
        stick_bits |= 0x20U;
    } else if (axis_x < 0.0f) {
        stick_bits |= 0x80U;
    }

    if (axis_y > 0.0f) {
        stick_bits |= 0x40U;
    } else if (axis_y < 0.0f) {
        stick_bits |= 0x10U;
    }

    EnbDebugInput_StepRepeatMask(out_input, &out->repeat_buf_24, stick_bits, out->timers_30);
    out->held_out_0C |= out->repeat_buf_24.held_00;
    out->pressed_out_08 |= out->repeat_buf_24.pressed_04;
    out->repeat_out_04 |= out->repeat_buf_24.repeat_08;

    if (gEnbGp_State_31 == 0) {
        EnbPadSpriteCfg_Construct((EnbSpriteDrawConfig *)(void *)gEnbGp_State_30);
        if (gEnbPad_DefaultSpriteCfgInit == 0U) {
            EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
            gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
            (void)Crt_InternalHelper_103(
                &gEnbPad_DefaultSpriteCfg,
                (void *)(uptr)EnbPadDefaultSprite_Destroy,
                gEnbBss_Buffer_455);
            gEnbPad_DefaultSpriteCfgInit = 1U;
        }
        EnbPadSpriteCtrl_AttachSprite(
            (EnbSpriteDrawConfig *)(void *)gEnbGp_State_30, &gEnbPad_DefaultSpriteCfg, 0, 0);
        (void)Crt_InternalHelper_103(
            gEnbGp_State_30,
            (void *)(uptr)EnbPadSpriteCfg_BaseDestroy,
            gEnbBss_Buffer_454);
        gEnbGp_State_31 = 1;
    }

    if (pad_ctrl != (void *)gEnbGp_State_30) {
        out->prev_held_10 = stick_bits;
    }
    return out_input;
}

/* 0x001FF990 */
void EnbTitlePanel_SetSlotsActive(void *panel_raw, u8 active_flag) {
    EnbDebugPanelOverlayView *panel = (EnbDebugPanelOverlayView *)panel_raw;
    s32 i;

    for (i = 0; i < 4; ++i) {
        EnbDebugSlotPtrCell *cell = (EnbDebugSlotPtrCell *)EnbMenuPtrArray_GetSlotPtr(
            panel->alt_slot_array_29C, i);

        if (cell->ptr != NULL) {
            EnbDebugSlotNodeView *slot = (EnbDebugSlotNodeView *)cell->ptr;
            slot->visible_04 = active_flag;
        }
    }
}

/* 0x001FFA00 */
void EnbTitlePanel_DrawSlotDebugInfo(void *panel_raw, f32 x, f32 y) {
    EnbDebugPanelOverlayView *panel = (EnbDebugPanelOverlayView *)panel_raw;
    f32 text_x = x + 150.0f;
    f32 cur_y = y;
    s32 i;

    for (i = 0; i < 8; ++i) {
        EnbDebugSlotPtrCell *cell = (EnbDebugSlotPtrCell *)EnbTitleViewport_IndexPtrSlot(
            panel->slot_array_17C, i);
        const void *tag = (i == panel->mode_3BC)
            ? (const void *)kEnbRoData_Table_2347
            : (const void *)kEnbRoData_Table_2348;
        EnbDebugSlotNodeView *slot = (EnbDebugSlotNodeView *)cell->ptr;

        EnbOverlay_DrawStatusText(
            gEnbDebug_OverlayDrawSysPtr,
            kEnbStr_d_p_s,
            (f64)x,
            (f64)cur_y,
            i,
            slot,
            tag);
        cell = (EnbDebugSlotPtrCell *)EnbTitleViewport_IndexPtrSlot(panel->slot_array_17C, i);
        slot = (EnbDebugSlotNodeView *)cell->ptr;
        slot->vtable_00->draw_debug_info(slot, text_x, cur_y);
        cur_y += 60.0f;
    }
}

/* 0x001FFB10 */
void EnbTitlePanel_SetMode(void *panel_raw, s32 mode) {
    EnbDebugPanelOverlayView *panel = (EnbDebugPanelOverlayView *)panel_raw;

    panel->mode_3BC = mode;
}

/* 0x001FFB20 */
void EnbDebugQuad_DrawBox(void *node_raw, void *viewport_raw, s32 mode) {
    EnbDebugPanelOverlayView *node = (EnbDebugPanelOverlayView *)node_raw;
    EnbDebugViewportView *viewport = (EnbDebugViewportView *)viewport_raw;
    EnbDebugOverlaySysView *sys = (EnbDebugOverlaySysView *)(void *)gEnbDebug_OverlayDrawSysPtr;
    EnbGifStreamCursor *gif = viewport->gif_110;
    u32 ret_hi;
    u64 cnt_lo;
    u64 test_val = 0x30000ULL;
    u64 clamp_val = 0ULL;
    u64 test_reg;
    u64 clamp_reg;
    s32 i;

    DmaPacket_WriteRetTag(&ret_hi, 3U);
    DmaPacket_WriteCntTag(&cnt_lo, 3U);
    GifPacket_PushQuad((EnbPacketCursor *)(void *)gif, &ret_hi, &cnt_lo);
    EnbGifStream_PushAdTag(gif, 1U, 2);
    EnbGifStream_PushTestPacket(gif, EnbGsTestReg_Copy(&test_reg, &test_val));
    EnbGifStream_PushClampPacket(gif, EnbGsClampReg_Copy(&clamp_reg, &clamp_val));

    node->sorted_count_2B4 = 0;
    for (i = 0; i <= node->count_3C0; ++i) {
        EnbDebugSlotPtrCell *cell = (EnbDebugSlotPtrCell *)EnbPtrArray_IndexU32(
            node->widget_array_7C, i);

        if (cell->ptr != NULL) {
            EnbDebugWidgetNodeView *widget = *(EnbDebugWidgetNodeView **)EnbPtrArray_IndexU32(
                node->widget_array_7C, i);
            s32 insert_idx = 0;
            s32 k;

            if (node->sorted_count_2B4 > 0) {
                s32 prio = widget->sub_04->priority_1C;
                for (insert_idx = 0; insert_idx < node->sorted_count_2B4; ++insert_idx) {
                    if (prio < node->sorted_2B0[insert_idx]->sub_04->priority_1C) {
                        break;
                    }
                }
            }
            for (k = node->sorted_count_2B4; k > insert_idx; --k) {
                node->sorted_2B0[k] = node->sorted_2B0[k - 1];
            }
            node->sorted_2B0[insert_idx] = widget;
            node->sorted_count_2B4 += 1;
        }
    }

    for (i = 0; i < node->sorted_count_2B4; ++i) {
        EnbDebugWidgetNodeView *widget = node->sorted_2B0[i];
        widget->vtable_00->draw(widget, viewport_raw);
    }

    gEnbBss_Buffer_445 = -1;
    for (i = 0; i < 8; ++i) {
        EnbDebugSlotPtrCell *cell = (EnbDebugSlotPtrCell *)EnbTitleViewport_IndexPtrSlot(
            node->slot_array_17C, i);

        if (cell->ptr != NULL) {
            EnbDebugSlotNodeView *slot = *(EnbDebugSlotNodeView **)EnbTitleViewport_IndexPtrSlot(
                node->slot_array_17C, i);
            slot->vtable_00->draw_slot(slot, viewport_raw, (u8)(i == node->mode_3BC));
        }
    }

    if (mode != 0) {
        EnbGsTex_UploadImageAndClut(gif, sys->tex_desc_160, 1U);
    }

    for (i = 0; i < node->sorted_count_2B4; ++i) {
        EnbMenuWidget_DrawText(node->sorted_2B0[i], viewport_raw);
    }
}

/* 0x001FFDD0 */
void EnbGifStream_PushClampPacket(void *cursor_raw, const u64 *clamp_reg) {
    EnbGifStream_PushReg64Pair(cursor_raw, clamp_reg, 0x08ULL);
}

/* 0x001FFE20 */
void EnbTitleViewport_ApplyAttr(void *panel_raw, s32 attr_id, s32 slot_idx, void *attr_val_raw) {
    EnbTitleViewport_DispatchAttrSlot(panel_raw, attr_id, slot_idx, attr_val_raw);
}

/* 0x001FFF10 */
void EnbScrollList_UpdateRows(
    void *panel_raw, s32 attr_id, s32 start_idx, s32 end_idx, void *attr_val_raw) {
    s32 idx;

    for (idx = start_idx; idx <= end_idx; ++idx) {
        EnbTitleViewport_DispatchAttrSlot(panel_raw, attr_id, idx, attr_val_raw);
    }
}
