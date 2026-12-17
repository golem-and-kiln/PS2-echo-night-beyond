/* Monitor camera switcher scene step, multi-window render pass, and camera slot table allocation. */

#include <stdarg.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "camera/monitor_cam_scene.h"

static s32 enb_wrap_cam_index(s32 idx, s32 count) {
    if (idx >= count) {
        idx = 0;
    }
    if (idx < 0) {
        idx = count - 1;
    }
    return idx;
}

static void enb_push_monitor_tex_desc(EnbDrawViewport *viewport, const EnbScreenTexDesc *desc) {
    viewport->tex_stack_top--;
    *viewport->tex_stack_top = *desc;
    EnbDrawViewport_PushRenderTarget(desc, viewport, 1);
}

static void enb_pop_monitor_tex_desc(EnbDrawViewport *viewport) {
    EnbScreenTexDesc popped;
    EnbScreenTexDesc *top_desc;
    EnbVec4f fog_vec;

    EnbScreenTexDesc_PopCopy(&popped, &viewport->tex_stack_top);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    EnbDrawViewport_PushRenderTargetSwapped(viewport, top_desc, 0);
    top_desc = EnbScreenTexDescPtr_Deref(&viewport->tex_stack_top);
    {
        const void *origin_raw = EnbScreenTexDesc_GetOriginPtr(top_desc);
        EnbDrawViewport_UpdateProjVec(viewport, EnbVec4_CopyFromVec3(&fog_vec, origin_raw));
    }
}

static void enb_release_type_id_slot(void **slot_ptr) {
    if (EnbTypeId_IsDefaultSentinel(*slot_ptr) == 0) {
        EnbTypeId_Release(*slot_ptr);
        *slot_ptr = EnbTypeId_GetDefault();
    }
}

void EnbMonitorCamSub_StepInput(void *sub_raw, void *pad_input_raw, f32 dt) {
    EnbMonitorCamSub *sub = sub_raw;
    const EnbPadStickAxisInput *pad = pad_input_raw;
    EnbDebugPollPadBuf input_state;
    EnbMonitorCamRef *refs;
    void *cam_slot;
    u32 trig;
    s32 switched_prev;
    s32 switched_next;
    s32 pressed_confirm;
    s32 next_idx;
    EnbGhostCamStickInput axes;
    const f32 *clamped_x;
    const f32 *clamped_y;
    s32 is_idle;
    s32 any_btn;
    EnbMonitorWorldState *world;
    EnbMonitorCamTransform cam_xf;

    EnbDebugRect_Reset(&input_state);
    EnbDebugInput_PollPad(&input_state, pad_input_raw, dt);
    trig = input_state.cur_buttons & input_state.pressed_buttons;

    if ((trig & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbGhostCamSub_SendCmd(sub, 0);
        return;
    }

    if ((trig & 0x800U) != 0U) {
        next_idx = enb_wrap_cam_index(sub->active_cam_idx_c68 - 1, sub->cam_entries_10.capacity);
        if (sub->active_cam_idx_c68 != next_idx) {
            sub->active_cam_idx_c68 = next_idx;
        }
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x68, 1.0f);
    }

    if ((trig & 0x200U) != 0U) {
        next_idx = enb_wrap_cam_index(sub->active_cam_idx_c68 + 1, sub->cam_entries_10.capacity);
        if (sub->active_cam_idx_c68 != next_idx) {
            sub->active_cam_idx_c68 = next_idx;
        }
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x68, 1.0f);
    }

    if ((u32)sub->active_cam_idx_c68 >= (u32)sub->cam_entries_10.capacity) {
        return;
    }

    refs = sub->cam_entries_10.data;
    cam_slot = refs[sub->active_cam_idx_c68].slot_08;

    axes.zoom_axis = 0.0f;
    axes.yaw_axis = pad->stick_y;
    axes.pitch_axis = -1.0f * pad->stick_x;

    if ((pad->flags_00 & 0x10U) != 0U) {
        axes.pitch_axis += 1.0f;
    }
    if ((pad->flags_00 & 0x40U) != 0U) {
        axes.pitch_axis -= 1.0f;
    }
    if ((pad->flags_00 & 0x20U) != 0U) {
        axes.yaw_axis += 1.0f;
    }
    if ((pad->flags_00 & 0x80U) != 0U) {
        axes.yaw_axis -= 1.0f;
    }
    if ((pad->flags_00 & 0x1000U) != 0U) {
        axes.zoom_axis += 1.0f;
    }
    if ((pad->flags_00 & 0x8000U) != 0U) {
        axes.zoom_axis -= 1.0f;
    }

    clamped_x = EnbMath_ClampF32Ptr(&kEnbMonitor_AxisMinX, &axes.pitch_axis, &kEnbMonitor_AxisMaxX);
    axes.pitch_axis = *clamped_x;
    clamped_y = EnbMath_ClampF32Ptr(&kEnbMonitor_AxisMinY, &axes.yaw_axis, &kEnbMonitor_AxisMaxY);
    axes.yaw_axis = *clamped_y;

    cam_slot = EnbGhostCamCtrl_UpdateInput(cam_slot, &axes, dt);

    trig = input_state.cur_buttons & input_state.pressed_buttons;
    switched_next = (trig & 0x200U) != 0U;
    pressed_confirm = (trig & 0x2000U) != 0U;
    switched_prev = (trig & 0x800U) != 0U;

    if (pressed_confirm != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
    }

    any_btn = (switched_next || pressed_confirm || switched_prev) ? 1 : 0;
    is_idle = (axes.pitch_axis == 0.0f && axes.yaw_axis == 0.0f) ? 1 : 0;

    EnbMonitorCam_StepControl(&sub->input_c78, cam_slot, is_idle, any_btn, dt);

    cam_slot = refs[sub->active_cam_idx_c68].slot_08;
    if (cam_slot != NULL) {
        EnbWorld_EvalCamTransform(&cam_xf, cam_slot);
        world = gEnbWorld_ActiveInstance;
        world->active_cam_tag_2230 = cam_xf.tag_00;
        sceVu0CopyMatrix(&world->active_cam_mat_2240, &cam_xf.mat_10);
    }
}

void *EnbMonitorCamSub_GetActiveCamSlot(const void *sub_raw) {
    const EnbMonitorCamSub *sub = sub_raw;
    const EnbMonitorCamRef *refs;

    if ((u32)sub->active_cam_idx_c68 >= (u32)sub->cam_entries_10.capacity) {
        return NULL;
    }
    refs = sub->cam_entries_10.data;
    return refs[sub->active_cam_idx_c68].slot_08;
}

void EnbMonitorCamSub_Render(void *sub_raw, void *viewport_raw) {
    EnbMonitorCamSub *sub = sub_raw;
    EnbDrawViewport *viewport = viewport_raw;
    EnbMonitorCamRef *refs;
    EnbScreenTexDesc saved_desc;
    EnbScreenTexDesc sub_desc;
    const void *env_raw;
    const EnbMonitorEnvViewLayout *env_view;
    EnbVec2f label_pos;
    s32 i;
    u32 blit_res = 0U;

    if (sub->cam_entries_10.capacity <= 0) {
        if (sub->scene_c64 != NULL) {
            EnbOverlay_DrawStatusText(gEnbPrint_SystemPtr, kEnbStr_NoMonitorCamera, 32.0f, 200.0f);
        } else {
            EnbOverlay_DrawStatusText(gEnbPrint_SystemPtr, kEnbStr_NoSceneData, 32.0f, 200.0f);
        }
        return;
    }

    if (sub->tex_saved_flag_c70 == 0U) {
        gEnbMonitor_SavedTexRect.x0 = kEnbMonitor_DefaultRectMin[0];
        gEnbMonitor_SavedTexRect.y0 = kEnbMonitor_DefaultRectMin[1];
        gEnbMonitor_SavedTexRect.x1 = kEnbMonitor_DefaultRectMax[0];
        gEnbMonitor_SavedTexRect.y1 = kEnbMonitor_DefaultRectMax[1];

        saved_desc.tex0 = gEnbMonitor_SavedTex0;
        saved_desc.clut_or_misc = gEnbMonitor_SavedTexClut;
        saved_desc.width = gEnbMonitor_SavedTexWidth;
        saved_desc.height = gEnbMonitor_SavedTexHeight;
        saved_desc.viewport_rect = gEnbMonitor_SavedTexRect;
        saved_desc.clear_rgba = gEnbMonitor_SavedClearRgba;
        saved_desc.reserved_2c = 0U;
        saved_desc.origin_pos.x = EnbBits_S32ToF32(gEnbGp_State_418);
        saved_desc.origin_pos.y = gEnbMonitor_SavedOriginY;
        saved_desc.origin_pos.z = gEnbMonitor_SavedOriginZ;
        saved_desc.origin_pos.w = 1.0f;

        enb_push_monitor_tex_desc(viewport, &saved_desc);
        enb_pop_monitor_tex_desc(viewport);
        sub->tex_saved_flag_c70 = 1U;
    }

    sub_desc = *viewport->tex_stack_top;
    sub_desc.viewport_rect = gEnbMonitor_ViewportRect;
    sub_desc.origin_pos.w = 1.0f;
    enb_push_monitor_tex_desc(viewport, &sub_desc);

    refs = sub->cam_entries_10.data;
    EnbMonitorCam_DrawMainView(&refs[sub->active_cam_idx_c68], viewport, &gEnbMonitor_ViewportRect, gEnbMonitor_ViewLayer);
    enb_pop_monitor_tex_desc(viewport);

    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
    env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    env_view = env_raw;
    label_pos.x = (f32)env_view->label_cfg_104->label_x_18;
    label_pos.y = (f32)env_view->label_cfg_104->label_y_1a;
    EnbCamera_DrawLabelText(&sub->cam_1c, viewport, &label_pos, 0x20);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);

    for (i = 0; i < sub->cam_entries_10.capacity; i++) {
        sub->preview_cam_idx_c6c++;
        if (sub->preview_cam_idx_c6c >= sub->cam_entries_10.capacity) {
            sub->preview_cam_idx_c6c = 0;
        }
        if (sub->preview_cam_idx_c6c != sub->active_cam_idx_c68) {
            EnbMonitorCam_DrawPreviewPip(&refs[sub->preview_cam_idx_c6c], viewport);
            break;
        }
    }

    EnbDebug_DrawSceneOverlay(gEnbDebug_SceneOverlayPtr, viewport);

    for (i = 0; i < sub->cam_entries_10.capacity; i++) {
        EnbMonitorCamRef_DrawPipFrame(&refs[i], viewport, &gEnbMonitor_SubWinRects[i], gEnbMonitor_SubWinFlags[i]);
    }

    EnbDraw_BlitScreenTex(
        &blit_res,
        viewport,
        &viewport->tex_stack_top->viewport_rect,
        &viewport->tex_stack_top->viewport_rect,
        env_view->blit_cfg_44->enable_flag);

    gEnbCam_HudScreenLeft = 0;
    gEnbCam_HudScaleX = 1.0f;
    gEnbCam_HudScaleY = 1.0f;
    gEnbCam_HudScreenTop = 0;
}

void EnbMonitorCamSub_UpdateSubWindowLayouts(void *layout_tbl_raw) {
    u8 *base = layout_tbl_raw;
    void *slot_tbl = base + 0x7C;
    void *const *entry_slot;
    const EnbScreenLayoutEntry *entry;
    s32 i;

    entry_slot = EnbPtrArray_IndexU32(slot_tbl, 0x1E);
    entry = *entry_slot;
    if (entry == NULL) {
        const void *fallback = gEnbBss_Buffer_451;
        entry = fallback;
    }
    EnbScreenLayout_ComputeRect(entry, &gEnbMonitor_ViewportRect);
    gEnbMonitor_ViewportRect.x0 = (s32)(0.8f * (f32)gEnbMonitor_ViewportRect.x0);
    gEnbMonitor_ViewportRect.x1 = (s32)(0.8f * (f32)gEnbMonitor_ViewportRect.x1);
    gEnbMonitor_ViewLayer = entry->layer_14;

    for (i = 0; i < 4; i++) {
        entry_slot = EnbPtrArray_IndexU32(slot_tbl, 0x1F + i);
        entry = *entry_slot;
        if (entry == NULL) {
            const void *fallback = gEnbBss_Buffer_451;
            entry = fallback;
        }
        EnbScreenLayout_ComputeRect(entry, &gEnbMonitor_SubWinRects[i]);
        gEnbMonitor_SubWinRects[i].x0 = (s32)(0.8f * (f32)gEnbMonitor_SubWinRects[i].x0);
        gEnbMonitor_SubWinRects[i].x1 = (s32)(0.8f * (f32)gEnbMonitor_SubWinRects[i].x1);
        gEnbMonitor_SubWinFlags[i] = entry->layer_14;
    }
}

void EnbMonitorCamSub_Step(void *sub_raw, void *pad_input_raw, f32 dt) {
    EnbMonitorCamSub *sub = sub_raw;

    EnbMonitorCamSub_StepInput(sub, pad_input_raw, dt);
    if (sub->scene_c64 != NULL) {
        EnbWorld_StepScene(gEnbWorld_ActiveInstance, sub->scene_c64, dt);
    }
    EnbCamera_Step(&sub->cam_1c, dt);
}

void EnbMonitorCamSub_ResetSceneRef(void *sub_raw) {
    EnbMonitorCamSub *sub = sub_raw;

    EnbTypeId_ResetSlot(&sub->type_id_c74);
    enb_release_type_id_slot(&sub->type_id_c74);
    if (sub->scene_c64 != NULL) {
        EnbGhostScene_SetActive(sub->scene_c64, 0);
    }
}

void EnbMonitorCamSub_ActivateScene(void *sub_raw) {
    EnbMonitorCamSub *sub = sub_raw;
    EnbMonitorWorldState *world = gEnbWorld_ActiveInstance;
    void *found_type = NULL;
    EnbTypeIdHeader *type_hdr;

    EnbWorld_FindSceneIdByCode(&found_type, &world->sub_2220, 0x66, 0);
    enb_release_type_id_slot(&sub->type_id_c74);
    sub->type_id_c74 = found_type;
    type_hdr = found_type;
    type_hdr->ref_count++;
    enb_release_type_id_slot(&found_type);

    sub->tex_saved_flag_c70 = 0U;
    if (sub->scene_c64 != NULL) {
        EnbGhostScene_SetActive(sub->scene_c64, 1);
    }
}

s32 EnbMonitorCamSub_BindScene(void *sub_raw, void *scene_raw) {
    EnbMonitorCamSub *sub = sub_raw;
    EnbMonitorSceneHost *scene = scene_raw;
    EnbMonitorCamRef *refs;
    u32 tracker_token = 0U;
    s32 i;

    EnbMemTracker_TagPtr(&tracker_token, kEnbStr_MonitorCamUiTitle);
    if (sub->cam_entries_10.owned != 0U) {
        CRT____destroy_new_array(sub->cam_entries_10.data, EnbGhostSubsysEntry_Destroy);
        sub->cam_entries_10.owned = 0U;
    }
    sub->cam_entries_10.data = NULL;
    sub->cam_entries_10.capacity = 0;
    sub->scene_c64 = scene_raw;

    EnbMonitorCamRefArray_AllocFormatted(&sub->cam_entries_10, scene->monitor_cam_count, kEnbStr_CMonitorCameraCtrlScene_);

    refs = sub->cam_entries_10.data;
    for (i = 0; i < sub->cam_entries_10.capacity; i++) {
        refs[i].index_04 = i;
        refs[i].slot_08 = &scene->monitor_cams[i];
    }

    sub->active_cam_idx_c68 = 0;
    EnbMemTracker_DetachScope(&tracker_token, -1);
    return 1;
}

s32 EnbMonitorCamRefArray_AllocFormatted(void *arr_raw, s32 count, const char *fmt, ...) {
    EnbArrayStorage *arr = arr_raw;
    char tag_buf[32];
    va_list ap;
    u8 *term;
    void *raw_mem;

    va_start(ap, fmt);
    if (arr->owned != 0U) {
        CRT____destroy_new_array(arr->data, EnbGhostSubsysEntry_Destroy);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        const char *empty_str = kEnbStr_Empty;

        if (empty_str != NULL) {
            CRT__strncpy(tag_buf, empty_str, 0x1F);
            term = Crt_InternalHelper_091(tag_buf, 0x1F);
            *term = 0U;
        } else {
            term = Crt_InternalHelper_091(tag_buf, 0);
            *term = 0U;
        }
        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 0x20, fmt, ap);
            term = Crt_InternalHelper_091(tag_buf, 0x1F);
            *term = 0U;
        } else {
            term = Crt_InternalHelper_091(tag_buf, 0);
            *term = 0U;
        }

        raw_mem = EnbMemoryArena_OpNew((u32)((count * 0x0C) + 0x10), tag_buf);
        arr->data = CRT____construct_new_array(
            raw_mem, EnbMonitorCamRef_Construct, EnbGhostSubsysEntry_Destroy, 0x0C, count);
        arr->capacity = count;
        arr->owned = 1U;
    }
    va_end(ap);
    return arr->data != NULL ? 1 : 0;
}

void *EnbMonitorCamRef_Construct(void *ref_raw) {
    EnbMonitorCamRef *ref = ref_raw;

    ref->vtable = kEnbGhostCamAux_Vtable;
    ref->vtable = gEnbData_Table_156;
    return ref;
}

const void *EnbMonitorCamSub_GetTypeDesc(void *sub_raw) {
    (void)sub_raw;
    return kEnbMonitorCamSub_TypeDesc;
}
