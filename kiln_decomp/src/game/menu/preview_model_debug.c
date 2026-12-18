#include "menu/preview_model_debug.h"
#include "menu/preview_model_menu.h"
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

extern s32 EnbMonitorCamViewer_LoadTriggerNames(void *viewer_raw, const void *trigger_list_raw, u8 active_flag);

static const char *enb_preview_dbg_read_str_ptr(const void *rodata_slot) {
    u32 raw_addr = 0U;

    CRT__memcpy(&raw_addr, rodata_slot, sizeof(raw_addr));
    return (const char *)(uintptr_t)raw_addr;
}

static void enb_preview_dbg_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_573);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_preview_dbg_add_float_tweaker(EnbTweakerFolder *folder,
                                              const EnbPreviewTweakerFloatDesc *desc) {
    void *item;
    f32 *target_ptr = (f32 *)(void *)((u8 *)desc->target_buf + desc->offset);

    enb_preview_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item,
                                 (const char *)(const void *)desc->fmt_table,
                                 target_ptr,
                                 desc->precision_flag,
                                 desc->min_val,
                                 desc->max_val,
                                 desc->step_val);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_preview_dbg_add_int_tweaker(EnbTweakerFolder *folder,
                                            const u32 *fmt_table,
                                            void *target_buf) {
    void *item;

    enb_preview_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item,
                               (const char *)(const void *)fmt_table,
                               (s32 *)target_buf,
                               -1000,
                               1000,
                               1,
                               1);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_preview_dbg_write_rgba(void *dst, f32 r, f32 g, f32 b, f32 a) {
    EnbVec4f color;

    color.x = r;
    color.y = g;
    color.z = b;
    color.w = a;
    CRT__memcpy(dst, &color, sizeof(color));
}

static void *enb_preview_dbg_get_widget_slot(void *ptr_array, s32 index) {
    void *slot_ptr = NULL;
    void *elem_ref = EnbPtrArray_IndexU32(ptr_array, index);

    CRT__memcpy(&slot_ptr, elem_ref, sizeof(slot_ptr));
    if (slot_ptr == NULL) {
        return gEnbBss_Buffer_451;
    }
    elem_ref = EnbPtrArray_IndexU32(ptr_array, index);
    CRT__memcpy(&slot_ptr, elem_ref, sizeof(slot_ptr));
    return slot_ptr;
}

static s32 enb_preview_dbg_get_world_doc_flag(u32 key_id) {
    const u8 *world_bytes = (const u8 *)gEnbWorld_ActiveInstance;
    u8 *doc_core_base = NULL;

    CRT__memcpy(&doc_core_base, &world_bytes[0x22F0U], sizeof(doc_core_base));
    return EnbDocCore_GetKeyValueFlagAlt(doc_core_base + 4, key_id, 0);
}

static void enb_preview_dbg_project_pos(const EnbMat44 *proj_mat,
                                        const EnbVec4f *in_pos,
                                        const s32 *vp_origin,
                                        s32 *out_screen_pos,
                                        s32 *out_z) {
    const f32 *r0 = &proj_mat->m[0][0];
    const f32 *r1 = &proj_mat->m[1][0];
    const f32 *r2 = &proj_mat->m[2][0];
    const f32 *r3 = &proj_mat->m[3][0];
    f32 cx = (r0[0] * in_pos->x) + (r1[0] * in_pos->y) + (r2[0] * in_pos->z) + (r3[0] * in_pos->w);
    f32 cy = (r0[1] * in_pos->x) + (r1[1] * in_pos->y) + (r2[1] * in_pos->z) + (r3[1] * in_pos->w);
    f32 cz = (r0[2] * in_pos->x) + (r1[2] * in_pos->y) + (r2[2] * in_pos->z) + (r3[2] * in_pos->w);
    f32 cw = (r0[3] * in_pos->x) + (r1[3] * in_pos->y) + (r2[3] * in_pos->z) + (r3[3] * in_pos->w);
    f32 inv_w = (cw != 0.0f) ? (1.0f / cw) : 0.0f;
    s32 sx = ((s32)((cx * inv_w) * 16.0f)) >> 4;
    s32 sy = ((s32)((cy * inv_w) * 16.0f)) >> 4;
    s32 sz = ((s32)((cz * inv_w) * 16.0f)) >> 4;

    sx -= vp_origin[0];
    sy -= vp_origin[1];
    out_screen_pos[0] = (s32)((f32)sx * 1.25f);
    out_screen_pos[1] = sy;
    if (out_z != NULL) {
        *out_z = sz;
    }
}

static void enb_preview_dbg_build_view_matrix(void *viewport_raw, const EnbMat44 *local_mat) {
    u8 *vp_bytes = viewport_raw;
    EnbMat44 *mat_120 = (EnbMat44 *)(void *)&vp_bytes[0x120U];
    EnbMat44 *mat_160 = (EnbMat44 *)(void *)&vp_bytes[0x160U];
    EnbMat44 *mat_1a0 = (EnbMat44 *)(void *)&vp_bytes[0x1A0U];
    const EnbMat44 *mat_a0 = (const EnbMat44 *)(const void *)&vp_bytes[0xA0U];
    EnbMat44 *work_mat;
    EnbMat44 mul_mat;
    EnbMat44 norm_mat;
    EnbMat44 rot_mat;
    EnbMat44 out_mat;

    EnbVu0_CopyMat44(mat_120, local_mat);
    work_mat = EnbDrawViewport_GetWorkMatrixPtr(viewport_raw);
    EnbVu0_MulMatrices(&mul_mat, mat_120, work_mat);
    EnbVu0_CopyMat44(mat_160, &mul_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(mat_160));
    EnbVu0_ApplyTransformToMat(&norm_mat, local_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&norm_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);
    EnbVu0_CopyMat3x3Rows(&rot_mat, mat_a0);
    EnbVu0_MulMatrices(&out_mat, &norm_mat, &rot_mat);
    EnbVu0_CopyMat44(mat_1a0, &out_mat);
}

static void enb_preview_dbg_fade_step_bg(void *scene_raw, f32 dt) {
    u8 *scene_bytes = scene_raw;

    if (gEnbGp_State_110 == 0) {
        EnbDebugRect_Reset(gEnbGp_State_111);
        gEnbGp_State_110 = 1;
    }
    EnbTitleViewport_StepUpdate(&scene_bytes[0x3D0U], gEnbGp_State_111, dt);
}

/* 0x0021D3F0 */
void EnbMenu_PreviewModel_InitDebug(void *preview_raw, void *debug_folder) {
    static const EnbPreviewTweakerFloatDesc kMainDescs[] = {
        {kEnbRoData_Table_2450, gEnbBss_Buffer_564, 0, -1000.0f, 1000.0f, 1.0f, 0},
        {kEnbRoData_Table_2451, gEnbBss_Buffer_565, 0, -1000.0f, 1000.0f, 1.0f, 0},
        {kEnbRoData_Table_2452, gEnbBss_Buffer_566, 0, -1000.0f, 1000.0f, 1.0f, 0},
        {kEnbRoData_Table_2453, gEnbBss_Buffer_567, 0, -180.0f, 180.0f, 1.0f, 1},
        {kEnbRoData_Table_2454, gEnbBss_Buffer_568, 0, -180.0f, 180.0f, 1.0f, 1},
        {kEnbRoData_Table_2455, gEnbBss_Buffer_569, 0, -180.0f, 180.0f, 1.0f, 1},
        {kEnbRoData_Table_2456, gEnbBss_Buffer_571, 0, -1000.0f, 1000.0f, 10.0f, 1},
        {kEnbRoData_Table_2457, gEnbBss_Buffer_570, 0, -1000.0f, 1000.0f, 10.0f, 1},
        {kEnbRoData_Table_2458, gEnbBss_Buffer_572, 0, 0.0f, 10.0f, 0.01f, 1},
    };
    static const EnbPreviewTweakerFloatDesc kColorDescs[] = {
        {kEnbRoData_Table_2462, gEnbVmd_MaterialTintColors, 0x0, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2463, gEnbVmd_MaterialTintColors, 0x4, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2464, gEnbVmd_MaterialTintColors, 0x8, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2465, gEnbVmd_MaterialTintColors, 0xC, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2466, gEnbBss_Buffer_548, 0x0, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2467, gEnbBss_Buffer_548, 0x4, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2468, gEnbBss_Buffer_548, 0x8, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2469, gEnbBss_Buffer_548, 0xC, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2470, gEnbBss_Buffer_560, 0x0, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2471, gEnbBss_Buffer_560, 0x4, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2472, gEnbBss_Buffer_560, 0x8, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2473, gEnbBss_Buffer_560, 0xC, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2474, gEnbBss_Buffer_556, 0x0, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2475, gEnbBss_Buffer_556, 0x4, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2476, gEnbBss_Buffer_556, 0x8, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2477, gEnbBss_Buffer_556, 0xC, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2478, gEnbBss_Buffer_552, 0x0, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2479, gEnbBss_Buffer_552, 0x4, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2480, gEnbBss_Buffer_552, 0x8, 0.0f, 1.0f, 0.01f, 0},
        {kEnbRoData_Table_2481, gEnbBss_Buffer_552, 0xC, 0.0f, 1.0f, 0.01f, 0},
    };
    EnbTweakerFolder *folder = debug_folder;
    EnbTweakerFolder *color_folder;
    u32 idx;

    (void)preview_raw;
    for (idx = 0U; idx < (u32)(sizeof(kMainDescs) / sizeof(kMainDescs[0])); idx++) {
        enb_preview_dbg_add_float_tweaker(folder, &kMainDescs[idx]);
    }
    enb_preview_dbg_add_int_tweaker(folder, kEnbRoData_Table_2459, gEnbBss_Buffer_542);
    enb_preview_dbg_add_int_tweaker(folder, kEnbRoData_Table_2460, gEnbBss_Buffer_543);

    color_folder = EnbTweakerFolder_Create(folder, (const char *)(const void *)kEnbRoData_Table_2461);
    for (idx = 0U; idx < (u32)(sizeof(kColorDescs) / sizeof(kColorDescs[0])); idx++) {
        enb_preview_dbg_add_float_tweaker(color_folder, &kColorDescs[idx]);
    }
}

/* 0x0021E960 */
void EnbPreviewDebug_DrawSlotOverlay(void *obj_raw, const char *mat_name, EnbVec4f *out_pos, s32 divisor) {
    EnbPreviewModelObj *obj = obj_raw;
    EnbVmdCtrlObject *vmd;
    EnbVec3f base_pos;
    EnbVmdMaterial *mat;

    vmd = EnbModelMatrixSlot_GetVmdSlot((EnbModelMatrixRenderSlot *)(void *)&obj->sub_vtable_04, 0);
    if (vmd == NULL) {
        return;
    }

    EnbVmd_ScalePackedVec3i(vmd->vmd_data,
                            &base_pos,
                            (const s16 *)(const void *)vmd->vmd_data->header->meshes);
    vmd = EnbModelMatrixSlot_GetVmdSlot((EnbModelMatrixRenderSlot *)(void *)&obj->sub_vtable_04, 0);
    mat = EnbVmdObject_FindMaterialByName((EnbVmdObject *)vmd, mat_name);
    if (mat == NULL) {
        base_pos.x = 0.0f;
        base_pos.y = 0.0f;
        base_pos.z = 0.0f;
    } else {
        const s16 *packed_offset = NULL;
        EnbVec3f local_off;
        f32 sin_a;
        f32 cos_a;
        f32 div_f = (f32)divisor;
        f32 rot_x;
        f32 rot_z;

        CRT__memcpy(&packed_offset, &mat->reserved_40[0xCU], sizeof(packed_offset));
        EnbVmd_ScalePackedVec3i(vmd->vmd_data, &local_off, packed_offset);
        sin_a = CRT__sinf(mat->rot_y);
        cos_a = CRT__cosf(mat->rot_y);
        rot_x = (local_off.z * cos_a) + (local_off.x * sin_a);
        rot_z = (local_off.z * sin_a) - (local_off.x * cos_a);
        base_pos.x += (mat->ambient_or_vec0.x + rot_x) / div_f;
        base_pos.y += (mat->ambient_or_vec0.y + local_off.y) / div_f;
        base_pos.z += (mat->ambient_or_vec0.z + rot_z) / div_f;
    }

    out_pos->x = base_pos.x;
    out_pos->y = base_pos.y;
    out_pos->z = base_pos.z;
    out_pos->w = 1.0f;
}

/* 0x0021EAE0 */
void EnbPreviewDebug_ApplyTintAndSelect(void *obj_raw) {
    EnbPreviewModelObj *obj = obj_raw;
    const EnbPreviewModelEntry *entry;

    obj->sub_vtable_04->bind_loader(&obj->sub_vtable_04, obj->loader_sub_00);
    enb_preview_dbg_write_rgba(gEnbVmd_MaterialTintColors, 0.0f, 0.8f, 0.5f, 0.5f);
    enb_preview_dbg_write_rgba(gEnbBss_Buffer_548, 0.8f, 0.2f, 0.1f, 0.7f);
    enb_preview_dbg_write_rgba(gEnbBss_Buffer_556, 0.75f, 0.9f, 1.0f, 0.8f);
    enb_preview_dbg_write_rgba(gEnbBss_Buffer_560, 0.1f, 0.3f, 0.8f, 0.8f);
    enb_preview_dbg_write_rgba(gEnbBss_Buffer_552, 0.5f, 0.5f, 0.5f, 0.8f);

    entry = EnbMenu_PreviewModel_ResolveEntry(obj->entry_table_1c, obj->active_id_20, obj->bypass_unlock_28);
    obj->resolved_entry_24 = entry;
    if (entry != NULL) {
        s32 off_x = 0x96;
        s32 off_y = 0xC8;

        CRT__memcpy(gEnbBss_Buffer_564, &entry->cam_params[0], sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_565, &entry->cam_params[1], sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_566, &entry->cam_params[2], sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_567, &entry->cam_params[3], sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_568, &entry->cam_params[4], sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_569, &entry->cam_params[5], sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_571, &entry->min_zoom, sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_570, &entry->max_zoom, sizeof(f32));
        CRT__memcpy(gEnbBss_Buffer_542, &off_x, sizeof(off_x));
        CRT__memcpy(gEnbBss_Buffer_543, &off_y, sizeof(off_y));
    }
}

/* 0x0021ECC0 */
void EnbPreviewScene_EnterView(void *scene_raw) {
    u8 *scene_bytes = scene_raw;
    u8 *slot;
    s32 slot_x = 0;
    s32 slot_y = 0;
    u32 slot_idx;

    EnbGhostCamView_PushAltPreset(scene_raw);
    for (slot_idx = 0x1EU; slot_idx < 0x25U; slot_idx++) {
        u8 *widget = enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], (s32)slot_idx);
        const u8 *sub_obj = NULL;

        CRT__memcpy(&sub_obj, &widget[0x04U], sizeof(sub_obj));
        CRT__memcpy(&widget[0x0CU], &sub_obj[0x20U], sizeof(s32));
        CRT__memcpy(&widget[0x10U], &sub_obj[0x24U], sizeof(s32));
    }

    slot = EnbCursorGrid_GetCurrentSlot(&scene_bytes[0x1308U]);
    CRT__memcpy(&slot_x, &slot[0x0CU], sizeof(slot_x));
    CRT__memcpy(&slot_y, &slot[0x10U], sizeof(slot_y));
    slot_x -= 0x10;
    CRT__memcpy(&slot[0x0CU], &slot_x, sizeof(slot_x));
    CRT__memcpy(&slot[0x10U], &slot_y, sizeof(slot_y));
    EnbMenuFade_Start(&scene_bytes[0x794U], &scene_bytes[0x3D0U], (1U << 31) | 2U);
    EnbTitlePanel_SetSlotsActive(&scene_bytes[0x3D0U], 1U);
}

/* 0x0021ED90 */
void EnbPreviewScene_LoadAreaLayouts(void *scene_raw, void *area_list_raw) {
    u8 *scene_bytes = scene_raw;
    const u8 *list_bytes = area_list_raw;
    EnbArrayStorage *layout_arr = (EnbArrayStorage *)(void *)&scene_bytes[0x1378U];
    const char *names_base = NULL;
    s32 count = 0;
    s32 area_id = 0;
    s32 idx;
    char unused_init[128];

    CRT__strncpy(unused_init, kEnbStr_EmptyName128, 0x7FU);
    *EnbStr_Advance128(unused_init, 0x7F) = '\0';

    CRT__memcpy(&count, &list_bytes[0x14U], sizeof(count));
    CRT__memcpy(&names_base, &list_bytes[0x10U], sizeof(names_base));
    EnbMapEnvLayer_AllocCharaEntries(layout_arr, count, kEnbStr_TMemory_d_27, count);

    for (idx = 0; idx < count; idx++) {
        u8 *layout_entry = (u8 *)layout_arr->data + (idx * 0x58);
        const char *area_name = names_base + (idx * 0x80);
        char layout_path[256];
        char tex_fmt_buf[128];
        char tex_path[256];
        u8 active_940 = 0U;
        s32 tex_variant;

        EnbPathStatic_Format(layout_path,
                             1,
                             enb_preview_dbg_read_str_ptr(kEnbStr_scene_s_layout_txt),
                             area_name);
        EnbSceneLayout_LoadLayoutIni(layout_entry, layout_path);

        CRT__memcpy(&active_940, &scene_bytes[0x940U], sizeof(active_940));
        if (active_940 == 0U) {
            char name_part[16];
            s32 major_id = 0;
            s32 minor_id = 0;
            const u8 *loader_bytes = (const u8 *)gEnbScene_ActiveDataLoader;
            s32 fmg_count = 0;
            const void *tex_ptr = NULL;
            u8 *widget;

            CRT__strncpy(name_part, kEnbStr_ReverbDefaultEmpty, 0x0FU);
            *EnbStr_AdvanceBytes(name_part, 0x0F) = '\0';
            if (area_name != NULL) {
                CRT__strncpy(name_part, area_name, 0x0FU);
                *EnbStr_AdvanceBytes(name_part, 0x0F) = '\0';
            }

            if (SCE__sscanf(name_part, kEnbStr_m_03d_02d, &major_id, &minor_id) == 2) {
                area_id = (major_id % 100) + (minor_id * 100);
            } else {
                area_id = 0;
            }

            CRT__memcpy(&fmg_count, &loader_bytes[0x9E0U], sizeof(fmg_count));
            if (fmg_count > 0) {
                EnbResourceDirectory *fmg_dir = NULL;

                CRT__memcpy(&fmg_dir, &loader_bytes[0x9DCU], sizeof(fmg_dir));
                EnbResourceDirectory_Lookup(&tex_ptr, fmg_dir, area_id);
            }
            widget = enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], idx + 0x1E);
            CRT__memcpy(&widget[0x70U], &tex_ptr, sizeof(tex_ptr));
        }

        tex_variant = (enb_preview_dbg_get_world_doc_flag(0x75300000U | ((u32)area_id & 0xFFFFU)) > 0) ? 0 : 1;
        Sce_InternalHelper_960(tex_fmt_buf,
                               enb_preview_dbg_read_str_ptr(kEnbStr_menu_areaimage_s_02d_tm2),
                               area_name,
                               (s32)(u8)tex_variant);
        EnbPathStatic_Format(tex_path, 1, tex_fmt_buf);
        EnbSceneResList_RegisterTexFile(&scene_bytes[0x3D0U], tex_path);
    }
}

/* 0x0021F070 */
void EnbPreviewScene_SetViewTarget(void *scene_raw, void *target_info, const void *vec3_pos, u8 active_flag) {
    u8 *scene_bytes = scene_raw;
    const f32 *vec_f = vec3_pos;
    EnbVec4f target_pos;

    CRT__memcpy(&scene_bytes[0x920U], &target_info, sizeof(target_info));
    target_pos.x = vec_f[0];
    target_pos.y = vec_f[1];
    target_pos.z = vec_f[2];
    target_pos.w = 1.0f;
    CRT__memcpy(&scene_bytes[0x930U], &target_pos, sizeof(target_pos));
    scene_bytes[0x940U] = active_flag;
    EnbMonitorCamViewer_LoadTriggerNames(&scene_bytes[0x944U], target_info, active_flag);
}

/* 0x0021F0B0 */
void EnbPreviewScene_Draw(void *scene_raw, void *viewport_raw) {
    u8 *scene_bytes = scene_raw;
    u8 *vp_bytes = viewport_raw;
    const u8 *target_info = NULL;
    const u8 *layout_arr_base = NULL;
    s32 area_idx = 0;
    s32 pin_count = 0;
    u32 target_flags = 0U;
    EnbPreviewModelObj *model_obj = NULL;
    const char *names_base = NULL;
    EnbVmdCtrlObject *vmd;
    EnbMat44 local_mat;
    const u8 *pins_base = NULL;
    s32 vp_origin[2];
    u8 *marker_widget;
    s32 marker_h = 0;
    EnbVec4f target_pos;
    s32 screen_pos[2];
    s32 screen_z = 0;
    s32 idx;

    CRT__memcpy(&area_idx, &scene_bytes[0x1310U], sizeof(area_idx));
    CRT__memcpy(&layout_arr_base, &scene_bytes[0x1378U], sizeof(layout_arr_base));
    CRT__memcpy(&target_info, &scene_bytes[0x920U], sizeof(target_info));
    CRT__memcpy(&pin_count, &layout_arr_base[(area_idx * 0x58) + 0x2C], sizeof(pin_count));
    CRT__memcpy(&target_flags, &target_info[0x14U], sizeof(target_flags));

    if ((target_flags << 7) == 0U) {
        EnbDebugQuad_DrawBox(&scene_bytes[0x3D0U], viewport_raw, 1);
        return;
    }

    EnbMenuWidget_SetPtmf48Mode(enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], 0x2D), 2);
    for (idx = 0; idx < pin_count; idx++) {
        EnbMenuWidget_SetPtmf48Mode(enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], idx + 0x28), 2);
    }
    for (idx = pin_count; idx < 4; idx++) {
        u8 *widget = enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], idx + 0x28);

        CRT__memcpy(&widget[0x48U], gEnbGp_State_41, 0x0CU);
    }

    EnbDebugQuad_DrawBox(&scene_bytes[0x3D0U], viewport_raw, 0);
    EnbMenu_PreviewModel_Draw(&scene_bytes[0x1C0U], viewport_raw);

    CRT__memcpy(&model_obj, &scene_bytes[0x1C0U], sizeof(model_obj));
    if (model_obj == NULL) {
        return;
    }

    CRT__memcpy(&vp_origin[0], &vp_bytes[0x1E0U], sizeof(s32));
    CRT__memcpy(&vp_origin[1], &vp_bytes[0x1E4U], sizeof(s32));
    CRT__memcpy(&names_base, &target_info[0x10U], sizeof(names_base));
    vmd = EnbModelMatrixSlot_GetVmdSlot((EnbModelMatrixRenderSlot *)(void *)&model_obj->sub_vtable_04, 0);
    EnbVmdObject_GetMaterialMatrixByName((EnbVmdObject *)vmd, &local_mat, names_base + (area_idx * 0x80));
    enb_preview_dbg_build_view_matrix(viewport_raw, &local_mat);

    CRT__memcpy(&pins_base, &layout_arr_base[(area_idx * 0x58) + 0x28], sizeof(pins_base));
    for (idx = 0; idx < pin_count; idx++) {
        const u8 *pin_entry = pins_base + (idx * 0x70);
        EnbVec4f pin_pos;
        u8 *pin_widget;

        CRT__memcpy(&pin_pos.x, &pin_entry[0x30U], sizeof(f32));
        CRT__memcpy(&pin_pos.y, &pin_entry[0x34U], sizeof(f32));
        CRT__memcpy(&pin_pos.z, &pin_entry[0x38U], sizeof(f32));
        pin_pos.w = 1.0f;
        enb_preview_dbg_project_pos((const EnbMat44 *)(const void *)&vp_bytes[0x160U],
                                    &pin_pos,
                                    vp_origin,
                                    screen_pos,
                                    NULL);
        pin_widget = enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], idx + 0x28);
        EnbMenuWidget_SetPosCentered(pin_widget, screen_pos);
    }

    CRT__memcpy(&target_pos, &scene_bytes[0x930U], sizeof(target_pos));
    enb_preview_dbg_project_pos((const EnbMat44 *)(const void *)&vp_bytes[0x160U],
                                &target_pos,
                                vp_origin,
                                screen_pos,
                                &screen_z);
    (void)screen_z;
    marker_widget = enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], 0x2D);
    CRT__memcpy(&marker_h, &marker_widget[0x44U], sizeof(marker_h));
    screen_pos[1] = (s32)((f32)screen_pos[1] - ((f32)marker_h / 2.0f));
    EnbMenuWidget_SetPosCentered(marker_widget, screen_pos);
    EnbMenuWidget_DrawQuadThunk(marker_widget, viewport_raw);

    for (idx = 0; idx < pin_count; idx++) {
        EnbMenuWidget_DrawQuadThunk(enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], idx + 0x28),
                                    viewport_raw);
    }
}

/* 0x0021F8D0 */
void EnbPreviewScene_SubmitOrder(void *scene_raw) {
    u8 *scene_bytes = scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &scene_bytes[0x04U]);
    EnbSceneMgr_DrawStack(scene_raw);
}

/* 0x0021F910 */
void EnbPreviewScene_SyncMarkers(void *scene_raw, void *pad_input, f32 dt) {
    u8 *scene_bytes = scene_raw;
    const u8 *layout_arr_base = NULL;
    s32 area_idx = 0;
    s32 pin_count = 0;
    const u8 *pins_base = NULL;
    s32 idx;
    EnbPreviewModelMenu *preview;

    preview = (EnbPreviewModelMenu *)(void *)&scene_bytes[0x1C0U];
    if (preview->obj_00 == NULL) {
        return;
    }

    CRT__memcpy(&area_idx, &scene_bytes[0x1310U], sizeof(area_idx));
    EnbMenu_PreviewModel_Select(preview, area_idx);

    CRT__memcpy(&layout_arr_base, &scene_bytes[0x1378U], sizeof(layout_arr_base));
    CRT__memcpy(&pin_count, &layout_arr_base[(area_idx * 0x58) + 0x2C], sizeof(pin_count));
    CRT__memcpy(&pins_base, &layout_arr_base[(area_idx * 0x58) + 0x28], sizeof(pins_base));
    for (idx = 0; idx < pin_count; idx++) {
        const u8 *pin_entry = pins_base + (idx * 0x70);
        f32 px_f = 0.0f;
        f32 py_f = 0.0f;
        s32 px_i;
        s32 py_i;
        u8 *widget;

        CRT__memcpy(&px_f, &pin_entry[0x30U], sizeof(px_f));
        CRT__memcpy(&py_f, &pin_entry[0x34U], sizeof(py_f));
        px_i = (s32)px_f;
        py_i = (s32)py_f;
        widget = enb_preview_dbg_get_widget_slot(&scene_bytes[0x44CU], idx + 0x28);
        CRT__memcpy(&widget[0x0CU], &px_i, sizeof(px_i));
        CRT__memcpy(&widget[0x10U], &py_i, sizeof(py_i));
    }

    EnbMenu_PreviewModel_Update(preview, pad_input, dt);
}

/* 0x0021FB60 */
void EnbPreviewScene_Step(void *scene_raw, void *pad_input, f32 dt) {
    u8 *scene_bytes = scene_raw;
    s32 exit_flag = 0;
    u32 fade_state = 0U;
    u32 btn_pressed = 0U;
    u32 btn_mask = 0U;
    u32 held;

    EnbGhostScene_StepCam(scene_raw, pad_input, dt);
    CRT__memcpy(&exit_flag, &scene_bytes[0x18U], sizeof(exit_flag));
    if (exit_flag > 0) {
        return;
    }

    EnbDebugInput_PollPad(&scene_bytes[0x8E0U], pad_input, dt);
    CRT__memcpy(&fade_state, &scene_bytes[0x8DCU], sizeof(fade_state));

    if (fade_state == ((1U << 31) | 2U)) {
        if (EnbMenuFade_StepTimer(&scene_bytes[0x794U], dt) != 0) {
            enb_preview_dbg_fade_step_bg(scene_raw, dt);
            return;
        }
        CRT__memset(&scene_bytes[0x8DCU], 0, sizeof(u32));
        return;
    }

    if (fade_state == ((1U << 31) | 1U)) {
        if (EnbMenuFade_StepTimer(&scene_bytes[0x794U], dt) != 0) {
            enb_preview_dbg_fade_step_bg(scene_raw, dt);
            return;
        }
        {
            const u8 *slot = EnbCursorGrid_GetCurrentSlot(&scene_bytes[0x1308U]);
            s32 area_idx = 0;
            u32 slot_tag = 0U;

            CRT__memcpy(&slot_tag, &slot[0x70U], sizeof(slot_tag));
            CRT__memcpy(&area_idx, &scene_bytes[0x1310U], sizeof(area_idx));
            CRT__memcpy(&scene_bytes[0x1034U], &area_idx, sizeof(area_idx));
            CRT__memcpy(&scene_bytes[0x1038U], &slot_tag, sizeof(slot_tag));
            EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)scene_raw,
                                         (EnbSceneController *)(void *)&scene_bytes[0x944U],
                                         0);
        }
        CRT__memset(&scene_bytes[0x8DCU], 0, sizeof(u32));
        return;
    }

    if (fade_state == 1U) {
        if (EnbMenuFade_StepTimer(&scene_bytes[0x794U], dt) != 0) {
            enb_preview_dbg_fade_step_bg(scene_raw, dt);
            EnbPreviewScene_SyncMarkers(scene_raw, &scene_bytes[0x8E0U], dt);
            return;
        }
        EnbMenuFade_Start(&scene_bytes[0x794U], &scene_bytes[0x3D0U], (1U << 31) | 3U);
        EnbTitlePanel_SetSlotsActive(&scene_bytes[0x3D0U], 1U);
        CRT__memset(&scene_bytes[0x8DCU], 0, sizeof(u32));
        return;
    }

    if (fade_state == 2U) {
        if (EnbMenuFade_StepTimer(&scene_bytes[0x794U], dt) != 0) {
            enb_preview_dbg_fade_step_bg(scene_raw, dt);
            return;
        }
        EnbGhostCamSub_SendCmd(scene_raw, 0);
        CRT__memset(&scene_bytes[0x8DCU], 0, sizeof(u32));
        return;
    }

    CRT__memcpy(&btn_pressed, &scene_bytes[0x8E8U], sizeof(btn_pressed));
    CRT__memcpy(&btn_mask, &scene_bytes[0x918U], sizeof(btn_mask));
    held = btn_pressed & btn_mask;

    if ((held & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbMenuFade_Start(&scene_bytes[0x794U], &scene_bytes[0x3D0U], 2U);
        EnbTitlePanel_SetSlotsActive(&scene_bytes[0x3D0U], 0U);
        return;
    }

    if ((held & 0x4000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x0F, 1.0f);
        EnbMenuFade_Start(&scene_bytes[0x794U], &scene_bytes[0x3D0U], (1U << 31) | 1U);
        EnbTitlePanel_SetSlotsActive(&scene_bytes[0x3D0U], 0U);
        return;
    }

    EnbTitleViewport_StepUpdate(&scene_bytes[0x3D0U], &scene_bytes[0x8E0U], dt);
    EnbPreviewScene_SyncMarkers(scene_raw, &scene_bytes[0x8E0U], dt);
}
