#include "menu/item_menu_list.h"
#include "menu/main_menu_scenes.h"
#include "menu/menu_subscene_dtors.h"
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

#define ENB_DATA_MENU_PCT_SCALE 100.0f

/* External callees not yet declared in game_protos.h */
extern void EnbArchiveTexSlot_LoadImage(void *tex_slot_raw, s32 category, s32 entry_id, s32 sub_id);
extern void *EnbArchiveCounts_GetSlotPtr(void *counts_raw, s32 index);
extern void EnbSceneResHeader_ResetBuf(void *buf_raw);
extern void EnbSceneResList_CopyVecItemZ(void *out_raw, void *obj_raw, s32 idx);
extern void EnbMenuWidget_SetSize(void *widget_raw, const void *size2);
extern void EnbMenuWidget_SetPtmf48Mode(void *widget_raw, s32 mode);
extern void EnbFmgTextBank_Construct(void *bank_raw);

typedef const s32 *(*EnbDataMenuGetIndexCb)(void *slot_raw);

static EnbDataMenuWidgetView *enb_data_menu_get_widget(void *panel_slots_raw, s32 index) {
    void **slot = EnbPtrArray_IndexU32(panel_slots_raw, index);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(panel_slots_raw, index);
        return *slot;
    }
    return (void *)gEnbBss_Buffer_451;
}

static const void *enb_data_menu_lookup_entry_label(const EnbDataMenuSceneView *scene, s32 tab_idx, const EnbDataMenuEntry *entry) {
    const void *label = NULL;

    if (tab_idx == 0) {
        if (entry->kind_04 == 1 || (entry->key_00 == 0x12 && entry->kind_04 == 2)) {
            return kEnbStr_Text_27;
        }
        if (scene->extra_count_CC0 > 0) {
            EnbResourceDirectory_Lookup(&label, scene->extra_dir_CBC, entry->key_00 * 100);
        }
        return label;
    }
    if (tab_idx == 1) {
        if ((s32)gEnbScene_ActiveDataLoader->loader_buf_9d8.size > 0) {
            EnbResourceDirectory_Lookup(&label, gEnbScene_ActiveDataLoader->loader_buf_9d8.data, entry->key_00);
        }
        return label;
    }
    if (tab_idx == 2) {
        if (scene->word_count_CF0 > 0) {
            EnbResourceDirectory_Lookup(&label, scene->word_dir_CEC, entry->key_00 * 100);
        }
        return label;
    }
    return NULL;
}

static void enb_data_menu_set_widget_range_pos(void *panel_slots_raw, s32 start_idx, s32 end_idx, const void *ro_pos) {
    const EnbVec3f *src = ro_pos;
    s32 idx;

    for (idx = start_idx; idx < end_idx; idx++) {
        EnbDataMenuWidgetView *widget = enb_data_menu_get_widget(panel_slots_raw, idx);

        widget->pos_48 = *src;
    }
}

/* 0x001F6FB0 */
void *EnbDataMenuTexSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbDataMenuTexSlotView *slot = self_raw;

    if (slot != NULL) {
        slot->vtable = gEnbData_Table_414;
        EnbTextureBank_Clear((void *)slot->bank_04);
        EnbOwnedMemBuf_Clear((void *)slot->own_buf_34);
        if (slot->arr_owned_30 != 0U) {
            CRT____destroy_new_array3(slot->arr_ptr_28, EnbSceneResourceEntry_Destroy, EnbMi3Obj_DeleteThunk, 0);
            slot->arr_owned_30 = 0U;
        }
        slot->arr_ptr_28 = NULL;
        slot->arr_cap_2C = 0U;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}

/* 0x001F7070 */
void *EnbMenuSlotList_GetAt(void *list_raw, s32 index) {
    void **slots = list_raw;

    return slots + index;
}

/* 0x001F7080 */
void EnbMainMenuScene_Draw_Thunk04(void *sub_raw, void *render_ctx_raw) {
    EnbMainMenuScene_Draw((u8 *)sub_raw - 0x04, render_ctx_raw);
}

/* 0x001F7090 */
void *EnbStaySceneWrap_Destroy_Thunk04(void *sub_raw, s16 delete_flag) {
    return EnbStaySceneWrap_Destroy((u8 *)sub_raw - 0x04, delete_flag);
}

/* 0x001F70A0 */
void EnbMainMenuGrid_OnCursorMove_Thunk1B0(void *sub_raw, void *entry_raw) {
    EnbMainMenuGrid_OnCursorMove((u8 *)sub_raw - 0x1B0, entry_raw);
}

/* 0x001F70B0 */
void EnbDataMenuScene_EnqueueRender(void *scene_raw) {
    EnbDataMenuSceneView *scene = scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &scene->sub_vtable_04);
}

/* 0x001F70D0 */
void EnbDataMenuScene_PopulateTab(void *scene_raw, s32 tab_idx) {
    EnbDataMenuSceneView *scene = scene_raw;
    const EnbDataMenuScrollSlot *scroll_slot = &scene->vmd_slots_5F8[tab_idx];
    const EnbDataMenuTabListSlot *tab_slot = &scene->tab_lists_D60[tab_idx];
    const s32 *clamped_total_ptr;
    const EnbVec3f *hide_pos = (const void *)gEnbGp_State_41;
    EnbDataMenuWidgetView *widget;
    s32 min_arg = tab_slot->count_08;
    s32 item_limit;
    s32 pct_total = 0;
    const s32 *unlocked_ptr;
    f32 raw_pct;
    const f32 *clamped_pct_ptr;
    f64 pct_dp;

    EnbDataMenuScene_UpdateTabSlots(scene, 0);
    EnbTitlePanel_SetMode(scene->panel_38, tab_idx);

    clamped_total_ptr = EnbMath_MinS32Ptr(&min_arg, (const void *)kEnbRoData_Table_712);
    item_limit = *clamped_total_ptr + 0x1E;

    if (scroll_slot->flat_mode_BE == 0U) {
        s32 base_offset = scroll_slot->cur_offset_B0;
        s32 page_stride = scroll_slot->page_size_AC + 2;
        s32 cur_slot = base_offset % page_stride;
        s32 stop_slot = (cur_slot - 1 >= 0) ? (cur_slot - 1) : (scroll_slot->page_size_AC + 1);
        s32 row_idx = 0;

        while (cur_slot != stop_slot) {
            const EnbDataMenuEntry *entry = &tab_slot->entries_04[base_offset + row_idx];

            widget = enb_data_menu_get_widget(scene->panel_slots_B4, cur_slot + 0x1E);
            widget->clip_x_0C = 0x2D;
            widget->clip_y_10 = 0x71;
            widget->label_70 = enb_data_menu_lookup_entry_label(scene, tab_idx, entry);

            cur_slot = (cur_slot + 1) % page_stride;
            row_idx++;
        }

        widget = enb_data_menu_get_widget(scene->panel_slots_B4, stop_slot + 0x1E);
        widget->pos_48 = *hide_pos;
    } else {
        s32 slot_idx = 0x1E;
        s32 row_idx = 0;

        while (slot_idx < item_limit) {
            const EnbDataMenuEntry *entry = &tab_slot->entries_04[row_idx];

            widget = enb_data_menu_get_widget(scene->panel_slots_B4, slot_idx);
            widget->clip_x_0C = 0x2D;
            widget->clip_y_10 = 0x71;
            widget->label_70 = enb_data_menu_lookup_entry_label(scene, tab_idx, entry);

            slot_idx++;
            row_idx++;
        }

        while (slot_idx < 0x27) {
            widget = enb_data_menu_get_widget(scene->panel_slots_B4, slot_idx);
            widget->pos_48 = *hide_pos;
            slot_idx++;
        }
    }

    EnbDataMenuScene_UpdateScrollBar(scene);
    EnbSceneResList_CopyVecItemZ(&pct_total, scene->layout_ED4, tab_idx);
    unlocked_ptr = EnbArchiveCounts_GetSlotPtr(scene->count_table_DB4, tab_idx);
    raw_pct = ENB_DATA_MENU_PCT_SCALE * ((f32)(*unlocked_ptr) / (f32)pct_total);
    clamped_pct_ptr = EnbMath_ClampF32Ptr((const void *)kEnbRoData_Table_713, &raw_pct, (const void *)kEnbRoData_Table_714);
    pct_dp = SCE__fptodp(*clamped_pct_ptr);
    Sce_InternalHelper_960(scene->pct_str_DD4, scene->pct_fmt_DD0, pct_dp);

    widget = enb_data_menu_get_widget(scene->panel_slots_B4, 0x3C);
    widget->label_70 = scene->pct_str_DD4;
}

/* 0x001F7710 */
void EnbDataMenuScene_UpdateTabSlots(void *scene_raw, s32 mode) {
    EnbDataMenuSceneView *scene = scene_raw;
    EnbDataMenuSubStateView *sub = scene_raw;
    EnbDataMenuWidgetView *widget;
    s32 cur_tab = scene->cur_tab_3F4;
    s32 i;

    sub->sub_active_994 = mode;
    if (mode == 0) {
        enb_data_menu_set_widget_range_pos(scene->panel_slots_B4, 0xA, 0x27, kEnbRoData_Table_705);
        enb_data_menu_set_widget_range_pos(scene->panel_slots_B4, 0x36, 0x3C, gEnbGp_State_41);
        for (i = 0; i < 3; i++) {
            EnbTitleWidget_SetPos(&scene->vmd_slots_5F8[i], (const void *)kEnbRoData_Table_710);
        }
        enb_data_menu_get_widget(scene->panel_slots_B4, 0x38)->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
        enb_data_menu_get_widget(scene->panel_slots_B4, 0x3E)->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
        return;
    }

    if (mode == 1) {
        EnbDataMenuScrollSlot *slot_ptr = &scene->vmd_slots_5F8[cur_tab];
        const void **slot_vt = &slot_ptr->vtable;
        const EnbDataMenuGetIndexCb *slot_fns = *slot_vt;
        const s32 *sel_idx_ptr;
        const EnbDataMenuEntry *entry;
        s32 icon_id;

        enb_data_menu_set_widget_range_pos(scene->panel_slots_B4, 0xA, 0x27, gEnbGp_State_41);
        enb_data_menu_set_widget_range_pos(scene->panel_slots_B4, 0x36, 0x3C, kEnbRoData_Table_705);
        for (i = 0; i < 3; i++) {
            EnbTitleWidget_SetPos(&scene->vmd_slots_5F8[i], (const void *)kEnbRoData_Table_711);
        }

        if (cur_tab == 1) {
            enb_data_menu_get_widget(scene->panel_slots_B4, 0x38)->pos_48 = *(const EnbVec3f *)(const void *)kEnbRoData_Table_705;
            enb_data_menu_get_widget(scene->panel_slots_B4, 0x3E)->pos_48 = *(const EnbVec3f *)(const void *)kEnbRoData_Table_705;
        } else {
            enb_data_menu_get_widget(scene->panel_slots_B4, 0x38)->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
            enb_data_menu_get_widget(scene->panel_slots_B4, 0x3E)->pos_48 = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
        }

        sel_idx_ptr = slot_fns[12](slot_ptr);
        entry = &scene->tab_lists_D60[cur_tab].entries_04[*sel_idx_ptr];
        EnbArchiveTexSlot_LoadImage(&scene->tex_bank_D18, cur_tab, entry->key_00, entry->kind_04);

        if (scene->unlock_cd_D5C > 0) {
            scene->unlock_cd_D5C--;
            icon_id = 0;
        } else {
            icon_id = (s32)(uptr)EnbSceneResourceDatabase_GetEntry((void *)scene->tex_bank_D18.bank_04, 0U);
        }

        widget = enb_data_menu_get_widget(scene->panel_slots_B4, 0x3B);
        widget->icon_id_74 = icon_id;
        widget = enb_data_menu_get_widget(scene->panel_slots_B4, 0x36);
        EnbMenuWidget_SetPtmf48Mode(widget, 2);
    }
}

/* 0x001F7CB0 */
void EnbMainMenuSlotList_Cleanup(void *menu_raw) {
    EnbDataMenuSceneView *menu = menu_raw;

    EnbDataMenuNode_Cleanup(&menu->tab_lists_D60[0].alloc_node_10, 0);
    EnbDataMenuNode_Cleanup(&menu->tab_lists_D60[1].alloc_node_10, 0);
    EnbDataMenuNode_Cleanup(&menu->tab_lists_D60[2].alloc_node_10, 0);
    EnbFmgTextBank_Construct(menu->text_bank_a_CB8);
    EnbFmgTextBank_Construct(menu->text_bank_b_CE8);
    EnbSceneResList_Cleanup(menu->panel_38);
    if (menu->vm_pushed_14 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        menu->vm_pushed_14 = 0U;
    }
    EnbFileBindHandle_Reset(menu->file_bind_18);
    EnbTextureBank_Clear((void *)menu->tex_bank_D18.bank_04);
    EnbSceneResHeader_ResetBuf(menu->layout_ED4);
}

/* 0x001F7D40 */
void EnbMenuSlotPair_SetBounds(void *pair_raw, void *items_ptr, s32 max_val) {
    EnbMenuSlotPairView *pair = pair_raw;

    pair->items_04 = items_ptr;
    pair->cur_08 = 0;
    pair->max_0C = max_val;
}

/* 0x001F7D50 */
void *EnbMenuSlotPair_GetAt(void *pair_raw, s32 index) {
    EnbMenuSlotPairView *pair = pair_raw;
    EnbDataMenuEntry *entries = pair->data_00;

    return entries + index;
}

/* 0x001F7D60 */
s32 EnbDataMenuNode_Cleanup(void *node_raw, s32 count) {
    return EnbDataMenuNode_AllocTag(node_raw, count, kEnbStr_TMemory_d_24, count);
}

/* 0x001F7D70 */
s32 EnbDataMenuNode_AllocTag(void *node_raw, s32 count, const char *fmt, ...) {
    EnbDataMenuAllocNode *node = node_raw;

    if (node->owned_08 != 0U) {
        EnbMemoryArena_Delete(node->entries_00);
        node->owned_08 = 0U;
    }
    node->entries_00 = NULL;
    node->count_04 = 0;

    if (count > 0) {
        char tag_buf[32];
        va_list ap;

        va_start(ap, fmt);
        CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1FU);
        *(char *)Crt_InternalHelper_091(tag_buf, 0x1F) = '\0';

        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 0x20, fmt, ap);
            *(char *)Crt_InternalHelper_091(tag_buf, 0x1F) = '\0';
        } else {
            *(char *)Crt_InternalHelper_091(tag_buf, 0) = '\0';
        }
        va_end(ap);

        node->entries_00 = EnbMemoryArena_OpNew((u32)(count * 8), tag_buf);
        node->count_04 = count;
        node->owned_08 = 1U;
    }
    return (node->entries_00 != NULL) ? 1 : 0;
}

/* 0x001F7EB0 */
void EnbDataMenuScene_Cleanup_Thunk(void *scene_raw) {
    EnbMainMenuSlotList_Cleanup(scene_raw);
}

/* 0x001F7EC0 */
void EnbDataMenuScene_Draw(void *scene_raw, void *render_ctx_raw) {
    EnbDataMenuSceneView *scene = scene_raw;
    EnbDataMenuSubStateView *sub = scene_raw;
    s32 cur_tab = scene->cur_tab_3F4;

    if (sub->sub_active_994 != 0) {
        scene->vmd_slots_5F8[cur_tab].active_flag_1C = -1;
    }

    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 1);
    EnbPrintSystem_SetFontSpacing(gEnbDebug_OverlayDrawSysPtr, 0.0f, 4.0f);
    EnbDebugQuad_DrawBox(scene->panel_38, render_ctx_raw, 1);
    EnbPrintSystem_SetFontSpacing(gEnbDebug_OverlayDrawSysPtr, 0.0f, 0.0f);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);

    if (sub->sub_active_994 != 0) {
        scene->vmd_slots_5F8[cur_tab].active_flag_1C = 0;
    }
}

/* 0x001F7F90 */
void EnbDataMenuScene_UpdateScrollBar(void *scene_raw) {
    EnbDataMenuSceneView *scene = scene_raw;
    const EnbDataMenuScrollSlot *slot = &scene->vmd_slots_5F8[scene->cur_tab_3F4];
    s32 page_rows = slot->page_size_AC + 1;
    s32 total_rows = slot->total_count_A0 + 1;
    s32 scroll_denom = total_rows - page_rows;
    f32 thumb_step;
    f32 height_ratio;
    EnbDataMenuWidgetView *widget;
    s16 track_h;
    s32 thumb_h;
    s32 rect_38[2];

    if (scroll_denom < 0) {
        scroll_denom = 0;
    }
    thumb_step = (f32)slot->cur_offset_B0 / (f32)scroll_denom;
    height_ratio = (f32)page_rows / (f32)total_rows;

    widget = enb_data_menu_get_widget(scene->panel_slots_B4, 0xD);
    track_h = widget->scroll_geom_08->track_h_1A;
    thumb_h = (s32)((f32)track_h * height_ratio);

    widget->clip_x_0C = widget->geom_04->width_20;
    widget->clip_y_10 = (s32)((f32)widget->geom_04->thumb_y_base_24 + ((f32)(track_h - thumb_h) * thumb_step));
    rect_38[0] = (s32)widget->scroll_geom_08->x_18;
    rect_38[1] = thumb_h;
    EnbMenuWidget_SetSize(widget, rect_38);
}
