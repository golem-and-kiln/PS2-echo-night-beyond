#include "field/scene_world_loader.h"
#include "field/scene_audio_pool.h"
#include "game_protos.h"
#include "globals.h"
#include "menu/hud_meter_core.h"
#include "player/suit_visor.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

typedef union EnbLoaderGhostRouteBuf {
    EnbGhostManipRouteTable route;
    EnbVisorRouteCopyView fields;
} EnbLoaderGhostRouteBuf;

static const char *enb_loader_default_str_arg(sptr imm_val) {
    union {
        sptr imm;
        const char *str;
    } arg;

    arg.imm = imm_val;
    return arg.str;
}

static void enb_loader_ensure_arena(void *guard_node) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, guard_node);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_loader_clear_slot_refs(EnbSceneDataLoaderView *loader) {
    s32 i;

    EnbFmgTextBank_Construct(loader->fmg_bank_a);
    for (i = 0; i < 2; i++) {
        void **slot = EnbSuitVisor_GetSlotPtrAt(loader->slot_ptrs, i);
        if (*slot != NULL) {
            EnbSceneTweakerRoot *root = gEnbMenu_VmdDebugRootPtr;
            slot = EnbSuitVisor_GetSlotPtrAt(loader->slot_ptrs, i);
            root->vtable->remove_item(root, *slot);
        }
    }
    CRT__memset(loader->slot_ptrs, 0, 8U);
}

static void enb_loader_init_name32(char *dst_name) {
    const char *empty_str = kEnbStr_Empty;

    if (empty_str != NULL) {
        char *nul_pos;
        CRT__strncpy(dst_name, empty_str, 0x1FU);
        nul_pos = Crt_InternalHelper_091(dst_name, 0x1F);
        *nul_pos = '\0';
    } else {
        char *nul_pos = Crt_InternalHelper_091(dst_name, 0);
        *nul_pos = '\0';
    }
}

static f32 enb_loader_wrap_min_max_angle(f32 min_rad, f32 *max_rad) {
    f32 limit_rad = -180.0f * kEnbMath_DegToRadF32;
    f32 step_rad = 360.0f * kEnbMath_DegToRadF32;

    while (min_rad < limit_rad) {
        min_rad += step_rad;
        *max_rad += step_rad;
    }
    return min_rad;
}

static void enb_loader_write_lut_words(void *dst_raw, s32 start_idx, s32 count, u32 fixed_val, s32 ramp_alpha) {
    u32 *dst = dst_raw;
    s32 i;

    for (i = 0; i < count; i++) {
        dst[i] = (ramp_alpha != 0) ? (((u32)(start_idx + i) & 0xFFU) << 24) : fixed_val;
    }
}

/* 0x0022E310 */
void *EnbTitleSceneManager_Construct(void *mgr_raw, EnbDocument *doc) {
    EnbTitleSceneMgrView *mgr = mgr_raw;

    (void)doc;
    if (mgr->stream_owned != 0U) {
        CRT____destroy_new_array(mgr->stream_slots, EnbMapEnvStreamSlot_Destroy);
        mgr->stream_owned = 0U;
    }
    mgr->stream_slots = NULL;
    mgr->stream_count = 0U;
    EnbMainGameSceneManager_Construct(mgr->tail_mgr, NULL);
    mgr->tail_state = 0U;
    mgr->active_state = 1U;
    mgr->ready_flag = 0U;
    return mgr_raw;
}

/* 0x002332C0 */
void EnbGhostSceneObj_Cleanup(void *scene_obj) {
    EnbGhostSceneCleanupObj *obj = scene_obj;

    if (obj->sub_c != NULL) {
        obj->sub_c->vtable->release_slot(obj->sub_c, 1);
    }
    if (obj->sub_b != NULL) {
        obj->sub_b->vtable->destroy(obj->sub_b, 1);
    }
    if (obj->sub_a != NULL) {
        obj->sub_a->vtable->destroy(obj->sub_a, 1);
    }
    obj->sub_a = NULL;
    obj->sub_b = NULL;
    obj->sub_c = NULL;
}

/* 0x0023A810 */
void EnbSceneDataLoader_ResetStayStorage(void *loader) {
    EnbSceneDataLoaderView *view = loader;

    CRT__memset(view->slot_ptrs, 0, 8U);
}

/* 0x0023A9D0 */
s32 EnbSceneDataLoader_GetResourceByName(void *loader, const void *out_name, void *in_name) {
    EnbSceneDataLoaderView *view = loader;
    const s8 *bnd_flag = EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0);

    if (*bnd_flag != 0) {
        EnbTaggedTaskDescriptor desc;
        u8 ok;

        EnbTaggedTaskDescriptor_Init(&desc, view->task_param, 1U);
        EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uintptr_t)&desc);
        ok = (u8)EnbFileSystemHandle_LoadFile(&desc, (EnbOwnedMemBuf *)(void *)out_name, in_name, 1);
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        desc.vtable_address = &kEnbMiBase_Vtable;
        return (s32)ok;
    }

    {
        EnbFileSystemEx2Obj *fs = (EnbFileSystemEx2Obj *)*gEnbFileSystem_ActivePtr;
        return fs->vtable->load_file(fs, (EnbOwnedMemBuf *)(void *)out_name, in_name, 1);
    }
}

/* 0x0023AAB0 */
void *EnbSceneDataLoader_PreDestroyHook(void *self_raw) {
    EnbSceneDataLoaderView *loader = self_raw;

    enb_loader_clear_slot_refs(loader);
    return self_raw;
}

/* 0x0023AB40 */
void EnbSceneDataLoader_LoadSaveDataTxt(void *loader) {
    EnbSceneDataLoaderView *view = loader;
    char buf_a[0x110];
    char buf_b[0x110];
    char buf_c[0x110];
    char buf_d[0x110];
    char buf_e[0x110];
    char buf_item[0x110];
    EnbIniTextParser parser;
    EnbOwnedMemBuf ini_buf;
    const char *path_str;
    const s8 *bnd_flag;
    s32 enemy_count;
    s32 idx;
    u32 scope_tag = 0U;
    EnbFileSystemEx2Obj *fs;

    enb_loader_clear_slot_refs(view);
    EnbMemTracker_TagPtr(&scope_tag, (const char *)kEnbRoData_Table_2589);

    path_str = EnbPathStatic_Format(buf_a, 1, kEnbStr_scene_common_ObjDesc_fmg);
    EnbFmgTextBank_Load(view->fmg_bank_a, path_str, (void *)(sptr)1);

    path_str = EnbPathStatic_Format(buf_b, 1, kEnbStr_message_MapName_fmg);
    EnbFmgTextBank_Load(view->fmg_bank_b, path_str, (void *)(sptr)1);

    bnd_flag = EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0);
    if (*bnd_flag != 0) {
        path_str = EnbPathStatic_Format(buf_c, 2, kEnbStr_script_bnd);
        EnbFileBindHandle_LoadFromFs(&view->task_param, path_str);
    }

    path_str = EnbPathStatic_Format(buf_d, 1, kEnbStr_staydata_menu_map_menu_a);
    view->base_vtable->load_menu_map(&view->base_vtable, path_str);

    parser.stream.text_stream.vtable_word = (u32)(uintptr_t)kEnbIniParser_StreamVtable;
    EnbTextStreamStorage_Reset(&parser.stream.text_stream);
    parser.stream.text_stream.vtable_word = (u32)(uintptr_t)kEnbIniParser_Vtable;

    ini_buf.vtable = (const void *)kEnbSceneLinkCursor_Vtable;
    ini_buf.data = NULL;
    ini_buf.size = 0U;
    ini_buf.owned = 0U;
    ini_buf.vtable = (const void *)kEnbReverbIniBuf_Vtable;
    EnbIniTextParser_ResetCursor(&ini_buf);

    path_str = EnbPathStatic_Format(buf_e, 1, kEnbStr_staydata_GhostParam_txt);
    EnbIniParser_OpenFile(&parser, path_str, 1);
    EnbIniParser_SelectSection(&parser, kEnbStr_EnemyData, 0);
    enemy_count = (s32)EnbIniParser_GetU8(&parser, NULL, kEnbStr_EnemyDataNum);

    EnbDynArrayS32_InitWithCapacity(&view->route_ids, enemy_count);
    EnbGhostRouteVec_Init(view->route_vec, enemy_count);

    for (idx = 0; idx < enemy_count; idx++) {
        EnbLoaderGhostRouteBuf tmp_route;
        EnbGhostManipRouteTable copy_route;
        EnbName32 key_buf;
        EnbVisorRouteIter iter;
        s32 ene_id;
        s32 *id_begin;
        s32 *id_end;
        s32 *pos;
        s32 insert_idx;

        EnbIniParser_SelectSection(&parser, (const char *)kEnbRoData_Table_2590, idx);
        ene_id = (s32)(s8)EnbIniParser_GetU8(&parser, enb_loader_default_str_arg(-1), kEnbStr_EneID);
        if (ene_id < 0) {
            continue;
        }

        enb_loader_init_name32(tmp_route.fields.name);
        EnbName32_Format((EnbName32 *)tmp_route.fields.name, (const char *)kEnbRoData_Table_2588, ene_id);

        tmp_route.fields.route_id = (s32)EnbIniParser_GetU8(&parser, NULL, kEnbStr_ResourceID);
        tmp_route.fields.flags = (s32)EnbIniParser_GetU8(&parser, NULL, kEnbStr_Flag);
        tmp_route.fields.vals[0] = EnbIniParser_GetF32(&parser, kEnbStr_BlurRange, NULL, 7.0f);
        tmp_route.fields.vals[1] = EnbIniParser_GetF32(&parser, kEnbStr_BlurHeight, NULL, 2.0f);
        tmp_route.fields.vals[2] = EnbIniParser_GetF32(&parser, kEnbStr_BlackDamage, NULL, 20.0f);
        tmp_route.fields.vals[3] = EnbIniParser_GetF32(&parser, kEnbStr_BogyDamage, NULL, 20.0f);
        tmp_route.fields.vals[4] = EnbIniParser_GetF32(&parser, kEnbStr_QuakeRange, NULL, 10.0f);
        tmp_route.fields.vals[5] =
            EnbIniParser_GetF32(&parser, kEnbStr_SearchAngle, NULL, 90.0f) * kEnbMath_DegToRadF32;
        tmp_route.fields.vals[6] = EnbIniParser_GetF32(&parser, kEnbStr_SearchDistance, NULL, 3.0f);
        tmp_route.fields.vals[7] = EnbIniParser_GetF32(&parser, kEnbStr_SearchHeight, NULL, 4.0f);
        tmp_route.fields.vals[8] = EnbIniParser_GetF32(&parser, kEnbStr_HitRange_0, NULL, 0.5f);
        tmp_route.fields.vals[9] = EnbIniParser_GetF32(&parser, kEnbStr_HitHeight_0, NULL, 0.5f);
        tmp_route.fields.vals[12] =
            EnbIniParser_GetF32(&parser, kEnbStr_EventArea0_MinAngle, NULL, -30.0f) * kEnbMath_DegToRadF32;
        tmp_route.fields.vals[13] =
            EnbIniParser_GetF32(&parser, kEnbStr_EventArea0_MaxAngle, NULL, 30.0f) * kEnbMath_DegToRadF32;
        tmp_route.fields.vals[14] = EnbIniParser_GetF32(&parser, kEnbStr_EventArea0_AcceptDist, NULL, 2.0f);
        tmp_route.fields.vals[15] = EnbIniParser_GetF32(&parser, kEnbStr_EventArea0_Radius, NULL, 1.0f);
        tmp_route.fields.vals[16] = EnbIniParser_GetF32(&parser, kEnbStr_EventArea0_Height, NULL, 2.0f);
        tmp_route.fields.vals[12] = enb_loader_wrap_min_max_angle(
            tmp_route.fields.vals[12],
            &tmp_route.fields.vals[13]);

        EnbName32_FormatArg(&key_buf, kEnbStr_HitRange_d, 1);
        tmp_route.fields.vals[10] =
            EnbIniParser_GetF32(&parser, key_buf.text, NULL, tmp_route.fields.vals[8]);

        EnbName32_FormatArg(&key_buf, kEnbStr_HitHeight_d, 1);
        tmp_route.fields.vals[11] =
            EnbIniParser_GetF32(&parser, key_buf.text, NULL, tmp_route.fields.vals[9]);

        EnbName32_FormatArg(&key_buf, kEnbStr_EventArea_d_MinAngle, 1);
        tmp_route.fields.vals[17] =
            EnbIniParser_GetF32(&parser, key_buf.text, NULL, tmp_route.fields.vals[12] * kEnbMath_RadToDeg) *
            kEnbMath_DegToRadF32;

        EnbName32_FormatArg(&key_buf, kEnbStr_EventArea_d_MaxAngle, 1);
        tmp_route.fields.vals[18] =
            EnbIniParser_GetF32(&parser, key_buf.text, NULL, tmp_route.fields.vals[13] * kEnbMath_RadToDeg) *
            kEnbMath_DegToRadF32;

        EnbName32_FormatArg(&key_buf, kEnbStr_EventArea_d_AcceptDist, 1);
        tmp_route.fields.vals[19] =
            EnbIniParser_GetF32(&parser, key_buf.text, NULL, tmp_route.fields.vals[14]);

        EnbName32_FormatArg(&key_buf, kEnbStr_EventArea_d_Radius, 1);
        tmp_route.fields.vals[20] =
            EnbIniParser_GetF32(&parser, key_buf.text, NULL, tmp_route.fields.vals[15]);

        EnbName32_FormatArg(&key_buf, kEnbStr_EventArea_d_Height, 1);
        tmp_route.fields.vals[21] =
            EnbIniParser_GetF32(&parser, key_buf.text, NULL, tmp_route.fields.vals[16]);

        tmp_route.fields.vals[17] = enb_loader_wrap_min_max_angle(
            tmp_route.fields.vals[17],
            &tmp_route.fields.vals[18]);

        tmp_route.fields.vals[22] = EnbIniParser_GetF32(&parser, kEnbStr_AlphaCamOneDist, NULL, 3.2f);
        tmp_route.fields.vals[23] = EnbIniParser_GetF32(&parser, kEnbStr_AlphaCamZeroDist, NULL, 18.0f);
        tmp_route.fields.vals[24] = EnbIniParser_GetF32(&parser, kEnbStr_AlphaEyeOneDist, NULL, 2.2f);
        tmp_route.fields.vals[25] = EnbIniParser_GetF32(&parser, kEnbStr_AlphaEyeZeroDist, NULL, 2.8f);
        tmp_route.fields.vals[26] = EnbIniParser_GetF32(&parser, kEnbStr_AlphaPolygOneDist, NULL, 20.0f);
        tmp_route.fields.vals[27] = EnbIniParser_GetF32(&parser, kEnbStr_AlphaPolygZeroDist, NULL, 99.0f);

        EnbGhostRouteEntry_CopyFields(&copy_route, &tmp_route.route);

        id_begin = EnbDynArrayS32_GetData(&view->route_ids);
        id_end = EnbDynArrayS32_GetEnd(&view->route_ids);
        pos = Crt_InternalHelper_093(id_begin, id_end, &ene_id);
        insert_idx = (s32)(pos - EnbDynArrayS32_GetData(&view->route_ids));

        if (pos != EnbDynArrayS32_GetEnd(&view->route_ids) && *pos == ene_id) {
            EnbGhostRouteEntry_CopyAssign(
                EnbGhostRouteVec_At(view->route_vec, insert_idx),
                &copy_route);
        } else {
            EnbDynArrayS32_InsertAt(&view->route_ids, insert_idx, &ene_id);
            EnbGhostRouteVec_InsertAt(view->route_vec, insert_idx, &copy_route);
        }

        EnbGhostRouteIter_Init(
            &iter,
            pos,
            EnbGhostRouteVec_Data(view->route_vec) + insert_idx);
    }

    parser.stream.text_stream.vtable_word = (u32)(uintptr_t)kEnbIniParser_Vtable;
    ini_buf.vtable = (const void *)kEnbReverbIniBuf_Vtable;
    EnbOwnedMemBuf_Clear(&ini_buf);
    ini_buf.vtable = (const void *)kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf_Clear(&ini_buf);

    parser.stream.byte_queue.vtable_word = (u32)(uintptr_t)kEnbIniParser_StreamVtable;
    EnbByteQueueStorage_Reset(&parser.stream.byte_queue);

    fs = (EnbFileSystemEx2Obj *)*gEnbFileSystem_ActivePtr;
    path_str = EnbPathStatic_Format(buf_item, 1, kEnbStr_staydata_item_itemparam_);
    if (fs->vtable->load_file(fs, &view->item_buf, path_str, 1) != 0) {
        EnbSceneItemParamHeader *hdr = view->item_buf.data;
        s32 item_count = hdr->count;

        if (view->item_owned != 0U) {
            EnbMemoryArena_Delete(view->item_entries);
            view->item_owned = 0U;
        }
        view->item_entries = hdr->entries;
        view->item_count = item_count;
        view->item_owned = 0U;
    } else {
        if (view->item_owned != 0U) {
            EnbMemoryArena_Delete(view->item_entries);
            view->item_owned = 0U;
        }
        view->item_entries = NULL;
        view->item_count = 0;
    }

    EnbSuitVisor_ClearSlotRefs(view);
    EnbMemTracker_DetachScope(&scope_tag, -1);
}

/* 0x0023BC50 */
void EnbSceneDataLoader_InitWorldTables(void *stay_fog) {
    EnbStayFogDataView *fog = stay_fog;
    char buf_a[0x110];
    char buf_b[0x110];
    char buf_c[0x110];
    const char *path_b;
    const char *path_c;

    (void)EnbPathStatic_Format(buf_a, 1, kEnbStr_PX);
    path_b = EnbPathStatic_Format(buf_b, 1, kEnbStr_pX);
    EnbFmgTextBank_Load(&fog->entry_a, path_b, (void *)(sptr)1);
    path_c = EnbPathStatic_Format(buf_c, 1, (const char *)kEnbRoData_Table_1111);
    EnbFmgTextBank_Load(&fog->entry_b, path_c, (void *)(sptr)1);
}

/* 0x002424B0 */
s32 EnbWorldSoundStream_Pause(void *stream_slot_raw) {
    EnbWorldSoundStreamSlot *slot = stream_slot_raw;

    if (slot->state == 1) {
        slot->state = 2;
        return 1;
    }
    return 0;
}

/* 0x00242770 */
void *EnbMainGameSceneManager_Construct(void *mgr_raw, EnbDocument *doc) {
    EnbMainGameSceneMgrInitView *mgr = mgr_raw;

    (void)doc;
    if (mgr->active_state != 0U) {
        u8 *app_bytes = gEnbEcho3_AppInstancePtr;
        EnbStreamAudioPlayer *audio_player = (EnbStreamAudioPlayer *)(void *)(app_bytes + 0x2650);

        if (audio_player != NULL) {
            EnbStreamAudioPlayer_BeginFadeOut(audio_player, 0.0f);
        }
        mgr->active_state = 0U;
    }
    EnbOwnedMemBuf_Clear(&mgr->buf_a);
    EnbOwnedMemBuf_Clear(&mgr->buf_b);
    mgr->secondary_state = 0U;
    mgr->active_state = 0U;
    mgr->tail_state = 0U;
    return mgr_raw;
}

/* 0x0024B7E0 */
s32 EnbPastVisionCam_SelectScene(void *obj, s32 scene_id) {
    EnbPastVisionCamView *cam = obj;
    EnbPastVisionSceneTable *scene_tbl = (EnbPastVisionSceneTable *)(void *)gEnbGp_State_55;

    if (cam->view != NULL) {
        EnbSceneNode_ClearOwner(cam, cam->view);
        if (cam->view != NULL) {
            cam->view->vtable->destroy(cam->view, 1);
        }
    }
    cam->world_scene = NULL;
    cam->view = NULL;

    if ((u32)scene_id < scene_tbl->count) {
        EnbSceneManifestEntry *entry;
        void *view;

        enb_loader_ensure_arena(gEnbBss_Buffer_727);
        view = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x2710, kEnbStr_PolygScene);
        if (view != NULL) {
            view = EnbDramaView_InitWork(view);
        }
        cam->view = view;
        EnbSceneNode_SetOwner(cam, cam->view);

        entry = &scene_tbl->entries[scene_id];
        cam->world_scene = EnbWorld_SwitchScene(gEnbWorld_ActiveInstance, entry->map_name);
        if (cam->world_scene != NULL && cam->view != NULL) {
            if (EnbDramaView_LoadCutscene(cam->view, entry, scene_id, 0) != 0) {
                return 1;
            }
        }
    } else {
        u8 *assert_once = (u8 *)kEnbRoData_Table_1191;
        if (*assert_once != 0U) {
            s32 keep = EnbDebug_AssertPrompt(
                kEnbStr_EN3_PastVisionScene_cpp,
                0x42,
                (const char *)kEnbRoData_Table_2679,
                scene_id);
            *assert_once = ((u8)keep == 1U) ? 1U : 0U;
        }
    }

    return 0;
}

/* 0x002502D0 */
void EnbSceneDrawHook_Init(void *hook_obj) {
    EnbGhostDrawHook_RegisterDebugTweakers(hook_obj, gEnbMenu_VmdDebugRootPtr);
}

/* 0x00252400 */
void EnbSceneDrawHookSub_Init(void *sub_obj) {
    EnbSceneDrawHookSubObj *sub = sub_obj;

    sub->vtable = kEnbDrawBase_Vtable;
    sub->vtable = kEnbMapEnvGroup_SubA_Vtable;

    if (gEnbBss_Buffer_752 == 0U) {
        enb_loader_write_lut_words(gEnbBss_Buffer_749, 0, 0x80, ((u32)0x81U << 24), 0);
        enb_loader_write_lut_words(gEnbBss_Buffer_750, 0, 1, 0U, 0);
        enb_loader_write_lut_words(gEnbBss_Buffer_751, 0x81, 0x7F, 0U, 1);
        gEnbBss_Buffer_752 = 1U;
    }
}

/* 0x0026E2D0 */
s32 EnbWorldCamCtrl_IsReady(void *cam_ctrl) {
    EnbWorldCamCtrlView *ctrl = cam_ctrl;

    return (ctrl->ready_state == 4U) ? 1 : 0;
}

/* 0x00262170 */
void EnbHudFont_CalcTextBounds(f32 *out_w, f32 *out_h, const void *text_ptr, s32 unused_flag) {
    (void)EnbHudText_MeasureLayout(out_w, out_h, NULL, text_ptr, unused_flag, 0, NULL);
}

/* 0x00262190 */
void EnbHudFont_SyncCursorRange(void *min_ptr, void *max_ptr) {
    f32 cur_x = 0.0f;

    CRT__memcpy(&cur_x, gEnbBss_Buffer_811, sizeof(cur_x));
    CRT__memcpy(min_ptr, &cur_x, sizeof(cur_x));
    CRT__memcpy(max_ptr, &gEnbBss_Buffer_812, sizeof(gEnbBss_Buffer_812));
}

/* 0x002621B0 */
void EnbHudFont_ApplyAlignFlags(u32 flags) {
    EnbHudFontCtx *ctx = gEnbGp_State;

    ctx->align_flags = (u8)((ctx->align_flags & 0xFCU) | ((flags >> 4) & 3U));
    ctx->align_flags = (u8)((ctx->align_flags & 0xF3U) | (((flags >> 6) & 3U) << 2));
    ctx->align_flags = (u8)((ctx->align_flags & 0xEFU) | (((flags >> 8) & 1U) << 4));
}

/* 0x00262230 */
void EnbHudFont_SetCharSpacing(f32 x_gap, f32 y_gap) {
    EnbHudFontCtx *ctx = gEnbGp_State;

    ctx->glyph_spacing[0] = x_gap;
    ctx->gap_x = y_gap;
}
