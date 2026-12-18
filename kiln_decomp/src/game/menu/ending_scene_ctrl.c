#include "menu/ending_scene_ctrl.h"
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

/* Using EnbEndingSceneHost_Destroy from game_protos.h */

static void enb_ending_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_907);
        gEnbMemoryArena_Initialized = 1U;
    }
}

/* 0x002683A0 */
void *EnbEndingScene_Construct(void *scene_raw, void *stay_sub_raw) {
    EnbEndingSceneObj *scene = scene_raw;

    EnbRenderChainBinding_Init(scene_raw, 0x6111U);
    scene->vtable = kEnbSceneMgrMain_Vtable;
    scene->sub_vtable_04 = kEnbSceneDrawSlotA_Vtable;
    EnbSceneSwitch_BeginTransition(scene_raw, NULL, 0.0f, 0.0f);
    scene->vtable = gEnbData_Table_605;
    scene->sub_vtable_04 = gEnbData_Table_606;
    scene->stay_sub_2c = stay_sub_raw;
    scene->slot_30 = 0U;
    scene->slot_34 = 0U;
    scene->slot_38 = 0U;
    scene->slot_40 = 0U;
    scene->slot_3c = 0U;
    scene->slot_44 = 0U;
    return scene;
}

/* 0x00268450 */
const char *EnbEndingScene_GetTypeName(void) {
    const void *raw = kEnbRoData_Table_2824;

    return raw;
}

/* 0x00268460 */
s32 EnbEndingScene_OnExit(void *scene_raw) {
    return EnbGhostCamSub_SendCmd(scene_raw, 0);
}

/* 0x00268470 */
void EnbEndingSceneMgr_OnExit(void *mgr_raw) {
    EnbEndingSceneMgr *mgr = mgr_raw;

    EnbGhostScene_ClearAndReset(mgr);
    if (mgr->drama_view_1bc != NULL) {
        mgr->drama_view_1bc->vtable->destroy(mgr->drama_view_1bc, 1);
    }
    mgr->drama_view_1bc = NULL;
    if (mgr->unload_flag_1b4 != 0U) {
        EnbWorld_UnloadAllScenes(mgr->world_1b8);
    }
}

/* 0x002684D0 */
f32 EnbEndingSceneMgr_Step(void *mgr_raw, void *input_raw, f32 dt) {
    return EnbGhostScene_StepCam(mgr_raw, input_raw, dt);
}

/* 0x002684E0 */
void EnbEndingSceneMgr_OnEnter(void *mgr_raw) {
    EnbEndingSceneMgr *mgr = mgr_raw;
    const EnbEndingCutsceneEntry *const *table_ptr;
    const EnbEndingCutsceneEntry *entry;
    void *view;
    void *scene_obj;
    s32 idx;

    EnbSceneMgrA_InitSubChannels(mgr);
    if (mgr->drama_view_1bc != NULL) {
        mgr->drama_view_1bc->vtable->destroy(mgr->drama_view_1bc, 1);
    }
    mgr->drama_view_1bc = NULL;

    enb_ending_ensure_arena();
    view = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x2710, kEnbStr_CPolygScene);
    if (view != NULL) {
        view = EnbDramaView_InitWork(view);
    }
    mgr->drama_view_1bc = view;

    idx = mgr->cutscene_idx_1b0;
    EnbGhostCamView_PushDefaultPreset(mgr);
    table_ptr = (const void *)gEnbGp_State_55;
    entry = &(*table_ptr)[idx];
    scene_obj = EnbWorld_SwitchScene(mgr->world_1b8, entry->scene_name);
    if (scene_obj != NULL) {
        if (EnbGhostLayout_ApplySpawnIndex(scene_obj, mgr->world_1b8->voice_sub_10, 0) != 0 &&
            mgr->drama_view_1bc != NULL) {
            if (EnbDramaView_LoadCutscene(mgr->drama_view_1bc, entry, (s32)(sptr)scene_obj, 0) != 0) {
                EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)mgr, (EnbSceneController *)mgr->drama_view_1bc, 0);
            }
        }
    }
}

/* 0x00268640 */
void *EnbEndingSceneMgr_Construct(void *mgr_raw, u32 channel_id, void *world_raw, s32 unload_flag) {
    EnbEndingSceneMgr *mgr = mgr_raw;
    s32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)mgr, channel_id);
    mgr->vtable = kEnbSceneMgrMain_Vtable;
    mgr->sub_vtable_04 = kEnbSceneDrawSlotA_Vtable;

    mgr->list_10.vtable = kEnbStayEntryBase_Vtable;
    mgr->list_10.entries = mgr->list_10.inline_entries;
    mgr->list_10.count = 0;
    mgr->list_10.capacity = 8;
    mgr->list_10.vtable = kEnbStayEntrySub_Vtable;
    for (i = 0; i < 8; i++) {
        mgr->list_10.inline_entries[i].scene_ptr = NULL;
        mgr->list_10.inline_entries[i].tag_word = 0U;
    }

    mgr->links_60.vtable = kEnbStayNodeBase_Vtable;
    mgr->links_60.items = mgr->links_60.inline_storage;
    mgr->links_60.count = 0;
    mgr->links_60.capacity = 16;
    mgr->links_60.vtable = kEnbStayNodeSub_Vtable;

    EnbSceneMgrA_InitSubChannels(mgr);
    mgr->vtable = gEnbData_Table_607;
    mgr->sub_vtable_04 = gEnbData_Table_608;
    mgr->unload_flag_1b4 = (u8)unload_flag;
    mgr->world_1b8 = world_raw;
    mgr->drama_view_1bc = NULL;
    mgr->cutscene_idx_1b0 = 0;
    return mgr;
}

/* 0x00268760 */
const char *EnbEndingSceneMgr_GetTypeName(void) {
    const void *raw = kEnbRoData_Table_2821;

    return raw;
}

/* 0x00268770 */
void *EnbEndingSceneMgr_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    u8 *base_ptr = (u8 *)sub_raw - 4;

    return EnbEndingSceneHost_Destroy(base_ptr, delete_flag);
}

/* 0x00268780 */
void *EnbEndingScene_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *base_ptr = (u8 *)sub_raw - 4;

    return EnbEndingSceneMgr_Destroy(base_ptr, delete_flag);
}
