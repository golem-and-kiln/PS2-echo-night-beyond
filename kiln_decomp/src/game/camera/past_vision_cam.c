#include "camera/past_vision_cam.h"

#include <stdarg.h>

#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_pv_ensure_arena(void *atexit_node) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, atexit_node);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_pv_copy_cstr31(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x1F);
        *((u8 *)Crt_InternalHelper_091(dst, 0x1F)) = 0U;
    } else {
        *((u8 *)Crt_InternalHelper_091(dst, 0)) = 0U;
    }
}

static void enb_pv_copy_cstr127(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x7F);
        *EnbStr_Advance128(dst, 0x7F) = '\0';
    } else {
        *EnbStr_Advance128(dst, 0) = '\0';
    }
}

static s32 enb_pv_post_task_slot(u32 cmd_id) {
    EnbPastVisionTaskVm *task_vm = (EnbPastVisionTaskVm *)&gEnbScene_TaskVm;

    return task_vm->vtable->post_event(task_vm, 6, cmd_id, 0, 0);
}

static void enb_pv_add_tweaker_float(
    EnbDebugPanel *panel,
    const char *fmt,
    const void *target_ro,
    s32 precision_flag,
    f32 min_val,
    f32 max_val,
    f32 step) {
    void *item;
    EnbPastVisionRoCast ptr_cast;

    ptr_cast.ro = target_ro;
    enb_pv_ensure_arena(gEnbBss_Buffer_736);
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, fmt, ptr_cast.rw, precision_flag, min_val, max_val, step);
    }
    panel->vtable->add_child(panel, item, 1);
}

/* 0x0024ABD0 */
void EnbPastVisionDebug_BuildSaveSlotMenu(void *panel_raw, void *doc_raw) {
    EnbPastVisionDebugCtrlLayout *ctrl = panel_raw;
    EnbDebugPanel *subpanel = &ctrl->subpanel_6a0;
    s32 slot_idx;

    subpanel->vtable->slot_20(subpanel);
    EnbDebugPanel_SetTitle(subpanel, (const char *)kEnbRoData_Table_2671);

    for (slot_idx = 0; slot_idx < 8; slot_idx++) {
        const EnbDocSaveSlotEntry *slot = EnbPastVisionSaveSlots_GetEntryAt((u8 *)doc_raw + 0x24, slot_idx);
        char name_buf[32];
        char cmd_buf[128];
        const char *mode_tag;
        s32 total_sec;
        s32 total_min;
        s32 hours;
        s32 map_id;

        enb_pv_copy_cstr31(name_buf, kEnbStr_Empty);
        if (slot->status == 1U) {
            enb_pv_copy_cstr31(name_buf, slot->label.text);
            if (*(const s8 *)EnbPtr_AdvanceBytesAlt(name_buf, 0) == 0) {
                char fmt_tmp[16];
                char out_tmp[16];

                EnbString_InitEmpty(fmt_tmp);
                EnbString_Format(fmt_tmp, kEnbStr_m_03d_02d_2, slot->map_id / 100, slot->map_id % 100);
                EnbString_AssignCStr(out_tmp, EnbString_CStr(fmt_tmp));
                enb_pv_copy_cstr31(name_buf, out_tmp);
            }
        } else {
            enb_pv_copy_cstr31(name_buf, (const char *)kEnbRoData_Table_2672);
        }

        enb_pv_copy_cstr127(cmd_buf, kEnbStr_EmptyName128);
        map_id = slot->map_id;
        total_sec = (s32)slot->play_time;
        total_min = (s32)(slot->play_time * 0.016666668f);
        hours = (s32)((f32)total_sec * 0.00027777778f);
        mode_tag = (slot->status == 2U)
            ? (const char *)kEnbRoData_Table_2674
            : (const char *)kEnbRoData_Table_2675;

        EnbDramaView_FormatScenePath(
            cmd_buf,
            (const char *)kEnbRoData_Table_2673,
            mode_tag,
            hours,
            total_min % 60,
            total_sec % 60,
            map_id / 100,
            map_id % 100,
            slot->label.text);
        EnbPastVisionDebug_AddCommandLabel(subpanel, ctrl, kEnbRoData_Table_1175, (u32)slot_idx, cmd_buf);
    }
}

/* 0x0024AED0 */
void *EnbPastVisionDebug_AddCommandLabel(
    void *panel_raw,
    void *target_obj,
    const void *ptmf_raw,
    u32 param,
    const char *fmt,
    ...) {
    EnbDebugPanel *panel = panel_raw;
    const EnbPtmf *ptmf_src = ptmf_raw;
    EnbPtmf ptmf_copy = *ptmf_src;
    EnbDebugCommandLabel *item;
    va_list args;

    enb_pv_ensure_arena(gEnbBss_Buffer_726);
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_CommandLabel_2);
    if (item != NULL) {
        item->base.vtable = &kEnbDebugMenuItem_Vtable;
        item->base.vtable = &kEnbDebugCommandItemBase_Vtable;
        item->base.visible_flag = 0U;
        item->base.parent_node = 0;
        item->base.prev_node = 0;
        item->base.next_node = 0;
        item->base.vtable = &kEnbDebugCommandBase_Vtable;
        CRT__strncpy(item->base.label, kEnbStr_EmptyDebugLabel, 0x3F);
        *EnbStr_OffsetPtr(item->base.label, 0x3F) = '\0';
        item->base.vtable = (const EnbDebugWidgetVtable *)(const void *)gEnbData_Table_552;
        item->target_obj = target_obj;
        item->callback = ptmf_copy;
        item->callback_param = param;
        va_start(args, fmt);
        EnbDebugItem_FormatLabel(item, fmt, args);
        va_end(args);
    }
    panel->vtable->add_child(panel, item, 1);
    return item;
}

/* 0x0024B0B0 */
s32 EnbPastVisionDebug_SelectSlotAndClose(void *ctrl_raw, s32 slot_idx) {
    EnbPastVisionDebugCtrlLayout *ctrl = ctrl_raw;

    ctrl->selected_slot_18 = slot_idx;
    return EnbGhostCamSub_SendCmd(ctrl_raw, 0);
}

/* 0x0024B0C0 */
s32 EnbPastVisionDebug_ConfirmSelection(void *ctrl_raw) {
    return EnbGhostCamSub_SendCmd(ctrl_raw, 1);
}

/* 0x0024B0D0 */
void EnbPastVisionDebug_RefreshSlotList(void *ctrl_raw) {
    EnbPastVisionDebugCtrlLayout *ctrl = ctrl_raw;

    EnbPastVisionDebug_BuildSaveSlotMenu(ctrl, ctrl->doc_slots_49c);
    ctrl->ready_state_14 = 3;
}

/* 0x0024B100 */
void EnbPastVisionDebug_SetReadyState(void *ctrl_raw) {
    EnbPastVisionDebugCtrlLayout *ctrl = ctrl_raw;

    ctrl->ready_state_14 = 2;
}

/* 0x0024B110 */
void *EnbPastVisionSaveSlots_ResetAll(void *slots_raw) {
    EnbDocSaveSlotEntry *entries = slots_raw;
    s32 i;

    for (i = 0; i < 8; i++) {
        entries[i].play_time = 0.0f;
        enb_pv_copy_cstr31(entries[i].label.text, kEnbStr_Empty);
        EnbDocSaveSlotEntry_Reset(&entries[i]);
    }
    return slots_raw;
}

/* 0x0024B1A0 */
s32 EnbPastVisionTask_PostSlot05(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0005U);
}

/* 0x0024B1D0 */
s32 EnbPastVisionTask_PostSlot04(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0004U);
}

/* 0x0024B200 */
s32 EnbPastVisionTask_PostSlot03(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0003U);
}

/* 0x0024B230 */
s32 EnbPastVisionTask_PostSlot02(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0002U);
}

/* 0x0024B260 */
s32 EnbPastVisionTask_PostSlot01(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0001U);
}

/* 0x0024B290 */
s32 EnbPastVisionTask_PostSlot00(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0000U);
}

/* 0x0024B2C0 */
s32 EnbPastVisionTask_PostSlot08(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0008U);
}

/* 0x0024B2F0 */
s32 EnbPastVisionTask_PostSlot07(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0007U);
}

/* 0x0024B320 */
s32 EnbPastVisionTask_PostSlot06(void *unused_raw) {
    (void)unused_raw;
    return enb_pv_post_task_slot(0x004E0006U);
}

/* 0x0024B350 */
void *EnbPastVisionCommandLabel_Destroy(void *item_raw, s16 delete_flag) {
    EnbDebugCommandLabel *item = item_raw;

    if (item != NULL) {
        item->base.vtable = (const EnbDebugWidgetVtable *)(const void *)gEnbData_Table_552;
        item->base.vtable = &kEnbDebugCommandBase_Vtable;
        item->base.vtable = &kEnbDebugCommandItemBase_Vtable;
        item->base.vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_pv_ensure_arena(gEnbBss_Buffer_726);
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, item);
        }
    }
    return item;
}

/* 0x0024B420 */
s32 EnbPastVisionCommandLabel_Execute(void *item_raw) {
    EnbDebugCommandLabel *item = item_raw;

    (void)CRT____ptmf_scall(item->target_obj, item->callback_param, &item->callback);
    return 1;
}

/* 0x0024B450 */
void *EnbPastVisionSaveSlots_GetEntryAt(void *base_raw, s32 slot_idx) {
    return (u8 *)base_raw + (slot_idx * 0x3C);
}

/* 0x0024B470 */
s32 EnbPastVisionDebug_CancelCmd(void *ctrl_raw) {
    return EnbGhostCamSub_SendCmd(ctrl_raw, 0);
}

/* 0x0024B480 */
void EnbPastVisionCam_Render(void *cam_raw, void *viewport_raw) {
    EnbPastVisionCamObj *cam = cam_raw;
    EnbDrawViewport *viewport = viewport_raw;
    EnbRect4i sub_rect;
    EnbScreenTexDesc tex_desc;
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *top_desc;
    EnbVec4f fog_vec;

    if (cam->target_14 == NULL) {
        return;
    }

    sub_rect.x0 = 0x20;
    sub_rect.y0 = 0x4D;
    sub_rect.x1 = 0x179;
    sub_rect.y1 = 0x17B;

    tex_desc = *viewport->tex_stack_top;
    tex_desc.viewport_rect.x0 = sub_rect.x0;
    tex_desc.viewport_rect.y0 = sub_rect.y0;
    tex_desc.viewport_rect.x1 = sub_rect.x1;
    tex_desc.viewport_rect.y1 = sub_rect.y1;
    tex_desc.origin_pos.x = (f32)(sub_rect.x1 - sub_rect.x0) / 512.0f;
    tex_desc.origin_pos.y = (f32)(sub_rect.y1 - sub_rect.y0) / 448.0f;
    tex_desc.origin_pos.z = 1.0f;
    tex_desc.origin_pos.w = 1.0f;

    viewport->tex_stack_top--;
    *viewport->tex_stack_top = tex_desc;
    EnbDrawViewport_PushRenderTarget(&tex_desc, viewport, 1);

    cam->target_14->vtable->render(cam->target_14, viewport);

    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, top_desc, 0);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    {
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(top_desc);
        EnbDrawViewport_UpdateProjVec(viewport, EnbVec4_CopyFromVec3(&fog_vec, origin_raw));
    }
}

/* 0x0024B6C0 */
void EnbPastVisionCam_OnSlot2c(void *cam_raw) {
    EnbPastVisionCamObj *cam = cam_raw;

    if (cam->target_14 != NULL) {
        cam->target_14->vtable->slot_2c(cam->target_14);
    }
}

/* 0x0024B700 */
void EnbPastVisionCam_OnSlot34(void *cam_raw) {
    EnbPastVisionCamObj *cam = cam_raw;

    if (cam->target_14 != NULL) {
        cam->target_14->vtable->slot_34(cam->target_14);
    }
}

/* 0x0024B740 */
void EnbPastVisionCam_OnSlot28(void *cam_raw) {
    EnbPastVisionCamObj *cam = cam_raw;

    if (cam->target_14 != NULL) {
        cam->target_14->vtable->slot_28(cam->target_14);
    }
}

/* 0x0024B780 */
void EnbPastVisionCam_ClearTarget(void *obj) {
    EnbPastVisionCamObj *cam = obj;

    if (cam->target_14 != NULL) {
        EnbSceneNode_ClearOwner(cam, cam->target_14);
        if (cam->target_14 != NULL) {
            cam->target_14->vtable->destroy(cam->target_14, 1);
        }
    }
    cam->owner_10 = NULL;
    cam->target_14 = NULL;
}

/* 0x0024B990 */
void *EnbPastVisionCam_Construct(void *obj) {
    EnbPastVisionCamObj *cam = obj;

    EnbRenderChainBinding_Init(obj, 0x6108U);
    cam->vtable = kEnbSceneMgrA_Vtable;
    cam->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    cam->vtable = kEnbPastVisionCamCtrl_Vtable;
    cam->sub_vtable_04 = kEnbPastVisionCamTarget_Vtable;
    cam->owner_10 = NULL;
    cam->target_14 = NULL;
    return cam;
}

/* 0x0024BA00 */
const void *EnbPastVisionCam_GetTypeName(void *obj) {
    (void)obj;
    return kEnbRoData_Table_2676;
}

/* 0x0024BA10 */
void EnbPastVisionCam_RenderThunk(void *sub_raw, void *viewport_raw) {
    EnbPastVisionCam_Render((u8 *)sub_raw - 4, viewport_raw);
}

/* 0x0024BA20 */
void *EnbPastVisionCam_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbMonitorSceneMgr_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x0024BA30 */
void EnbPastVisionScene_EnqueueOrder(void *obj_raw) {
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (u8 *)obj_raw + 4);
}

/* 0x0024BA50 */
void *EnbPastVisionScene_Destroy(void *obj_raw, s16 delete_flag) {
    EnbPastVisionSceneLayout *scene = obj_raw;

    if (scene != NULL) {
        scene->vtable = gEnbData_Table_555;
        scene->sub_vtable_04 = gEnbData_Table_556;
        EnbSceneResList_Cleanup(scene->res_list_4c);
        if (scene->vm_active_14 != 0U) {
            EnbStackVm_PopWord(&gEnbScene_TaskVm);
            scene->vm_active_14 = 0U;
        }
        EnbFileBindHandle_Reset(scene->file_bind_18);
        scene->slot_vtable_59c = gEnbData_Table_429;
        scene->slot_vtable_59c = kEnbStaySceneSlot_Vtable;
        scene->slot_vtable_59c = &kEnbMiBase_Vtable;
        *(const void **)(void *)scene->res_list_4c = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(scene->region_table_410, -1);
        EnbGhostRegionStream_Destroy(scene->region_stream_2f8, -1);
        EnbGhostRegionEntryAList_Destroy(scene->region_list_bc, -1);
        EnbGhostZoneNode_Destroy(scene->res_list_4c, 0);
        EnbFromLogoBindSlot_Cleanup(&scene->vm_active_14);
        EnbFileSystemHandle_Destroy(scene->fs_handle_2c, -1);
        EnbStayDataEntry_Destroy(scene->file_bind_18, -1);
        EnbSceneMgrA_ShutdownSubsystems(obj_raw, 0);
        if (delete_flag > 0) {
            enb_pv_ensure_arena(gEnbBss_Buffer_736);
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, scene);
        }
    }
    return scene;
}

/* 0x0024BBF0 */
void EnbPastVisionDebug_BuildTweakerPanel(void *unused_raw, void *panel_raw) {
    EnbDebugPanel *panel = panel_raw;

    (void)unused_raw;
    enb_pv_add_tweaker_float(panel, (const char *)kEnbRoData_Table_2684, gEnbBss_Buffer_730, 0, -100.0f, 100.0f, 0.1f);
    enb_pv_add_tweaker_float(panel, (const char *)kEnbRoData_Table_2685, gEnbBss_Buffer_731, 0, -100.0f, 100.0f, 0.1f);
    enb_pv_add_tweaker_float(panel, (const char *)kEnbRoData_Table_2686, gEnbBss_Buffer_732, 0, -100.0f, 100.0f, 0.1f);
    enb_pv_add_tweaker_float(panel, kEnbStr_rx_1f, gEnbBss_Buffer_734, 1, -3.14f, 3.14f, 0.01f);
    enb_pv_add_tweaker_float(panel, kEnbStr_ry_1f, gEnbBss_Buffer_735, 1, -3.14f, 3.14f, 0.01f);
    enb_pv_add_tweaker_float(panel, kEnbStr_scale_1f, kEnbRoData_Table_1194, 1, 0.0f, 1.0f, 0.01f);
}
