/* Archive / Encyclopedia viewer scene (Character, Area, Word gallery and 3D preview). */

#include "menu/archive_viewer_scene.h"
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

/* External callees not yet declared in game_protos.h */
extern void EnbMenuBox_SetLabelPtr(void *box_raw, const void *label_ptr);
extern void *EnbMenuBox_SetName15(void *box_raw, const char *name);
extern void EnbMenuBox_NoOp(void *box_raw);
extern void EnbMenuBox_ResetRectBounds(void *box_raw);
extern void *EnbMenuBox_Construct(void *box_raw);
extern void *EnbMenuNavCtrl_Construct(void *ctrl_raw);
extern void *EnbDataMenuScene_Destroy(void *self_raw, s16 delete_flag);
extern void *EnbMenuVmdSlot_Destroy(void *self_raw, s16 delete_flag);
extern void *EnbMenuIconSlot_Destroy(void *self_raw, s16 delete_flag);
extern void EnbDataMenuScene_PopulateTab(void *scene_raw, s32 tab_idx);
extern void EnbDataMenuScene_UpdateTabSlots(void *scene_raw, s32 mode);
extern void EnbMenuSlotPair_SetBounds(void *pair_raw, void *items_ptr, s32 max_val);
extern void *EnbMenuSlotPair_GetAt(void *pair_raw, s32 index);
extern s32 EnbDataMenuNode_Cleanup(void *node_raw, s32 count);
extern void EnbDataMenuScene_Draw(void *scene_raw, void *render_ctx_raw);
extern void EnbDataMenuScene_UpdateScrollBar(void *scene_raw);
extern void EnbTitleViewport_AttachEntry(void *vp_raw, s32 slot_idx, void *entry_raw);
extern void EnbSceneResHeader_ResetBuf(void *buf_raw);
extern s32 EnbSceneResList_LoadPackedBuf(void *buf_raw, const char *path);
extern void EnbMenuTween_Init(void *tween_raw);
extern void EnbMenu_PreviewModel_Draw(void *preview_raw, void *viewport_raw);
extern void EnbMenu_PreviewModel_InitDebug(void *preview_raw, void *debug_folder);

/* Cluster-local C3 sibling callees declared before their source files are merged */
extern void EnbListSlot_InitCellState(void *slot_raw, s32 col, s32 row, s32 count);
extern void EnbListBox_OnMove(void *box_raw);
extern void EnbListBox_OnSelect(void *box_raw);
extern void EnbScrollNode_InitVtable(void *node_raw);
extern void EnbDebugOverlay_BuildFrameList(void *viewport_raw);

typedef void (*EnbArchiveVoidCb)(void *self_raw);
typedef s32 (*EnbArchiveBoolCb)(void *self_raw);
typedef void (*EnbArchiveUpdateCb)(void *self_raw, void *pad_input, s32 inactive_flag, f32 dt);
typedef const void *(*EnbArchivePtrQueryCb)(void *self_raw);
typedef void (*EnbArchiveRectQueryCb)(void *self_raw, void *out_rect_raw);

static const char *enb_archive_read_ro_str_ptr(const char *str_word_bytes) {
    const void *raw = str_word_bytes;
    const u32 *word_ptr = raw;

    return (const char *)(uptr)(*word_ptr);
}

static EnbArchiveWidgetView *enb_archive_get_widget_or_fallback(void *widget_array_raw, s32 idx) {
    void *slot_raw = EnbPtrArray_IndexU32(widget_array_raw, idx);
    void **slot_ptr = slot_raw;

    if (*slot_ptr != NULL) {
        return *slot_ptr;
    }
    return (EnbArchiveWidgetView *)gEnbBss_Buffer_451;
}

static const void *enb_archive_lookup_fmg(const EnbResourceDirectory *dir, s32 count, s32 key) {
    const void *entry_out = NULL;

    if (count <= 0) {
        return NULL;
    }
    EnbResourceDirectory_Lookup(&entry_out, dir, key);
    return entry_out;
}

static const void *enb_archive_get_tab_text(EnbArchiveSceneView *scene, s32 tab, s32 item_id, s32 arg) {
    if (tab == 0) {
        if (arg == 1 || (item_id == 0x12 && arg == 2)) {
            return kEnbStr_Text_27;
        }
        return enb_archive_lookup_fmg(scene->char_fmg_dir_CBC, scene->char_fmg_count_CC0, item_id * 100);
    }
    if (tab == 1) {
        const EnbArchiveDataLoaderView *loader = (const void *)gEnbScene_ActiveDataLoader;
        return enb_archive_lookup_fmg(loader->fmg_dir_9DC, loader->fmg_count_9E0, item_id);
    }
    if (tab == 2) {
        return enb_archive_lookup_fmg(scene->word_fmg_dir_CEC, scene->word_fmg_count_CF0, item_id * 100);
    }
    return NULL;
}

static const void *enb_archive_get_tab_desc(EnbArchiveSceneView *scene, s32 tab, s32 item_id, s32 arg) {
    if (arg == 0) {
        return NULL;
    }
    if (tab == 0) {
        return enb_archive_lookup_fmg(scene->char_fmg_dir_CBC, scene->char_fmg_count_CC0, item_id * 100 + arg);
    }
    if (tab == 1) {
        const EnbArchiveDataLoaderView *loader = (const void *)gEnbScene_ActiveDataLoader;
        return enb_archive_lookup_fmg(loader->fmg_dir_9DC, loader->fmg_count_9E0, item_id * 10 + arg - 1);
    }
    if (tab == 2) {
        return enb_archive_lookup_fmg(scene->word_fmg_dir_CEC, scene->word_fmg_count_CF0, item_id * 100 + arg);
    }
    return NULL;
}

static void enb_archive_update_tex_desc_widget(EnbArchiveSceneView *scene) {
    const void *tex_desc = NULL;
    EnbArchiveWidgetView *widget3b;

    if (scene->tex_slot_D18.page_count > 0) {
        scene->tex_slot_D18.page_count--;
    } else {
        tex_desc = EnbSceneResourceDatabase_GetEntry((EnbSceneResourceDatabase *)&scene->tex_slot_D18.tex_bank, 0U);
    }
    widget3b = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x3B);
    widget3b->tex_desc_74 = tex_desc;
}

static void enb_archive_reset_vram_for_bank(EnbTextureBank *bank) {
    s32 size = EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
    s32 csize = EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U);
    s32 tsize;
    s32 psize;
    s32 total;
    s32 tbp;

    size += csize * 2;
    tsize = EnbGsTex_CalcImageBytes(0x400, 0x400, 0x14);
    size += tsize;
    psize = EnbGsTex_CalcClutBytes(0x14, 0);
    total = size + psize;
    if (total < 0) {
        total += 0xFF;
    }
    tbp = total >> 8;
    EnbTextureVramAlloc_FillTbpWords(bank->vram_tbp_words, tbp);
    EnbTextureBank_ResetAndAlloc(bank, 1);
}

static void enb_archive_init_scissor_slot(
    EnbArchiveScissorSlot *slot, const char *name_str, const u32 *pos_table) {
    const void *pos_raw = pos_table;
    const EnbVec3f *pos_vec = pos_raw;

    EnbMenuBox_Construct(slot);
    slot->vtable = gEnbData_Table_366;
    EnbRect4i_Construct((EnbRect4i *)&slot->tail_pad[0x2C]);
    EnbMenuBox_ResetRectBounds(slot);
    EnbMenuBox_NoOp(slot);
    slot->pos_48 = *pos_vec;
    EnbMenuBox_SetName15(slot, name_str);
    EnbMenuBox_SetLabelPtr(slot, kEnbRoData_Table_2303);
}

static void enb_archive_copy_padded_name(char *dst, s32 max_len, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, max_len);
        *(char *)Crt_InternalHelper_091(dst, max_len) = '\0';
    } else {
        *(char *)Crt_InternalHelper_091(dst, 0) = '\0';
    }
}

static void enb_archive_copy_path_buf(char *dst, s32 max_len, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, max_len);
        *EnbStr_Advance128(dst, max_len) = '\0';
    } else {
        *EnbStr_Advance128(dst, 0) = '\0';
    }
}

/* 0x001F80D0 */
void EnbArchiveScene_OnFrame(void *scene_raw) {
    EnbArchiveSceneView *scene = scene_raw;

    EnbDataMenuScene_UpdateScrollBar(scene_raw);
    if (scene->panel_mode_994 == 1) {
        EnbArchiveListBoxSlot *tab_slot = &scene->tabs[scene->panel_38.active_tab];
        const void *const *vt = tab_slot->vtable;
        EnbArchiveBoolCb is_ready = (EnbArchiveBoolCb)vt[6];

        if (is_ready(tab_slot) != 0) {
            scene->panel_mode_994 = 2;
            EnbMenuFade_Start(scene->fade_3FC, &scene->panel_38, (1U << 31));
            EnbTitlePanel_SetSlotsActive(&scene->panel_38, 1U);
        }
    }
}

/* 0x001F8150 */
void EnbArchiveScene_UpdateSelection(void *scene_raw, void *list_slot_raw, s32 use_current_only) {
    EnbArchiveSceneView *scene = scene_raw;
    EnbArchiveListBoxSlot *list_slot = list_slot_raw;
    s32 tab = scene->panel_38.active_tab;
    s32 widget_idx = list_slot->slot_idx_90;
    EnbArchiveWidgetView *widget = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, widget_idx);
    s32 val_94 = list_slot->value_94;
    s32 val_98 = list_slot->value_98;
    const void *const *slot_vt = list_slot->vtable;
    EnbArchivePtrQueryCb get_range = (EnbArchivePtrQueryCb)slot_vt[12];
    const EnbArchiveRangeState *range = get_range(list_slot);
    s32 entry_idx;
    const EnbArchiveIdPair *pair;
    s32 item_id;
    s32 item_arg;
    const void *desc_ptr;
    const EnbArchiveDataLoaderView *loader = (const void *)gEnbScene_ActiveDataLoader;
    s32 cur_idx;
    const void *title_ptr;
    EnbArchiveWidgetView *widget3e;

    if (use_current_only != 0) {
        entry_idx = range->cur_offset - 1;
    } else {
        entry_idx = range->cur_offset + range->base_idx + 1;
    }
    pair = &scene->cat_lists[tab].items[entry_idx];
    item_id = pair->entry_id;
    item_arg = pair->entry_arg;
    widget->text_id_0C = val_94;
    widget->text_arg_10 = val_98;

    desc_ptr = enb_archive_get_tab_text(scene, tab, item_id, item_arg);
    widget->data_ptr_70 = desc_ptr;
    if (scene->panel_mode_994 == 0) {
        const void *pos_raw = kEnbRoData_Table_705;
        const EnbVec3f *pos_vec = pos_raw;
        widget->pos_48 = *pos_vec;
    }
    if (use_current_only != 0) {
        EnbListBox_OnSelect(list_slot);
    } else {
        EnbListBox_OnMove(list_slot);
    }

    cur_idx = scene->tabs[tab].cur_idx_9C;
    title_ptr = enb_archive_lookup_fmg(loader->fmg_dir_9DC, loader->fmg_count_9E0, cur_idx * 10);
    widget3e = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x3E);
    widget3e->data_ptr_70 = title_ptr;
}

/* 0x001F8460 */
void EnbArchiveScene_Update(void *scene_raw, void *pad_input, f32 dt) {
    EnbArchiveSceneView *scene = scene_raw;
    s32 tab;
    u32 pressed_masked;
    EnbArchiveListBoxSlot *tab_slot;
    const void *const *cursor_vt;
    const void *const *tab_vt;
    EnbArchiveUpdateCb cursor_update;
    EnbArchiveUpdateCb tab_update;

    if (EnbMenuFade_StepTimer(scene->fade_3FC, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(&scene->panel_38, gEnbGp_State_111, dt);
        return;
    }

    if (scene->state_544 == 2) {
        EnbGhostCamSub_SendCmd(scene_raw, 0);
    }

    EnbDebugInput_PollPad(&scene->pad_548, pad_input, dt);
    tab = scene->panel_38.active_tab;
    pressed_masked = scene->pad_548.pressed_buttons & scene->pad_548.active_mask;

    if (scene->panel_mode_994 == 2) {
        const EnbArchiveIdPair *pair = &scene->cat_lists[tab].items[scene->tabs[tab].cur_idx_9C];
        EnbArchiveTexSlot_LoadImage(&scene->tex_slot_D18, tab, pair->entry_id, pair->entry_arg);
        enb_archive_update_tex_desc_widget(scene);
        scene->panel_mode_994 = 1;
        EnbMenuFade_Start(scene->fade_3FC, &scene->panel_38, (1U << 31) | 1U);
        EnbTitlePanel_SetSlotsActive(&scene->panel_38, 1U);
    } else if (scene->panel_mode_994 == 1) {
        if ((pressed_masked & 0x2000U) != 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
            EnbDataMenuScene_UpdateTabSlots(scene_raw, 0);
            EnbDataMenuScene_PopulateTab(scene_raw, tab);
            return;
        }
        if ((pressed_masked & 0x4000U) != 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x0F, 1.0f);
            {
                const EnbArchiveIdPair *pair = &scene->cat_lists[tab].items[scene->tabs[tab].cur_idx_9C];
                s32 item_id = pair->entry_id;
                s32 item_arg = pair->entry_arg;
                EnbArchiveWidgetView *w39 = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x39);
                EnbArchiveWidgetView *w36 = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x36);
                EnbArchiveWidgetView *w3e = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x3E);
                const void *title_ptr;

                w39->data_ptr_70 = enb_archive_get_tab_text(scene, tab, item_id, item_arg);
                w36->data_ptr_70 = enb_archive_get_tab_desc(scene, tab, item_id, item_arg);
                enb_archive_update_tex_desc_widget(scene);

                if (tab == 1) {
                    const EnbArchiveDataLoaderView *loader = (const void *)gEnbScene_ActiveDataLoader;
                    title_ptr = enb_archive_lookup_fmg(loader->fmg_dir_9DC, loader->fmg_count_9E0, item_id * 10);
                } else {
                    title_ptr = kEnbRoData_Table_2320;
                }
                w3e->data_ptr_70 = title_ptr;
            }
            EnbDataMenuScene_UpdateTabSlots(scene_raw, 2);
        }
    } else if (scene->panel_mode_994 == 0) {
        if ((pressed_masked & 0x2000U) != 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
            EnbMenuFade_Start(scene->fade_3FC, &scene->panel_38, 2U);
            EnbTitlePanel_SetSlotsActive(&scene->panel_38, 0U);
            return;
        }
        if ((pressed_masked & 0x4000U) != 0U) {
            s32 *count_slot;
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x0F, 1.0f);
            count_slot = EnbArchiveCounts_GetSlotPtr(scene->tab_counts_DB4, tab);
            if (*count_slot > 0) {
                EnbDataMenuScene_UpdateTabSlots(scene_raw, 1);
            }
            return;
        }
    }

    tab_slot = &scene->tabs[tab];
    cursor_vt = scene->main_cursor_588.vtable;
    cursor_update = (EnbArchiveUpdateCb)cursor_vt[3];
    cursor_update(&scene->main_cursor_588, pad_input, (tab_slot->active_24 == 0), dt);

    if (scene->main_cursor_588.pending_flag_14 != 0U) {
        EnbDataMenuScene_PopulateTab(scene_raw, scene->main_cursor_588.target_tab_08);
        scene->main_cursor_588.pending_flag_14 = 0U;
        return;
    }

    tab_vt = tab_slot->vtable;
    tab_update = (EnbArchiveUpdateCb)tab_vt[3];
    tab_update(tab_slot, pad_input, (tab_slot->active_24 == 0), dt);
}

/* 0x001F8C00 */
void EnbArchiveScene_LoadResources(void *scene_raw) {
    EnbArchiveSceneView *scene = scene_raw;
    u32 scope_token = 0U;
    char path_a[256];
    char path_b[256];
    char path_c[256];
    char path_d[256];
    char path_e[256];
    char path_f[256];
    const char *loaded_path;
    EnbArchiveWidgetView *w0d;
    const EnbArchiveWorldView *world;
    void *doc_core;
    s32 i;
    s32 widget_idx;
    EnbArchiveWidgetView *w33;
    EnbArchiveWidgetView *w32;
    EnbArchiveWidgetView *w3c;
    const EnbVec3f *default_pos = (const void *)gEnbGp_State_41;
    EnbArchiveRect4f scissor_bounds;
    const void *const *box_vt;
    EnbArchiveRectQueryCb get_bounds;

    EnbMemTracker_TagPtr(&scope_token, (const char *)kEnbRoData_Table_2321);

    loaded_path = EnbPathStatic_Format(path_a, 2, enb_archive_read_ro_str_ptr(kEnbStr_x));
    EnbFileBindHandle_LoadFromFs(scene->file_handle_18, loaded_path);

    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->vm_flag_2C);
    scene->vm_active_flag_14 = 1U;

    loaded_path = EnbPathStatic_Format(path_b, 1, enb_archive_read_ro_str_ptr(kEnbStr_Text_5));
    EnbSceneResList_LoadFromPath(&scene->panel_38, loaded_path, 0);

    loaded_path = EnbPathStatic_Format(path_c, 1, enb_archive_read_ro_str_ptr(kEnbStr_Text_6));
    EnbDrawViewport_ProjInit(scene->fade_3FC);
    EnbMenuLayout_LoadIni(scene->fade_3FC, loaded_path);

    loaded_path = EnbPathStatic_Format(path_d, 1, kEnbStr_menu_data_Character_fmg);
    EnbFmgTextBank_Load(&scene->char_fmg_sub_CB8, loaded_path, (void *)1);

    loaded_path = EnbPathStatic_Format(path_e, 1, kEnbStr_menu_data_OtherWord_fmg);
    EnbFmgTextBank_Load(&scene->word_fmg_sub_CE8, loaded_path, (void *)1);

    loaded_path = EnbPathStatic_Format(path_f, 1, kEnbStr_menu_data_data_parm);
    EnbSceneResList_LoadPackedBuf(scene->param_file_ED4, loaded_path);

    if (scene->vm_active_flag_14 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_active_flag_14 = 0U;
    }

    enb_archive_reset_vram_for_bank(&scene->tex_slot_D18.tex_bank);

    w0d = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x0D);
    scene->screen_w_DC0 = w0d->text_id_0C;
    scene->screen_h_DC4 = w0d->text_arg_10;

    world = (const void *)gEnbWorld_ActiveInstance;
    doc_core = &world->doc_22F0->doc_core_04;

    scene->tab_counts_DB4[0] = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x72000000U, 0);
    scene->tab_counts_DB4[1] = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x73000000U, 0);
    scene->tab_counts_DB4[2] = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x75000000U, 0);

    for (i = 0; i < ENB_ARCHIVE_TAB_COUNT; i++) {
        s32 cnt = *(s32 *)EnbArchiveCounts_GetSlotPtr(scene->tab_counts_DB4, i);
        EnbDataMenuNode_Cleanup(&scene->cat_lists[i].items, cnt);
        if (cnt > 0) {
            void *slot_ptr = EnbMenuSlotPair_GetAt(&scene->cat_lists[i].items, 0);
            EnbMenuSlotPair_SetBounds(&scene->cat_lists[i], slot_ptr, cnt);
        }
    }

    for (i = 0; i < *(s32 *)EnbArchiveCounts_GetSlotPtr(scene->tab_counts_DB4, 0); i++) {
        s32 idx_key = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x72000000U | (u32)((i + 1) & 0xFFFF), 0);
        s32 sub_flag = EnbDocCore_GetKeyValueFlagAlt(
            doc_core, ((u32)(idx_key & 0xFFFF) << 16) | 5U, 0);
        s32 dst_i = scene->cat_lists[0].count;
        scene->cat_lists[0].items[dst_i].entry_id = idx_key - 0xC8;
        scene->cat_lists[0].items[dst_i].entry_arg = sub_flag;
        scene->cat_lists[0].count = dst_i + 1;
    }

    for (i = 0; i < *(s32 *)EnbArchiveCounts_GetSlotPtr(scene->tab_counts_DB4, 1); i++) {
        s32 idx_key = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x73000000U | (u32)((i + 1) & 0xFFFF), 0);
        s32 sub_flag = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x71000000U | (u32)(idx_key & 0xFFFF), 0);
        if (sub_flag >= 2) {
            s32 dst_i = scene->cat_lists[1].count;
            scene->cat_lists[1].items[dst_i].entry_id = idx_key;
            scene->cat_lists[1].items[dst_i].entry_arg = sub_flag - 1;
            scene->cat_lists[1].count = dst_i + 1;
        }
    }

    for (i = 0; i < *(s32 *)EnbArchiveCounts_GetSlotPtr(scene->tab_counts_DB4, 2); i++) {
        s32 idx_key = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x75000000U | (u32)((i + 1) & 0xFFFF), 0);
        s32 raw_flag = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x74000000U | (u32)(idx_key & 0xFFFF), 0);
        s32 mapped_flag = raw_flag;
        s32 dst_i = scene->cat_lists[2].count;

        if (raw_flag == 2) {
            mapped_flag = 0;
        } else if (raw_flag == 3) {
            mapped_flag = 2;
        }
        scene->cat_lists[2].items[dst_i].entry_id = idx_key;
        scene->cat_lists[2].items[dst_i].entry_arg = mapped_flag;
        scene->cat_lists[2].count = dst_i + 1;
    }

    {
        const void *tab_pos_raw = kEnbRoData_Table_708;
        const EnbVec3f *tab_pos = tab_pos_raw;
        EnbTitleWidget_BindStorage(&scene->main_cursor_588, scene->main_cursor_588.storage_50);
        EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&scene->main_cursor_588, 0x29U, 3);
        EnbTitleWidget_SetPos(&scene->main_cursor_588, tab_pos);
        scene->main_cursor_588.step_val_1C = 0;
    }

    for (i = 0; i < ENB_ARCHIVE_TAB_COUNT; i++) {
        EnbArchiveListBoxSlot *box = &scene->tabs[i];
        const void *box_pos_raw = kEnbRoData_Table_709;
        const EnbVec3f *box_pos = box_pos_raw;

        EnbTitleWidget_BindStorage(box, box->storage_50);
        EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)box, 0x1EU, 8);
        EnbTitleWidget_SetPos(box, box_pos);
        box->owner_38 = (scene_raw != NULL) ? &scene->sub_vtable_10 : NULL;
        box->cell_68 = 0x2D;
        box->cell_6C = 0x71;
        box->cell_70 = 0x212;
        box->cell_74 = 0x1C;
        box->cell_78 = 0;
        box->cell_7C = 0;
        box->cell_80 = 0x212;
        box->cell_84 = 0x1C;
        box->scroll_rate_124 = 0.03f;
        EnbListSlot_InitCellState(box, 8, 2, scene->cat_lists[i].count);
    }

    EnbTitlePanel_BindChild(&scene->panel_38, 3, &scene->main_cursor_588);
    for (i = 0; i < ENB_ARCHIVE_TAB_COUNT; i++) {
        EnbArchiveListBoxSlot *box = &scene->tabs[i];
        EnbTitlePanel_BindChild(&scene->panel_38, i, box);
        if (*(s32 *)EnbArchiveCounts_GetSlotPtr(scene->tab_counts_DB4, i) > 0) {
            const void *const *vt = box->vtable;
            EnbArchiveUpdateCb init_sel = (EnbArchiveUpdateCb)vt[7];
            init_sel(box, NULL, 0, 0.0f);
        }
    }

    {
        const void *const *main_vt = scene->main_cursor_588.vtable;
        EnbArchiveVoidCb main_refresh = (EnbArchiveVoidCb)main_vt[7];
        main_refresh(&scene->main_cursor_588);
    }
    EnbTitlePanel_SetMode(&scene->panel_38, 0);

    w33 = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x33);
    w33->pos_48 = *default_pos;
    scene->widget_32_ptr_9BC = w33;
    scene->char_fmg_name_CC4[0] = 0;

    w33 = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x33);
    w33->pos_48 = *default_pos;
    w32 = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x32);
    w32->pos_48 = *default_pos;

    w32 = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x32);
    w32->pos_48 = *default_pos;
    scene->widget_32_ptr_9BC = w32;
    EnbTitleSaveSlot_InitList(scene->save_slot_list_9C4);

    EnbTitlePanel_RegisterWidget(&scene->panel_38, 0, scene->tab_preview_998);
    EnbTitlePanel_RegisterWidget(&scene->panel_38, 1, scene->tab_preview_9AC);
    scene->tabs[0].slot_idx_90 = 1;
    w3c = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, 0x3C);
    scene->text_color_DD0 = (s32)(uptr)w3c->data_ptr_70;
    EnbDataMenuScene_PopulateTab(scene_raw, 0);

    box_vt = scene->tabs[0].vtable;
    get_bounds = (EnbArchiveRectQueryCb)box_vt[11];
    get_bounds(&scene->tabs[0], &scissor_bounds);
    *(f32 *)&scene->pad_BAC[0] = scissor_bounds.x0;
    *(f32 *)&scene->pad_BAC[1] = scissor_bounds.y0;
    *(f32 *)&scene->pad_BAC[2] = scissor_bounds.x1;
    *(f32 *)&scene->pad_BAC[3] = scissor_bounds.y1;
    *(s32 *)&scene->scissor_start_AC4.mid_pad[0] = 0x6A4;
    *(s32 *)&scene->scissor_end_BBC.mid_pad[0] = 0x76C;

    EnbTitleViewport_AttachEntry(&scene->panel_38, 0x34, &scene->scissor_start_AC4);
    EnbTitleViewport_AttachEntry(&scene->panel_38, 0x35, &scene->scissor_end_BBC);

    for (widget_idx = 0x1E; widget_idx < 0x27; widget_idx++) {
        EnbArchiveWidgetView *w_slot = enb_archive_get_widget_or_fallback(scene->panel_38.widget_array, widget_idx);
        EnbArchiveWidgetView *sub_w = w_slot->sub_04;
        sub_w->child_priority_1C = 0x708;
    }

    EnbMenuFade_Start(scene->fade_3FC, &scene->panel_38, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->panel_38, 1U);
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x001F9530 */
void EnbArchiveListBox_GetItemRect(const void *box_raw, void *out_rect_raw) {
    const EnbArchiveListBoxGeom *box = box_raw;
    EnbArchiveRect4i *out_rect = out_rect_raw;

    if (box->vertical_mode != 0U) {
        out_rect->x0 = box->origin_x;
        out_rect->y0 = box->origin_y;
        out_rect->x1 = box->origin_x + box->cell_w * box->item_index + box->step_x * (box->item_index - 1);
        out_rect->y1 = box->origin_y + box->cell_h;
    } else {
        out_rect->x0 = box->origin_x;
        out_rect->y0 = box->origin_y;
        out_rect->x1 = box->origin_x + box->cell_w;
        out_rect->y1 = box->origin_y + box->cell_h * box->item_index + box->step_y * (box->item_index - 1);
    }
}

/* 0x001F95E0 */
void *EnbArchiveScene_Construct(void *scene_raw) {
    EnbArchiveSceneView *scene = scene_raw;
    u8 *base_bytes = scene_raw;
    u8 *panel_bytes;

    EnbRenderChainBinding_Init(scene_raw, 0x6019U);
    scene->sub_vtable_10 = gEnbData_Table_426;
    scene->vtable = gEnbData_Table_415;
    scene->sub_vtable_04 = gEnbData_Table_416;
    scene->sub_vtable_10 = gEnbData_Table_417;

    EnbFileMgrHandle_Init(scene->file_handle_18);
    {
        const void **fh_vt = (const void **)scene->file_handle_18;
        *fh_vt = kEnbSceneLinkCursor_Vtable;
    }
    scene->vm_active_flag_14 = 0U;
    scene->vm_flag_2C = 0U;

    panel_bytes = (u8 *)&scene->panel_38;
    EnbGhostWorldRegionNode_Construct(&scene->panel_38);
    {
        EnbArchivePanelCtrlView *panel_ctrl = (void *)panel_bytes;
        panel_ctrl->vtable = gEnbData_Table_147;
    }
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)(void *)(panel_bytes + 0x70));
    EnbInlineByteStream_Init((EnbInlineByteStream *)(void *)(panel_bytes + 0x2AC));
    EnbGhostRegionTable7c_Construct(panel_bytes + 0x3C4);
    EnbGhostCamAuxRect_Init(panel_bytes + 0x510);
    EnbDrawViewport_Construct(&scene->panel_38);

    scene->state_544 = 0;
    *(const void **)&scene->pad_548 = kEnbPadDefaultSprite_Vtable;
    EnbSpriteDrawConfig_Init((EnbSpriteDrawConfig *)&scene->pad_548);
    EnbDebugRect_Reset(&scene->pad_548);

    EnbArchiveListBase_Construct(&scene->main_cursor_588);
    scene->main_cursor_588.pending_flag_14 = 0U;
    scene->main_cursor_588.cursor_18 = 0;
    scene->main_cursor_588.step_val_1C = 0;

    CRT____construct_array(scene->tabs, EnbArchiveListBox_Construct, EnbMenuVmdSlot_Destroy, 0x134, 3);
    scene->panel_mode_994 = 0;
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)scene->tab_preview_998, -1);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)scene->tab_preview_9AC, -1);
    scene->widget_32_ptr_9BC = NULL;

    {
        EnbArchiveSaveSlotListView *save_list = (void *)scene->save_slot_list_9C4;
        save_list->vtable = gEnbData_Table_381;
        save_list->sub_vtable_18 = gEnbData_Table_481;
        CRT____construct_array(save_list->entries_20, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);
    }

    enb_archive_init_scissor_slot(&scene->scissor_start_AC4, kEnbStr_Scissor_Start, kEnbRoData_Table_706);
    enb_archive_init_scissor_slot(&scene->scissor_end_BBC, kEnbStr_Scissor_End, kEnbRoData_Table_707);

    scene->char_fmg_vtable_CB4 = gEnbData_Table_413;
    scene->char_fmg_sub_CB8 = kEnbSceneLinkCursor_Vtable;
    scene->char_fmg_dir_CBC = NULL;
    scene->char_fmg_count_CC0 = 0;
    scene->char_fmg_name_CC4[0] = '\0';
    enb_archive_copy_padded_name((char *)(base_bytes + 0xCC8), 0x1F, kEnbStr_Empty);

    scene->word_fmg_sub_CE8 = kEnbSceneLinkCursor_Vtable;
    scene->word_fmg_dir_CEC = NULL;
    scene->word_fmg_count_CF0 = 0;
    base_bytes[0xCF4] = 0;
    enb_archive_copy_padded_name((char *)(base_bytes + 0xCF8), 0x1F, kEnbStr_Empty);

    scene->tex_slot_D18.vtable = gEnbData_Table_414;
    EnbTextureBank_Clear(&scene->tex_slot_D18.tex_bank);
    scene->tex_slot_D18.page_count = 0;

    CRT____construct_array(scene->cat_lists, EnbArchiveSlotCursor_Construct, EnbMenuIconSlot_Destroy, 0x1C, 3);
    enb_archive_copy_path_buf(scene->path_buf_a_DD4, 0x7F, kEnbStr_EmptyName128);
    enb_archive_copy_path_buf(scene->path_buf_b_E54, 0x7F, kEnbStr_EmptyName128);

    {
        EnbArchiveParamFileView *param = (void *)scene->param_file_ED4;
        param->vtable = kEnbSceneLinkCursor_Vtable;
        param->buf_data = 0U;
        param->buf_size = 0U;
        param->active_0C = 0U;
        param->data_ptr = 0U;
        param->entry_count = 0U;
    }

    return scene;
}

/* 0x001F9A50 */
void *EnbArchiveFileHandle_Destroy(void *handle_raw, s16 delete_flag) {
    const void **vt_ptr = handle_raw;

    if (handle_raw != NULL) {
        EnbSceneResHeader_ResetBuf(handle_raw);
        if (handle_raw != NULL) {
            *vt_ptr = kEnbSceneLinkCursor_Vtable;
            EnbOwnedMemBuf_Clear(handle_raw);
        }
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(handle_raw);
        }
    }
    return handle_raw;
}

/* 0x001F9AC0 */
void *EnbArchiveSlotCursor_Construct(void *cursor_raw) {
    u32 *words = cursor_raw;
    u8 *bytes = cursor_raw;

    words[0] = (u32)(uptr)gEnbData_Table_412;
    words[1] = 0U;
    words[2] = 0U;
    words[3] = 0U;
    words[4] = 0U;
    words[5] = 0U;
    bytes[0x18] = 0U;
    return cursor_raw;
}

/* 0x001F9B00 */
void *EnbArchiveListBox_Construct(void *box_raw) {
    EnbArchiveListBoxExtraView *box = box_raw;

    EnbArchiveListBase_Construct(box_raw);
    box->vtable = gEnbData_Table_364;
    EnbGsIdentityPtr_PassThrough(box->slot_70);
    EnbGsIdentityPtr_PassThrough(box->slot_78);
    EnbGsIdentityPtr_PassThrough(box->slot_80);
    EnbGsIdentityPtr_PassThrough(box->slot_88);
    EnbGsIdentityPtr_PassThrough(box->slot_94);
    EnbMenuNavCtrl_Construct(box->grid_9C);
    EnbArchiveColorQuad_Construct(box->quad_D0);
    EnbScrollNode_InitVtable(box_raw);
    box->vtable = gEnbData_Table_428;
    box->mode_12C = 0;
    return box_raw;
}

/* 0x001F9B90 */
void *EnbArchiveColorQuad_Construct(void *quad_raw) {
    const void **vt = quad_raw;

    *vt = &kEnbMiBase_Vtable;
    *vt = kEnbGhostRegionNode_Vtable;
    EnbMenuTween_Init(quad_raw);
    return quad_raw;
}

/* 0x001F9BD0 */
void *EnbArchiveListBase_Construct(void *base_raw) {
    EnbArchiveListBaseView *base = base_raw;

    base->vtable = &kEnbMiBase_Vtable;
    base->vtable = kEnbStaySceneSlot_Vtable;
    base->range_ptr = 0U;
    base->vtable = gEnbData_Table_429;
    base->cur_idx = 0U;
    base->max_idx = 0U;
    base->prev_idx = 0U;
    base->dirty = 0U;
    base->clamp_fn_18 = (u32)(uptr)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(base_raw);
    return base_raw;
}

/* 0x001F9C40 */
void EnbArchiveTexSlot_LoadImage(void *tex_slot_raw, s32 category, s32 entry_id, s32 sub_id) {
    EnbArchiveTexSlot *slot = tex_slot_raw;
    char fmt_buf[256];
    char path_buf[256];
    const char *full_path;

    enb_archive_copy_path_buf(fmt_buf, 0x7F, kEnbStr_EmptyName128);
    if (slot->tex_bank.entries != NULL && slot->tex_bank.entry_count > 0) {
        EnbTextureBank_Clear(&slot->tex_bank);
        enb_archive_reset_vram_for_bank(&slot->tex_bank);
        slot->page_count = 0;
    }

    if (category == 0) {
        Sce_InternalHelper_960(fmt_buf, kEnbStr_menu_charaimage_c_02d_02, entry_id, sub_id);
    } else if (category == 1) {
        const EnbArchiveWorldView *world = (const void *)gEnbWorld_ActiveInstance;
        void *doc_core = &world->doc_22F0->doc_core_04;
        s32 flag = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x75300000U | (u32)(entry_id & 0xFFFF), 0);
        s32 locked = (flag == 0) ? 1 : 0;
        s32 hi = entry_id / 100;
        s32 lo = entry_id % 100;
        Sce_InternalHelper_960(fmt_buf, kEnbStr_menu_areaimage_m_03d_02d, hi, lo, locked);
    } else if (category == 2) {
        Sce_InternalHelper_960(fmt_buf, kEnbStr_menu_wordimage_w_02d_tm2, entry_id, sub_id);
    }

    full_path = EnbPathStatic_Format(path_buf, 1, fmt_buf);
    EnbTextureBank_RegisterFile(&slot->tex_bank, full_path);
}

/* 0x001F9E50 */
const void *EnbArchiveScene_GetDebugName(void *scene_raw) {
    (void)scene_raw;
    return kEnbRoData_Table_2318;
}

/* 0x001F9E60 */
void *EnbArchiveCounts_GetSlotPtr(void *counts_raw, s32 index) {
    s32 *arr = counts_raw;

    return &arr[index];
}

/* 0x001F9E70 */
void EnbArchiveScene_SubDrawPreviewThunk(void *sub_raw, void *render_ctx) {
    EnbDataMenuScene_Draw((u8 *)sub_raw - 4, render_ctx);
}

/* 0x001F9E80 */
void *EnbArchiveScene_SubDestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbDataMenuScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x001F9E90 */
void EnbArchiveScene_SubOnFrameThunk(void *sub_raw) {
    EnbArchiveScene_OnFrame((u8 *)sub_raw - 0x10);
}

/* 0x001F9EA0 */
void EnbArchiveScene_SubUpdateSelectionThunk(void *sub_raw, void *slot_raw, s32 use_current_only) {
    EnbArchiveScene_UpdateSelection((u8 *)sub_raw - 0x10, slot_raw, use_current_only);
}

/* 0x001F9EB0 */
void EnbArchivePreview_EnqueueRender(void *node_raw) {
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (u8 *)node_raw + 4);
}

/* 0x001F9ED0 */
void EnbArchivePreview_DrawScene(void *node_raw, void *viewport_raw) {
    EnbArchivePreviewNode *node = node_raw;
    EnbArchiveViewportView *vp = viewport_raw;
    EnbMat44 inv_mat;
    EnbMat44 work_mat;
    EnbMat44 basis_copy;
    EnbMat44 rot_mat;
    u8 draw_cam[0xA0];
    f32 dist;
    f32 off_y;
    f32 off_z;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;

    if (gEnbBss_Buffer_442 == 0) {
        u32 scope_token = 0U;
        void *dbg_folder;
        EnbMemTracker_TagPtr(&scope_token, (const char *)kEnbRoData_Table_2324);
        dbg_folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, (const char *)kEnbRoData_Table_2324);
        EnbMenu_PreviewModel_InitDebug(node_raw, dbg_folder);
        gEnbBss_Buffer_442 = 1;
        EnbMemTracker_DetachScope(&scope_token, -1);
    }

    EnbDrawViewport_UpdateProjection(viewport_raw, 0.78125f, 0.66964287f, 1.0f);
    sceVu0UnitMatrix(inv_mat.m);
    EnbVu0_CopyMat44(&vp->mat_120, &inv_mat);
    EnbVu0_MulMatrices(&work_mat, &vp->mat_120, EnbDrawViewport_GetWorkMatrixPtr(viewport_raw));
    EnbVu0_CopyMat44(&vp->mat_160, &work_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&vp->mat_160));

    EnbVu0_ApplyTransformToMat(&basis_copy, &inv_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&basis_copy, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&basis_copy, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&basis_copy, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&basis_copy, 3), 0.0f, 0.0f, 0.0f, 1.0f);

    EnbVu0_CopyMat3x3Rows(&work_mat, &node->cam_basis_A0);
    EnbVu0_MulMatrices(&inv_mat, &basis_copy, &work_mat);
    EnbVu0_CopyMat44(&node->cam_world_1A0, &inv_mat);

    EnbDrawCamera_Construct(draw_cam);
    sceVu0UnitMatrix(rot_mat.m);
    rot_z = *(const f32 *)(const void *)gEnbBss_Buffer_569;
    rot_y = *(const f32 *)(const void *)gEnbBss_Buffer_568;
    rot_x = *(const f32 *)(const void *)gEnbBss_Buffer_567;
    sceVu0RotMatrixZ(rot_mat.m, rot_mat.m, rot_z * kEnbMath_DegToRadF32);
    sceVu0RotMatrixY(rot_mat.m, rot_mat.m, rot_y * kEnbMath_DegToRadF32);
    sceVu0RotMatrixX(rot_mat.m, rot_mat.m, rot_x * kEnbMath_DegToRadF32);

    dist = *(const f32 *)(const void *)gEnbBss_Buffer_564;
    off_y = *(const f32 *)(const void *)gEnbBss_Buffer_565;
    off_z = *(const f32 *)(const void *)gEnbBss_Buffer_566;
    rot_mat.m[3][0] = node->preview_model_40.center_00.x;
    rot_mat.m[3][1] = node->preview_model_40.center_00.y;
    rot_mat.m[3][2] = node->preview_model_40.center_00.z;
    rot_mat.m[3][3] = 1.0f;

    rot_mat.m[3][0] += rot_mat.m[0][0] * dist;
    rot_mat.m[3][1] += rot_mat.m[0][1] * dist;
    rot_mat.m[3][2] += rot_mat.m[0][2] * dist;
    rot_mat.m[3][0] += rot_mat.m[1][0] * off_y;
    rot_mat.m[3][1] += rot_mat.m[1][1] * off_y;
    rot_mat.m[3][2] += rot_mat.m[1][2] * off_y;
    rot_mat.m[3][0] += rot_mat.m[2][0] * off_z;
    rot_mat.m[3][1] += rot_mat.m[2][1] * off_z;
    rot_mat.m[3][2] += rot_mat.m[2][2] * off_z;

    sceVu0CopyMatrix(draw_cam + 0x20, rot_mat.m);
    EnbDrawCamera_BuildMatrix(draw_cam);
    EnbDrawViewport_ApplyCamera(viewport_raw, (const EnbDrawCamera *)draw_cam);
    EnbDebugOverlay_BuildFrameList(viewport_raw);
}

/* 0x001FA200 */
void EnbArchivePreview_DrawOverlay(void *node_raw, void *render_ctx) {
    EnbArchivePreviewNode *node = node_raw;

    EnbDebugQuad_DrawBox(&node->panel_250, render_ctx, 0);
    if (node->b28_ready_flag != 0U) {
        u8 writer[0x20];
        if (node->preview_loaded_AC4 == 0) {
            EnbDebugOverlay_BuildFrameList(render_ctx);
            EnbMenu_PreviewModel_Draw(&node->preview_model_40, render_ctx);
        }
        EnbDebugTextWriter_Construct(writer);
        EnbDebugTextWriter_DrawFormatted(writer, kEnbStr_List_d, 0.0f, 345.0f, node->cur_tab_83C);
        EnbDebugTextWriter_Destroy(writer, -1);
    }
}
