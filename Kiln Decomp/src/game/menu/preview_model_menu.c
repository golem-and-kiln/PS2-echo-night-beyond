#include "menu/preview_model_menu.h"
#include "game_protos.h"
#include "globals.h"
#include <stdarg.h>
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void EnbPreviewDebug_DrawSlotOverlay(void *obj_raw, const char *mat_name, EnbVec4f *out_pos, s32 divisor);
extern void EnbPreviewDebug_ApplyTintAndSelect(void *obj_raw);
extern void EnbMonitorCamViewer_LerpVec3EaseOut(void *out_vec_raw, const void *start_vec_raw, const void *end_vec_raw, f32 ratio);

static const char *enb_preview_menu_read_str_ptr(const void *rodata_slot) {
    u32 raw_addr = 0U;

    CRT__memcpy(&raw_addr, rodata_slot, sizeof(raw_addr));
    return (const char *)(uintptr_t)raw_addr;
}

static void enb_preview_menu_format_mat_name(char *dst, s32 id) {
    Sce_InternalHelper_960(dst, enb_preview_menu_read_str_ptr(kEnbStr_m_03d_02d_3), id / 100, id % 100);
}

static void enb_preview_menu_emit_xyoffset(EnbGifStreamCursor *cursor, s32 x_coord, s32 y_coord) {
    u32 *dma_words = (u32 *)cursor->write_ptr;
    u64 *qword_ptr;
    u64 *data_ptr;

    dma_words[2] = 0U;
    dma_words[3] = 0x50000002U;
    *cursor->write_ptr = 0x10000002ULL;
    cursor->write_ptr += 2;

    qword_ptr = cursor->write_ptr;
    cursor->write_ptr += 2;
    qword_ptr[0] = 0x1000000000008001ULL;
    qword_ptr[1] = 0x000000000000000EULL;

    data_ptr = cursor->write_ptr;
    cursor->write_ptr += 1;
    *data_ptr = ((u64)(u32)(y_coord << 4) << 32) | (u64)(u32)(x_coord << 4);

    data_ptr = cursor->write_ptr;
    cursor->write_ptr += 1;
    *data_ptr = 0x0000000000000018ULL;
}

static EnbRenderContext *enb_preview_menu_read_vp_render_ctx(const void *viewport_raw) {
    const u8 *vp_bytes = viewport_raw;
    EnbRenderContext *render_ctx = NULL;

    CRT__memcpy(&render_ctx, &vp_bytes[0x110U], sizeof(render_ctx));
    return render_ctx;
}

static void enb_preview_menu_read_vp_scissor(const void *viewport_raw, s32 *out_x, s32 *out_y) {
    const u8 *vp_bytes = viewport_raw;

    CRT__memcpy(out_x, &vp_bytes[0x1E0U], sizeof(*out_x));
    CRT__memcpy(out_y, &vp_bytes[0x1E4U], sizeof(*out_y));
}

static s32 enb_preview_menu_entry_has_area(const EnbPreviewModelEntry *entry, const s32 *area_ids, s32 map_id) {
    s32 idx;

    for (idx = entry->start_idx; idx <= entry->end_idx; idx++) {
        if (area_ids[idx] == map_id) {
            return 1;
        }
    }
    return 0;
}

static s32 enb_preview_menu_get_world_doc_flag(u32 key_id) {
    const u8 *world_bytes = (const u8 *)gEnbWorld_ActiveInstance;
    u8 *doc_core_base = NULL;

    CRT__memcpy(&doc_core_base, &world_bytes[0x22F0U], sizeof(doc_core_base));
    return EnbDocCore_GetKeyValueFlagAlt(doc_core_base + 4, key_id, 0);
}

static void enb_preview_menu_check_world_progress(s32 area_id) {
    const u8 *world_bytes = (const u8 *)gEnbWorld_ActiveInstance;
    EnbDocCore *doc_core_sub = NULL;

    CRT__memcpy(&doc_core_sub, &world_bytes[0x22F0U], sizeof(doc_core_sub));
    EnbDocCore_CheckProgressThreshold((EnbDocCore *)((u8 *)doc_core_sub + 4), area_id, 1, 0U);
}

static void enb_preview_menu_read_world_stage_name(char *out_buf, s32 buf_len) {
    const u8 *world_bytes = (const u8 *)gEnbWorld_ActiveInstance;
    const u8 *stage_info = NULL;

    CRT__memcpy(&stage_info, &world_bytes[0x2388U], sizeof(stage_info));
    CRT__strncpy(out_buf, (const char *)&stage_info[0x4B68U], buf_len - 1);
    out_buf[buf_len - 1] = '\0';
}

/* 0x0021C2F0 */
void *EnbMenu_PreviewModel_ResolveEntry(void *table_raw, s32 map_id, s32 bypass_unlock) {
    EnbPreviewModelEntryTable *table = table_raw;
    s32 count = *table->count_ptr;
    s32 idx;

    if (bypass_unlock != 0) {
        for (idx = 0; idx < count; idx++) {
            if (table->entries[idx].stage_id == map_id) {
                return &table->entries[idx];
            }
        }
        return NULL;
    }

    if (map_id == 0x2DB4) {
        s32 special_stages[6];
        s32 key_val = enb_preview_menu_get_world_doc_flag(0x2DB40000U);

        CRT__memcpy(special_stages, kEnbRoData_Table_933, sizeof(special_stages));
        for (idx = 0; idx < count; idx++) {
            const EnbPreviewModelEntry *entry = &table->entries[idx];

            if (entry->bypass_flag == 0U && entry->stage_id == special_stages[key_val] &&
                enb_preview_menu_entry_has_area(entry, table->area_ids, map_id) != 0) {
                return (void *)entry;
            }
        }
        return NULL;
    }

    for (idx = 0; idx < count; idx++) {
        const EnbPreviewModelEntry *entry = &table->entries[idx];

        if (entry->bypass_flag == 0U &&
            enb_preview_menu_entry_has_area(entry, table->area_ids, map_id) != 0) {
            return (void *)entry;
        }
    }
    return NULL;
}

/* 0x0021C510 */
void EnbMenu_PreviewModel_Select(void *preview_raw, s32 model_id) {
    EnbPreviewModelMenu *preview = preview_raw;
    s32 divisor = (preview->bypass_unlock_28 == 0U) ? 1 : 4;
    s32 prev_id = preview->cur_id_100;
    const EnbPreviewModelSlotPair *pairs;
    const char *mat_name;

    if (model_id == prev_id) {
        return;
    }

    pairs = (const EnbPreviewModelSlotPair *)preview->cam_target_2c.bounds_ptr;
    if (prev_id == -1) {
        preview->cur_id_100 = model_id;
        if (preview->cur_id_100 != -1) {
            enb_preview_menu_format_mat_name(preview->selected_name_80, pairs[preview->cur_id_100].id);
            mat_name = preview->selected_name_80;
        } else {
            mat_name = NULL;
        }
        EnbPreviewDebug_DrawSlotOverlay(preview->obj_00, mat_name, &preview->target_pos_60, divisor);
        preview->start_pos_50.x = preview->target_pos_60.x;
        preview->start_pos_50.y = preview->target_pos_60.y;
        preview->start_pos_50.z = preview->target_pos_60.z;
        preview->start_pos_50.w = 1.0f;
    } else {
        preview->cur_id_100 = model_id;
        preview->start_pos_50.x = preview->target_pos_60.x;
        preview->start_pos_50.y = preview->target_pos_60.y;
        preview->start_pos_50.z = preview->target_pos_60.z;
        preview->start_pos_50.w = 1.0f;
        if (preview->cur_id_100 != -1) {
            enb_preview_menu_format_mat_name(preview->selected_name_80, pairs[preview->cur_id_100].id);
            mat_name = preview->selected_name_80;
        } else {
            mat_name = NULL;
        }
        EnbPreviewDebug_DrawSlotOverlay(preview->obj_00, mat_name, &preview->target_pos_60, divisor);
    }

    preview->timer_48 = 0.0f;
}

/* 0x0021C6B0 */
void EnbMenu_PreviewModel_Draw(void *preview_raw, void *viewport_raw) {
    EnbPreviewModelMenu *preview = preview_raw;
    EnbVec4f eased_pos;
    EnbDebugTextWriterStorage writer;
    const EnbPreviewModelSlotPair *pairs;
    const char *label_name;
    EnbRenderContext *render_ctx;
    s32 saved_x = 0;
    s32 saved_y = 0;
    EnbVmdCtrlObject *vmd_obj;
    char mat_name[256];
    s32 idx;

    if (preview->obj_00 == NULL) {
        return;
    }

    eased_pos.w = 1.0f;
    EnbMonitorCamViewer_LerpVec3EaseOut(&eased_pos, &preview->start_pos_50, &preview->target_pos_60, preview->timer_48);
    EnbDebugTextWriter_Construct(&writer);
    pairs = (const EnbPreviewModelSlotPair *)preview->cam_target_2c.bounds_ptr;
    if (preview->cur_id_100 != -1) {
        enb_preview_menu_format_mat_name(preview->selected_name_80, pairs[preview->cur_id_100].id);
        label_name = preview->selected_name_80;
    } else {
        label_name = NULL;
    }
    EnbDebugTextWriter_DrawFormatted(&writer,
                                     enb_preview_menu_read_str_ptr(kEnbStr_Current_d_Name_s),
                                     0.0f,
                                     420.0f,
                                     preview->cur_id_100,
                                     label_name);
    EnbDebugTextWriter_Destroy(&writer, -1);

    render_ctx = enb_preview_menu_read_vp_render_ctx(viewport_raw);
    enb_preview_menu_read_vp_scissor(viewport_raw, &saved_x, &saved_y);
    if (preview->bypass_unlock_28 == 0U) {
        s32 off_x = 0x800;
        s32 off_y = 0x800;

        CRT__memcpy(&off_x, gEnbBss_Buffer_542, sizeof(s32));
        CRT__memcpy(&off_y, gEnbBss_Buffer_543, sizeof(s32));
        enb_preview_menu_emit_xyoffset(render_ctx->gif_cursor, 0x800 - off_x, 0x800 - off_y);
    }

    EnbArchivePreview_DrawScene(preview->obj_00, viewport_raw);
    vmd_obj = EnbModelMatrixSlot_GetVmdSlot((EnbModelMatrixRenderSlot *)(void *)&preview->obj_00->sub_vtable_04, 0);
    CRT__strncpy(mat_name, kEnbStr_EmptyTweakerFmt, 0xFFU);
    *EnbStr_OffsetPtr256(mat_name, 0xFF) = '\0';
    EnbVmdObject_ResetAllMaterialParams((EnbVmdObject *)vmd_obj, 0.0f);

    for (idx = 0; idx < preview->cam_target_2c.count; idx++) {
        u8 mode;
        s32 slot_id = pairs[idx].id;

        enb_preview_menu_format_mat_name(mat_name, slot_id);
        if (idx == preview->cur_id_100) {
            mode = 1U;
        } else if (slot_id == preview->obj_00->active_id_20) {
            mode = 3U;
        } else {
            mode = (pairs[idx].state != 0) ? 0U : 4U;
        }
        EnbVmdObject_SetMaterialParam((EnbVmdObject *)vmd_obj, mat_name, mode, 1.0f);
    }

    if (preview->bypass_unlock_28 != 0U) {
        enb_preview_menu_format_mat_name(mat_name, preview->entry_20->stage_id);
        EnbVmdObject_SetMaterialParam((EnbVmdObject *)vmd_obj, mat_name, 3U, 1.0f);
    }

    EnbModelMatrixSlot_SubmitVmdSlot((EnbModelMatrixRenderSlot *)(void *)&preview->obj_00->sub_vtable_04,
                                     0,
                                     viewport_raw);

    if (preview->bypass_unlock_28 == 0U) {
        enb_preview_menu_emit_xyoffset(render_ctx->gif_cursor, saved_x, saved_y);
    }
}

/* 0x0021CB30 */
void EnbMenu_PreviewModel_Update(void *preview_raw, void *pad_input, f32 dt) {
    EnbPreviewModelMenu *preview = preview_raw;
    const u8 *pad_bytes = pad_input;
    f32 min_t = 0.0f;
    f32 max_t = 0.0f;
    f32 next_t;
    EnbPreviewModelObj *obj;

    if (preview->obj_00 == NULL) {
        return;
    }

    CRT__memcpy(&min_t, kEnbRoData_Table_931, sizeof(min_t));
    CRT__memcpy(&max_t, kEnbRoData_Table_932, sizeof(max_t));
    next_t = preview->timer_48 + (dt / preview->duration_4c);
    preview->timer_48 = next_t;
    preview->timer_48 = *EnbMath_ClampF32Ptr(&min_t, &preview->timer_48, &max_t);

    obj = preview->obj_00;
    obj->sub_vtable_04->init_pose(&obj->sub_vtable_04, kEnbStr_EmptySceneName);

    if (obj->bypass_unlock_28 == 0U) {
        u32 btn_curr = 0U;
        u32 btn_mask = 0U;
        u32 held;

        CRT__memcpy(&btn_curr, &pad_bytes[0x0CU], sizeof(btn_curr));
        CRT__memcpy(&btn_mask, &pad_bytes[0x38U], sizeof(btn_mask));
        held = btn_curr & btn_mask;

        if ((held & 0x1000U) != 0U) {
            f32 zoom_cur = 0.0f;
            f32 zoom_min = 0.0f;
            f32 zoom_max = 0.0f;
            f32 zoom_step = 0.0f;
            f32 cand;

            CRT__memcpy(&zoom_cur, gEnbBss_Buffer_566, sizeof(zoom_cur));
            CRT__memcpy(&zoom_min, gEnbBss_Buffer_571, sizeof(zoom_min));
            CRT__memcpy(&zoom_max, gEnbBss_Buffer_570, sizeof(zoom_max));
            CRT__memcpy(&zoom_step, gEnbBss_Buffer_572, sizeof(zoom_step));
            cand = zoom_cur + zoom_step;
            zoom_cur = *EnbMath_ClampF32Ptr(&zoom_min, &cand, &zoom_max);
            CRT__memcpy(gEnbBss_Buffer_566, &zoom_cur, sizeof(zoom_cur));
        } else if ((held & 0x8000U) != 0U) {
            f32 zoom_cur = 0.0f;
            f32 zoom_min = 0.0f;
            f32 zoom_max = 0.0f;
            f32 zoom_step = 0.0f;
            f32 cand;

            CRT__memcpy(&zoom_cur, gEnbBss_Buffer_566, sizeof(zoom_cur));
            CRT__memcpy(&zoom_min, gEnbBss_Buffer_571, sizeof(zoom_min));
            CRT__memcpy(&zoom_max, gEnbBss_Buffer_570, sizeof(zoom_max));
            CRT__memcpy(&zoom_step, gEnbBss_Buffer_572, sizeof(zoom_step));
            cand = zoom_cur - zoom_step;
            zoom_cur = *EnbMath_ClampF32Ptr(&zoom_min, &cand, &zoom_max);
            CRT__memcpy(gEnbBss_Buffer_566, &zoom_cur, sizeof(zoom_cur));
        }
    }
}

/* 0x0021CC70 */
void EnbGhostNodeHolder_Cleanup(void *holder_raw) {
    EnbPreviewModelMenu *holder = holder_raw;
    EnbPreviewModelObj *obj = holder->obj_00;

    if (obj != NULL) {
        obj->sub_vtable_04->cleanup(&obj->sub_vtable_04);
        obj->sub_vtable_04 = (const EnbPreviewModelSubVtable *)(void *)kEnbSceneLoaderSubObj_Vtable;
        obj->sub_vtable_04->cleanup(&obj->sub_vtable_04);
        obj->sub_vtable_04 = (const EnbPreviewModelSubVtable *)(const void *)&kEnbMiBase_Vtable;
        EnbMemoryArena_DeleteArray(obj);
        holder->obj_00 = NULL;
    }

    EnbOwnedMemBuf_Clear(&holder->table_04.buf_00);
    holder->table_04.count_ptr = NULL;
    holder->table_04.entries = NULL;
    holder->table_04.area_ids = NULL;
    EnbPreviewCamEntry_Alloc(&holder->pair_arr_3c, 0);
    EnbMenu_PreviewModel_ResetState(holder);
}

/* 0x0021CD80 */
void EnbPreviewCamTarget_SetBounds(void *target_raw, void *bounds_ptr, s32 count) {
    EnbPreviewCamTarget *target = target_raw;

    target->bounds_ptr = bounds_ptr;
    target->count = 0;
    target->capacity = count;
}

/* 0x0021CD90 */
void *EnbPreviewCamEntry_GetSlot(void *arr_raw, s32 index) {
    EnbPreviewCamEntryArray *arr = arr_raw;

    return (u8 *)arr->data + (index * 8);
}

/* 0x0021CDA0 */
s32 EnbPreviewCamEntry_Alloc(void *arr_raw, s32 count) {
    return EnbPreviewCamEntry_AllocTagged(arr_raw, count, kEnbStr_TMemory_d_26, count);
}

/* 0x0021CDB0 */
s32 EnbPreviewCamEntry_AllocTagged(void *arr_raw, s32 count, const char *tag_fmt, ...) {
    EnbPreviewCamEntryArray *arr = arr_raw;
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U && arr->data != NULL) {
        EnbMemoryArena_Delete(arr->data);
        arr->data = NULL;
    }

    arr->count = 0;
    va_start(ap, tag_fmt);
    SCE__vsnprintf(tag_buf, sizeof(tag_buf), tag_fmt, ap);
    va_end(ap);

    arr->data = EnbMemoryArena_OpNew((u32)(count * 8), tag_buf);
    arr->count = count;
    arr->owned = 1U;
    return arr->data != NULL ? 1 : 0;
}

/* 0x0021CEF0 */
s32 EnbMenu_PreviewModel_FindId(void *preview_raw) {
    EnbPreviewModelMenu *preview = preview_raw;
    const EnbPreviewModelSlotPair *pairs = (const EnbPreviewModelSlotPair *)preview->cam_target_2c.bounds_ptr;
    s32 idx;

    for (idx = 0; idx < preview->cam_target_2c.count; idx++) {
        if (pairs[idx].id == preview->cur_entry_id_24) {
            return idx;
        }
    }
    return -1;
}

/* 0x0021CF40 */
void *EnbMenu_PreviewModel_LookupTex(void *preview_raw, s32 slot_idx) {
    EnbPreviewModelMenu *preview = preview_raw;
    const EnbPreviewModelSlotPair *pairs = (const EnbPreviewModelSlotPair *)preview->cam_target_2c.bounds_ptr;
    const u8 *loader_bytes = (const u8 *)gEnbScene_ActiveDataLoader;
    EnbResourceDirectory *fmg_dir = NULL;
    const void *tex_ptr = NULL;
    void *result = NULL;

    CRT__memcpy(&fmg_dir, &loader_bytes[0x9DCU], sizeof(fmg_dir));
    EnbResourceDirectory_Lookup(&tex_ptr, fmg_dir, pairs[slot_idx].id * 10);
    CRT__memcpy(&result, &tex_ptr, sizeof(result));
    return result;
}

/* 0x0021CFA0 */
void *EnbMenu_PreviewModel_LookupSlotTex(void *preview_raw, s32 slot_idx) {
    EnbPreviewModelMenu *preview = preview_raw;
    const EnbPreviewModelSlotPair *pairs = (const EnbPreviewModelSlotPair *)preview->cam_target_2c.bounds_ptr;
    const u8 *loader_bytes = (const u8 *)gEnbScene_ActiveDataLoader;
    EnbResourceDirectory *fmg_dir = NULL;
    const void *tex_ptr = NULL;
    void *result = NULL;

    CRT__memcpy(&fmg_dir, &loader_bytes[0x9DCU], sizeof(fmg_dir));
    EnbResourceDirectory_Lookup(&tex_ptr, fmg_dir, pairs[slot_idx].id);
    CRT__memcpy(&result, &tex_ptr, sizeof(result));
    return result;
}

/* 0x0021D000 */
u8 EnbMenu_PreviewModel_LoadResources(void *preview_raw, s32 mode) {
    EnbPreviewModelMenu *preview = preview_raw;
    const u8 *fs_holder = (const u8 *)gEnbFileSystem_ActivePtr;
    EnbFileSystemObj *fs = NULL;
    char path_buf[256];
    char stage_name_buf[64];
    s32 major_id = 0;
    s32 minor_id = 0;
    s32 map_id;
    u8 loaded;
    u8 *base_ptr;
    EnbPreviewModelObj *obj;
    s32 slot_count;
    s32 idx;
    EnbPreviewModelSlotPair *pairs;
    s32 area_count;

    CRT__memcpy(&fs, &fs_holder[0x00U], sizeof(fs));
    EnbPathStatic_Format(path_buf, 1, enb_preview_menu_read_str_ptr(kEnbStr_staydata_menu_map_MapAre));
    loaded = fs->vtable->load_file(fs, &preview->table_04.buf_00, path_buf, 1);

    base_ptr = (u8 *)preview->table_04.buf_00.data;
    preview->table_04.count_ptr = (s32 *)(void *)base_ptr;
    {
        s32 entries_off = 0;
        s32 areas_off = 0;

        CRT__memcpy(&entries_off, &base_ptr[0x08U], sizeof(entries_off));
        CRT__memcpy(&areas_off, &base_ptr[0x0CU], sizeof(areas_off));
        preview->table_04.entries = (EnbPreviewModelEntry *)(void *)(base_ptr + entries_off);
        preview->table_04.area_ids = (s32 *)(void *)(base_ptr + areas_off);
    }

    if (loaded == 0U) {
        return 0U;
    }

    preview->bypass_unlock_28 = (u8)mode;
    enb_preview_menu_read_world_stage_name(stage_name_buf, (s32)sizeof(stage_name_buf));
    if (SCE__sscanf(stage_name_buf, kEnbStr_m_03d_02d, &major_id, &minor_id) == 2) {
        map_id = (major_id % 100) + (minor_id * 100);
    } else {
        map_id = 0;
    }
    preview->cur_entry_id_24 = map_id;

    preview->entry_20 = EnbMenu_PreviewModel_ResolveEntry(&preview->table_04, map_id, preview->bypass_unlock_28);
    if (preview->entry_20 == NULL) {
        return 0U;
    }

    obj = EnbMemoryArena_OpNewArray(0x2CU, kEnbStr_CAllMapMdl);
    if (obj != NULL) {
        u8 *loader_bytes = (u8 *)gEnbScene_ActiveDataLoader;
        f32 one_val = 1.0f;
        f32 zero_val = 0.0f;

        obj->loader_sub_00 = loader_bytes + 4;
        obj->sub_vtable_04 = (const EnbPreviewModelSubVtable *)(const void *)&kEnbMiBase_Vtable;
        EnbSceneLoaderSubObj_InitZero(&obj->sub_vtable_04);
        obj->sub_vtable_04 = (const EnbPreviewModelSubVtable *)(const void *)kEnbSceneLoaderSubObj_Vtable;

        obj->entry_table_1c = &preview->table_04;
        obj->active_id_20 = preview->cur_entry_id_24;
        obj->bypass_unlock_28 = preview->bypass_unlock_28;

        CRT__memcpy(gEnbBss_Buffer_572, &one_val, sizeof(one_val));
        CRT__memcpy(gEnbBss_Buffer_564, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_565, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_566, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_542, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_543, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_567, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_568, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_569, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_570, &zero_val, sizeof(zero_val));
        CRT__memcpy(gEnbBss_Buffer_571, &zero_val, sizeof(zero_val));
        obj->resolved_entry_24 = NULL;
        obj->sub_vtable_04->cleanup(&obj->sub_vtable_04);
        EnbPreviewDebug_ApplyTintAndSelect(obj);
    }

    preview->obj_00 = obj;
    slot_count = preview->entry_20->slot_count;
    EnbPreviewCamEntry_Alloc(&preview->pair_arr_3c, slot_count);
    if (slot_count > 0) {
        EnbPreviewCamTarget_SetBounds(&preview->cam_target_2c,
                                      EnbPreviewCamEntry_GetSlot(&preview->pair_arr_3c, 0),
                                      slot_count);
    }

    pairs = (EnbPreviewModelSlotPair *)preview->cam_target_2c.bounds_ptr;
    for (idx = preview->entry_20->start_idx; idx <= preview->entry_20->end_idx; idx++) {
        s32 area_id = Sce_InternalHelper_887(preview->table_04.area_ids[idx]);

        if (preview->entry_20->bypass_flag != 0U) {
            pairs[preview->cam_target_2c.count].id = area_id;
            pairs[preview->cam_target_2c.count].state = 1;
            preview->cam_target_2c.count++;
        } else {
            s32 key_flag = enb_preview_menu_get_world_doc_flag(0x71000000U | ((u32)area_id & 0xFFFFU));

            if (key_flag > 0) {
                pairs[preview->cam_target_2c.count].id = area_id;
                pairs[preview->cam_target_2c.count].state = key_flag - 1;
                preview->cam_target_2c.count++;
            }
        }
    }

    if (mode != 0) {
        area_count = preview->cam_target_2c.count;
        for (idx = 0; idx < area_count; idx++) {
            enb_preview_menu_check_world_progress(pairs[idx].id);
        }
    }

    return 1U;
}

/* 0x0021D390 */
void EnbMenu_PreviewModel_ResetState(void *preview_raw) {
    EnbPreviewModelMenu *preview = preview_raw;

    preview->obj_00 = NULL;
    preview->entry_20 = NULL;
    preview->cur_entry_id_24 = 0;
    preview->bypass_unlock_28 = 0U;
    preview->table_04.count_ptr = NULL;
    preview->table_04.entries = NULL;
    preview->table_04.area_ids = NULL;
    preview->cur_id_100 = -1;
    preview->timer_48 = 0.0f;
    preview->duration_4c = 0.14f;
    preview->start_pos_50.x = 0.0f;
    preview->start_pos_50.y = 0.0f;
    preview->start_pos_50.z = 0.0f;
    preview->target_pos_60.x = 0.0f;
    preview->target_pos_60.y = 0.0f;
    preview->target_pos_60.z = 0.0f;
    preview->pad_pos_70.x = 0.0f;
    preview->pad_pos_70.y = 0.0f;
    preview->pad_pos_70.z = 0.0f;
}
