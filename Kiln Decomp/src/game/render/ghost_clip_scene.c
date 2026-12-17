#include "render/ghost_clip_scene.h"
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

extern void EnbGhostFilterContainer_DrawOverlay(void *scene_raw, void *viewport_raw);
extern void *EnbGhostFilterContainer_Destroy(void *scene_raw, s16 delete_flag);

static EnbGhostClipWidget *enb_ghost_clip_get_widget(void *ptr_array_raw, s32 slot_idx) {
    void **slot = EnbPtrArray_IndexU32(ptr_array_raw, slot_idx);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(ptr_array_raw, slot_idx);
        return *slot;
    }
    return (EnbGhostClipWidget *)gEnbBss_Buffer_451;
}

static const char *enb_ghost_clip_read_rodata_str_ptr(const void *slot_raw) {
    u32 raw_addr = 0U;

    CRT__memcpy(&raw_addr, slot_raw, sizeof(raw_addr));
    return (const char *)(uintptr_t)raw_addr;
}

static void enb_ghost_clip_copy_vec3(EnbVec3f *dst, const void *src_raw) {
    CRT__memcpy(dst, src_raw, sizeof(*dst));
}

static f32 enb_ghost_clip_read_f32_slot(const s32 *slot) {
    f32 value = 0.0f;

    CRT__memcpy(&value, slot, sizeof(value));
    return value;
}

static void enb_ghost_clip_write_f32_slot(s32 *slot, f32 value) {
    CRT__memcpy(slot, &value, sizeof(value));
}

static void enb_ghost_clip_reset_common(EnbGhostClipSceneState *scene) {
    f32 *vel_pair = (f32 *)(void *)gEnbBss_Buffer_758;

    EnbSceneResList_Cleanup(&scene->viewport);
    if (scene->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_pushed = 0U;
    }
    EnbFileBindHandle_Reset(scene->file_handle);
    scene->owner = NULL;
    scene->confirm_active = 0U;
    scene->confirm_timer = 0.0f;
    scene->state_a = 0;
    scene->state_b = 0;
    vel_pair[0] = 0.0f;
    vel_pair[1] = 0.0f;
    enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_756, 0.0f);
    enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_757, 0.0f);
    gEnbBss_Buffer_760 = 0U;
    gEnbBss_Buffer_761 = 0;
}

static void enb_ghost_clip_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_762);
        gEnbMemoryArena_Initialized = 1U;
    }
}

/* 0x00254010 */
const char *EnbGhostClip_GetTypeName(void) {
    return (const char *)kEnbRoData_Table_2712;
}

/* 0x00254020 */
void EnbGhostClip_DrawClipThunk(void *sub_raw, void *render_ctx) {
    EnbGhostFilterContainer_DrawOverlay((u8 *)sub_raw - 4, render_ctx);
}

/* 0x00254030 */
void *EnbGhostClip_DestroyBaseThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostFilterContainer_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x00254040 */
void EnbGhostClip_EnqueueRender(void *scene_raw) {
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (u8 *)scene_raw + 4);
}

/* 0x00254060 */
void EnbGhostClip_Draw(void *scene_raw, void *render_ctx) {
    EnbGhostClipSceneState *scene = scene_raw;
    void *ptr_array = scene->viewport.ptr_array;

    EnbMenuWidget_SetPtmf48Mode(enb_ghost_clip_get_widget(ptr_array, 1), 2);
    EnbMenuWidget_SetPtmf48Mode(enb_ghost_clip_get_widget(ptr_array, 0xC), 2);
    EnbMenuWidget_SetPtmf48Mode(enb_ghost_clip_get_widget(ptr_array, 0xD), 2);
    EnbDebugQuad_DrawBox(&scene->viewport, render_ctx, 1);

    if (scene->confirm_active != 0U) {
        EnbMenuWidget_DrawTexturedQuad(enb_ghost_clip_get_widget(ptr_array, 1), render_ctx);
        EnbMenuWidget_DrawTexturedQuad(enb_ghost_clip_get_widget(ptr_array, 0xC), render_ctx);
        EnbMenuWidget_DrawText(enb_ghost_clip_get_widget(ptr_array, 0xD), render_ctx);
    }
}

/* 0x00254200 */
void EnbGhostClip_StepUpdate(void *scene_raw, void *pad_input, f32 dt) {
    EnbGhostClipSceneState *scene = scene_raw;
    EnbGhostClipWidget *cursor = NULL;
    f32 cursor_delta[2];
    s32 widget_ids[3];
    s32 text_ids[3];
    u32 held_masked;
    f32 speed_val;
    f32 *vel_pair;
    f32 cur_x;
    f32 cur_y;

    if (EnbMenuFade_StepTimer(&scene->viewport.fade, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(&scene->viewport, gEnbGp_State_111, dt);
        return;
    }

    if (scene->viewport.fade.pending_cmd_state != 0) {
        if (scene->viewport.fade.pending_cmd_state == 2) {
            EnbGhostCamSub_SendCmd(scene, 0);
        }
        scene->viewport.fade.pending_cmd_state = 0;
        return;
    }

    EnbDebugInput_PollPad(&scene->viewport.pad_input, pad_input, dt);
    cursor = scene->cursor_widget;

    if (scene->confirm_active != 0U) {
        scene->confirm_timer += dt;
        if (scene->confirm_timer >= kEnbRoData_Table_1236) {
            EnbGhostCamSub_SendCmd(scene, 0);
        }
        return;
    }

    held_masked = scene->viewport.pad_input.held_buttons & scene->viewport.pad_input.button_mask;
    if ((held_masked & 0x2000U) != 0U) {
        EnbGhostCamSub_SendCmd(scene, 0);
        return;
    }

    if ((held_masked & 0x4000U) != 0U) {
        EnbGhostClipWidget *hit_box = enb_ghost_clip_get_widget(scene->viewport.ptr_array, 0x14);
        s32 box_x0 = hit_box->pos_x;
        s32 box_y0 = hit_box->pos_y;
        s32 box_x1 = box_x0 + hit_box->width;
        s32 box_y1 = box_y0 + hit_box->height;
        s32 cur_px = cursor->pos_x;
        s32 cur_py = cursor->pos_y;

        if (cur_px >= box_x0 && cur_px <= box_x1 && cur_py >= box_y0 && cur_py <= box_y1) {
            u8 **world_bytes = (u8 **)gEnbWorld_ActiveInstance;
            u8 *doc_base = *(u8 **)(*world_bytes + 0x22F0);
            s32 key_idx = EnbDocCore_GetKeyValueFlagAlt(doc_base + 4, 0x2BC40000U, 0);
            s32 selected_widget;
            s32 text_id;

            CRT__memcpy(widget_ids, kEnbRoData_Table_1237, sizeof(widget_ids));
            CRT__memcpy(text_ids, kEnbRoData_Table_1238, sizeof(text_ids));
            selected_widget = widget_ids[key_idx];
            text_id = text_ids[key_idx];

            scene->viewport.fade.host->target_panel->target_slot = 0x14;
            EnbMenuFade_Start(&scene->viewport.fade, &scene->viewport, (1U << 31));
            EnbTitlePanel_SetSlotsActive(&scene->viewport, 1U);

            enb_ghost_clip_copy_vec3(
                &enb_ghost_clip_get_widget(scene->viewport.ptr_array, 1)->tint_or_mode,
                kEnbRoData_Table_1232);
            enb_ghost_clip_copy_vec3(
                &enb_ghost_clip_get_widget(scene->viewport.ptr_array, selected_widget)->tint_or_mode,
                kEnbRoData_Table_1232);
            EnbMenuWidget_SetTextId(
                enb_ghost_clip_get_widget(scene->viewport.ptr_array, 0xD),
                text_id);

            if (selected_widget == 0xC) {
                EnbGhostScene_DispatchEvent(scene->owner->dispatch_scene, 0x1570, 0);
                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x194, 1.0f);
            } else {
                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x195, 1.0f);
            }

            scene->confirm_active = 1U;
            enb_ghost_clip_copy_vec3(&scene->cursor_widget->tint_or_mode, gEnbGp_State_41);
            return;
        }
    }

    vel_pair = (f32 *)(void *)gEnbBss_Buffer_758;
    EnbGhostClip_ResetCursorVelocity(vel_pair);
    speed_val = *((const f32 *)(const void *)kEnbRoData_Table_1235);

    if (EnbGhostClipPad_CheckMask80(&scene->viewport.pad_input) != 0) {
        vel_pair[0] = -speed_val;
    } else if (EnbGhostClipPad_CheckMask20(&scene->viewport.pad_input) != 0) {
        vel_pair[0] = speed_val;
    }

    if (EnbGhostClipPad_CheckMask10(&scene->viewport.pad_input) != 0) {
        vel_pair[1] = -speed_val;
    } else if (EnbGhostClipPad_CheckMask40(&scene->viewport.pad_input) != 0) {
        vel_pair[1] = speed_val;
    }

    EnbSfxVec2f_Init(cursor_delta);
    cursor_delta[0] = enb_ghost_clip_read_f32_slot(&gEnbBss_Buffer_756) + vel_pair[0] * dt;
    cursor_delta[1] = enb_ghost_clip_read_f32_slot(&gEnbBss_Buffer_757) + vel_pair[1] * dt;

    cur_x = cursor_delta[0];
    if ((f32)EnbRect4i_GetX0(scene->bounds_rect) <= cur_x &&
        cur_x <= (f32)EnbRect4i_GetX1(scene->bounds_rect)) {
        enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_756, cur_x);
    }

    cur_y = cursor_delta[1];
    if ((f32)EnbRect4i_GetY0(scene->bounds_rect) <= cur_y &&
        cur_y <= (f32)EnbRect4i_GetY1(scene->bounds_rect)) {
        enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_757, cur_y);
    }

    scene->cursor_widget->pos_x = (s32)enb_ghost_clip_read_f32_slot(&gEnbBss_Buffer_756);
    scene->cursor_widget->pos_y = (s32)enb_ghost_clip_read_f32_slot(&gEnbBss_Buffer_757);
    EnbTitleViewport_StepUpdate(&scene->viewport, &scene->viewport.pad_input, dt);
}

/* 0x002547D0 */
s32 EnbGhostClipPad_CheckMask40(const void *pad_raw) {
    const EnbGhostClipPadInput *pad = pad_raw;

    return ((pad->held_buttons & pad->button_mask) & 0x40U) != 0U ? 1 : 0;
}

/* 0x002547F0 */
s32 EnbGhostClipPad_CheckMask10(const void *pad_raw) {
    const EnbGhostClipPadInput *pad = pad_raw;

    return ((pad->held_buttons & pad->button_mask) & 0x10U) != 0U ? 1 : 0;
}

/* 0x00254810 */
s32 EnbGhostClipPad_CheckMask20(const void *pad_raw) {
    const EnbGhostClipPadInput *pad = pad_raw;

    return ((pad->held_buttons & pad->button_mask) & 0x20U) != 0U ? 1 : 0;
}

/* 0x00254830 */
s32 EnbGhostClipPad_CheckMask80(const void *pad_raw) {
    const EnbGhostClipPadInput *pad = pad_raw;

    return ((pad->held_buttons & pad->button_mask) & 0x80U) != 0U ? 1 : 0;
}

/* 0x00254850 */
void EnbGhostClip_ResetCursorVelocity(void *vel_raw) {
    f32 *vel = vel_raw;

    vel[0] = 0.0f;
    vel[1] = 0.0f;
}

/* 0x00254860 */
void EnbGhostClip_OnExit(void *scene_raw) {
    enb_ghost_clip_reset_common(scene_raw);
}

/* 0x002548F0 */
void EnbGhostClip_OnEnter(void *scene_raw) {
    EnbGhostClipSceneState *scene = scene_raw;
    char path_bind[0x110];
    char path_res[0x110];
    char path_ini[0x110];
    u32 tracker_scope = 0U;
    EnbGhostClipFolderObj *folder = NULL;
    void *item = NULL;
    s32 i;

    EnbMemTracker_TagPtr(&tracker_scope, (const char *)kEnbRoData_Table_2721);
    EnbFileBindHandle_LoadFromFs(
        scene->file_handle,
        EnbPathStatic_Format(path_bind, 2, enb_ghost_clip_read_rodata_str_ptr(kEnbRoData_Table_1234)));

    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uintptr_t)scene->task_desc);
    scene->vm_pushed = 1U;

    EnbSceneResList_LoadFromPath(
        &scene->viewport,
        EnbPathStatic_Format(path_res, 1, enb_ghost_clip_read_rodata_str_ptr(kEnbStr_f)),
        0);

    EnbPathStatic_Format(path_ini, 1, enb_ghost_clip_read_rodata_str_ptr(kEnbRoData_Table_1233));
    EnbDrawViewport_ProjInit(&scene->viewport.fade);
    EnbMenuLayout_LoadIni(&scene->viewport.fade, path_ini);

    if (scene->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->vm_pushed = 0U;
    }

    scene->cursor_widget = enb_ghost_clip_get_widget(scene->viewport.ptr_array, 3);
    EnbMenuFade_Start(&scene->viewport.fade, &scene->viewport, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->viewport, 1U);

    scene->bounds_rect[0] = 0xA;
    scene->bounds_rect[1] = 0xA;
    scene->bounds_rect[2] = 0x276;
    scene->bounds_rect[3] = 0x1B6;

    enb_ghost_clip_copy_vec3(
        &enb_ghost_clip_get_widget(scene->viewport.ptr_array, 1)->tint_or_mode,
        gEnbGp_State_41);
    for (i = 0xA; i < 0xD; i++) {
        enb_ghost_clip_copy_vec3(
            &enb_ghost_clip_get_widget(scene->viewport.ptr_array, i)->tint_or_mode,
            gEnbGp_State_41);
    }

    enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_756, (f32)scene->cursor_widget->pos_x);
    enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_757, (f32)scene->cursor_widget->pos_y);

    folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, (const char *)kEnbRoData_Table_2719);
    enb_ghost_clip_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(
            item,
            (const char *)kEnbRoData_Table_2720,
            (f32 *)(void *)kEnbRoData_Table_1235,
            1,
            -1000.0f,
            1000.0f,
            1.0f);
    }
    folder->vtable->add_child(folder, item, 1);
    EnbMemTracker_DetachScope(&tracker_scope, -1);
}

/* 0x00254C00 */
void EnbGhostClip_CleanupScene(void *scene_raw) {
    enb_ghost_clip_reset_common(scene_raw);
}

/* 0x00254C90 */
s32 EnbGhostClip_ResetWithOwner(void *scene_raw, void *owner_raw) {
    EnbGhostClipSceneState *scene = scene_raw;

    enb_ghost_clip_reset_common(scene);
    scene->owner = owner_raw;
    return 1;
}

/* 0x00254D30 */
void *EnbGhostClip_Construct(void *scene_raw, u32 owner_handle) {
    EnbGhostClipSceneState *scene = scene_raw;
    f32 *vel_pair = (f32 *)(void *)gEnbBss_Buffer_758;
    u32 *file_words = (u32 *)(void *)scene->file_handle;

    EnbRenderChainBinding_Init(scene_raw, owner_handle);
    scene->vtable = gEnbData_Table_572;
    scene->sub_vtable = gEnbData_Table_573;

    EnbFileMgrHandle_Init(scene->file_handle);
    file_words[1] = (u32)(uintptr_t)kEnbSceneLinkCursor_Vtable;
    file_words[2] = 0U;
    file_words[3] = 0U;
    *((u8 *)(void *)&file_words[4]) = 0U;

    EnbTaggedTaskDescriptor_Init(
        (EnbTaggedTaskDescriptor *)scene->task_desc,
        (u32)(uintptr_t)scene->file_handle,
        1U);
    scene->vm_pushed = 0U;

    EnbGhostWorldRegionNode_Construct(&scene->viewport);
    scene->viewport.vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)scene->viewport.channel_desc);
    EnbInlineByteStream_Init((EnbInlineByteStream *)scene->viewport.byte_stream);
    EnbGhostRegionTable7c_Construct(&scene->viewport.fade);
    EnbGhostCamAuxRect_Init(&scene->viewport.pad_input);
    EnbDrawViewport_Construct(&scene->viewport);

    scene->owner = NULL;
    scene->confirm_active = 0U;
    scene->confirm_timer = 0.0f;
    scene->state_a = 0;
    scene->state_b = 0;
    vel_pair[0] = 0.0f;
    vel_pair[1] = 0.0f;
    enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_756, 0.0f);
    enb_ghost_clip_write_f32_slot(&gEnbBss_Buffer_757, 0.0f);
    gEnbBss_Buffer_760 = 0U;
    gEnbBss_Buffer_761 = 0;
    return scene;
}

/* 0x00254E40 */
void EnbGhostClip_DrawSubThunk(void *sub_raw, void *render_ctx) {
    EnbGhostClip_Draw((u8 *)sub_raw - 4, render_ctx);
}

/* 0x00254E50 */
void *EnbGhostClip_DestroyDerivedSubThunk(void *sub_raw, s16 delete_flag) {
    return EnbStayClipScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}
