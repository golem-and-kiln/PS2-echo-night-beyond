/* Monitor camera scene manager state machine, past-vision transition, and slot filter callbacks. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "camera/monitor_cam_state.h"

static void enb_free_in_monitor_arena(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbWorldDtor_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void *enb_alloc_in_monitor_arena(u32 size, const char *tag) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbWorldDtor_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, size, tag);
}

static f32 enb_get_monitor_fade_duration(void) {
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbMonitorEnvViewLayout *env_view = env_raw;

    return env_view->fade_cfg_14->fade_duration;
}

void EnbMonitorSceneMgr_EnsureDefaultCam(void *mgr_raw) {
    EnbMonitorSceneMgr *mgr = mgr_raw;
    void *last_slot;

    if (mgr->state_1b0 != 0U) {
        return;
    }
    if (mgr->stay_entries_10.count == 0U) {
        last_slot = NULL;
    } else {
        last_slot = mgr->stay_entries_10.items[mgr->stay_entries_10.count - 1U].slot_ptr;
    }
    if (last_slot == &mgr->slot_1b4) {
        EnbGhostCamView_PushDefaultPreset(mgr);
        EnbSceneMgrA_InitSubsystems(mgr_raw, mgr->ctrl_2b4, 0);
    }
}

void EnbMonitorSceneMgr_StepFadeState(void *mgr_raw) {
    EnbMonitorSceneMgr *mgr = mgr_raw;

    if (mgr->state_1b0 == 1U) {
        EnbGhostCamView_PushDefaultPreset(mgr);
        if (mgr->past_vision_2b8 != NULL && EnbPastVisionCam_SelectScene(mgr->past_vision_2b8, mgr->scene_id_2bc) != 0) {
            void *slot_raw = &mgr->slot_1b4;
            EnbSceneMgrA_InitSubsystems(mgr_raw, mgr->past_vision_2b8, 0);
            EnbSceneMgrA_InitSubsystems(mgr_raw, slot_raw, 1);
            mgr->slot_1b4.active_10 = 0U;
            EnbScreenNoiseLayer_SetFadeMode2(&mgr->slot_1b4.view_14, enb_get_monitor_fade_duration());
            mgr->state_1b0 = 2U;
        } else {
            EnbSceneMgrA_InitSubsystems(mgr_raw, mgr->ctrl_2b4, 0);
        }
    } else if (mgr->state_1b0 == 3U) {
        void *slot_raw = &mgr->slot_1b4;
        EnbGhostCamView_PushDefaultPreset(mgr);
        EnbSceneMgrA_InitSubsystems(mgr_raw, mgr->ctrl_2b4, 0);
        EnbSceneMgrA_InitSubsystems(mgr_raw, slot_raw, 1);
        mgr->slot_1b4.active_10 = 1U;
        EnbScreenNoiseLayer_SetFadeMode2(&mgr->slot_1b4.view_14, enb_get_monitor_fade_duration());
        mgr->state_1b0 = 0U;
    }
}

void EnbMonitorSceneMgr_BeginReturnFade(void *mgr_raw) {
    EnbMonitorSceneMgr *mgr = mgr_raw;

    if (mgr->state_1b0 == 2U) {
        mgr->state_1b0 = 3U;
        mgr->slot_1b4.active_10 = 0U;
        EnbScreenNoiseLayer_SetFadeMode1(&mgr->slot_1b4.view_14, enb_get_monitor_fade_duration());
    }
}

void EnbMonitorSceneMgr_ForceDone(void *mgr_raw) {
    EnbMonitorSceneMgr *mgr = mgr_raw;

    mgr->state_1b0 = 4U;
}

s32 EnbMonitorSceneMgr_RequestPastVision(void *mgr_raw, s32 scene_id) {
    EnbMonitorSceneMgr *mgr = mgr_raw;

    if (mgr->state_1b0 != 0U) {
        return 0;
    }
    mgr->scene_id_2bc = scene_id;
    {
        void *slot_raw = &mgr->slot_1b4;
        EnbSceneMgrA_InitSubsystems(mgr_raw, slot_raw, 0);
    }
    mgr->state_1b0 = 1U;
    mgr->slot_1b4.active_10 = 1U;
    EnbScreenNoiseLayer_SetFadeMode1(&mgr->slot_1b4.view_14, enb_get_monitor_fade_duration());
    return 1;
}

s32 EnbMonitorSceneMgr_RenderDispatch(void *mgr_raw, void *viewport_raw) {
    return EnbGhostScene_DispatchRender(mgr_raw, viewport_raw);
}

f32 EnbMonitorSceneMgr_StepCam(void *mgr_raw, void *input_raw, f32 dt) {
    return EnbGhostScene_StepCam(mgr_raw, input_raw, dt);
}

void EnbMonitorSceneMgr_Close(void *mgr_raw) {
    EnbMonitorSceneMgr *mgr = mgr_raw;
    EnbMonitorOwnedObj *ctrl = mgr->ctrl_2b4;
    EnbMonitorOwnedObj *past = mgr->past_vision_2b8;

    EnbGhostScene_ClearAndReset(mgr);
    if (ctrl != NULL) {
        ctrl->vtable->destroy(ctrl, 1);
    }
    if (past != NULL) {
        past->vtable->destroy(past, 1);
    }
    mgr->ctrl_2b4 = NULL;
    mgr->past_vision_2b8 = NULL;
    mgr->scene_id_2bc = -1;
    mgr->state_1b0 = 0U;
}

void *EnbMonitorSceneMgr_Destroy(void *self_raw, s16 delete_flag) {
    EnbMonitorSceneMgr *mgr = self_raw;

    if (mgr != NULL) {
        mgr->vtable = kEnbPastVisionCamCtrl_Vtable;
        mgr->sub_vtable_04 = kEnbPastVisionCamTarget_Vtable;
        EnbPastVisionCam_ClearTarget(mgr);
        mgr->vtable = &kEnbSceneMgrA_Vtable;
        mgr->sub_vtable_04 = &kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_free_in_monitor_arena(mgr);
        }
    }
    return mgr;
}

s32 EnbMonitorSceneMgr_Open(void *mgr_raw, void *scene_raw) {
    EnbMonitorSceneMgr *mgr = mgr_raw;
    EnbMonitorCamSub *sub;
    void *past;

    EnbMonitorSceneMgr_Close(mgr);

    sub = enb_alloc_in_monitor_arena(0xC84U, kEnbStr_MonitorCamUiTitle);
    if (sub != NULL) {
        void *sub_raw = sub;
        EnbRenderChainBinding_Init(sub_raw, 0x610FU);
        sub->vtable = gEnbData_Table_168;
        sub->sub_vtable_04 = gEnbData_Table_169;
        sub->cam_entries_10.data = NULL;
        sub->cam_entries_10.capacity = 0;
        sub->cam_entries_10.owned = 0U;
        EnbCamera_Construct(&sub->cam_1c);
        sub->type_id_c74 = EnbTypeId_GetDefault();
        EnbMonitorCamInput_Init(&sub->input_c78, 1U);
        sub->scene_c64 = NULL;
        sub->active_cam_idx_c68 = 0;
        sub->preview_cam_idx_c6c = 0;
    }
    mgr->ctrl_2b4 = sub;
    EnbMonitorCamSub_BindScene(mgr->ctrl_2b4, scene_raw);

    past = enb_alloc_in_monitor_arena(0x18U, kEnbStr_PastVisionTitle);
    if (past != NULL) {
        past = EnbPastVisionCam_Construct(past);
    }
    mgr->past_vision_2b8 = past;
    mgr->state_1b0 = 0U;
    EnbSceneMgrA_InitSubsystems(mgr_raw, mgr->ctrl_2b4, 0);
    return 1;
}

void *EnbMonitorSceneMgr_Construct(void *mgr_raw) {
    EnbMonitorSceneMgr *mgr = mgr_raw;
    s32 i;

    EnbRenderChainBinding_Init(mgr_raw, 0U);
    mgr->vtable = &kEnbSceneMgrA_Vtable;
    mgr->sub_vtable_04 = &kEnbSceneMgrA_ExtVtable;
    mgr->vtable = &kEnbSceneMgrA_BaseVtable;
    mgr->sub_vtable_04 = &kEnbSceneMgrA_SubVtable;

    mgr->stay_entries_10.vtable = &kEnbStayEntryBase_Vtable;
    mgr->stay_entries_10.items = mgr->stay_entries_10.entries;
    mgr->stay_entries_10.count = 0U;
    mgr->stay_entries_10.capacity = 8U;
    mgr->stay_entries_10.vtable = &kEnbStayEntrySub_Vtable;
    for (i = 0; i < 8; i++) {
        mgr->stay_entries_10.entries[i].slot_ptr = NULL;
        mgr->stay_entries_10.entries[i].slot_tag = 0U;
    }

    mgr->stay_nodes_60.vtable = &kEnbStayNodeBase_Vtable;
    mgr->stay_nodes_60.items = mgr->stay_nodes_60.entries;
    mgr->stay_nodes_60.count = 0U;
    mgr->stay_nodes_60.capacity = 0x10U;
    mgr->stay_nodes_60.vtable = &kEnbStayNodeSub_Vtable;

    EnbSceneMgrA_InitSubChannels(mgr);
    mgr->vtable = kEnbGhostTriggerGroup_Vtable;
    mgr->sub_vtable_04 = kEnbGhostTriggerGroup_SubVtable;

    {
        void *slot_raw = &mgr->slot_1b4;
        EnbRenderChainBinding_Init(slot_raw, 0x6110U);
    }
    mgr->slot_1b4.vtable = kEnbGhostCamSlot_Vtable;
    mgr->slot_1b4.sub_vtable_04 = kEnbGhostCamSlot_SubVtable;
    EnbGhostFilterSub_Construct(&mgr->slot_1b4.view_14);
    mgr->slot_1b4.active_10 = 0U;

    mgr->ctrl_2b4 = NULL;
    mgr->past_vision_2b8 = NULL;
    mgr->scene_id_2bc = -1;
    mgr->state_1b0 = 0U;
    return mgr;
}

void *EnbMonitorCamSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbMonitorCamSlotObj *slot = self_raw;

    if (slot != NULL) {
        slot->vtable = kEnbGhostCamSlot_Vtable;
        slot->sub_vtable_04 = kEnbGhostCamSlot_SubVtable;
        EnbOwnedObj_ReleaseAndFree(&slot->view_14, -1);
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_free_in_monitor_arena(slot);
        }
    }
    return slot;
}

const void *EnbMonitorSceneMgr_GetTypeDesc(void *mgr_raw) {
    (void)mgr_raw;
    return kEnbMonitorSceneMgr_TypeDesc;
}

void EnbMonitorCamSlot_Noop(void *slot_raw) {
    (void)slot_raw;
}

void EnbMonitorCamSlot_DrawFilter(void *slot_raw, void *viewport_raw) {
    EnbMonitorCamSlotObj *slot = slot_raw;
    EnbDrawViewport *viewport = viewport_raw;
    u32 unused_res = 0U;
    f32 weight;

    if (slot->active_10 != 0U) {
        weight = EnbGhostCamFilter_EvalWeight(&slot->view_14);
        EnbGhostFilter_DrawNoiseOverlay(
            &unused_res,
            viewport,
            &viewport->tex_stack_top->viewport_rect,
            (s32)(64.0f + (weight * -16.0f)),
            (s32)(128.0f + (weight * -64.0f)),
            (s32)(128.0f + (weight * 20.0f)));
    }
    EnbScreenNoiseLayer_Draw(&slot->view_14, viewport, &gEnbMonitor_ViewportRect);
}

void EnbMonitorCamSlot_Step(void *slot_raw, f32 dt) {
    EnbMonitorCamSlotObj *slot = slot_raw;
    f32 weight;

    EnbGhostCamView_Step(&slot->view_14, dt);
    weight = EnbGhostCamFilter_EvalWeight(&slot->view_14);
    if (weight <= 0.0f) {
        EnbGhostCamSub_QueryState(slot, 1, NULL);
    } else if (weight >= 1.0f) {
        EnbGhostCamSub_QueryState(slot, 2, NULL);
    }
}

void EnbMonitorCamSlot_OnDetach(void *slot_raw) {
    (void)slot_raw;
}

s32 EnbMonitorCamSub_SetActiveLabel(void *sub_raw, const char *label) {
    EnbMonitorCamSub *sub = sub_raw;
    const void *env_raw;
    const EnbMonitorEnvViewLayout *env_view;

    if (label == NULL) {
        return 0;
    }
    env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    env_view = env_raw;
    sub->cam_flag_838 = env_view->label_cfg_104->enabled_1c;
    sub->cam_scale_82c = (f32)env_view->label_cfg_104->scale_1e;
    EnbCamera_SetActiveLabel(&sub->cam_1c, "%s", label);
    return 1;
}

s32 EnbMonitorCamSub_CheckAndFade(void *sub_raw) {
    EnbMonitorCamSub *sub = sub_raw;
    const char *label_head = EnbByteOffset_Add(&sub->cam_1c, 0);

    if (*label_head != '\0') {
        EnbCamera_ActivateFade(&sub->cam_1c);
    }
    return 1;
}
