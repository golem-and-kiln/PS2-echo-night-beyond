/* Ghost camera scene controllers, PTMF timer relays, preset accessors, and MI thunks. */

#include <stddef.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "camera/ghost_cam_ctrl_scene.h"

static void enb_free_in_ctrl_arena(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbWorldDtor_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

static void enb_release_cam_type_slot(void **slot_ptr) {
    if (EnbTypeId_IsDefaultSentinel(*slot_ptr) == 0) {
        EnbTypeId_Release(*slot_ptr);
        *slot_ptr = EnbTypeId_GetDefault();
    }
}

void *EnbMonitorCamSceneBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRegionEntryBase *self = self_raw;

    if (self != NULL) {
        self->vtable = kEnbMonitorCamSceneBase_Vtable;
        self->vtable = &kEnbMiBase_Vtable;
        if (delete_flag > 0) {
            enb_free_in_ctrl_arena(self);
        }
    }
    return self;
}

void EnbGhostSceneTimer_Update(void *self_raw, f32 dt) {
    EnbGhostSceneTimer *timer = self_raw;

    if (timer->flush_target_6c != NULL) {
        EnbDrawMgr_FlushDefaultTex(timer);
    }
    if (Sce_InternalHelper_108(&timer->cb_update_54) != 0) {
        CRT____ptmf_scall(timer, dt, &timer->cb_update_54);
    }
}

void EnbGhostSceneTimer_Trigger(void *self_raw, s32 arg) {
    EnbGhostSceneTimer *timer = self_raw;

    if (Sce_InternalHelper_108(&timer->cb_trigger_48) != 0) {
        CRT____ptmf_scall(timer, arg, &timer->cb_trigger_48);
    }
}

void EnbGhostVisionBase_Noop00(void *self_raw) {
    (void)self_raw;
}

s32 EnbGhostVisionBase_ReturnZero03(void *self_raw) {
    (void)self_raw;
    return 0;
}

s32 EnbGhostVisionBase_ReturnOne01(void *self_raw) {
    (void)self_raw;
    return 1;
}

s32 EnbGhostVisionBase_ReturnZero04(void *self_raw) {
    (void)self_raw;
    return 0;
}

void EnbGhostVisionBase_Noop06(void *self_raw) {
    (void)self_raw;
}

s32 EnbGhostVisionSub_ReturnOne04(void *self_raw) {
    (void)self_raw;
    return 1;
}

u32 EnbGhostCamCtrl_GetPresetModeWord(const void *ctrl_raw) {
    const EnbGhostCamCtrlExt *ctrl = ctrl_raw;

    return ctrl->preset->mode_flags_68;
}

const void *EnbGhostCamCtrl_GetPresetDocPtr(const void *ctrl_raw) {
    const EnbGhostCamCtrlExt *ctrl = ctrl_raw;

    return &ctrl->preset->doc_id;
}

void EnbGhostCamCtrl_ForwardMsg1C(void *ctrl_raw, void *target_raw) {
    EnbGhostMsgTargetObj *target = target_raw;

    target->vtable->slot_1c(target, ctrl_raw);
}

void *EnbGhostTriggerSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostCamCtrlExt *ctrl = self_raw;

    if (ctrl != NULL) {
        ctrl->vtable = gEnbData_Table_157;
        ctrl->sub_vtable_04 = gEnbData_Table_158;
        ctrl->unused_18.vtable = gEnbData_Table_160;
        ctrl->unused_1c = 0U;
        ctrl->unused_20 = 0U;
        ctrl->unused_24_f = 1.0f;
        {
            const void *preset_raw = &kEnbGhostCam_DefaultPreset;
            ctrl->preset = preset_raw;
        }
        ctrl->state_ed0 = 0;
        ctrl->state_ed1 = 0;
        ctrl->flags_1470 &= (u8)(~0x01U);

        EnbSceneCamFile_Clear(&ctrl->cam_file);
        ctrl->cam_file.vtable = gEnbData_Table_149;
        EnbGhostCamAux_Destroy(&ctrl->cam_file, 0);

        enb_release_cam_type_slot(&ctrl->type_ecc);
        enb_release_cam_type_slot(&ctrl->type_ec8);
        EnbOwnedObj_ReleaseAndFree(&ctrl->cam_view_dd8, -1);

        ctrl->cam_draw_28.vtable = kEnbScreenFilter_MiVtable;
        ctrl->cam_draw_28.sub_vtable_04 = kEnbScreenFilter_DrawVtable;
        ctrl->cam_draw_28.sub_vtable_04 = kEnbDrawBase_Vtable;
        ctrl->cam_draw_28.vtable = &kEnbMiBase_Vtable;

        ctrl->vtable = kEnbGhostModelNodeBase_Vtable;
        ctrl->sub_vtable_04 = kEnbGhostModelNodeSub_Vtable;
        EnbRefCountedTarget_Release(&ctrl->ref_target_14);
        enb_release_cam_type_slot(&ctrl->type_id_0c);

        ctrl->sub_vtable_04 = kEnbDrawBase_Vtable;
        ctrl->vtable = kEnbBaseSceneObject_Vtable;
        ctrl->vtable = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            enb_free_in_ctrl_arena(ctrl);
        }
    }
    return ctrl;
}

s32 EnbGhostCamCtrl_CanActivate(void *ctrl_raw) {
    (void)ctrl_raw;
    return 1;
}

void EnbGhostCamCtrl_Slot00Noop(void *ctrl_raw) {
    (void)ctrl_raw;
}

void EnbGhostCamCtrl_Slot03Noop(void *ctrl_raw) {
    (void)ctrl_raw;
}

void EnbGhostCamCtrl_Slot04Noop(void *ctrl_raw) {
    (void)ctrl_raw;
}

void EnbGhostCamCtrl_Slot05Noop(void *ctrl_raw) {
    (void)ctrl_raw;
}

void EnbGhostSceneMgr_InitChannelsThunk(void *mgr_raw) {
    EnbSceneMgrA_InitSubChannels(mgr_raw);
}

void EnbGhostSceneMgr_Slot06Noop(void *mgr_raw) {
    (void)mgr_raw;
}

void EnbGhostSceneMgr_Slot07Noop(void *mgr_raw) {
    (void)mgr_raw;
}

void *EnbMonitorSceneMgr_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbMonitorSceneMgr *mgr = self_raw;
    EnbMonitorOwnedObj *ctrl;
    EnbMonitorOwnedObj *past;

    if (mgr != NULL) {
        mgr->vtable = kEnbGhostTriggerGroup_Vtable;
        mgr->sub_vtable_04 = kEnbGhostTriggerGroup_SubVtable;
        EnbGhostScene_ClearAndReset(mgr);

        ctrl = mgr->ctrl_2b4;
        if (ctrl != NULL) {
            ctrl->vtable->destroy(ctrl, 1);
        }
        past = mgr->past_vision_2b8;
        if (past != NULL) {
            past->vtable->destroy(past, 1);
        }
        mgr->ctrl_2b4 = NULL;
        mgr->past_vision_2b8 = NULL;
        mgr->scene_id_2bc = -1;
        mgr->state_1b0 = 0U;

        mgr->slot_1b4.vtable = kEnbGhostCamSlot_Vtable;
        mgr->slot_1b4.sub_vtable_04 = kEnbGhostCamSlot_SubVtable;
        EnbOwnedObj_ReleaseAndFree(&mgr->slot_1b4.view_14, -1);
        {
            void *slot_raw = &mgr->slot_1b4;
            EnbSceneMgrA_ShutdownSubsystems(slot_raw, 0);
        }

        mgr->vtable = &kEnbSceneMgrA_BaseVtable;
        mgr->sub_vtable_04 = &kEnbSceneMgrA_SubVtable;
        mgr->stay_nodes_60.vtable = &kEnbStayNodeSub_Vtable;
        mgr->stay_nodes_60.vtable = &kEnbStayNodeBase_Vtable;
        mgr->stay_entries_10.vtable = &kEnbStayEntrySub_Vtable;
        mgr->stay_entries_10.vtable = &kEnbStayEntryBase_Vtable;

        mgr->vtable = &kEnbSceneMgrA_Vtable;
        mgr->sub_vtable_04 = &kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_free_in_ctrl_arena(mgr);
        }
    }
    return mgr;
}

void *EnbPtrArray_IndexU32(void *base_raw, s32 index) {
    void **entries = base_raw;

    return &entries[index];
}

void *EnbByteOffset_Add(void *base_raw, s32 offset) {
    u8 *bytes = base_raw;

    return bytes + offset;
}

const f32 *EnbMath_ClampF32PtrAlt(const f32 *min_v, const f32 *val, const f32 *max_v) {
    if (*val < *min_v) {
        return min_v;
    }
    if (*val <= *max_v) {
        return val;
    }
    return max_v;
}

void EnbMonitorCamSub_RenderThunk(void *sub_raw, void *viewport_raw) {
    EnbMonitorCamSub_Render(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbMonitorCamSub, sub_vtable_04)),
        viewport_raw);
}

void *EnbGhostSubsys_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostSubsys_Destroy(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbGhostCamCtrlExt, sub_vtable_04)),
        delete_flag);
}

void EnbMonitorCamSlot_DrawFilterThunk(void *sub_raw, void *viewport_raw) {
    EnbMonitorCamSlot_DrawFilter(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbMonitorCamSlotObj, sub_vtable_04)),
        viewport_raw);
}

void *EnbMonitorCamSlot_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbMonitorCamSlot_Destroy(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbMonitorCamSlotObj, sub_vtable_04)),
        delete_flag);
}

s32 EnbMonitorSceneMgr_RenderDispatchThunk(void *sub_raw, void *viewport_raw) {
    return EnbMonitorSceneMgr_RenderDispatch(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbMonitorSceneMgr, sub_vtable_04)),
        viewport_raw);
}

void *EnbMonitorSceneMgr_BaseDestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbMonitorSceneMgr_BaseDestroy(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbMonitorSceneMgr, sub_vtable_04)),
        delete_flag);
}

void EnbGhostCamCtrl_NoopThunk(void *sub_raw) {
    EnbGhostCamCtrl_Noop(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbGhostCamCtrlExt, sub_vtable_04)));
}

void *EnbGhostTriggerSlot_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostTriggerSlot_Destroy(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbGhostCamCtrlExt, sub_vtable_04)),
        delete_flag);
}

s32 EnbGhostCamCtrl_CanActivateSubThunk(void *sub_raw) {
    return EnbGhostCamCtrl_CanActivate(
        EnbPtr_AdvanceBytes(sub_raw, -(s32)offsetof(EnbGhostCamCtrlExt, unused_18)));
}
