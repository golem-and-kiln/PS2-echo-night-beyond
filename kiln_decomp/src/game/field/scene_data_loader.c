#include "field/scene_data_loader.h"
#include "field/stay_data_ops.h"
#include "field/scene_archive_init.h"
#include "audio/echo_sound_banks.h"
#include "globals.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop
#include "game_protos.h"

static void enb_ensure_arena_registered(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGp_State_242);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_destroy_owned_buf_slot(void *self_raw, const void *leaf_vt, const void *base_vt, s16 delete_flag) {
    EnbStayTypedBufArrayView *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = leaf_vt;
        if (arr->owned != 0U) {
            EnbMemoryArena_Delete(arr->items);
            arr->owned = 0U;
        }
        arr->items = NULL;
        arr->count = 0;

        if (arr->owned != 0U) {
            EnbMemoryArena_Delete(arr->items);
            arr->owned = 0U;
        }
        arr->items = NULL;
        arr->count = 0;
        arr->vtable = base_vt;
    }

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(arr);
    }

    return arr;
}

static void *enb_destroy_new_array_slot(
    void *self_raw,
    const void *leaf_vt,
    const void *base_vt,
    s16 delete_flag
) {
    EnbStayTypedBufArrayView *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = leaf_vt;
        if (arr->owned != 0U) {
            if (arr->items != NULL) {
                void *raw_items = arr->items;
                EnbNewArrayHeader *hdr = raw_items;
                EnbMemoryArena_Delete(hdr - 1);
            }
            arr->owned = 0U;
        }
        arr->items = NULL;
        arr->count = 0;

        if (arr->owned != 0U) {
            if (arr->items != NULL) {
                void *raw_items = arr->items;
                EnbNewArrayHeader *hdr = raw_items;
                EnbMemoryArena_Delete(hdr - 1);
            }
            arr->owned = 0U;
        }
        arr->items = NULL;
        arr->count = 0;
        arr->vtable = base_vt;
    }

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(arr);
    }

    return arr;
}

static void enb_load_stay_ini_textures(EnbStayAssetStoreView *store, void *ini_stream) {
    char path_buf[0x110];
    s32 i;
    s32 count;
    EnbOwnedMemBuf *param_bufs;
    EnbTextureSlot *tex_slots;
    EnbTweakerPropSchema *menu_schemas;
    EnbSceneLoaderBaseView *dbg_models;
    EnbDebugDrawSlotView *dbg_shaders;
    u32 tex_cursor = 0U;

    EnbMemTracker_TagPtr(&store->dbg_menus, kEnbStr_StayTag_Param);
    count = EnbFileIni_GetDataNum(ini_stream, kEnbStr_StayIni_ParamSec);
    EnbSoundParamArray_Alloc(&store->owned_bufs, count, kEnbStr_m_aParam);
    param_bufs = store->owned_bufs.data;
    for (i = 0; i < count; ++i) {
        const char *entry_name = EnbFileIni_GetDataEntryStr(ini_stream, kEnbStr_StayIni_ParamSec, i);
        const char *formatted = EnbPathStatic_Format(path_buf, 1, entry_name);
        void *raw_fs = *gEnbFileSystem_ActivePtr;
        EnbFileSystemEx2Obj *fs = raw_fs;
        fs->vtable->load_file(fs, &param_bufs[i], formatted, 1);
    }
    EnbMemTracker_DetachScope(&store->dbg_menus, -1);

    EnbMemTracker_TagPtr(&store->dbg_shaders, kEnbStr_StayTag_Texture);
    tex_cursor = EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
    tex_cursor += EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U);
    count = EnbFileIni_GetDataNum(ini_stream, kEnbStr_StayIni_TextureSec);
    EnbSceneResourceEntryArray_Alloc(&store->textures, count, kEnbStr_m_aTexture);
    tex_slots = store->textures.data;
    for (i = 0; i < count; ++i) {
        const char *entry_name = EnbFileIni_GetDataEntryStr(ini_stream, kEnbStr_StayIni_TextureSec, i);
        const char *formatted = EnbPathStatic_Format(path_buf, 1, entry_name);
        EnbTextureSlot_LoadFromFile(&tex_slots[i], &tex_cursor, formatted);
    }
    EnbMemTracker_DetachScope(&store->dbg_shaders, -1);

    EnbMemTracker_TagPtr(&store->stay_fog, kEnbStr_StayTag_DbMenuMaker);
    count = EnbFileIni_GetDataNum(ini_stream, kEnbStr_StayIni_MenuSec);
    EnbStayDataEntryArray_Alloc(&store->dbg_menus, count, kEnbStr_m_aDbMenuMaker);
    menu_schemas = store->dbg_menus.data;
    for (i = 0; i < count; ++i) {
        const char *entry_name = EnbFileIni_GetDataEntryStr(ini_stream, kEnbStr_StayIni_MenuSec, i);
        const char *formatted = EnbPathStatic_Format(path_buf, 1, entry_name);
        EnbTweakerPropSchema_Load(&menu_schemas[i], formatted);
    }
    EnbMemTracker_DetachScope(&store->stay_fog, -1);

    EnbMemTracker_TagPtr(&store->stay_res, kEnbStr_StayTag_DbModel);
    count = EnbFileIni_GetDataNum(ini_stream, kEnbStr_StayIni_ModelSec);
    EnbMapEnvLayer_LoadCharaModels(&store->dbg_models, count, kEnbStr_m_aDbMdl);
    EnbDebugShaderArray_Alloc(&store->dbg_shaders, count, kEnbStr_m_aDbMdlShader);
    dbg_models = store->dbg_models.data;
    dbg_shaders = store->dbg_shaders.data;
    for (i = 0; i < count; ++i) {
        const char *entry_name = EnbFileIni_GetDataEntryStr(ini_stream, kEnbStr_StayIni_ModelSec, i);
        const char *formatted = EnbPathStatic_Format(path_buf, 1, entry_name);
        void *model_raw = &dbg_models[i];
        void *shader_raw = &dbg_shaders[i];
        EnbStayResSubSlotView *model_slot = model_raw;
        EnbStayResSubSlotView *shader_slot = shader_raw;

        model_slot->vtable->load_or_bind(model_slot, formatted);
        shader_slot->vtable->load_or_bind(shader_slot, model_slot);
    }
    EnbMemTracker_DetachScope(&store->stay_res, -1);
}

/* 0x0015E030 */
void EnbSceneDataLoader_LoadResourceTxt(void *loader, const char *path) {
    char work_path[0x110];
    char objlist_path[0x110];
    EnbStayIniScopeView scope;
    void *parser_raw = &scope.parser;
    EnbStayAssetStoreView *store = loader;
    void *snd_param;
    void *doc_factory;
    void *world_data;
    EnbStayResHolderView *stay_res;
    EnbStayFogDataView *stay_fog;
    EnbSceneDataLoader *stay_loader;
    EnbEnvRootExtView *env_root;
    EnbEnvTexDescExtView *tex_desc;
    const u8 *clut_src = NULL;
    const void *vt_reverb = kEnbReverbIniBuf_Vtable;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;
    s32 clut_bytes;
    u32 scope_tag_a;
    u32 scope_tag_b;
    u32 scope_tag_c;
    u32 scope_tag_d;

    scope.parser.ini_vtable = kEnbIniParser_StreamVtable;
    {
        EnbTextStreamStorage *ts = parser_raw;
        EnbTextStreamStorage_Reset(ts);
    }
    scope.parser.ini_vtable = kEnbIniParser_Vtable;

    scope.mem_buf.vtable = vt_cur;
    scope.mem_buf.data = NULL;
    scope.mem_buf.size = 0U;
    scope.mem_buf.owned = 0U;
    scope.mem_buf.vtable = vt_reverb;
    EnbIniTextParser_ResetCursor(&scope.mem_buf);

    scope.parser.ini_vtable = gEnbIniParser_ModelLoadVtable;
    EnbFileIni_LoadFromActiveFs(&scope.parser, path);

    enb_load_stay_ini_textures(store, &scope.parser);

    EnbMemTracker_TagPtr(&scope_tag_a, kEnbStr_StayTag_SoundParam);
    {
        const char *fmt_snd = EnbPathStatic_Format(work_path, 1, kEnbStr_sound_soundparam_dat);
        snd_param = EnbMemoryArena_OpNewArray(0x1CU, kEnbStr_SoundParamData);
        if (snd_param != NULL) {
            snd_param = EnbSoundParamData_Construct(snd_param);
        }
        store->sound_param = snd_param;
        EnbSoundParam_LoadAllSoundTxt(snd_param, fmt_snd);
    }
    EnbMemTracker_DetachScope(&scope_tag_a, -1);

    {
        const char *scene_path = EnbPathStatic_Format(work_path, 1, kEnbStr_scene_scenelist_txt);
        const char *poly_path;
        EnbSceneIdTable_LoadFromFile(&store->scene_ids, scene_path);
        poly_path = EnbPathStatic_Format(objlist_path, 8, kEnbStr_polyglist_txt);
        void *raw_manifest = store->scene_manifest;
        EnbSceneManifest_LoadFromFile(raw_manifest, poly_path);
    }

    EnbMemTracker_TagPtr(&scope_tag_b, kEnbStr_StayTag_DocFactory);
    enb_ensure_arena_registered();
    doc_factory = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x94, kEnbStr_CEcho3DocFactory);
    if (doc_factory != NULL) {
        EnbStayDocFactoryView *fac = doc_factory;
        EnbArrayStorage_ConstructZero9(&fac->slot_00);
        EnbArrayStorage_ConstructZero9(&fac->slot_0c);
        EnbArrayStorage_ConstructZero9(&fac->slot_18);
        EnbStayDataNodeBase_Destroy(&fac->arr_24, 0);
        EnbStayOwnedBufBase_Destroy(&fac->arr_40, 0);
        EnbDocDynArrayPair_Construct(&fac->arr_pair_5c);
    }
    store->doc_factory = doc_factory;
    {
        const char *obj_path = EnbPathStatic_Format(objlist_path, 1, kEnbStr_staydata_ObjList_txt);
        const char *fog_path = EnbPathStatic_Format(work_path, 1, kEnbStr_staydata_FogData_ini);
        EnbEventObjectList_LoadIni(store->doc_factory, obj_path, fog_path, &store->scene_ids);
    }
    EnbMemTracker_DetachScope(&scope_tag_b, -1);

    EnbMemTracker_TagPtr(&scope_tag_c, kEnbStr_StayTag_InitSave);
    enb_ensure_arena_registered();
    world_data = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x908, kEnbStr_CWorldData);
    if (world_data != NULL) {
        EnbStayWorldDataView *wd = world_data;
        EnbApp_SetMiBaseVtable(wd);
        wd->vtable = kEnbDocCore_Vtable;
        EnbDocGridSet_Construct(&wd->grid_set);
        EnbDocKeyMap_Construct(&wd->key_map);
        EnbDocPoseMap_Construct(&wd->pose_map);
        EnbStayFogClut_ClearBuffer(&wd->fog_clut);
        EnbDocCore_ClearAll(wd);
    }
    store->world_data = world_data;
    {
        const char *save_path = EnbPathStatic_Format(work_path, 1, kEnbStr_staydata_EN3_SaveData_tx);
        EnbDocCore_InitFromSaveDataIni(store->world_data, save_path);
    }
    EnbMemTracker_DetachScope(&scope_tag_c, -1);

    EnbMemTracker_TagPtr(&scope_tag_d, kEnbStr_StayTag_StayData);
    enb_ensure_arena_registered();
    stay_res = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0xE0, kEnbStr_StayResHolderName);
    if (stay_res != NULL) {
        void *raw_owned_bufs = &stay_res->owned_bufs;
        EnbApp_SetMiBaseVtable(stay_res);
        EnbStayResHolder_SetActive(&stay_res->owned_bufs);
        EnbSceneLinkSlot_Reset6(raw_owned_bufs);
        stay_res->vtable = kEnbStayResHolder_Vtable;
        EnbSceneNameBuf_Construct(&stay_res->tex_buf);
        EnbGhostWorldRegionNode_Destroy(&stay_res->sub_40, 0);
        EnbStaySlotB0_Construct(&stay_res->sub_b0);
    }
    store->stay_res = stay_res;
    EnbSceneArchive_LoadStayDataTables(store->stay_res);
    EnbMemTracker_DetachScope(&scope_tag_d, -1);

    EnbMemTracker_TagPtr(&scope_tag_d, kEnbStr_StayTag_StayDataAlt);
    enb_ensure_arena_registered();
    stay_fog = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x64, kEnbStr_StayFogDataName);
    if (stay_fog != NULL) {
        EnbApp_SetMiBaseVtable(stay_fog);
        EnbSceneResDb_SetActiveFlag(&stay_fog->entry_a);
        stay_fog->vtable = kEnbSceneResourceDatabase_Vtable;
        EnbSceneNameBuf_Construct(&stay_fog->entry_a);
        EnbSceneNameBuf_Construct(&stay_fog->entry_b);
    }
    store->stay_fog = stay_fog;
    EnbSceneDataLoader_InitWorldTables(store->stay_fog);
    EnbMemTracker_DetachScope(&scope_tag_d, -1);

    EnbMemTracker_TagPtr(&scope_tag_c, kEnbStr_StayTag_MainGameStay);
    enb_ensure_arena_registered();
    stay_loader = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0xA40, kEnbStr_MainGameStayName);
    if (stay_loader != NULL) {
        void *raw_loader = stay_loader;
        EnbSceneLoaderBaseView *base_view = raw_loader;

        EnbSceneDataLoader_SetActive(stay_loader);
        stay_loader->vtable = kEnbSceneDataLoader_Vtable;
        EnbSceneArchive_Construct(stay_loader);
        EnbSceneNameBuf_Construct(&base_view->name_970);
        EnbStayNameAndPtrArray_Construct(&base_view->pair_9a0);
        EnbSceneNameBuf_Construct(&base_view->name_9d8);
        EnbArrayStorage_ResetZero9(&base_view->storage_a08);
        EnbSceneLinkCursor_Init(&base_view->buf_a14);
        EnbStayMemBuf_Init(&base_view->buf_a28);
        EnbSceneDataLoader_ResetStayStorage(stay_loader);
    }
    store->stay_loader = stay_loader;
    EnbSceneDataLoader_LoadSaveDataTxt(store->stay_loader);
    EnbMemTracker_DetachScope(&scope_tag_c, -1);

    EnbMemTracker_TagPtr(&scope_tag_c, kEnbStr_StayTag_FogClut);
    {
        void *raw_root = gEnbScene_DefaultEnvRootPtr;
        env_root = raw_root;
        tex_desc = &env_root->scene_tex_holder->fog_tex_desc;
        if (tex_desc->clut_offset != 0U) {
            const u8 *tm2_bytes = tex_desc->tm2_data;
            clut_src = tm2_bytes + 0x20U + tex_desc->clut_offset;
        }
        clut_bytes = EnbGsTex_CalcClutBytes(
            (s32)((tex_desc->tex_psm_word >> 4U) & 0x3FU),
            (s32)((tex_desc->clut_psm_byte >> 3U) & 0xFU)
        );
        EnbOwnedMemBuf_ReallocFormatted(&store->fog_clut_buf, (u32)clut_bytes, kEnbStr_StayTag_FogClut);
        memcpy(store->fog_clut_buf.data, clut_src, (size_t)clut_bytes);
    }
    EnbMemTracker_DetachScope(&scope_tag_c, -1);

    scope.mem_buf.vtable = vt_reverb;
    EnbOwnedMemBuf_Clear(&scope.mem_buf);
    scope.mem_buf.vtable = vt_cur;
    EnbOwnedMemBuf_Clear(&scope.mem_buf);
    scope.parser.ini_vtable = kEnbIniParser_StreamVtable;
    {
        EnbByteQueueStorage *bq = parser_raw;
        EnbByteQueueStorage_Reset(bq);
    }
}

/* 0x0015E9F0 */
void *EnbMapEnvStreamSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbOwnedMemBuf *buf = self_raw;

    const void *vt_cur = kEnbSceneLinkCursor_Vtable;

    if (buf != NULL) {
        buf->vtable = vt_cur;
        EnbOwnedMemBuf_Clear(buf);
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(buf);
    }
    return buf;
}

/* 0x0015EA50 */
void *EnbStayOwnedBufSub_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_owned_buf_slot(
        self_raw,
        kEnbStayOwnedBufSub_Vtable,
        kEnbStayOwnedBufBase_Vtable,
        delete_flag
    );
}

/* 0x0015EB00 */
void *EnbStayDataNodeArray_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_new_array_slot(
        self_raw,
        kEnbStayDataNodeArray_Vtable,
        kEnbStayDataNodeBase_Vtable,
        delete_flag
    );
}

/* 0x0015EBD0 */
void *EnbArrayStorage_ResetZero9(void *arr_raw) {
    EnbArrayStorage *arr = arr_raw;

    arr->data = NULL;
    arr->capacity = 0;
    arr->owned = 0U;
    return arr;
}

/* 0x0015EBF0 */
void *EnbStayNameAndPtrArray_Construct(void *pair_raw) {
    EnbStayDualArrayPairView *pair = pair_raw;

    pair->primary.vtable = &kEnbArrayStorageName32_Vtable;
    pair->primary.vtable = &kEnbDynArrayPtr_Vtable;
    pair->primary.items = NULL;
    pair->primary.count = 0;
    pair->primary.owned = 0U;

    pair->secondary.vtable = kEnbStayPtrArrayBase_Vtable;
    pair->secondary.items = NULL;
    pair->secondary.count = 0;
    pair->secondary.owned = 0U;
    pair->secondary.vtable = kEnbStayPtrArraySub_Vtable;
    return pair;
}

/* 0x0015EC60 */
void *EnbSceneSubList9bc_Destroy(void *self_raw, s16 delete_flag) {
    return enb_destroy_new_array_slot(
        self_raw,
        kEnbStayPtrArraySub_Vtable,
        kEnbStayPtrArrayBase_Vtable,
        delete_flag
    );
}

/* 0x0015ED30 */
void *EnbDynArrayPtr_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbStayTypedBufArrayView *arr = self_raw;

    if ((arr != NULL) && (delete_flag > 0)) {
        arr->vtable = kEnbStayPtrArrayBase_Vtable;
        EnbMemoryArena_DeleteArray(arr);
    }
    return arr;
}
