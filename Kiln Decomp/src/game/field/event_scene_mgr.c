#include "field/event_scene_mgr.h"

#include "boot/memory_arena_core.h"
#include "field/ghost_filter_subscenes.h"
#include "field/ghost_region_dtors.h"
#include "field/ghost_subsystems.h"
#include "field/scene_destructors.h"
#include "field/scene_dispatch_mgr.h"
#include "field/scene_entry_cleanup.h"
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

/* Pending unlifted callees in neighboring swL clusters */
extern void EnbGhostShaderBaseA_CleanupScene(void *scene_raw);                              /* 0x0025CFB0 */
extern void *EnbGhostShaderBaseA_Construct(void *scene_raw, u32 owner_handle);                     /* 0x0025D010 */
extern s32 EnbGhostShaderBaseA_SetParam10(void *scene_raw, s32 val);   /* 0x0025D000 */
extern void *EnbGhostShaderA_Construct(void *scene_raw, u32 owner_handle);             /* 0x0025E520 */
extern s32 EnbGhostShaderA_SetMode(void *scene_raw, s32 mode);   /* 0x0025E4E0 */
extern void *EnbGhostShaderB_Construct(void *scene_raw, u32 owner_handle);             /* 0x0025FEE0 */
extern s32 EnbGhostShaderB_SwitchScene(void *scene_raw, s32 param);   /* 0x0025FE90 */
extern void *EnbGhostClip_Construct(void *scene_raw, u32 owner_handle);                   /* 0x00254D30 */
extern s32 EnbGhostClip_ResetWithOwner(void *scene_raw, void *owner_raw); /* 0x00254C90 */

/* Future swL_c2 functions in draw_viewport_fog.c */
extern void EnbGhostRegionScene_Cleanup(void *scene_raw);                               /* 0x002530E0 */
extern s32 EnbGhostRegionScene_Open(void *scene_raw, void *owner_raw, void *param_raw); /* 0x00253130 */
extern void *EnbGhostRegionScene_Construct(void *scene_raw);                            /* 0x00253150 */
extern void EnbGhostFilterContainer_Cleanup(void *scene_raw);                           /* 0x00253E20 */
extern s32 EnbGhostFilterContainer_Open(void *scene_raw, void *owner_raw, void *param_raw); /* 0x00253E70 */
extern void *EnbGhostFilterContainer_Construct(void *scene_raw);                        /* 0x00253E80 */

static void EnsureMemoryArenaInitialized(void) {
    if ((s8)gEnbMemoryArena_Initialized != 0) {
        return;
    }
    EnbMemoryArena_Construct(&gEnbMemoryArena);
    Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_739);
    gEnbMemoryArena_Initialized = 1;
}

static void DestroyObjectVirtual(void *obj_raw) {
    EnbEventSceneObject *obj = (EnbEventSceneObject *)obj_raw;
    obj->vtable->destroy(obj_raw, 1);
}

static void *AllocSubSceneSlot(s32 size) {
    EnsureMemoryArenaInitialized();
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, size,
                                            (const char *)(const void *)kEnbRoData_Table_2699);
}

static void *CreateSubScene2Arg(s32 size, EnbSubSceneCtor1Fn ctor, EnbSubSceneOpen2Fn open_fn, void *owner_raw) {
    void *obj = AllocSubSceneSlot(size);
    if (obj != NULL) {
        obj = ctor(obj);
    }
    if (obj != NULL && open_fn(obj, owner_raw) != 0) {
        return obj;
    }
    if (obj != NULL) {
        DestroyObjectVirtual(obj);
    }
    return NULL;
}

static void *DestroySubSceneBase(EnbEventSubScene *scene, s16 delete_flag) {
    scene->region_node_vtable = gEnbData_Table_429;
    scene->region_node_vtable = kEnbStaySceneSlot_Vtable;
    scene->region_node_vtable = &kEnbMiBase_Vtable;

    scene->region_bundle.vtable = gEnbData_Table_147;
    EnbGhostRegionTable7c_Destroy(scene->region_bundle.table_7c, -1);
    EnbGhostRegionStream_Destroy(scene->region_bundle.stream, -1);
    EnbGhostRegionEntryAList_Destroy(scene->region_bundle.entry_list, -1);
    EnbGhostZoneNode_Destroy(&scene->region_bundle, 0);

    EnbFromLogoBindSlot_Cleanup(&scene->bind_slot);
    EnbFileSystemHandle_Destroy(scene->bind_slot.fs_handle, -1);
    EnbStayDataEntry_Destroy(scene->bind_slot.stay_entry, -1);
    EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)scene, 0);

    if (delete_flag > 0) {
        EnsureMemoryArenaInitialized();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, scene);
    }
    return scene;
}

/* 0x0024E7F0 */
void *EnbEventSceneMgr_CreateShaderBScene(void *owner_raw, void *param_raw) {
    void *obj = AllocSubSceneSlot(0x1054);
    (void)param_raw;
    if (obj != NULL) {
        obj = EnbGhostShaderB_Construct(obj, 0x610BU);
    }
    if (obj != NULL && EnbGhostShaderB_SwitchScene(obj, (s32)(sptr)owner_raw) != 0) {
        return obj;
    }
    if (obj != NULL) {
        DestroyObjectVirtual(obj);
    }
    return NULL;
}

/* 0x0024E900 */
void *EnbEventSceneMgr_CreateShaderAScene(void *owner_raw, void *param_raw) {
    void *obj = AllocSubSceneSlot(0x68C);
    (void)param_raw;
    if (obj != NULL) {
        obj = EnbGhostShaderA_Construct(obj, 0x610BU);
    }
    if (obj != NULL && EnbGhostShaderA_SetMode(obj, (s32)(sptr)owner_raw) != 0) {
        return obj;
    }
    if (obj != NULL) {
        DestroyObjectVirtual(obj);
    }
    return NULL;
}

/* 0x0024EA10 */
void *EnbEventSceneMgr_CreateShaderCScene(void *owner_raw, void *param_raw) {
    void *obj = AllocSubSceneSlot(0x6C0);
    (void)param_raw;
    if (obj != NULL) {
        obj = EnbGhostShaderBaseA_Construct(obj, 0x610BU);
    }
    if (obj != NULL && EnbGhostShaderBaseA_SetParam10(obj, (s32)(sptr)owner_raw) != 0) {
        return obj;
    }
    if (obj != NULL) {
        DestroyObjectVirtual(obj);
    }
    return NULL;
}

/* 0x0024EB20 */
void *EnbGhostShaderBase_Destroy(void *scene_raw, s16 delete_flag) {
    EnbEventSubScene *scene = (EnbEventSubScene *)scene_raw;
    if (scene == NULL) {
        return NULL;
    }
    scene->vtable = gEnbData_Table_592;
    scene->sub_vtable = gEnbData_Table_593;
    EnbGhostShaderBaseA_CleanupScene(scene);

    scene->shader_node_vtable = gEnbData_Table_424;
    scene->shader_node_vtable = gEnbData_Table_429;
    scene->shader_node_vtable = kEnbStaySceneSlot_Vtable;
    scene->shader_node_vtable = &kEnbMiBase_Vtable;
    return DestroySubSceneBase(scene, delete_flag);
}

/* 0x0024ECE0 */
void *EnbEventSceneMgr_CreateFilterContainerScene(void *owner_raw, void *param_raw) {
    void *obj = AllocSubSceneSlot(0x710);
    if (obj != NULL) {
        obj = EnbGhostFilterContainer_Construct(obj);
    }
    if (obj != NULL && EnbGhostFilterContainer_Open(obj, owner_raw, param_raw) != 0) {
        return obj;
    }
    if (obj != NULL) {
        DestroyObjectVirtual(obj);
    }
    return NULL;
}

/* 0x0024EDF0 */
void *EnbGhostFilterContainer_Destroy(void *scene_raw, s16 delete_flag) {
    EnbEventSubScene *scene = (EnbEventSubScene *)scene_raw;
    if (scene == NULL) {
        return NULL;
    }
    scene->vtable = gEnbData_Table_570;
    scene->sub_vtable = gEnbData_Table_571;
    EnbGhostFilterContainer_Cleanup(scene);
    return DestroySubSceneBase(scene, delete_flag);
}

/* 0x0024EF70 */
void *EnbEventSceneMgr_CreateClipScene(void *owner_raw, void *param_raw) {
    void *obj = AllocSubSceneSlot(0x5AC);
    (void)param_raw;
    if (obj != NULL) {
        obj = EnbGhostClip_Construct(obj, 0x610BU);
    }
    if (obj != NULL && EnbGhostClip_ResetWithOwner(obj, owner_raw) != 0) {
        return obj;
    }
    if (obj != NULL) {
        DestroyObjectVirtual(obj);
    }
    return NULL;
}

/* 0x0024F080 */
void *EnbEventSceneMgr_CreateRegionScene(void *owner_raw, void *param_raw) {
    void *obj = AllocSubSceneSlot(0x618);
    if (obj != NULL) {
        obj = EnbGhostRegionScene_Construct(obj);
    }
    if (obj != NULL && EnbGhostRegionScene_Open(obj, owner_raw, param_raw) != 0) {
        return obj;
    }
    if (obj != NULL) {
        DestroyObjectVirtual(obj);
    }
    return NULL;
}

/* 0x0024F190 */
void *EnbGhostRegionScene_Destroy(void *scene_raw, s16 delete_flag) {
    EnbEventSubScene *scene = (EnbEventSubScene *)scene_raw;
    if (scene == NULL) {
        return NULL;
    }
    scene->vtable = gEnbData_Table_567;
    scene->sub_vtable = gEnbData_Table_568;
    EnbGhostRegionScene_Cleanup(scene);
    return DestroySubSceneBase(scene, delete_flag);
}

/* 0x0024F300 */
void *EnbEventSceneMgr_CreateGhostFilterAltScene(void *owner_raw, void *param_raw) {
    (void)param_raw;
    return CreateSubScene2Arg(0x6C8, EnbGhostFilterAlt_Construct, EnbGhostFilterAlt_StartTransition, owner_raw);
}

/* 0x0024F410 */
void *EnbEventSceneMgr_CreateGhostFilterScene(void *owner_raw, void *param_raw) {
    (void)param_raw;
    return CreateSubScene2Arg(0x6C0, EnbGhostFilter_Construct, EnbGhostFilter_StartTransition, owner_raw);
}

/* 0x0024F520 */
void *EnbEventSceneMgr_CreateSolarPanelScene(void *owner_raw, void *param_raw) {
    (void)param_raw;
    return CreateSubScene2Arg(0x6D8, EnbSolarPanelScene_Construct, EnbSolarPanelScene_OpenScene, owner_raw);
}

/* 0x0024F630 */
void *EnbEventSceneMgr_CreateGhostFilterSubScene(void *owner_raw, void *param_raw) {
    (void)param_raw;
    return CreateSubScene2Arg(0x610, EnbGhostFilterSubScene_Construct, EnbGhostFilterSub_StartTransition, owner_raw);
}

/* 0x0024F740 */
s32 EnbEventSceneMgr_CancelCmd(void *event_mgr_raw) {
    EnbGhostCamSub_SendCmd(event_mgr_raw, 0);
    return 1;
}

/* 0x0024F760 */
s32 EnbEventSceneMgr_DispatchMenuCmd(void *event_mgr_raw, const void *cmd_pair_raw) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    const EnbEventSceneCmdPair *cmd_pair = (const EnbEventSceneCmdPair *)cmd_pair_raw;
    if (cmd_pair == NULL) {
        return 0;
    }
    return EnbPlayerCtrlSub_OpenMenuByCmd(mgr->stay_sub, cmd_pair->cmd_id, (void *)(uptr)cmd_pair->cmd_arg_addr);
}

/* 0x0024F7A0 */
void EnbEventSceneMgr_Close(void *event_mgr_raw) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    EnbGhostScene_ClearAndReset(mgr);
    if (mgr->active_scene != NULL) {
        DestroyObjectVirtual(mgr->active_scene);
    }
    mgr->active_scene = NULL;
}

/* 0x0024F7F0 */
void EnbEventSceneMgr_DrawHud(void *event_mgr_raw, void *viewport_raw) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    EnbPlayerCtrlSub_DrawHud(mgr->stay_sub, viewport_raw);
}

/* 0x0024F800 */
void EnbEventSceneMgr_EnqueueDraw(void *event_mgr_raw) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    EnbSceneMgr_DrawStack(mgr);
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &mgr->base.sub_vtable_04);
}

/* 0x0024F840 */
void EnbEventSceneMgr_Step(void *event_mgr_raw, void *input_raw, f32 dt) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    EnbGhostScene_StepCam(mgr, input_raw, dt);
    EnbPlayerCtrlSub_Step(mgr->stay_sub, input_raw, dt);
}

/* 0x0024F890 */
void EnbEventSceneMgr_Open(void *event_mgr_raw) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    void *entity;

    EnbSceneMgrA_InitSubChannels(mgr);
    entity = EnbWorld_FindEntityById(gEnbWorld_ActiveInstance, mgr->event_type_id);
    if (entity != NULL) {
        EnbEventSceneObject *entity_obj = (EnbEventSceneObject *)entity;
        u32 type_id = entity_obj->vtable->get_type_id(entity);
        void *created = NULL;
        u32 i;

        for (i = 0; i < 0xAU; i++) {
            if (kEnbRoData_Table_1211[i * 2U] == type_id) {
                EnbEventSceneFactoryFn factory = (EnbEventSceneFactoryFn)(uptr)kEnbRoData_Table_1212[i * 2U];
                created = factory(entity, 0);
                break;
            }
        }
        mgr->active_scene = created;
    }

    if (mgr->active_scene != NULL) {
        EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)mgr, (EnbSceneController *)mgr->active_scene, 0);
    }
    EnbPlayerCtrlSub_ClearActive(mgr->stay_sub);
}

/* 0x0024F980 */
s32 EnbEventSceneMgr_BeginEvent(void *event_mgr_raw, void *event_obj) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    EnbEventSceneObject *ev = (EnbEventSceneObject *)event_obj;

    if (mgr->active_scene != NULL) {
        DestroyObjectVirtual(mgr->active_scene);
    }
    mgr->active_scene = NULL;
    mgr->event_type_id = (s32)ev->vtable->get_type_id(event_obj);
    return 1;
}

/* 0x0024F9E0 */
void *EnbEventSceneMgr_Construct(void *event_mgr_raw, void *stay_sub_raw) {
    EnbEventSceneMgr *mgr = (EnbEventSceneMgr *)event_mgr_raw;
    u32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)mgr, 0x610CU);
    mgr->base.vtable = kEnbSceneMgrA_Vtable;
    mgr->base.sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    mgr->base.vtable = kEnbSceneMgrA_BaseVtable;
    mgr->base.sub_vtable_04 = kEnbSceneMgrA_SubVtable;

    mgr->base.sub_10_vtable = kEnbStayEntryBase_Vtable;
    mgr->base.entries_ptr = mgr->base.inline_entries;
    mgr->base.entry_count = 0U;
    mgr->base.entry_cap = 8U;
    mgr->base.sub_10_vtable = kEnbStayEntrySub_Vtable;
    for (i = 0; i < 8U; i++) {
        mgr->base.inline_entries[i].key_word = 0U;
        mgr->base.inline_entries[i].val_word = 0U;
    }

    mgr->base.sub_60_vtable = kEnbStayNodeBase_Vtable;
    mgr->base.nodes_ptr = mgr->base.inline_nodes;
    mgr->base.node_count = 0U;
    mgr->base.node_cap = 0x10U;
    mgr->base.sub_60_vtable = kEnbStayNodeSub_Vtable;

    EnbSceneMgrA_InitSubChannels(mgr);
    mgr->base.vtable = gEnbData_Table_561;
    mgr->base.sub_vtable_04 = gEnbData_Table_562;
    mgr->stay_sub = stay_sub_raw;
    mgr->active_scene = NULL;
    return event_mgr_raw;
}

/* 0x0024FB00 */
const void *EnbEventSceneMgr_GetName(void) {
    return kEnbRoData_Table_2695;
}

/* 0x0024FB10 */
void EnbEventSceneMgr_DrawHudThunk(void *sub_raw, void *viewport_raw) {
    u8 *sub_bytes = (u8 *)sub_raw;
    EnbEventSceneMgr_DrawHud(sub_bytes - offsetof(EnbEventSceneMgr, base.sub_vtable_04), viewport_raw);
}

/* 0x0024FB20 */
void *EnbEventSceneMgr_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *sub_bytes = (u8 *)sub_raw;
    return EnbStaySceneMgr_Destroy(sub_bytes - offsetof(EnbEventSceneMgr, base.sub_vtable_04), delete_flag);
}
