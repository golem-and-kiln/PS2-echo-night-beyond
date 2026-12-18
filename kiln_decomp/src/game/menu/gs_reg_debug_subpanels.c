/* Debug GS register sub-panels (CLAMP, TEST, ALPHA, SCISSOR), combo-u8 widgets, and GIF stream writers. */

#include "menu/gs_reg_debug_subpanels.h"
#include "globals.h"
#include "game_protos.h"
#include "hw/ee_regs.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_gs_subpanel_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_303);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_gs_add_combo_u8(
    const EnbDebugWidgetVtable *panel_vt,
    void *panel_raw,
    const char *fmt,
    void *target_byte_raw,
    const u32 *options_raw,
    s32 max_val) {
    EnbTweakerComboBox *box;
    const void *combo_vt_raw = gEnbData_Table_299;
    const void *opts_raw = options_raw;
    const EnbTweakerOption *opts = opts_raw;
    const s8 *target_s8 = target_byte_raw;

    enb_gs_subpanel_ensure_arena();
    box = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox_6);
    if (box != NULL) {
        s32 found_idx = -1;
        s32 i;

        EnbTweakerIntItem_Init(box, fmt, &box->selected_idx, 0, max_val, 1, 0);
        box->base.vtable = combo_vt_raw;
        box->target_ptr = target_byte_raw;
        box->options = opts;

        if (box->base.max_val >= 0) {
            s8 current = *target_s8;
            for (i = 0; i <= box->base.max_val; i++) {
                if ((s8)(opts[i].value & 0xFF) == current) {
                    found_idx = i;
                    break;
                }
            }
        }
        box->selected_idx = found_idx;
    }
    panel_vt->add_child(panel_raw, box, 1);
}

static void enb_gs_add_s16_item(
    const EnbDebugWidgetVtable *panel_vt,
    void *panel_raw,
    const char *fmt,
    s16 *target_val) {
    void *item;

    enb_gs_subpanel_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x60, kEnbStr_Tweaker_5);
    if (item != NULL) {
        EnbTweakerS16Item_Init(item, fmt, target_val, 0, 0x3FF, 1, 1);
    }
    panel_vt->add_child(panel_raw, item, 1);
}

static void enb_gs_add_u8_item(
    const EnbDebugWidgetVtable *panel_vt,
    void *panel_raw,
    const char *fmt,
    u8 *target_val) {
    void *item;

    enb_gs_subpanel_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x5C, kEnbStr_Tweaker_6);
    if (item != NULL) {
        EnbTweakerU8Item_Init(item, fmt, target_val, 0, 0xFF, 1, 1);
    }
    panel_vt->add_child(panel_raw, item, 1);
}

static void *enb_gs_subpanel_destroy_common(
    void *self_raw,
    const EnbDebugWidgetVtable *sub_vt,
    s16 delete_flag) {
    EnbDebugGsPanelBaseView *panel = self_raw;

    if (self_raw == NULL) {
        return NULL;
    }

    panel->vtable = sub_vt;
    panel->vtable = &kEnbDebugGsPanel_Vtable;
    EnbDebugSubPanel_Destroy(self_raw, 0);

    if (delete_flag > 0) {
        enb_gs_subpanel_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, self_raw);
    }
    return self_raw;
}

static void enb_gs_push_ad_reg_pair(
    EnbGifStreamCursor *cursor,
    u64 reg_addr,
    const u64 *reg_val) {
    u64 value = *reg_val;

    *cursor->write_ptr = value;
    cursor->write_ptr += 1;
    *cursor->write_ptr = reg_addr;
    cursor->write_ptr += 1;
}

static u64 *enb_gs_copy_reg_qword(u64 *dest, const u64 *src) {
    *dest = *src;
    return dest;
}

static void enb_gs_emit_reg_packet(
    EnbRenderContext *render_ctx,
    u64 reg_val,
    u64 *(*copy_fn)(u64 *, const u64 *),
    void (*push_fn)(EnbGifStreamCursor *, const u64 *)) {
    u32 ret_tag;
    u64 cnt_tag;
    u64 reg_copy;
    EnbGifStreamCursor *gif_cursor = render_ctx->gif_cursor;
    void *pkt_cursor_raw = gif_cursor;

    DmaPacket_WriteRetTag(&ret_tag, 2U);
    DmaPacket_WriteCntTag(&cnt_tag, 2U);
    GifPacket_PushQuad(pkt_cursor_raw, &ret_tag, &cnt_tag);
    EnbGifStream_PushAdTag(gif_cursor, 1U, 1);
    push_fn(gif_cursor, copy_fn(&reg_copy, &reg_val));
}

static u64 enb_gs_pack_clamp_reg(const EnbDebugGsClampPanel *panel) {
    u64 reg = (u64)(s64)panel->wms;

    reg |= ((u64)(s64)panel->wmt << 2);
    reg |= ((u64)(s64)panel->minu << 4);
    reg |= ((u64)(s64)panel->maxu << 14);
    reg |= ((u64)(s64)panel->minv << 24);
    reg |= ((u64)(s64)panel->maxv << 34);
    return reg;
}

static u64 enb_gs_pack_test_reg(const EnbDebugGsTestPanel *panel) {
    u64 reg = (u64)(s64)panel->ate;

    reg |= ((u64)(s64)panel->atst << 1);
    reg |= ((u64)(s32)panel->aref << 4);
    reg |= ((u64)(s64)panel->afail << 12);
    reg |= ((u64)(s64)panel->date << 14);
    reg |= ((u64)(s64)panel->datm << 15);
    reg |= ((u64)(s64)panel->zte << 16);
    reg |= ((u64)(s64)panel->ztst << 17);
    return reg;
}

static u64 enb_gs_pack_alpha_reg(const EnbDebugGsAlphaPanel *panel) {
    u64 reg = (u64)(s64)panel->a;

    reg |= ((u64)(s64)panel->b << 2);
    reg |= ((u64)(s64)panel->c << 4);
    reg |= ((u64)(s64)panel->d << 6);
    reg |= ((u64)(s32)panel->fix << 32);
    return reg;
}

/* 0x001C8040 */
void EnbDebugGsClampPanel_Init(void *panel_raw) {
    EnbDebugGsClampPanel *panel = panel_raw;

    panel->wms = 0;
    panel->wmt = 0;
    panel->minu = 0;
    panel->maxu = 0;
    panel->minv = 0;
    panel->maxv = 0;
}

/* 0x001C8060 */
void EnbDebugGsClampPanel_BuildTweaker(void *panel_raw) {
    EnbDebugGsClampPanel *panel = panel_raw;
    const EnbDebugWidgetVtable *vt = panel->vtable;

    enb_gs_add_combo_u8(vt, panel, kEnbStr_WMS_s, &panel->wms, kEnbRoData_Table_491, 3);
    enb_gs_add_combo_u8(vt, panel, kEnbStr_WMT_s, &panel->wmt, kEnbRoData_Table_491, 3);
    enb_gs_add_s16_item(vt, panel, kEnbStr_MINU_0x_08X, &panel->minu);
    enb_gs_add_s16_item(vt, panel, kEnbStr_MAXU_0x_08X, &panel->maxu);
    enb_gs_add_s16_item(vt, panel, kEnbStr_MINV_0x_08X, &panel->minv);
    enb_gs_add_s16_item(vt, panel, kEnbStr_MAXV_0x_08X, &panel->maxv);
}

/* 0x001C8540 */
void EnbDebugGsTestPanel_Init(void *panel_raw) {
    EnbDebugGsTestPanel *panel = panel_raw;

    panel->ate = 0;
    panel->atst = 0;
    panel->aref = 0U;
    panel->afail = 0;
    panel->date = 0;
    panel->datm = 0;
    panel->zte = 1;
    panel->ztst = 3;
}

/* 0x001C8570 */
void EnbDebugGsTestPanel_BuildTweaker(void *panel_raw) {
    EnbDebugGsTestPanel *panel = panel_raw;
    const EnbDebugWidgetVtable *vt = panel->vtable;

    enb_gs_add_combo_u8(vt, panel, kEnbStr_ATE_s, &panel->ate, kEnbRoData_Table_487, 1);
    enb_gs_add_combo_u8(vt, panel, kEnbStr_ATST_s, &panel->atst, kEnbRoData_Table_486, 7);
    enb_gs_add_u8_item(vt, panel, kEnbStr_AREF_3d, &panel->aref);
    enb_gs_add_combo_u8(vt, panel, kEnbStr_AFAIL_s, &panel->afail, kEnbRoData_Table_488, 3);
    enb_gs_add_combo_u8(vt, panel, kEnbStr_DATE_s, &panel->date, kEnbRoData_Table_489, 1);
    enb_gs_add_combo_u8(vt, panel, kEnbStr_DATM_s, &panel->datm, kEnbRoData_Table_490, 1);
    enb_gs_add_combo_u8(vt, panel, kEnbStr_ZTE_s, &panel->zte, kEnbRoData_Table_489, 1);
    enb_gs_add_combo_u8(vt, panel, kEnbStr_ZTST_s, &panel->ztst, kEnbRoData_Table_490, 3);
}

/* 0x001C8DF0 */
void EnbDebugGsAlphaPanel_Init(void *panel_raw) {
    EnbDebugGsAlphaPanel *panel = panel_raw;

    panel->a = 0;
    panel->b = 0;
    panel->c = 0;
    panel->d = 0;
    panel->fix = 0U;
}

/* 0x001C8E10 */
void EnbDebugGsAlphaPanel_BuildTweaker(void *panel_raw) {
    EnbDebugGsAlphaPanel *panel = panel_raw;
    const EnbDebugWidgetVtable *vt = panel->vtable;
    const void *fmt_a_raw = kEnbRoData_Table_2068;
    const void *fmt_b_raw = kEnbRoData_Table_2069;
    const void *fmt_c_raw = kEnbRoData_Table_2070;
    const void *fmt_d_raw = kEnbRoData_Table_2071;
    const void *fmt_fix_raw = kEnbRoData_Table_2072;

    enb_gs_add_combo_u8(vt, panel, fmt_a_raw, &panel->a, kEnbRoData_Table_485, 2);
    enb_gs_add_combo_u8(vt, panel, fmt_b_raw, &panel->b, kEnbRoData_Table_485, 2);
    enb_gs_add_combo_u8(vt, panel, fmt_c_raw, &panel->c, kEnbRoData_Table_486, 2);
    enb_gs_add_combo_u8(vt, panel, fmt_d_raw, &panel->d, kEnbRoData_Table_485, 2);
    enb_gs_add_u8_item(vt, panel, fmt_fix_raw, &panel->fix);
}

/* 0x001C9340 */
s32 EnbDebugGsPanel_InitWidgets(void *panel_raw) {
    EnbDebugGsPanelBaseView *panel = panel_raw;
    EnbTweakerComboBox *box;
    const void *fmt_raw = kEnbRoData_Table_2073;
    const void *vt_s32_raw = kEnbTweakerComboS32_Vtable;
    const void *opts_raw = kEnbRoData_Table_484;
    const EnbTweakerOption *opts = opts_raw;

    enb_gs_subpanel_ensure_arena();
    box = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox_3);
    if (box != NULL) {
        s32 found_idx = -1;
        s32 i;

        EnbTweakerIntItem_Init(box, fmt_raw, &box->selected_idx, 0, 2, 1, 0);
        box->base.vtable = vt_s32_raw;
        box->target_ptr = &panel->draw_mode;
        box->options = opts;

        if (box->base.max_val >= 0) {
            s32 current = panel->draw_mode;
            for (i = 0; i <= box->base.max_val; i++) {
                if (opts[i].value == current) {
                    found_idx = i;
                    break;
                }
            }
        }
        box->selected_idx = found_idx;
    }

    panel->vtable->add_child(panel, box, 1);
    panel->vtable->slot_30(panel);
    return 0;
}

/* 0x001C94A0 */
EnbDebugPanel *EnbDebugPanel_ConstructNamed(void *panel_raw, const char *name) {
    EnbDebugGsPanelBaseView *panel = panel_raw;
    const char *default_str = kEnbStr_ReverbDefaultEmpty;
    char *nul_slot;
    (void)name;

    EnbDebugGsRegPanel_Construct(panel_raw);
    panel->vtable = &kEnbDebugGsPanel_Vtable;
    panel->draw_mode = -1;

    if (default_str != NULL) {
        CRT__strncpy(panel->title, default_str, 0x0F);
        nul_slot = EnbStr_AdvanceBytes(panel->title, 0x0F);
        *nul_slot = '\0';
    } else {
        nul_slot = EnbStr_AdvanceBytes(panel->title, 0);
        *nul_slot = '\0';
    }
    return panel_raw;
}

/* 0x001C9520 */
void *EnbDebugGsComboU8_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *base = self_raw;

    if (self_raw == NULL) {
        return NULL;
    }

    {
        const void *vt_combo = gEnbData_Table_299;
        const void *vt_ext = kEnbDebugPanel_ExtVtable;

        base->vtable = vt_combo;
        base->vtable = vt_ext;
        base->vtable = &kEnbDebugPanelBase_Vtable;
        base->vtable = &kEnbDebugCommandItemBase_Vtable;
        base->vtable = &kEnbDebugMenuItem_Vtable;
    }

    if (delete_flag > 0) {
        enb_gs_subpanel_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, self_raw);
    }
    return self_raw;
}

/* 0x001C9600 */
void *EnbDebugGsScissorPanel_Destroy(void *self_raw, s16 delete_flag) {
    return enb_gs_subpanel_destroy_common(self_raw, &kEnbDebugGsScissorPanel_Vtable, delete_flag);
}

/* 0x001C96C0 */
void *EnbDebugGsClampPanel_Destroy(void *self_raw, s16 delete_flag) {
    return enb_gs_subpanel_destroy_common(self_raw, &kEnbDebugGsClampPanel_Vtable, delete_flag);
}

/* 0x001C9780 */
void EnbDebugGsClampPanel_ApplyDraw(void *panel_raw, void *render_ctx_raw) {
    enb_gs_emit_reg_packet(
        render_ctx_raw,
        enb_gs_pack_clamp_reg(panel_raw),
        EnbGsClampReg_Copy,
        EnbDebugGs_PushClamp1Reg);
}

/* 0x001C9840 */
void EnbDebugGs_PushClamp1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_ad_reg_pair(cursor, ENB_GS_REG_CLAMP_1, reg_val);
}

/* 0x001C9870 */
void EnbDebugGsClampPanel_ApplyPreview(void *panel_raw, void *render_ctx_raw) {
    enb_gs_emit_reg_packet(
        render_ctx_raw,
        enb_gs_pack_clamp_reg(panel_raw),
        EnbGsClamp2Reg_Copy,
        EnbDebugGs_PushClamp2Reg);
}

/* 0x001C9930 */
void EnbDebugGs_PushClamp2Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_ad_reg_pair(cursor, ENB_GS_REG_CLAMP_2, reg_val);
}

/* 0x001C9960 */
u64 *EnbGsClamp2Reg_Copy(u64 *dest, const u64 *src) {
    return enb_gs_copy_reg_qword(dest, src);
}

/* 0x001C9970 */
void *EnbDebugGsTestPanel_Destroy(void *self_raw, s16 delete_flag) {
    return enb_gs_subpanel_destroy_common(self_raw, &kEnbDebugGsTestPanel_Vtable, delete_flag);
}

/* 0x001C9A30 */
void EnbDebugGsTestPanel_ApplyDraw(void *panel_raw, void *render_ctx_raw) {
    enb_gs_emit_reg_packet(
        render_ctx_raw,
        enb_gs_pack_test_reg(panel_raw),
        EnbGsTestReg_Copy,
        EnbDebugGs_PushTest1Reg);
}

/* 0x001C9B10 */
void EnbDebugGs_PushTest1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_ad_reg_pair(cursor, ENB_GS_REG_TEST_1, reg_val);
}

/* 0x001C9B40 */
void EnbDebugGsTestPanel_ApplyPreview(void *panel_raw, void *render_ctx_raw) {
    enb_gs_emit_reg_packet(
        render_ctx_raw,
        enb_gs_pack_test_reg(panel_raw),
        EnbGsTest2Reg_Copy,
        EnbDebugGs_PushTest2Reg);
}

/* 0x001C9C20 */
void EnbDebugGs_PushTest2Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_ad_reg_pair(cursor, ENB_GS_REG_TEST_2, reg_val);
}

/* 0x001C9C50 */
u64 *EnbGsTest2Reg_Copy(u64 *dest, const u64 *src) {
    return enb_gs_copy_reg_qword(dest, src);
}

/* 0x001C9C60 */
void *EnbDebugGsAlphaPanel_Destroy(void *self_raw, s16 delete_flag) {
    return enb_gs_subpanel_destroy_common(self_raw, &kEnbDebugGsAlphaPanel_Vtable, delete_flag);
}

/* 0x001C9D20 */
void EnbDebugGsAlphaPanel_ApplyDraw(void *panel_raw, void *render_ctx_raw) {
    enb_gs_emit_reg_packet(
        render_ctx_raw,
        enb_gs_pack_alpha_reg(panel_raw),
        EnbGsAlphaReg_Copy,
        EnbDebugGs_PushAlpha1Reg);
}

/* 0x001C9DD0 */
void EnbDebugGs_PushAlpha1Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_ad_reg_pair(cursor, ENB_GS_REG_ALPHA_1, reg_val);
}

/* 0x001C9E00 */
void EnbDebugGsAlphaPanel_ApplyPreview(void *panel_raw, void *render_ctx_raw) {
    enb_gs_emit_reg_packet(
        render_ctx_raw,
        enb_gs_pack_alpha_reg(panel_raw),
        EnbGsAlpha2Reg_Copy,
        EnbDebugGs_PushAlpha2Reg);
}

/* 0x001C9EB0 */
void EnbDebugGs_PushAlpha2Reg(EnbGifStreamCursor *cursor, const u64 *reg_val) {
    enb_gs_push_ad_reg_pair(cursor, ENB_GS_REG_ALPHA_2, reg_val);
}

/* 0x001C9EE0 */
u64 *EnbGsAlpha2Reg_Copy(u64 *dest, const u64 *src) {
    return enb_gs_copy_reg_qword(dest, src);
}

/* 0x001C9EF0 */
void EnbDebugGsSubPanelList_EraseAt(void *subpanel_list, s32 index) {
    EnbDebugGsRegList *list = subpanel_list;
    s32 i;

    if (list->count <= 0) {
        return;
    }

    list->count -= 1;
    for (i = index; i < list->count; i++) {
        list->items[i] = list->items[i + 1];
    }
}

/* 0x001C9F70 */
void EnbDebugGsComboU8_FormatValue(void *widget_raw, char *out_buf, s32 buf_size) {
    EnbTweakerComboBox *combo = widget_raw;
    s32 idx = combo->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)combo->base.max_val) {
        s32 opt_idx = *combo->base.value_ptr;
        CRT__snprintf(out_buf, buf_size - 1, combo->base.label, combo->options[opt_idx].label);
    } else {
        const void *fallback_raw = kEnbRoData_Table_2074;
        const char *fallback_str = fallback_raw;
        CRT__strncpy(out_buf, fallback_str, buf_size - 1);
    }
}

/* 0x001CA010 */
void EnbDebugGsComboU8_StepValue(void *widget_raw, s32 delta, s32 wrap_flag, s32 step_scale) {
    EnbTweakerComboBox *combo = widget_raw;
    s32 idx;

    EnbTweakerWidget_StepValue(combo, delta, wrap_flag, step_scale);
    idx = combo->selected_idx;
    if (idx >= 0 && (u32)idx <= (u32)combo->base.max_val) {
        u8 *target = combo->target_ptr;
        *target = (u8)(s8)(combo->options[idx].value & 0xFF);
    }
}
