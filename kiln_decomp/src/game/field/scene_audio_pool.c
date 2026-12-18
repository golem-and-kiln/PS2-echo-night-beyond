#include "field/scene_audio_pool.h"
#include "game_protos.h"
#include "globals.h"
#include "menu/hud_meter_core.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_scene_pool_ensure_arena(void *guard_node) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, guard_node);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_scene_destroy_slot(EnbSceneDestructibleObj *obj) {
    if (obj != NULL) {
        obj->vtable->destroy(obj, 1);
    }
}

/* 0x001CE030 */
void EnbSceneRefHandle_FromSoundMgr(void *ref_handle, void *sfx_mgr) {
    EnbSceneSfxRefHandle *out_handle = ref_handle;
    EnbSceneSfxManagerView *mgr = sfx_mgr;
    s32 count = mgr->emitter_count;
    s32 i;

    for (i = 0; i < count; i++) {
        EnbSceneSfxEmitterSlot *slot = &mgr->emitters[i];
        if (EnbSfxEmitter_IsEmpty(slot) != 0U && slot->ref_count == 0) {
            out_handle->target = slot;
            slot->ref_count += 1;
            return;
        }
    }
    out_handle->target = NULL;
}

/* 0x001CEDE0 */
void EnbSceneAudioPool_Bind(void *emitter_handle, const void *ref_handle) {
    EnbSceneSfxRefHandle *dst = emitter_handle;
    const EnbSceneSfxRefHandle *src = ref_handle;
    EnbSceneSfxEmitterSlot *cur = dst->target;

    if (cur != NULL) {
        cur->ref_count -= 1;
        if (cur->ref_count < 0) {
            u8 *assert_once = (u8 *)kEnbRoData_Table_65;
            if (*assert_once != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_SfxEmitter_h_2,
                    0x25,
                    kEnbStr_SfxEmitter_RefCount_d);
                *assert_once = ((u8)keep == 1U) ? 1U : 0U;
            }
        }
        dst->target = NULL;
    }

    dst->target = src->target;
    if (dst->target != NULL) {
        dst->target->ref_count += 1;
    }
}

/* 0x001CEE90 */
void EnbSceneAudioPool_Clear(void *audio_pool) {
    EnbSceneSfxRefHandle *handle = audio_pool;

    if (handle->target != NULL) {
        EnbSfxEmitter_Cleanup(handle->target);
    }
}

/* 0x001CEEC0 */
void EnbSceneAudioPool_SubmitTag(void *emitter_handle, const void *tag_node) {
    EnbSceneSfxRefHandle *handle = emitter_handle;

    if (handle->target != NULL) {
        EnbSfxEmitter_PrepareRender(handle->target, (void *)tag_node);
    }
}

/* 0x001CEEF0 */
void EnbSceneAudioPool_Step(void *emitter_handle, f32 dt) {
    EnbSceneSfxRefHandle *handle = emitter_handle;

    if (handle->target != NULL) {
        EnbSfxEmitter_Update(handle->target, dt);
    }
}

/* 0x001D1DC0 */
void EnbSceneVmdModelSlot_Cleanup(void *slot) {
    EnbSceneVmdSlotView *vmd_slot = slot;

    EnbVmdCtrl_CleanupOwned(&vmd_slot->vmd_ctrl);
    EnbSceneDataLoader_BaseCleanup(vmd_slot);
}

/* 0x001D4160 */
void EnbWorldSceneRef_Init(void *scene_ref) {
    EnbWorldSceneRefView *ref = scene_ref;

    ref->active_token = 0U;
    ref->debug_item = NULL;
}

/* 0x001D4170 */
void EnbWorldSceneRef_Cleanup(void *scene_ref) {
    EnbWorldSceneRefView *ref = scene_ref;

    if (ref->debug_item != NULL) {
        EnbSceneTweakerRoot *root = gEnbMenu_VmdDebugRootPtr;
        root->vtable->remove_item(root, ref->debug_item);
    }
    ref->ref_state = 0U;
    ref->active_token = 0U;
    ref->debug_item = NULL;
}

/* 0x001DCDD0 */
void EnbGhostModelSys_AttachScene(void *cam_obj, void *scene_raw) {
    EnbGhostModelSysAttachView *sys = cam_obj;

    sys->scene = scene_raw;
    if (gEnbBss_Buffer_365 == 0) {
        u32 scope_tag = 0U;
        void *folder;

        EnbMemTracker_TagPtr(&scope_tag, (const char *)kEnbRoData_Table_2177);
        folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, (const char *)kEnbRoData_Table_2178);
        EnbShadowDebug_BuildMenu(sys, folder);
        gEnbBss_Buffer_365 = 1;
        EnbMemTracker_DetachScope(&scope_tag, -1);
    }
}

/* 0x001DDD90 */
void *EnbStartCheckScene_Construct(void *scene_raw) {
    EnbStartCheckSceneView *scene = scene_raw;

    enb_scene_destroy_slot(scene->sub_a);
    enb_scene_destroy_slot(scene->sub_b);
    if (scene->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_pushed = 0U;
    }
    EnbFileBindHandle_Reset(scene->bind_handle);
    scene->sub_a = NULL;
    scene->sub_b = NULL;
    return scene_raw;
}

/* 0x001DFD80 */
void *EnbFromLogoScene_Construct(void *scene_raw) {
    EnbFromLogoSceneView *scene = scene_raw;

    enb_scene_destroy_slot(scene->game_over);
    enb_scene_destroy_slot(scene->ending);
    enb_scene_destroy_slot(scene->event_mgr);
    enb_scene_destroy_slot(scene->obj_vision);
    enb_scene_destroy_slot(scene->drama_scene);
    enb_scene_destroy_slot(scene->monitor_scene);
    enb_scene_destroy_slot(scene->sub_game);
    enb_scene_destroy_slot(scene->world);
    EnbTitleSceneManager_Construct(scene->stay_sub, NULL);
    scene->world = NULL;
    scene->sub_game = NULL;
    scene->monitor_scene = NULL;
    scene->drama_scene = NULL;
    scene->obj_vision = NULL;
    scene->event_mgr = NULL;
    scene->ending = NULL;
    scene->game_over = NULL;
    scene->pause_flags = 4U;
    scene->step_ready = 0U;
    return scene_raw;
}

/* 0x001E6900 */
void *EnbMovieScene_Construct(void *scene_raw, s32 mode, s32 flag) {
    EnbMovieSceneView *scene = scene_raw;

    (void)flag;
    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene_raw, 0x6027U);
    scene->vtable = kEnbSceneMgrA_Vtable;
    scene->sub_vtable = kEnbSceneMgrA_ExtVtable;
    scene->vtable = kEnbSceneMgrMain_Vtable;
    scene->sub_vtable = kEnbSceneDrawSlotA_Vtable;
    EnbSceneSwitch_ClearSlots(scene);
    scene->vtable = kEnbMovieScene_Vtable;
    scene->sub_vtable = kEnbMovieScene_SubVtable;
    scene->mode = mode;
    scene->state_a = 0U;
    scene->state_b = 0U;
    scene->state_c = 0U;
    scene->state_d = 0U;
    return scene;
}

/* 0x001E7F60 */
void EnbGhostSceneObj_InitTail(void *obj) {
    EnbGhostSceneObjView *scene_obj = obj;

    sceVu0UnitMatrix(&scene_obj->model_mtx);
    scene_obj->state_token = 0U;
    scene_obj->layout = kEnbRoData_Table_623;
    scene_obj->tex_ctrl = NULL;
    scene_obj->hit_model = NULL;
    scene_obj->manip = NULL;
}

/* 0x001F0480 */
void EnbGhostSceneObj_CleanupTail(void *obj) {
    EnbGhostSceneObjView *scene_obj = obj;

    enb_scene_destroy_slot(scene_obj->tex_ctrl);
    if (scene_obj->manip != NULL) {
        scene_obj->manip->vtable->destroy(scene_obj->manip, 1);
    }
    enb_scene_destroy_slot(scene_obj->hit_model);
    sceVu0UnitMatrix(&scene_obj->model_mtx);
    scene_obj->state_token = 0U;
    scene_obj->layout = kEnbRoData_Table_623;
    scene_obj->tex_ctrl = NULL;
    scene_obj->hit_model = NULL;
    scene_obj->manip = NULL;
}

/* 0x001F05E0 */
void EnbGhostSceneObj_InitFromLayout(void *obj, const void *layout_entry, void *env_layer) {
    EnbGhostSceneObjView *scene_obj = obj;
    const EnbGhostModelLayoutEntry *layout = layout_entry;
    EnbMapObjSlotDataView *slot_data;
    EnbSceneDestructibleObj *tex_ctrl;
    EnbGhostRenderMatrixPair mat_pair;
    EnbMapObjManipObj *manip;
    void *raw_store;

    enb_scene_destroy_slot(scene_obj->tex_ctrl);
    if (scene_obj->manip != NULL) {
        scene_obj->manip->vtable->destroy(scene_obj->manip, 1);
    }
    enb_scene_destroy_slot(scene_obj->hit_model);

    sceVu0UnitMatrix(&scene_obj->model_mtx);
    scene_obj->state_token = 0U;
    scene_obj->layout = kEnbRoData_Table_623;
    scene_obj->tex_ctrl = NULL;
    scene_obj->hit_model = NULL;
    scene_obj->manip = NULL;

    if (strcmp(layout->name, kEnbStr_DUMMY_2) == 0) {
        raw_store = gEnbDraw_DebugListStorage;
        slot_data = EnbStayData_GetMapObjSlot(raw_store, 2);
    } else {
        slot_data = EnbMapEnvLayerA_GetLinkSlotElem(env_layer, layout->slot_idx, layout->elem_idx);
    }

    if (scene_obj->matrix_slot.vtable->load_slot(&scene_obj->matrix_slot, slot_data) == 0) {
        return;
    }

    enb_scene_pool_ensure_arena(gEnbBss_Buffer_432);
    tex_ctrl = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x14, kEnbStr_TextureCtrl);
    if (tex_ctrl != NULL) {
        EnbMapObjScalarFadeSlot_Init(tex_ctrl);
    }
    scene_obj->tex_ctrl = tex_ctrl;
    EnbMapObjAnimGroup_BuildFromModel(scene_obj->tex_ctrl, slot_data->anim_group_res);
    EnbMapObjAnimGroup_SetAllVisible(scene_obj->tex_ctrl, 1);

    if (slot_data->ani_file.chunk_container != NULL) {
        if (EnbAnimCtrl_InitWithMatrices(
                (EnbAnimCtrl *)(void *)scene_obj->anim_ctrl,
                &slot_data->ani_file,
                scene_obj->matrix_slot.matrices,
                scene_obj->matrix_slot.matrix_count) == 0) {
            return;
        }
        if (scene_obj->world_play != NULL && scene_obj->world_play->play_scale > 0.0f) {
            EnbAnimCtrl_PlayClip((EnbAnimCtrl *)(void *)scene_obj->anim_ctrl, 0, 0.0f);
        } else {
            EnbAnimCtrl_PlayClipScaled((EnbAnimCtrl *)(void *)scene_obj->anim_ctrl, 0, 0.0f);
        }
    }

    EnbMat44_ConstructSelf(&mat_pair.local_mtx);
    EnbMat44_ConstructSelf(&mat_pair.world_mtx);
    EnbGhostActor_BuildTransformMatPair(&mat_pair, &layout->pos, &layout->rot);
    EnbMapObjActor_ApplyTransform(scene_obj, &mat_pair.world_mtx);
    scene_obj->vmd_binder.vtable->attach(&scene_obj->vmd_binder, slot_data->vmd_bind_arg);

    if (slot_data->hit_res->hit_model != NULL) {
        EnbHitProbeObj *hit_probe;
        void *hit_raw;

        enb_scene_pool_ensure_arena(gEnbBss_Buffer_432);
        hit_raw = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x10, kEnbStr_CHitModel);
        hit_probe = hit_raw;
        if (hit_probe != NULL) {
            hit_probe->vtable = &kEnbMiBase_Vtable;
            hit_probe->sub_vtable = kEnbDrawBase_Vtable;
            hit_probe->vtable = kEnbGhostRenderHookBase_Vtable;
            hit_probe->sub_vtable = kEnbGhostRenderHookSub_Vtable;
            hit_probe->vtable = gEnbData_Table_289;
            hit_probe->sub_vtable = gEnbData_Table_290;
            hit_probe->span_ctrl = NULL;
            hit_probe->hit_data = NULL;
        }
        EnbHitProbeCtx_AttachDebugPanel(hit_probe, &slot_data->hit_res, scene_obj->matrix_slot.matrices);
        scene_obj->hit_model = hit_raw;
    } else {
        scene_obj->hit_model = NULL;
    }

    scene_obj->layout = layout_entry;
    manip = EnbMemoryArena_OpNewArray(0xECU, kEnbStr_CMapObjectManipulator);
    if (manip != NULL) {
        manip = EnbMapObjSceneObj_Construct(manip, scene_obj);
    }
    scene_obj->manip = manip;
    scene_obj->manip->vtable->init_state(scene_obj->manip);
    scene_obj->vmd_slot = EnbModelMatrixSlot_GetVmdSlot(
        (EnbModelMatrixRenderSlot *)(void *)&scene_obj->matrix_slot,
        5);
    scene_obj->matrices_copy = scene_obj->matrix_slot.matrices;
    scene_obj->matrix_count_copy = scene_obj->matrix_slot.matrix_count;
    scene_obj->tail_sub.vtable->attach(&scene_obj->tail_sub, scene_obj->matrix_slot.parent);
}

/* 0x001FF010 */
void EnbSceneArchive_LoadStayDataTables(void *stay_res) {
    EnbStayResHolderView *res = stay_res;
    char buf_a[0x110];
    char buf_b[0x110];
    char buf_c[0x110];
    char buf_d[0x110];
    const char *path_b;
    const char *path_c;
    const char *path_d;

    (void)EnbPathStatic_Format(buf_a, 1, (const char *)kEnbRoData_Table_743);
    path_b = EnbPathStatic_Format(buf_b, 1, (const char *)kEnbRoData_Table_745);
    EnbSceneResList_LoadFile(&res->sub_40, path_b, 0);
    path_c = EnbPathStatic_Format(buf_c, 1, (const char *)kEnbRoData_Table_744);
    EnbFmgTextBank_Load(&res->tex_buf, path_c, (void *)(sptr)1);
    path_d = EnbPathStatic_Format(buf_d, 1, (const char *)kEnbRoData_Table_746);
    EnbMenuLayout_LoadIni(&res->sub_b0, path_d);
}

/* 0x001FFE00 */
void EnbTitleSceneMgr_SubmitOverlay(void *render_ctx) {
    EnbTitleRenderCtxView *ctx = render_ctx;
    void *raw_sys = gEnbDebug_OverlayDrawSysPtr;
    EnbOverlaySysTexView *sys = raw_sys;

    EnbGsTex_UploadImageAndClut(ctx->cursor, sys->tex_desc, 1U);
}

/* 0x00202830 */
void EnbSceneTable7cSub_Cleanup(void *sub_raw) {
    EnbGhostTable7cSub *sub = sub_raw;

    if (sub->entries_1c.owned != 0U) {
        CRT____destroy_new_array3(
            sub->entries_1c.data,
            EnbGhostRegionEntryB_Destroy,
            EnbMi3Obj_DeleteThunk,
            0);
        sub->entries_1c.owned = 0U;
    }
    sub->entries_1c.data = NULL;
    sub->entries_1c.capacity = 0;
    EnbOwnedMemBuf_Clear(&sub->mem_buf_0c);
    sub->tail_state_a = 0U;
    sub->tail_state_b = 0U;
    sub->header_state_a = 0U;
    sub->header_state_b = 0U;
}

/* 0x002081A0 */
void EnbOverlayFont_SetSpacing(f32 sx, f32 sy) {
    EnbHudFontCtx *ctx = gEnbBss_Buffer_458;

    ctx->glyph_spacing[0] = sx;
    ctx->gap_x = sy;
}

/* 0x00208200 */
void EnbOverlayFont_SetScreenOffset(s32 ox, s32 oy) {
    gEnbBss_Buffer_493 = (void *)(sptr)ox;
    gEnbBss_Buffer_494 = oy;
}

/* 0x00217270 */
void EnbPlayerStress_AddDirect(void *stress_raw, f32 delta) {
    EnbPlayerStressView *stress = stress_raw;

    stress->stress_val += delta;
}

/* 0x00219AE0 */
s32 Crt_PureVirtualCallTrap(void *obj, s32 a1, s32 a2, s32 a3, s32 a4) {
    EnbAfxCmdTargetObj *target = obj;
    u32 sig_hi = 0U;
    u32 sig_lo = (u32)a2;
    const EnbAfxMsgMap *msg_map;

    if (a2 != -1) {
        sig_hi = ((u32)a2 >> 16) & 0xFFFFU;
        sig_lo = (u32)a2 & 0xFFFFU;
    }
    if (sig_hi == 0U) {
        sig_hi = 0x111U;
    }

    msg_map = target->vtable->get_msg_map(target);
    while (msg_map != NULL) {
        const EnbAfxMsgMapEntry *entry = msg_map->entries;

        while (entry->msg != 0U) {
            if (entry->msg == sig_hi &&
                entry->code == sig_lo &&
                (u32)a1 >= entry->id_min &&
                (u32)a1 <= entry->id_max) {
                break;
            }
            entry++;
        }

        if (entry->msg != 0U) {
            if ((u8)EnbVoiceScene_DispatchGhostCmd(
                    target,
                    (void *)(sptr)a1,
                    (void *)(sptr)sig_lo,
                    entry->ptmf_words,
                    (void *)(sptr)a3,
                    (s32)entry->sig_type,
                    (void *)(sptr)a4) != 0U) {
                return 1;
            }
        }
        msg_map = msg_map->base_map;
    }

    return 0;
}

/* 0x0022AB80 */
void EnbSceneCamTimer_Tick(void *timer_raw, void *viewport_raw) {
    EnbSceneCamTimerView *timer = timer_raw;

    if (timer->active != 0U) {
        EnbDebugQuad_DrawBox(timer->quad_node, viewport_raw, 1);
    }
}

/* 0x0022ABB0 */
void EnbSceneCamFile_Update(void *file_raw, f32 dt) {
    EnbSceneCamFileView *file = file_raw;

    if (file->loaded == 0U) {
        return;
    }

    if (gEnbGp_State_31 == 0) {
        EnbSpriteDrawConfig *pad_cfg = (EnbSpriteDrawConfig *)(void *)gEnbGp_State_30;

        EnbPadSpriteCfg_Construct(pad_cfg);
        if (gEnbPad_DefaultSpriteCfgInit == 0U) {
            EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
            gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
            Crt_InternalHelper_103(&gEnbPad_DefaultSpriteCfg, EnbPadDefaultSprite_Destroy, gEnbBss_Buffer_606);
            gEnbPad_DefaultSpriteCfgInit = 1U;
        }
        EnbPadSpriteCtrl_AttachSprite(pad_cfg, &gEnbPad_DefaultSpriteCfg, 0, 0);
        Crt_InternalHelper_103(pad_cfg, EnbPadSpriteCfg_BaseDestroy, gEnbBss_Buffer_605);
        gEnbGp_State_31 = 1;
    }

    EnbTitleViewport_PollAndStep(file->res_list, dt);
}

/* 0x0022ACB0 */
void EnbSceneCamFile_Clear(void *file_raw) {
    EnbSceneCamFileView *file = file_raw;

    EnbSceneResList_Cleanup(file->res_list);
    file->loaded = 0U;
}

/* 0x0022ACE0 */
s32 EnbSceneCamFile_Load(void *file_raw, const char *path) {
    EnbSceneCamFileView *file = file_raw;
    char path_buf[0x10C];
    u32 scope_tag = 0U;
    EnbFileSystemEx2Obj *fs;

    EnbMemTracker_TagPtr(&scope_tag, (const char *)kEnbRoData_Table_2513);
    EnbPathStatic_Format(path_buf, 1, path);
    if (file->loaded != 0U) {
        EnbSceneResList_Cleanup(file->res_list);
        file->loaded = 0U;
    }

    fs = (EnbFileSystemEx2Obj *)*gEnbFileSystem_ActivePtr;
    if (fs->vtable->file_exists(fs, path_buf) == 0) {
        EnbMemTracker_DetachScope(&scope_tag, -1);
        return 0;
    }

    EnbSceneResList_LoadFromPath(file->res_list, path_buf, 0);
    EnbPath_SetExtension(path_buf, kEnbStr_anm);
    fs = (EnbFileSystemEx2Obj *)*gEnbFileSystem_ActivePtr;
    if (fs->vtable->file_exists(fs, path_buf) != 0) {
        EnbDrawViewport_ProjInit(file->fade_panel);
        EnbMenuLayout_LoadIni(file->fade_panel, path_buf);
        EnbMenuFade_Start(file->fade_panel, file->res_list, 1U);
        EnbTitlePanel_SetSlotsActive(file->res_list, 1U);
    }

    file->loaded = 1U;
    EnbMemTracker_DetachScope(&scope_tag, -1);
    return 1;
}
