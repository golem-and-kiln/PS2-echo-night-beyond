#include "menu/title_scene_mgr.h"
#include "menu/title_scene_vtables.h"
#include "menu/title_sub_scene.h"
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


static void enb_scene_mgr_free_slot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_373);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void *enb_scene_mgr_alloc_slot0(s32 size, const char *tag_fmt) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_373);
        gEnbMemoryArena_Initialized = 1U;
    }
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, size, tag_fmt);
}

static void enb_scene_mgr_teardown_base(void *obj_raw) {
    u8 *bytes = obj_raw;
    const void **vt00 = obj_raw;
    void *vt04_raw = bytes + 0x04;
    const void **vt04 = vt04_raw;
    void *node_raw = bytes + 0x60;
    const void **node_vt = node_raw;
    void *entry_raw = bytes + 0x10;
    const void **entry_vt = entry_raw;

    *vt00 = kEnbSceneMgrA_BaseVtable;
    *vt04 = kEnbSceneMgrA_SubVtable;
    *node_vt = kEnbStayNodeSub_Vtable;
    *node_vt = kEnbStayNodeBase_Vtable;
    *entry_vt = kEnbStayEntrySub_Vtable;
    *entry_vt = kEnbStayEntryBase_Vtable;
    *vt00 = kEnbSceneMgrA_Vtable;
    *vt04 = kEnbSceneMgrA_ExtVtable;
    EnbSceneMgrA_ShutdownSubsystems(obj_raw, 0);
}

static void enb_scene_mgr_clear_scene_slots(EnbTitleSceneMgrObj *mgr) {
    u32 idx;

    for (idx = 0U; idx < 4U; idx++) {
        void *slot_raw = mgr->scenes[idx];
        if (slot_raw != NULL) {
            EnbTitleSubDestructHost *host = slot_raw;
            host->vtable->destroy(host, 1);
            mgr->scenes[idx] = NULL;
        }
    }
    for (idx = 0U; idx < 4U; idx++) {
        mgr->scenes[idx] = NULL;
    }
}

/* 0x001E5B60 */
const char *EnbTitleSceneList_GetTypeName(void *self_raw) {
    const void *ro_raw = kEnbRoData_Table_2267;

    (void)self_raw;
    return ro_raw;
}

/* 0x001E5B70 */
void EnbTitleSceneMgr_SubmitSubOverlay(void *self_raw, void *render_ctx) {
    (void)self_raw;
    EnbTitleSceneMgr_SubmitOverlay(render_ctx);
}

/* 0x001E5B80 */
void EnbMovieSub_ClearMem(void *scene_raw) {
    EnbTitleSceneMgrObj *mgr = scene_raw;

    enb_scene_mgr_clear_scene_slots(mgr);
}

/* 0x001E5C70 */
void *EnbTitleMenu_Destroy(void *self_raw, s16 delete_flag) {
    EnbTitleMenuObj *menu = self_raw;
    u8 *base_bytes = self_raw;

    if (menu != NULL) {
        menu->vtable = gEnbData_Table_382;
        menu->sub_vtable_04 = gEnbData_Table_383;
        EnbSceneResList_Cleanup(&menu->panel_vt_2d0);
        if (menu->stack_vm_pushed != 0U) {
            EnbStackVm_PopWord(&gEnbScene_TaskVm);
            menu->stack_vm_pushed = 0U;
        }
        EnbFileBindHandle_Reset(menu->bind_handle_1b4);

        {
            void *sub_raw = menu->sub_scene_928;
            const void **sub_vt00 = sub_raw;
            void *sub_vt04_raw = base_bytes + 0x92C;
            const void **sub_vt04 = sub_vt04_raw;

            *sub_vt00 = gEnbData_Table_379;
            *sub_vt04 = gEnbData_Table_380;
            EnbTitleSubScene_ClearViewport(sub_raw);
            EnbStaySceneSlotList_Destroy(base_bytes + 0x109C, -1);
            EnbSceneVmdGroup_Destroy(base_bytes + 0x102C, -1);
            EnbGhostWorldRegionNode_Destroy(base_bytes + 0xADC, -1);
            EnbSceneMgrA_Destroy(sub_raw, 0);
        }

        menu->region_arr_vt_824 = gEnbData_Table_481;
        CRT____destroy_arr(menu->regions, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        menu->panel_vt_2d0 = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(menu->fade_ctrl_694, -1);
        EnbGhostRegionStream_Destroy(menu->panel_sub_57c, -1);
        EnbGhostRegionEntryAList_Destroy(base_bytes + 0x340, -1);
        EnbGhostZoneNode_Destroy(&menu->panel_vt_2d0, 0);

        menu->list_vt_244 = gEnbData_Table_424;
        menu->list_vt_244 = gEnbData_Table_429;
        menu->list_vt_244 = kEnbStaySceneSlot_Vtable;
        menu->list_vt_244 = &kEnbMiBase_Vtable;

        menu->widget_vt_1d4 = gEnbData_Table_429;
        menu->widget_vt_1d4 = kEnbStaySceneSlot_Vtable;
        menu->widget_vt_1d4 = &kEnbMiBase_Vtable;

        EnbFromLogoBindSlot_Cleanup(&menu->stack_vm_pushed);
        EnbFileSystemHandle_Destroy(menu->bind_slot_1c8, -1);
        EnbStayDataEntry_Destroy(menu->bind_handle_1b4, -1);

        enb_scene_mgr_teardown_base(menu);
        if (delete_flag > 0) {
            enb_scene_mgr_free_slot0(menu);
        }
    }
    return menu;
}

/* 0x001E5F60 */
void *EnbTitleSceneList_Destroy(void *self_raw, s16 delete_flag) {
    EnbTitleSceneListObj *list_obj = self_raw;

    if (list_obj != NULL) {
        list_obj->vtable = gEnbData_Table_580;
        list_obj->sub_vtable_04 = gEnbData_Table_581;
        EnbTitleSceneMgrSub_Cleanup(list_obj);

        list_obj->sub_mgr_vt_8a0 = kEnbTitleSceneMgr_Vtable;
        list_obj->sub_mgr_ext_8a4 = kEnbTitleSceneMgr_SubVtable;
        EnbTitleSub_Cleanup(&list_obj->sub_mgr_vt_8a0);
        EnbSceneVmdGroup_Destroy(list_obj->sub_vmd_f00, -1);
        EnbGhostWorldRegionNode_Destroy(list_obj->sub_zone_9b0, -1);
        EnbStaySceneSlotList_Destroy(list_obj->sub_slot_list_8b0, -1);
        EnbSceneMgrA_ShutdownSubsystems((void *)&list_obj->sub_mgr_vt_8a0, 0);

        list_obj->cursor_vt_828 = gEnbData_Table_429;
        list_obj->cursor_vt_828 = kEnbStaySceneSlot_Vtable;
        list_obj->cursor_vt_828 = &kEnbMiBase_Vtable;

        list_obj->viewport_vt_2d8 = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(list_obj->table_69c, -1);
        EnbGhostRegionStream_Destroy(list_obj->stream_584, -1);
        EnbGhostRegionEntryAList_Destroy(list_obj->alist_348, -1);
        EnbGhostZoneNode_Destroy(&list_obj->viewport_vt_2d8, 0);

        list_obj->region_arr_vt_1d8 = gEnbData_Table_481;
        CRT____destroy_arr(list_obj->regions, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        EnbFromLogoBindSlot_Cleanup(&list_obj->bind_flag_1b0);
        EnbFileSystemHandle_Destroy(list_obj->bind_slot_1c8, -1);
        EnbStayDataEntry_Destroy(list_obj->bind_handle_1b4, -1);

        enb_scene_mgr_teardown_base(list_obj);
        if (delete_flag > 0) {
            enb_scene_mgr_free_slot0(list_obj);
        }
    }
    return list_obj;
}

/* 0x001E61E0 */
void *EnbTitleSceneHost_Destroy(void *self_raw, s16 delete_flag) {
    EnbTitleSceneHostObj *host = self_raw;

    if (host != NULL) {
        host->vtable = gEnbData_Table_432;
        host->sub_vtable_04 = gEnbData_Table_433;
        host->host_vt_1b0 = gEnbData_Table_434;
        EnbTitleSceneList_ReleaseSlots(host);

        host->cursor_vt_830 = gEnbData_Table_429;
        host->cursor_vt_830 = kEnbStaySceneSlot_Vtable;
        host->cursor_vt_830 = &kEnbMiBase_Vtable;

        host->viewport_vt_2e0 = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(host->table_6a4, -1);
        EnbGhostRegionStream_Destroy(host->stream_58c, -1);
        EnbGhostRegionEntryAList_Destroy(host->alist_350, -1);
        EnbGhostZoneNode_Destroy(&host->viewport_vt_2e0, 0);

        host->region_arr_vt_1e0 = gEnbData_Table_481;
        CRT____destroy_arr(host->regions, EnbGhostRegionEntryA_Destroy, 0x78, 2);

        EnbFromLogoBindSlot_Cleanup(&host->bind_flag_1b4);
        EnbFileSystemHandle_Destroy(host->bind_slot_1cc, -1);
        EnbStayDataEntry_Destroy(host->bind_handle_1b8, -1);

        enb_scene_mgr_teardown_base(host);
        if (delete_flag > 0) {
            enb_scene_mgr_free_slot0(host);
        }
    }
    return host;
}

/* 0x001E6410 */
void EnbTitleSceneMgr_SelectScene(void *mgr_raw) {
    EnbTitleSceneMgrObj *mgr = mgr_raw;
    EnbTitleMenuObj *menu = mgr->scenes[2];
    s32 action = menu->selected_action_11a4;
    s32 scene_map[5];
    void **target_slot;
    u32 idx;

    for (idx = 0U; idx < 5U; idx++) {
        scene_map[idx] = (s32)kEnbRoData_Table_620[idx];
    }

    if (action == 4) {
        u8 *movie_bytes = mgr->scenes[3];
        void *flag_raw = movie_bytes + 0x10;
        s32 *flag_ptr = flag_raw;
        s32 mode_val = (menu->sub_action_11a8 != 0) ? 3 : 2;
        *flag_ptr = (s32)((u32)mode_val & 0xFFU);
    }

    target_slot = EnbPtrSlot_Index(mgr->scene_slots_44, scene_map[action]);
    EnbSceneSwitch_BeginTransition(mgr, *target_slot, 0.5f, 0.5f);
}

/* 0x001E64B0 */
void EnbTitleSceneMgr_LeaveMenuAlt(void *mgr_raw) {
    EnbTitleSceneMgrObj *mgr = mgr_raw;
    EnbTitleMenuObj *menu = mgr->scenes[2];

    menu->enter_mode_11ac = 1U;
    EnbGhostCamSub_SendCmd(mgr, 1);
}

/* 0x001E64C0 */
void EnbTitleSceneMgr_LeaveMenu(void *mgr_raw) {
    EnbTitleSceneMgrObj *mgr = mgr_raw;
    EnbTitleMenuObj *menu = mgr->scenes[2];

    menu->enter_mode_11ac = 1U;
    EnbGhostCamSub_SendCmd(mgr, 0);
}

/* 0x001E64E0 */
void EnbTitleSceneMgr_EnterSavedMenu(void *mgr_raw) {
    EnbTitleSceneMgrObj *mgr = mgr_raw;
    EnbTitleMenuObj *menu = mgr->scenes[2];

    *menu->mode_ptr_11a0 = mgr->saved_mode;
    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[2], 0.5f, 0.5f);
}

/* 0x001E6510 */
void EnbTitleSceneMgr_EnterSubMenu(void *mgr_raw) {
    EnbTitleSceneMgrObj *mgr = mgr_raw;
    EnbTitleMenuObj *menu = mgr->scenes[2];

    *menu->mode_ptr_11a0 = 4;
    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[2], 0.5f, 0.5f);
}

/* 0x001E6540 */
void EnbTitleSceneMgr_EnqueueRender(void *mgr_raw) {
    EnbTitleSceneMgrObj *mgr = mgr_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3, mgr->sub_vtable_04);
    EnbSceneSwitch_InitActive(mgr);
}

/* 0x001E6580 */
void EnbTitleSceneMgr_OnEnter(void *mgr_raw) {
    EnbTitleSceneMgrObj *mgr = mgr_raw;
    s32 scope_token;
    void *raw_buf;
    EnbTitleMenuObj *menu;
    void **slot_ptr;

    enb_scene_mgr_clear_scene_slots(mgr);
    EnbMemTracker_TagPtr(&scope_token, kEnbStr_EchoNight3_TitleSceneMan);
    EnbSceneSwitch_ClearSlots(mgr);

    raw_buf = enb_scene_mgr_alloc_slot0(0x11B0, kEnbStr_CTitleScene);
    mgr->scenes[2] = (raw_buf != NULL) ? EnbTitleMenu_Construct(raw_buf, mgr->doc_ptr, &mgr->saved_mode) : NULL;

    raw_buf = enb_scene_mgr_alloc_slot0(0x28, kEnbStr_CMovieScene_2);
    mgr->scenes[3] = (raw_buf != NULL) ? EnbMovieScene_Construct(raw_buf, 5, 1) : NULL;

    raw_buf = enb_scene_mgr_alloc_slot0(0x8AC, kEnbStr_COptionScene);
    mgr->scenes[0] = (raw_buf != NULL) ? EnbOptionScene_Construct(raw_buf, mgr->doc_ptr, 0) : NULL;

    raw_buf = enb_scene_mgr_alloc_slot0(0x12B8, kEnbStr_CSlotScene);
    mgr->scenes[1] = (raw_buf != NULL) ? EnbSlotScene_Construct(raw_buf, mgr->doc_ptr, 0) : NULL;

    slot_ptr = EnbPtrSlot_Index(mgr->scene_slots_44, 0);
    *slot_ptr = NULL;

    slot_ptr = EnbPtrSlot_Index(mgr->scene_slots_44, 1);
    *slot_ptr = mgr->scenes[1];

    slot_ptr = EnbPtrSlot_Index(mgr->scene_slots_44, 2);
    *slot_ptr = mgr->scenes[0];

    slot_ptr = EnbPtrSlot_Index(mgr->scene_slots_44, 3);
    *slot_ptr = mgr->scenes[3];

    menu = mgr->scenes[2];
    menu->enter_mode_11ac = 1U;
    *menu->mode_ptr_11a0 = mgr->saved_mode;
    EnbSceneSwitch_BeginTransition(mgr, mgr->scenes[2], 0.5f, 0.5f);
    EnbMemTracker_DetachScope(&scope_token, -1);
}
