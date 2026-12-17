/* Top-level scene manager lifecycle, destructors, and scene transition thunks. */

#include "field/scene_dispatch_mgr.h"
#include "game_protos.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_scene_dispatch_free_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbSceneMgr_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void *enb_scene_dispatch_alloc_slot0(u32 size, const char *tag) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbSceneMgr_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, (s32)size, tag);
}

static void enb_scene_mgr_base_teardown(void *mgr_raw) {
    EnbSceneDispatchBase *mgr = mgr_raw;

    if (mgr != NULL) {
        mgr->vtable = kEnbSceneMgrA_BaseVtable;
        mgr->sub_vtable_04 = kEnbSceneMgrA_SubVtable;
        mgr->vtable = kEnbSceneMgrA_Vtable;
        mgr->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        {
            void *base_raw = mgr;

            EnbSceneMgrA_ShutdownSubsystems(base_raw, 0);
        }
    }
}

static void enb_scene_mgr_destroy_child_slots(EnbSceneDispatchMgr *mgr) {
    s32 i;

    for (i = 4; i >= 0; i--) {
        EnbBaseSceneDestructible *child = mgr->scenes[i];

        if (child != NULL) {
            child->vtable->destroy(child, 1);
        }
    }
    for (i = 0; i < 5; i++) {
        mgr->scenes[i] = NULL;
    }
}

static void enb_stay_data_sub_cleanup(EnbStayDataFullSub *sub) {
    EnbStayDataTailSub *tail = &sub->tail;

    tail->vtable = kEnbAudioEmitterHolder_Vtable;
    tail->emitter_state = 0U;
    tail->sub_vtable = kEnbGhostActiveSlot_Vtable;
    tail->sub_vtable = kEnbMapGridSlot_Vtable;
    CRT____destroy_arr(sub->voice_memories, EnbVoiceMemory_Destroy, (s32)sizeof(EnbVoiceMemory), 2U);
}

static void enb_owned_mem_buf_teardown(EnbOwnedMemBuf *buf) {
    const void *vt_sub = kEnbPrintOwnedBufSub_Vtable;
    const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
    const void *vt_cur = kEnbSceneLinkCursor_Vtable;

    buf->vtable = vt_sub;
    buf->vtable = vt_base;
    EnbOwnedMemBuf_Clear(buf);
    buf->vtable = vt_cur;
    EnbOwnedMemBuf_Clear(buf);
}

/* 0x001843C0 */
void *EnbEcho3SceneManager_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneDispatchMgr *mgr = self_raw;

    if (mgr != NULL) {
        mgr->base.vtable = kEnbSceneMgrMain_Vtable;
        mgr->base.sub_vtable_04 = kEnbSceneMgrMain_SubVtable;
        enb_scene_mgr_destroy_child_slots(mgr);
        enb_scene_mgr_base_teardown(mgr);
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(mgr);
        }
    }
    return mgr;
}

/* 0x00184570 */
void *EnbStartCheckScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbStartCheckSceneObj *scene = self_raw;

    if (scene != NULL) {
        scene->vtable = kEnbStartCheckScene_Vtable;
        scene->sub_vtable_04 = kEnbStartCheckScene_SubVtable;
        scene->inner_1c0.vtable = kEnbSceneMgrA_Vtable;
        scene->inner_1c0.sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        EnbStartCheckSub_Cleanup(&scene->inner_1c0);
        EnbSceneVmdGroup_Destroy(&scene->vmd_group_820, -1);
        EnbGhostWorldRegionNode_Destroy(&scene->region_node_2d0, -1);
        EnbStaySceneSlotList_Destroy(&scene->stay_list_1d0, -1);
        {
            void *inner_raw = &scene->inner_1c0;

            EnbSceneMgrA_ShutdownSubsystems(inner_raw, 0);
        }

        scene->vtable = kEnbSceneMgrA_BaseVtable;
        scene->sub_vtable_04 = kEnbSceneMgrA_SubVtable;
        scene->sub_vtable_60 = kEnbStayNodeSub_Vtable;
        scene->sub_vtable_60 = kEnbStayNodeBase_Vtable;
        scene->sub_vtable_10 = kEnbStayEntrySub_Vtable;
        scene->sub_vtable_10 = kEnbStayEntryBase_Vtable;
        scene->vtable = kEnbSceneMgrA_Vtable;
        scene->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        {
            void *base_raw = scene;

            EnbSceneMgrA_ShutdownSubsystems(base_raw, 0);
        }
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(scene);
        }
    }
    return scene;
}

/* 0x00184710 */
void *EnbStaySceneSlotList_Destroy(void *self_raw, s16 delete_flag) {
    EnbStaySceneSlotList *list = self_raw;

    if (list != NULL) {
        list->vtable = kEnbStaySceneSlot_Vtable;
        CRT____destroy_arr(list->entries, EnbGhostRegionEntryA_Destroy, (s32)sizeof(EnbGhostRegionEntryA), 2U);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(list);
        }
    }
    return list;
}

/* 0x00184780 */
void *EnbSceneVmdGroup_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbSceneVmdGroup_Vtable;
        obj->vtable_address = kEnbEcho3SceneApp_Vtable;
        obj->vtable_address = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(obj);
        }
    }
    return obj;
}

/* 0x00184840 */
void *EnbFromLogoScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbFromLogoSceneObj *scene = self_raw;

    if (scene != NULL) {
        scene->base.vtable = kEnbFromLogoScene_Vtable;
        scene->base.sub_vtable_04 = kEnbFromLogoScene_SubVtable;
        EnbFromLogoSub_Cleanup(scene);
        EnbFromLogoBindSlot_Cleanup(&scene->bind_slot_2c);
        EnbFileSystemHandle_Destroy(&scene->fs_handle_44, -1);
        EnbStayDataEntry_Destroy(&scene->stay_entry_30, -1);
        enb_scene_mgr_base_teardown(scene);
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(scene);
        }
    }
    return scene;
}

/* 0x00184970 */
void EnbFromLogoBindSlot_Cleanup(void *slot_raw) {
    EnbFromLogoBindSlot *slot = slot_raw;
    void *vm_raw = &gEnbScene_TaskVm;

    if (slot->active_flag != 0U) {
        EnbStackVm_PopWord(vm_raw);
        slot->active_flag = 0U;
    }
    EnbFileBindHandle_Reset(&slot->bind_handle);
}

/* 0x001849B0 */
void *EnbMovieScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbMovieSceneObj *scene = self_raw;

    if (scene != NULL) {
        scene->base.vtable = kEnbMovieScene_Vtable;
        scene->base.sub_vtable_04 = kEnbMovieScene_SubVtable;
        EnbMovieSub_ClearMem(&scene->base);
        enb_owned_mem_buf_teardown(&scene->mem_buf_18);
        {
            void *base_raw = scene;

            EnbSceneMgrA_ShutdownSubsystems(base_raw, 0);
        }
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(scene);
        }
    }
    return scene;
}

/* 0x00184AB0 */
void *EnbTitleSceneManager_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneDispatchBase *mgr = self_raw;

    if (mgr != NULL) {
        mgr->vtable = kEnbTitleSceneMgr_Vtable;
        mgr->sub_vtable_04 = kEnbTitleSceneMgr_SubVtable;
        EnbTitleSub_Cleanup(mgr);
        enb_scene_mgr_base_teardown(mgr);
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(mgr);
        }
    }
    return mgr;
}

/* 0x00184BB0 */
void *EnbMainGameSceneManager_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainGameSceneMgrObj *mgr = self_raw;

    if (mgr != NULL) {
        mgr->base.vtable = kEnbMainGameSceneMgr_Vtable;
        mgr->base.sub_vtable_04 = kEnbMainGameSceneMgr_SubVtable;
        EnbMainGameSub_Cleanup(mgr);

        mgr->stay_sub_34.vtable = kEnbStayDataFull_SubVtable;
        EnbStayFullSub_Reset(&mgr->stay_sub_34);
        EnbStayTailHost_Cleanup(&mgr->stay_sub_34.tail_root);
        enb_stay_data_sub_cleanup(&mgr->stay_sub_34);

        if (mgr->stay_sub_34.stream_owned != 0U) {
            CRT____destroy_new_array(mgr->stay_sub_34.stream_slots, EnbMapEnvStreamSlot_Destroy);
            mgr->stay_sub_34.stream_owned = 0U;
        }
        mgr->stay_sub_34.stream_slots = NULL;
        mgr->stay_sub_34.stream_count = 0;

        enb_scene_mgr_base_teardown(mgr);
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(mgr);
        }
    }
    return mgr;
}

/* 0x00184D80 */
void EnbEcho3SceneManager_GotoTitleA(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[3], 0.5f, 0.5f);
}

/* 0x00184DA0 */
void EnbEcho3SceneManager_GotoFromLogoA(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[1], 0.5f, 0.5f);
}

/* 0x00184DC0 */
void EnbEcho3SceneManager_GotoTitleB(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[3], 0.5f, 0.5f);
}

/* 0x00184DE0 */
void EnbEcho3SceneManager_GotoFromLogoB(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[1], 0.5f, 0.5f);
}

/* 0x00184E00 */
void EnbEcho3SceneManager_GotoMainGame(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[4], 0.5f, 0.5f);
}

/* 0x00184E20 */
void EnbEcho3SceneManager_GotoTitleC(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[3], 0.5f, 0.5f);
}

/* 0x00184E40 */
void EnbEcho3SceneManager_GotoMovie(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[2], 0.5f, 0.5f);
}

/* 0x00184E60 */
void EnbEcho3SceneManager_GotoTitleD(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[3], 0.5f, 0.5f);
}

/* 0x00184E80 */
void EnbEcho3SceneManager_GotoFromLogoCheckFlag(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;
    EnbStartCheckSceneObj *start_check = mgr->scenes[0];
    EnbTitleSceneFlagsView *title_flags = mgr->scenes[3];

    title_flags->mode_flag = (start_check->ready_flag_1b0 == 0U) ? 1U : 0U;
    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[1], 0.5f, 0.5f);
}

/* 0x00184EB0 */
void EnbEcho3SceneManager_UpdateDispatch(void *mgr_raw) {
    EnbSceneSwitch_StepActive(mgr_raw);
}

/* 0x00184EC0 */
void EnbEcho3SceneManager_RebuildAllScenes(void *mgr_raw) {
    EnbSceneDispatchMgr *mgr = mgr_raw;
    u32 scope_slot;
    void *raw_buf;

    enb_scene_mgr_destroy_child_slots(mgr);
    EnbMemTracker_TagPtr(&scope_slot, kEnbStr_EchoNight3_SceneManager);
    EnbSceneSwitch_ClearSlots(mgr);

    raw_buf = enb_scene_dispatch_alloc_slot0(0xDD0U, kEnbStr_CStartCheckScene);
    mgr->scenes[0] = (raw_buf != NULL) ? EnbStartCheckScene_Construct(raw_buf) : NULL;

    raw_buf = enb_scene_dispatch_alloc_slot0(0x58U, kEnbStr_CFromLogoScene);
    mgr->scenes[1] = (raw_buf != NULL) ? EnbFromLogoScene_Construct(raw_buf) : NULL;

    raw_buf = enb_scene_dispatch_alloc_slot0(0x28U, kEnbStr_CMovieScene);
    mgr->scenes[2] = (raw_buf != NULL) ? EnbMovieScene_Construct(raw_buf, 0, 1) : NULL;

    raw_buf = enb_scene_dispatch_alloc_slot0(0x50U, kEnbStr_CTitleSceneManager);
    mgr->scenes[3] = (raw_buf != NULL) ? EnbTitleSceneManager_Construct(raw_buf, mgr->doc_ptr) : NULL;

    raw_buf = enb_scene_dispatch_alloc_slot0(0xD08U, kEnbStr_CMainGameSceneManager);
    mgr->scenes[4] = (raw_buf != NULL) ? EnbMainGameSceneManager_Construct(raw_buf, mgr->doc_ptr) : NULL;

    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[0], 0.5f, 0.5f);
    EnbMemTracker_DetachScope(&scope_slot, -1);
}

/* 0x00185230 */
EnbSceneController *EnbSceneController_Construct(EnbSceneController *ctrl, EnbDocument *doc) {
    EnbSceneDispatchMgr *mgr;
    void *ctrl_raw = ctrl;
    s32 i;

    EnbRenderChainBinding_Init(ctrl_raw, 0x7008U);
    mgr = ctrl_raw;
    mgr->base.vtable = kEnbSceneMgrA_Vtable;
    mgr->base.sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    mgr->base.vtable = kEnbSceneMgrA_BaseVtable;
    mgr->base.sub_vtable_04 = kEnbSceneMgrA_SubVtable;
    EnbSceneSwitch_ClearSlots(mgr);
    mgr->base.vtable = kEnbSceneMgrMain_Vtable;
    mgr->base.sub_vtable_04 = kEnbSceneMgrMain_SubVtable;
    mgr->doc_ptr = doc;
    for (i = 0; i < 5; i++) {
        mgr->scenes[i] = NULL;
    }
    return ctrl;
}

/* 0x001852D0 */
void *EnbSceneStateBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneDispatchBase *mgr = self_raw;

    if (mgr != NULL) {
        enb_scene_mgr_base_teardown(mgr);
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(mgr);
        }
    }
    return mgr;
}

/* 0x001853B0 */
const void *EnbEcho3SceneManager_GetTypeInfo(void) {
    return kEnbSceneMgr_TypeInfo;
}

/* 0x001853C0 */
void *EnbStayDataFullSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbStayDataFullSub *sub = self_raw;

    if (sub != NULL) {
        sub->vtable = kEnbStayDataFull_SubVtable;
        EnbStayFullSub_Reset(sub);
        EnbStayTailHost_Cleanup(&sub->tail_root);
        enb_stay_data_sub_cleanup(sub);

        if (sub->stream_owned != 0U) {
            CRT____destroy_new_array(sub->stream_slots, EnbMapEnvStreamSlot_Destroy);
            sub->stream_owned = 0U;
        }
        sub->stream_slots = NULL;
        sub->stream_count = 0;

        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(sub);
        }
    }
    return sub;
}

/* 0x00185510 */
void *EnbEcho3SceneApp_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbEcho3SceneApp_Vtable;
        obj->vtable_address = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_scene_dispatch_free_slot0(obj);
        }
    }
    return obj;
}

/* 0x001855C0 */
void EnbEcho3SceneManager_InitSubThunk(void *sub_raw) {
    u8 *sub_bytes = sub_raw;
    void *mgr_raw = sub_bytes - sizeof(const void *);

    EnbSceneSwitch_InitActive(mgr_raw);
}

/* 0x001855D0 */
void *EnbEcho3SceneManager_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    u8 *sub_bytes = sub_raw;
    void *mgr_raw = sub_bytes - sizeof(const void *);

    return EnbEcho3SceneManager_Destroy(mgr_raw, delete_flag);
}
