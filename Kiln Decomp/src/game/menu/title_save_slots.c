#include "menu/title_save_slots.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_save_slot_read_world_sub_cc(u8 **out_sub_cc) {
    const u8 *mgr_bytes = (const void *)gEnbWorld_ManagerPtr;
    u8 *sub_cc = NULL;

    CRT__memcpy(&sub_cc, &mgr_bytes[0xCCU], sizeof(sub_cc));
    *out_sub_cc = sub_cc;
}

/* 0x0021BA70 */
s32 EnbTitleSaveSlot_ResetSubCursor(void *slot_raw, void *unused, s32 should_reset) {
    EnbTitleSaveSlotPair *slot = slot_raw;

    (void)unused;
    if (should_reset != 0) {
        slot->sub_vtable_18->reset_slot(&slot->sub_vtable_18);
    }
    return 1;
}

/* 0x0021BAA0 */
s32 EnbTitleSaveSlot_BindItemIcon(void *slot_raw, void *ctx_raw, void *widget_raw, s32 should_draw) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    EnbTitleSlotWidget *widget = widget_raw;

    if (should_draw != 0) {
        if (slot->secondary_active != 0U && Sce_InternalHelper_108(&widget->tint_48) != 0 && widget->alpha_60 == 0) {
            slot->sub_vtable_18->bind_slot(&slot->sub_vtable_18, ctx_raw, widget, should_draw);
        }
        if (slot->primary_active != 0U && Sce_InternalHelper_108(&widget->tint_48) != 0 && widget->alpha_60 == 0) {
            slot->widget_08->vtable->bind_slot(&slot->widget_08, ctx_raw, widget, should_draw);
        }
    }
    return 1;
}

/* 0x0021BB80 */
s32 EnbTitleSaveSlot_SetupLayout(void *slot_raw, void *render_ctx, void *widget_raw, s32 active_flag) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    EnbTitleSlotWidget *widget = widget_raw;

    if (active_flag != 0) {
        s32 center_pos[2] = {0, 0};

        EnbTitleSaveSlot_ClearPendingIdx();
        EnbMenuWidget_GetCenterPos(widget, center_pos);
        center_pos[1] = (s32)((f32)center_pos[1] - ((f32)(slot->widget_08->size_44 + widget->size_44) * 0.5f));
        EnbMenuWidget_SetPosCentered(slot->widget_08, center_pos);
        EnbMenuWidget_DrawQuadThunk(slot->widget_08, render_ctx);
    }
    return 1;
}

/* 0x0021BC40 */
void EnbTitleSaveSlot_ClearPendingIdx(void) {
    gEnbBss_Buffer_445 = -1;
}

/* 0x0021BC50 */
s32 EnbTitleSaveSlot_InitEntry(void *slot_raw, void *render_ctx, void *widget_raw, s32 active_flag) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    EnbTitleSlotWidget *widget = widget_raw;

    if (active_flag != 0) {
        s32 pos[2];

        EnbTitleSaveSlot_ClearPendingIdx();
        pos[0] = widget->pos_x_0c + widget->size_40;
        pos[1] = widget->pos_y_10 - 8;
        EnbMenuWidget_SetPosCentered(slot->widget_08, pos);
        EnbMenuWidget_DrawQuadThunk(slot->widget_08, render_ctx);
    }
    return 1;
}

/* 0x0021BCF0 */
void EnbTitleSaveSlot_AssignTargetNode(void *slot_raw, void *widget_raw) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    EnbTitleSlotWidget *widget = widget_raw;
    u8 *sub_cc = NULL;

    CRT__memcpy(&widget->tint_48, gEnbGp_State_41, sizeof(widget->tint_48));
    slot->widget_08 = widget;
    enb_save_slot_read_world_sub_cc(&sub_cc);
    slot->widget_10 = (void *)&sub_cc[0xF0U];
}

/* 0x0021BD30 */
s32 EnbTitleSaveSlot_SyncRegion(void *slot_raw, void *render_ctx, void *widget_raw) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    s32 center_pos[2] = {0, 0};

    EnbTitleSaveSlot_ClearPendingIdx();
    EnbMenuWidget_GetCenterPos(widget_raw, center_pos);
    EnbMenuWidget_SetPosCentered(slot->widget_08, center_pos);
    EnbMenuWidget_DrawQuadThunk(slot->widget_08, render_ctx);
    return 1;
}

/* 0x0021BE00 */
s32 EnbTitleSaveSlot_StepPanel(void *slot_raw, void *render_ctx, void *widget_raw) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    EnbTitleSlotWidget *widget = widget_raw;
    s32 center_pos[2] = {0, 0};
    s32 box_size[2];

    EnbMenuWidget_GetCenterPos(widget, center_pos);
    box_size[0] = widget->size_40 + 2;
    box_size[1] = widget->size_44 + 2;
    EnbMenuWidget_SetSize(slot->widget_08, box_size);
    EnbMenuWidget_SetPosCentered(slot->widget_08, center_pos);
    EnbMenuWidget_DrawQuadThunk(slot->widget_08, render_ctx);
    return 1;
}

/* 0x0021BEA0 */
s32 EnbTitleSaveSlot_CenterWidgetPair(void *slot_raw, void *render_ctx, void *widget_raw) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    s32 center_pos[2] = {0, 0};

    EnbMenuWidget_GetCenterPos(widget_raw, center_pos);
    EnbMenuWidget_SetPosCentered(slot->widget_08, center_pos);
    EnbMenuWidget_DrawQuadThunk(slot->widget_08, render_ctx);
    return 1;
}

/* 0x0021BF00 */
s32 EnbTitleSaveSlot_SetPairVisible(void *slot_raw, void *render_ctx, void *widget_raw, s32 draw_flag) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    EnbTitleSlotWidget *widget = widget_raw;

    slot->widget_08->pos_x_0c = widget->pos_x_0c;
    slot->widget_08->pos_y_10 = widget->pos_y_10;
    if (draw_flag != 0) {
        EnbMenuWidget_DrawQuadThunk(slot->widget_08, render_ctx);
    }
    return 1;
}

/* 0x0021BF40 */
s32 EnbTitleSaveSlot_ApplyTextLayout(void *slot_raw, void *render_ctx, void *widget_raw) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    EnbTitleSlotWidget *widget = widget_raw;
    s32 center_pos[2] = {0, 0};

    EnbMenuWidget_GetCenterPos(widget, center_pos);
    center_pos[1] = (s32)((f32)center_pos[1] + (5.0f + ((f32)widget->size_44 * 0.5f)));
    EnbMenuWidget_SetPosCentered(slot->widget_10, center_pos);
    EnbMenuWidget_DrawQuadThunk(slot->widget_10, render_ctx);
    return 1;
}

/* 0x0021BFE0 */
s32 EnbTitleSaveSlot_LoadText(void *slot_raw, void *render_ctx, void *widget_raw, s32 draw_second) {
    EnbTitleSaveSlotPair *slot = slot_raw;
    s32 center_pos[2] = {0, 0};
    u8 *base = slot_raw;

    EnbMenuWidget_GetCenterPos(widget_raw, center_pos);
    EnbMenuWidget_SetPosCentered(base + 0x08U, center_pos);
    EnbMenuWidget_SetPosCentered(&slot->widget_80, center_pos);
    slot->widget_08->vtable->draw_slot(base + 0x08U, render_ctx);
    if (draw_second != 0) {
        slot->widget_80.vtable->draw_slot(&slot->widget_80, render_ctx);
    }
    return 1;
}

/* 0x0021C080 */
s32 EnbTitleSaveSlot_DestroyEntry(void *slot_list_raw, void *unused, s32 active_flag, f32 dt) {
    u8 *list_bytes = slot_list_raw;
    EnbTitleSaveSlotList *list = slot_list_raw;
    s32 i;

    (void)unused;
    if (active_flag == 0) {
        return 1;
    }

    for (i = 0; i < 2; i++) {
        EnbTitleSlotSubObj *target = list->targets_f8[i];
        f32 val_x = 0.0f;
        f32 val_y = 0.0f;
        f32 val_z = 0.0f;
        u8 *entry_bytes = list_bytes + ((size_t)i * 0x78U);

        target->vtable->step_dt(target, dt);
        target->vtable->bind_slot(target, &val_x, NULL, 0);
        target->vtable->read_aux(target, &val_y);

        CRT__memcpy(&entry_bytes[0x1CU], &val_x, sizeof(val_x));
        CRT__memcpy(&entry_bytes[0x20U], &val_y, sizeof(val_y));
        CRT__memcpy(&entry_bytes[0x24U], &val_z, sizeof(val_z));
    }
    return 1;
}

/* 0x0021C160 */
void EnbTitleSaveSlot_InitList(void *slot_list_raw) {
    u8 *list_bytes = slot_list_raw;
    u8 *focus_state = EnbMenuPanel_GetFocusStatePtr(gEnbWorld_ManagerPtr);
    u8 *sub_cc = NULL;
    s32 i;
    u32 focus_ptr_18 = 0U;
    u32 focus_ptr_1c = 0U;
    u8 *sub_88_ptr = NULL;
    u32 two = 2U;

    enb_save_slot_read_world_sub_cc(&sub_cc);
    {
        u8 *t0 = sub_cc;
        u8 *t1 = &sub_cc[0x78U];

        CRT__memcpy(&list_bytes[0xF8U], &t0, sizeof(t0));
        CRT__memcpy(&list_bytes[0xFCU], &t1, sizeof(t1));
    }

    CRT__memcpy(&focus_ptr_18, &focus_state[0x18U], sizeof(focus_ptr_18));
    CRT__memcpy(&focus_ptr_1c, &focus_state[0x1CU], sizeof(focus_ptr_1c));
    for (i = 0; i < 2; i++) {
        u8 *entry_bytes = list_bytes + ((size_t)i * 0x78U);
        u32 focus_addr = (u32)(uintptr_t)focus_state;

        EnbMenuTexEntry_BindSlot(entry_bytes + 0x08U, (void *)(uintptr_t)focus_ptr_18, (void *)(uintptr_t)focus_ptr_1c);
        CRT__memcpy(&entry_bytes[0x70U], &focus_addr, sizeof(focus_addr));
    }

    CRT__memcpy(&sub_88_ptr, &list_bytes[0x88U], sizeof(sub_88_ptr));
    CRT__memcpy(&sub_88_ptr[0x14U], &two, sizeof(two));
}

/* 0x0021C200 */
s32 EnbTitleSaveSlot_DestroyList(void *slot_raw, void *unused, s32 active_flag) {
    u8 *slot_bytes = slot_raw;

    (void)unused;
    if (active_flag != 0) {
        u32 sub_ptr = 0U;

        CRT__memcpy(&sub_ptr, &slot_bytes[0x0CU], sizeof(sub_ptr));
        if (sub_ptr != 0U) {
            EnbTitleSlotSubObj *sub = (void *)(uintptr_t)sub_ptr;
            f32 val = 0.0f;
            u8 *widget_ptr = NULL;

            sub->vtable->step_dt(sub, 0.0f);
            sub->vtable->bind_slot(sub, &val, NULL, 0);
            CRT__memcpy(&widget_ptr, &slot_bytes[0x08U], sizeof(widget_ptr));
            CRT__memcpy(&widget_ptr[0x14U], &val, sizeof(val));
        }
    }
    return 1;
}

/* 0x0021C280 */
s32 EnbTitleSaveSlot_CleanupListEntry(void *slot_raw, void *unused, s32 active_flag) {
    u8 *slot_bytes = slot_raw;

    (void)unused;
    if (active_flag != 0) {
        u32 sub_ptr = 0U;
        EnbTitleSlotSubObj *sub;
        f32 val = 0.0f;
        u8 *widget_ptr = NULL;

        CRT__memcpy(&sub_ptr, &slot_bytes[0x10U], sizeof(sub_ptr));
        sub = (void *)(uintptr_t)sub_ptr;
        sub->vtable->step_dt(sub, 0.0f);
        sub->vtable->bind_slot(sub, &val, NULL, 0);
        CRT__memcpy(&widget_ptr, &slot_bytes[0x08U], sizeof(widget_ptr));
        CRT__memcpy(&widget_ptr[0x14U], &val, sizeof(val));
    }
    return 1;
}
