#include "field/ghost_filter_subscenes.h"

#include "boot/memory_arena_core.h"
#include "core/stream_channels.h"
#include "core/task_descriptors.h"
#include "field/ghost_region_dtors.h"
#include "field/stay_scene_dtors.h"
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

#include <string.h>

/* Pending unlifted callees in neighboring swL clusters */
extern void *EnbPastVisionScene_Destroy(void *obj_raw, s16 delete_flag); /* 0x0024BA50 */
extern void EnbPastVisionDebug_BuildTweakerPanel(void *unused_raw, void *panel_raw);  /* 0x0024BBF0 */

static inline EnbGhostFilterWidget *GetSlotWidgetOrFallback(EnbGhostFilterViewportBlock *vp, s32 index) {
    void **entry = (void **)EnbPtrArray_IndexU32(vp->widget_slots, index);
    if (*entry != NULL) {
        return (EnbGhostFilterWidget *)*((void **)EnbPtrArray_IndexU32(vp->widget_slots, index));
    }
    return (EnbGhostFilterWidget *)(void *)gEnbBss_Buffer_451;
}

static inline void CopyWidgetVec3(EnbGhostFilterWidget *widget, const void *src) {
    const f32 *vec = (const f32 *)src;
    widget->pos.x = vec[0];
    widget->pos.y = vec[1];
    widget->pos.z = vec[2];
}

static inline const char *LoadRodataCStrPtr(const void *slot_raw) {
    return (const char *)(uptr)(*(const u32 *)slot_raw);
}

static void EnsureDefaultPadSpriteInit(void) {
    if ((s8)gEnbGp_State_31 != 0) {
        return;
    }
    EnbPadSpriteCfg_Construct((EnbSpriteDrawConfig *)gEnbGp_State_30);
    if ((s8)gEnbPad_DefaultSpriteCfgInit == 0) {
        EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
        gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
        Crt_InternalHelper_103(&gEnbPad_DefaultSpriteCfg, EnbPadDefaultSprite_Destroy, gEnbBss_Buffer_738);
        gEnbPad_DefaultSpriteCfgInit = 1;
    }
    EnbPadSpriteCtrl_AttachSprite((EnbSpriteDrawConfig *)gEnbGp_State_30, &gEnbPad_DefaultSpriteCfg, 0, 0);
    Crt_InternalHelper_103(gEnbGp_State_30, EnbPadSpriteCfg_BaseDestroy, gEnbBss_Buffer_737);
    gEnbGp_State_31 = 1;
}

static s32 StepSceneFadeAndDebugRect(EnbGhostFilterViewportBlock *vp, f32 dt) {
    if (EnbMenuFade_StepTimer(&vp->fade_ctrl, dt) == 0) {
        return 0;
    }
    if ((s8)gEnbGp_State_110 == 0) {
        EnbDebugRect_Reset(gEnbGp_State_111);
        gEnbGp_State_110 = 1;
    }
    EnbTitleViewport_StepUpdate(vp, gEnbGp_State_111, dt);
    return 1;
}

static void CleanupSubSceneResources(EnbGhostFilterBindHeader *core, EnbGhostFilterViewportBlock *vp) {
    EnbSceneResList_Cleanup(vp);
    if (core->bind_slot.active_flag != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        core->bind_slot.active_flag = 0U;
    }
    EnbFileBindHandle_Reset(&core->bind_slot.bind_handle);
}

static void LoadSubSceneResAndIni(EnbGhostFilterBindHeader *core, EnbGhostFilterViewportBlock *vp,
                                  const char *res_path, const char *ini_path) {
    char res_buf[272];
    char ini_buf[272];

    EnbPathStatic_Format(res_buf, 1, res_path);
    EnbSceneResList_LoadFromPath(vp, res_buf, 0);
    EnbPathStatic_Format(ini_buf, 1, ini_path);
    EnbDrawViewport_ProjInit(&vp->fade_ctrl);
    EnbMenuLayout_LoadIni(&vp->fade_ctrl, ini_buf);
    if (core->bind_slot.active_flag != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        core->bind_slot.active_flag = 0U;
    }
}

static void InitSceneBindingAndCore(EnbGhostFilterBindHeader *core, const void *vtable0, const void *vtable4) {
    EnbRenderChainBinding_Init(&core->render_binding, 0U);
    core->render_binding.primary_vtable = vtable0;
    core->render_binding.secondary_vtable = vtable4;
    EnbFileMgrHandle_Init(&core->bind_slot.bind_handle);
    core->bind_slot.bind_handle.buf.vtable = (const EnbOwnedMemBufVtable *)(const void *)kEnbSceneLinkCursor_Vtable;
    core->bind_slot.bind_handle.buf.data = NULL;
    core->bind_slot.bind_handle.buf.size = 0U;
    core->bind_slot.bind_handle.buf.owned = 0U;
    EnbTaggedTaskDescriptor_Init(&core->task_desc, (u32)(uptr)&core->bind_slot.bind_handle, 1U);
    core->bind_slot.active_flag = 0U;
}

static void InitRegionViewportBlock(EnbGhostFilterViewportBlock *vp) {
    EnbGhostWorldRegionNode_Construct(vp);
    vp->vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init(&vp->channel);
    EnbInlineByteStream_Init(&vp->byte_stream);
    EnbGhostRegionTable7c_Construct(&vp->fade_ctrl);
    EnbGhostCamAuxRect_Init(&vp->pad_state);
    EnbDrawViewport_Construct(vp);
}

static void InitTitleCursorSlot(EnbGhostFilterCursorSlot *cursor_slot) {
    cursor_slot->vtable = (const EnbGhostFilterCursorVtable *)&kEnbMiBase_Vtable;
    cursor_slot->vtable = (const EnbGhostFilterCursorVtable *)kEnbStaySceneSlot_Vtable;
    cursor_slot->vtable = (const EnbGhostFilterCursorVtable *)gEnbData_Table_429;
    cursor_slot->range = NULL;
    cursor_slot->cur_idx = 0;
    cursor_slot->max_idx = 0;
    cursor_slot->prev_idx = 0;
    cursor_slot->dirty = 0U;
    cursor_slot->clamp_fn = EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(cursor_slot);
}

static void SetupSlotTitleWidget(EnbGhostFilterCursorSlot *widget, void *storage, u32 window_start,
                                 s32 window_count, const void *pos_src) {
    EnbVec3f pos;
    const f32 *src = (const f32 *)pos_src;

    pos.x = src[0];
    pos.y = src[1];
    pos.z = src[2];
    EnbTitleWidget_BindStorage(widget, storage);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)widget, window_start, window_count);
    EnbTitleWidget_SetPos(widget, &pos);
}

static void InvokeCursorVirtualRefresh(EnbGhostFilterCursorSlot *cursor_slot, s32 mode_arg) {
    cursor_slot->vtable->refresh_mode(cursor_slot, mode_arg);
}

/* 0x0024C040 */
void EnbGhostFilterSub_ResetFlag60d(void *scene_raw) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;
    scene->stepping_sub_flag = 0U;
}

/* 0x0024C050 */
void EnbGhostFilterSub_InitDifficultyMarkers(void *scene_raw) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;
    EnbGhostFilterWorld *world = (EnbGhostFilterWorld *)gEnbWorld_ActiveInstance;
    s32 flag;
    EnbGhostFilterWidget *widget0;
    EnbGhostFilterWidget *widget1;

    scene->done_flag = 0U;
    flag = EnbDocCore_GetKeyValueFlagAlt(&world->doc_holder->doc_core, 0x2EE00000U, 0);
    widget0 = GetSlotWidgetOrFallback(&scene->vp, 0x14);
    CopyWidgetVec3(widget0, (flag == 0) ? (const void *)kEnbRoData_Table_1192 : (const void *)gEnbGp_State_41);
    widget1 = GetSlotWidgetOrFallback(&scene->vp, 0x15);
    CopyWidgetVec3(widget1, (flag != 0) ? (const void *)kEnbRoData_Table_1192 : (const void *)gEnbGp_State_41);
}

/* 0x0024C1A0 */
void EnbGhostFilterSub_Draw(void *scene_raw, void *render_ctx_raw) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;
    EnbDrawViewport *render_ctx = (EnbDrawViewport *)render_ctx_raw;
    EnbScreenTexDesc **stack_top_ptr = &render_ctx->tex_stack_top;
    EnbScreenTexDesc target_desc;
    EnbScreenTexDesc popped_desc;
    EnbRect4i layout_rect;
    EnbDrawCamera cam;
    EnbVec4f proj_vec;
    f32 mat[4][4];

    EnbMenuWidget_SetPtmf48Mode(GetSlotWidgetOrFallback(&scene->vp, 9), 2);
    EnbDebugQuad_DrawBox(&scene->vp, render_ctx_raw, 1);
    EnbDebugOverlay_BuildFrameList(render_ctx_raw);

    target_desc = **stack_top_ptr;
    EnbScreenLayout_ComputeRect(GetSlotWidgetOrFallback(&scene->vp, 0x19), &layout_rect);
    layout_rect.x0 = (s32)(0.8f * (f32)layout_rect.x0);
    layout_rect.x1 = (s32)(0.8f * (f32)layout_rect.x1);

    target_desc.viewport_rect = layout_rect;
    target_desc.origin_pos.w = 1.0f;

    (*stack_top_ptr)--;
    **stack_top_ptr = target_desc;
    EnbDrawViewport_PushRenderTarget(&target_desc, render_ctx, 0);

    if (scene->world_scene != NULL) {
        f32 rot_x = *(const f32 *)&gEnbBss_Buffer_728;
        f32 rot_y = *(const f32 *)&gEnbBss_Buffer_729;

        EnbDrawCamera_Construct(&cam);
        sceVu0RotMatrixZ(mat, (f32 *)(uptr)kEnbStr_EmptySceneName, 0.0f);
        sceVu0RotMatrixX(mat, mat, rot_x);
        sceVu0RotMatrixY(mat, mat, rot_y);
        mat[3][0] = *(const f32 *)gEnbBss_Buffer_730;
        mat[3][1] = *(const f32 *)gEnbBss_Buffer_731;
        mat[3][2] = *(const f32 *)gEnbBss_Buffer_732;
        mat[3][3] = 1.0f;
        sceVu0CopyMatrix(cam.view_mat.m, mat);
        EnbDrawCamera_BuildMatrix(&cam);
        EnbDrawViewport_ApplyCamera(render_ctx, &cam);
        scene->world_scene->vtable->render(scene->world_scene, render_ctx_raw);
    }

    EnbScreenTexDesc_PopCopy(&popped_desc, stack_top_ptr);
    EnbDrawViewport_PushRenderTargetSwapped(render_ctx, EnbScreenTexDescPtr_Deref(stack_top_ptr), 0);
    EnbVec4_CopyFromVec3(&proj_vec,
                         (const EnbVec3f *)EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(stack_top_ptr)));
    EnbDrawViewport_UpdateProjVec(render_ctx, &proj_vec);

    if (scene->done_flag != 0U) {
        EnbMenuWidget_DrawTexturedQuad(GetSlotWidgetOrFallback(&scene->vp, 9), render_ctx_raw);
    }
}

/* 0x0024C540 */
void EnbGhostFilterSub_Step(void *scene_raw, void *pad_input_raw, f32 dt) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;
    EnbGhostFilterPadState *pad_state;
    u32 pressed;

    if (scene->stepping_sub_flag != 0U) {
        EnbWorld_StepScene(gEnbWorld_ActiveInstance, scene->world_scene, dt);
        return;
    }

    if (scene->world_scene != NULL) {
        EnbGhostLayout_StepFrame(scene->world_scene, dt);
    }

    if (StepSceneFadeAndDebugRect(&scene->vp, dt) != 0) {
        return;
    }
    if (scene->done_flag != 0U) {
        return;
    }

    if (scene->vp.list_mode != 0) {
        if (scene->vp.list_mode == 2) {
            EnbGhostCamSub_SendCmd(scene, 0);
        }
        scene->vp.list_mode = 0;
        return;
    }

    pad_state = &scene->vp.pad_state;
    EnbDebugInput_PollPad(pad_state, pad_input_raw, dt);
    pressed = pad_state->pressed_buttons & pad_state->active_mask;
    if ((pressed & 0x2000U) != 0U) {
        EnbMenuFade_Start(&scene->vp.fade_ctrl, &scene->vp, 2U);
        EnbTitlePanel_SetSlotsActive(&scene->vp, 0U);
        return;
    }

    if ((pressed & 0x4000U) != 0U) {
        s32 cursor_idx = scene->cursor_slot.cur_idx;
        EnbGhostFilterWorld *world = (EnbGhostFilterWorld *)gEnbWorld_ActiveInstance;
        s32 cur_flag = EnbDocCore_GetKeyValueFlagAlt(&world->doc_holder->doc_core, 0x2EE00000U, 0);
        EnbGhostFilterFocusTarget *fade_ctx = scene->vp.fade_ctrl.focus_owner->target;

        fade_ctx->selected_cmd = cursor_idx + 4;
        EnbMenuFade_Start(&scene->vp.fade_ctrl, &scene->vp, (1U << 31));
        EnbTitlePanel_SetSlotsActive(&scene->vp, 1U);

        if ((u32)(cursor_idx ^ cur_flag) == 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x131, 1.0f);
            EnbGhostScene_DispatchEvent(scene->world_scene, 0x15C6, 0);
            EnbGhostScene_DispatchEvent(scene->core.owner_scene->dispatch_target, 0x15BE, 0);
            scene->done_flag = 1U;
            scene->stepping_sub_flag = 1U;
            CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 0x14),
                           (cur_flag == 0) ? (const void *)kEnbRoData_Table_1192 : (const void *)gEnbGp_State_41);
            CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 0x15),
                           (cur_flag != 0) ? (const void *)kEnbRoData_Table_1192 : (const void *)gEnbGp_State_41);
            return;
        }
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x135, 1.0f);
    }

    EnbTitleViewport_StepUpdate(&scene->vp, pad_state, dt);
    scene->vp.list_mode = 0;
}

/* 0x0024C8D0 */
void EnbGhostFilterSub_Close(void *scene_raw) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;
    CleanupSubSceneResources(&scene->core, &scene->vp);
}

/* 0x0024C920 */
void EnbGhostFilterSub_Open(void *scene_raw) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;
    EnbGhostFilterWorld *world;
    s32 flag;
    EnbGhostFilterWidget *widget;
    char path_buf[272];
    u8 scope_guard[16];

    EnbMemTracker_TagPtr(scope_guard, (const char *)(const void *)kEnbRoData_Table_2687);
    world = (EnbGhostFilterWorld *)gEnbWorld_ActiveInstance;
    flag = (EnbDocCore_GetKeyValueFlagAlt(&world->doc_holder->doc_core, 0x2EE00000U, 0) != 0) ? 1 : 0;

    EnbPathStatic_Format(path_buf, 2, LoadRodataCStrPtr(kEnbRoData_Table_1193));
    EnbFileBindHandle_LoadFromFs(&scene->core.bind_slot.bind_handle, path_buf);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->core.task_desc);
    scene->core.bind_slot.active_flag = 1U;

    LoadSubSceneResAndIni(&scene->core, &scene->vp, LoadRodataCStrPtr(kEnbStr_Pa), LoadRodataCStrPtr(kEnbStr_pa));
    EnbMenuFade_Start(&scene->vp.fade_ctrl, &scene->vp, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->vp, 1U);

    SetupSlotTitleWidget(&scene->cursor_slot, scene->cursor_storage, 4U, 2, kEnbRoData_Table_1197);
    EnbTitlePanel_BindChild(&scene->vp, 0, &scene->cursor_slot);
    scene->cursor_slot.owner = 0;
    InvokeCursorVirtualRefresh(&scene->cursor_slot, (flag == 0) ? 1 : 0);
    EnbTitlePanel_SetMode(&scene->vp, 0);

    widget = GetSlotWidgetOrFallback(&scene->vp, 8);
    CopyWidgetVec3(widget, gEnbGp_State_41);
    scene->slot_accessor.widget = widget;
    EnbTitlePanel_RegisterWidget(&scene->vp, 0, &scene->slot_accessor);

    CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 0x14),
                   (flag == 0) ? (const void *)kEnbRoData_Table_1192 : (const void *)gEnbGp_State_41);
    CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 0x15),
                   (flag != 0) ? (const void *)kEnbRoData_Table_1192 : (const void *)gEnbGp_State_41);

    EnbPastVisionDebug_BuildTweakerPanel(
        scene, EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, (const char *)(const void *)kEnbRoData_Table_2688));
    EnbMemTracker_DetachScope(scope_guard, -1);
}

/* 0x0024CC50 */
s32 EnbGhostFilterSub_StartTransition(void *scene_raw, void *owner_raw) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;

    scene->core.owner_scene = NULL;
    scene->world_scene = NULL;
    scene->done_flag = 0U;
    scene->stepping_sub_flag = 0U;
    CleanupSubSceneResources(&scene->core, &scene->vp);
    scene->core.owner_scene = (EnbGhostFilterOwnerScene *)owner_raw;
    scene->world_scene = (EnbGhostFilterWorldScene *)EnbWorld_SwitchScene(gEnbWorld_ActiveInstance, kEnbStr_m_120_00);
    EnbGhostScene_SetActive(scene->world_scene, 1);
    return 1;
}

/* 0x0024CCE0 */
void *EnbGhostFilterSubScene_Construct(void *scene_raw) {
    EnbGhostFilterSubScene *scene = (EnbGhostFilterSubScene *)scene_raw;

    InitSceneBindingAndCore(&scene->core, gEnbData_Table_555, gEnbData_Table_556);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_accessor, -1);
    InitRegionViewportBlock(&scene->vp);
    InitTitleCursorSlot(&scene->cursor_slot);
    scene->core.owner_scene = NULL;
    scene->world_scene = NULL;
    scene->done_flag = 0U;
    scene->stepping_sub_flag = 0U;
    return scene_raw;
}

/* 0x0024CE20 */
const void *EnbGhostFilterSub_GetName(void) {
    return kEnbRoData_Table_2680;
}

/* 0x0024CE30 */
void EnbGhostFilterSub_DrawThunk(void *scene_sub_raw, void *render_ctx_raw) {
    EnbGhostFilterSub_Draw((u8 *)scene_sub_raw - 4, render_ctx_raw);
}

/* 0x0024CE40 */
void *EnbGhostFilterSub_DestroyThunk(void *scene_sub_raw, s16 delete_flag) {
    return EnbPastVisionScene_Destroy((u8 *)scene_sub_raw - 4, delete_flag);
}

/* 0x0024CE50 */
void EnbGhostFilter_Draw(void *scene_raw, void *render_ctx_raw) {
    EnbGhostFilterScene *scene = (EnbGhostFilterScene *)scene_raw;
    EnbDebugQuad_DrawBox(&scene->vp, render_ctx_raw, 1);
}

/* 0x0024CE60 */
void EnbGhostFilter_Step(void *scene_raw, void *pad_input_raw, f32 dt) {
    EnbGhostFilterScene *scene = (EnbGhostFilterScene *)scene_raw;
    s32 sound_state = 0;
    EnbGhostFilterPadState *pad_state;
    u32 pressed;

    if (scene->sfx_pending != 0U) {
        f32 rem = scene->sfx_timer - dt;
        if (rem <= 0.0f) {
            scene->sfx_timer = rem;
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, scene->sfx_id, 1.0f);
            scene->sfx_id = 0;
            scene->sfx_timer = 0.0f;
            scene->sfx_pending = 0U;
            sound_state = scene->sfx_id;
        } else {
            sound_state = -1;
        }
    }

    if (sound_state < 0) {
        EnsureDefaultPadSpriteInit();
        EnbTitleViewport_PollAndStep(&scene->vp, dt);
        return;
    }

    if (StepSceneFadeAndDebugRect(&scene->vp, dt) != 0) {
        return;
    }

    if (scene->active_state == 0) {
        f32 timer = scene->close_timer - dt;
        if (timer < 0.0f) {
            scene->close_timer = timer;
            EnbGhostCamSub_SendCmd(scene, 0);
        }
        return;
    }

    if (scene->vp.list_mode != 0) {
        if (scene->vp.list_mode == 2) {
            EnbGhostCamSub_SendCmd(scene, 0);
        }
        goto refresh_tiles;
    }

    pad_state = &scene->vp.pad_state;
    EnbDebugInput_PollPad(pad_state, pad_input_raw, dt);
    pressed = pad_state->pressed_buttons & pad_state->active_mask;
    if ((pressed & 0x2000U) != 0U) {
        EnbGhostCamSub_SendCmd(scene, 0);
        return;
    }

    if ((pressed & 0x4000U) != 0U) {
        s32 selected = scene->list_slot.grid.selected_cell;
        EnbGhostFilterFocusTarget *fade_ctx = scene->vp.fade_ctrl.focus_owner->target;

        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12C, 1.0f);
        scene->sfx_id = 0x18F;
        scene->sfx_timer = 0.4f;
        scene->sfx_pending = 1U;
        fade_ctx->selected_cmd = selected + 0x14;
        EnbMenuFade_Start(&scene->vp.fade_ctrl, &scene->vp, (1U << 31));
        EnbTitlePanel_SetSlotsActive(&scene->vp, 1U);

        if (selected < 6) {
            s32 col = scene->cursor_slot.cur_idx;
            if (col == -1) {
                scene->sfx_id = 0x12E;
                scene->sfx_timer = 0.3f;
                scene->sfx_pending = 1U;
            } else {
                s32 next_col;
                *(u8 *)EnbGhostFilter_CharAt(scene->code_digits, col) = (u8)selected;
                next_col = col + 1;
                if (next_col < 0) {
                    next_col = 0;
                } else if (next_col >= 9) {
                    next_col = 8;
                }
                if (next_col == 8) {
                    scene->list_slot.grid.col = 0;
                    scene->list_slot.grid.row = 2;
                    EnbTitleCursor_SelectCell(&scene->list_slot.grid, scene->list_slot.grid.col,
                                              scene->list_slot.grid.row);
                    if (scene->list_slot.cur_idx != scene->list_slot.grid.selected_cell) {
                        scene->list_slot.cur_idx = scene->list_slot.grid.selected_cell;
                        scene->list_slot.dirty = 1U;
                    }
                    InvokeCursorVirtualRefresh(&scene->cursor_slot, -1);
                    scene->slot_accessor_b.active_flag = 0U;
                } else {
                    InvokeCursorVirtualRefresh(&scene->cursor_slot, (s32)(uptr)scene->cursor_slot.vtable);
                    (void)next_col;
                }
            }
        } else if (selected == 6) {
            u8 target_bytes[8];
            const u8 *table_bytes = (const u8 *)kEnbRoData_Table_1203;
            s32 idx;
            for (idx = 0; idx < 8; idx++) {
                *(u8 *)EnbGhostFilter_CharAt(target_bytes, idx) = table_bytes[idx];
            }
            if (EnbGhostFilter_BytesEqual8(scene->code_digits, target_bytes) != 0) {
                scene->sfx_id = 0x12D;
                scene->sfx_timer = 0.4f;
                scene->sfx_pending = 1U;
                EnbGhostScene_DispatchEvent(scene->core.owner_scene->dispatch_target, 0x1622, 0);
                CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 1), gEnbGp_State_41);
                CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 2), kEnbRoData_Table_1198);
                scene->active_state = 0;
                scene->close_timer = 2.0f;
            } else {
                scene->sfx_id = 0x12E;
                scene->sfx_timer = 0.4f;
                scene->sfx_pending = 1U;
            }
        }

        if (selected == 6 || selected == 7) {
            CRT__memset(scene->code_digits, 6, 8);
            InvokeCursorVirtualRefresh(&scene->cursor_slot, 0);
            scene->slot_accessor_b.active_flag = 1U;
        }
    }

    EnbTitleViewport_StepUpdate(&scene->vp, pad_state, dt);

refresh_tiles:
    {
        u32 idx;
        s32 tile_wh[2];
        s32 cols[2];
        for (idx = 0xB; idx < 0x13U; idx++) {
            const u8 *ch = (const u8 *)EnbGhostFilter_CharAt(scene->code_digits, (s32)(idx - 0xB));
            tile_wh[0] = 0x1C;
            tile_wh[1] = 0x1F;
            cols[0] = 4;
            cols[1] = 2;
            EnbMenuWidget_SetTileFrame(GetSlotWidgetOrFallback(&scene->vp, (s32)idx), *ch, tile_wh, cols);
        }
        scene->vp.list_mode = 0;
    }
}

/* 0x0024D4F0 */
void EnbGhostFilter_Close(void *scene_raw) {
    EnbGhostFilterScene *scene = (EnbGhostFilterScene *)scene_raw;
    CleanupSubSceneResources(&scene->core, &scene->vp);
    scene->core.owner_scene = NULL;
    scene->active_state = 1;
    scene->close_timer = 0.0f;
}

/* 0x0024D550 */
void EnbGhostFilter_Open(void *scene_raw) {
    EnbGhostFilterScene *scene = (EnbGhostFilterScene *)scene_raw;
    EnbGhostFilterWidget *widget;
    char path_buf[272];
    u8 scope_guard[16];
    s32 idx;

    EnbMemTracker_TagPtr(scope_guard, (const char *)(const void *)kEnbRoData_Table_2689);
    EnbPathStatic_Format(path_buf, 2, LoadRodataCStrPtr(kEnbRoData_Table_1201));
    EnbFileBindHandle_LoadFromFs(&scene->core.bind_slot.bind_handle, path_buf);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->core.task_desc);
    scene->core.bind_slot.active_flag = 1U;

    LoadSubSceneResAndIni(&scene->core, &scene->vp, LoadRodataCStrPtr(kEnbRoData_Table_1199),
                          LoadRodataCStrPtr(kEnbRoData_Table_1200));

    EnbTitlePanel_SetupCursor(&scene->list_slot, 0x14, 8, kEnbRoData_Table_1202, 3, 3, 0);
    SetupSlotTitleWidget(&scene->cursor_slot, scene->cursor_storage, 0xB, 8, gEnbGp_State_41);

    EnbTitlePanel_BindChild(&scene->vp, 0, &scene->list_slot);
    scene->cursor_slot.owner = 0;
    EnbTitlePanel_BindChild(&scene->vp, 1, &scene->cursor_slot);
    InvokeCursorVirtualRefresh((EnbGhostFilterCursorSlot *)&scene->list_slot, 0);
    InvokeCursorVirtualRefresh(&scene->cursor_slot, 0);
    EnbTitlePanel_SetMode(&scene->vp, 0);

    widget = GetSlotWidgetOrFallback(&scene->vp, 0x28);
    CopyWidgetVec3(widget, gEnbGp_State_41);
    scene->slot_accessor_a.widget = widget;

    widget = GetSlotWidgetOrFallback(&scene->vp, 0x29);
    CopyWidgetVec3(widget, gEnbGp_State_41);
    scene->slot_accessor_b.widget = widget;

    EnbTitlePanel_RegisterWidget(&scene->vp, 0, &scene->slot_accessor_a);
    EnbTitlePanel_RegisterWidget(&scene->vp, 1, &scene->slot_accessor_b);
    scene->cursor_slot.target_slot = 1;

    CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 2), gEnbGp_State_41);
    CRT__memset(scene->code_digits, 6, 8);
    for (idx = 0xB; idx < 0x13; idx++) {
        EnbGhostFilterWidget *w = GetSlotWidgetOrFallback(&scene->vp, idx);
        w->sub_data->tile_u = 0;
        w = GetSlotWidgetOrFallback(&scene->vp, idx);
        w->sub_data->tile_v = 0;
    }

    EnbMenuFade_Start(&scene->vp.fade_ctrl, &scene->vp, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->vp, 1U);
    EnbMemTracker_DetachScope(scope_guard, -1);
}

/* 0x0024D8F0 */
void EnbGhostFilter_CleanupScene(void *scene_raw) {
    EnbGhostFilter_Close(scene_raw);
}

/* 0x0024D950 */
s32 EnbGhostFilter_StartTransition(void *scene_raw, void *owner_raw) {
    EnbGhostFilterScene *scene = (EnbGhostFilterScene *)scene_raw;
    EnbGhostFilter_Close(scene_raw);
    scene->core.owner_scene = (EnbGhostFilterOwnerScene *)owner_raw;
    return 1;
}

/* 0x0024D9C0 */
void *EnbGhostFilter_Construct(void *scene_raw) {
    EnbGhostFilterScene *scene = (EnbGhostFilterScene *)scene_raw;

    InitSceneBindingAndCore(&scene->core, gEnbData_Table_557, gEnbData_Table_558);
    EnbTitleListSlot_Construct(&scene->list_slot);
    InitTitleCursorSlot(&scene->cursor_slot);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_accessor_a, -1);
    scene->slot_accessor_a.vtable = gEnbData_Table_477;
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_accessor_b, -1);
    scene->slot_accessor_b.vtable = gEnbData_Table_477;
    InitRegionViewportBlock(&scene->vp);

    scene->sfx_id = 0;
    scene->sfx_timer = 0.0f;
    scene->sfx_pending = 0U;
    scene->core.owner_scene = NULL;
    scene->active_state = 1;
    scene->close_timer = 0.0f;
    return scene_raw;
}

/* 0x0024DB30 */
void *EnbGhostFilter_CharAt(void *buf_raw, s32 index) {
    return (u8 *)buf_raw + index;
}

/* 0x0024DB40 */
s32 EnbGhostFilter_BytesEqual8(const void *lhs_raw, const void *rhs_raw) {
    const u8 *lhs = (const u8 *)lhs_raw;
    const u8 *rhs = (const u8 *)rhs_raw;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (lhs[i] != rhs[i]) {
            return 0;
        }
    }
    return 1;
}

/* 0x0024DB90 */
void EnbGhostFilter_DrawThunk(void *scene_sub_raw, void *render_ctx_raw) {
    EnbGhostFilter_Draw((u8 *)scene_sub_raw - 4, render_ctx_raw);
}

/* 0x0024DBA0 */
void *EnbGhostFilter_DestroyThunk(void *scene_sub_raw, s16 delete_flag) {
    return EnbStayFilterScene_Destroy((u8 *)scene_sub_raw - 4, delete_flag);
}

/* 0x0024DBB0 */
void EnbGhostFilterAlt_EnqueueDraw(void *scene_raw) {
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, (u8 *)scene_raw + 4);
}

/* 0x0024DBD0 */
void EnbGhostFilterAlt_ResetOrCancel(void *scene_raw) {
    EnbGhostFilterAltScene *scene = (EnbGhostFilterAltScene *)scene_raw;
    if (scene->active_state == 0) {
        EnbGhostCamSub_SendCmd(scene_raw, 0);
    } else {
        scene->locked_flag = 0U;
    }
}

/* 0x0024DC10 */
void EnbGhostFilterAlt_Draw(void *scene_raw, void *render_ctx_raw) {
    EnbGhostFilterAltScene *scene = (EnbGhostFilterAltScene *)scene_raw;
    EnbDebugQuad_DrawBox(&scene->vp, render_ctx_raw, 1);
}

/* 0x0024DC20 */
void EnbGhostFilterAlt_Step(void *scene_raw, void *pad_input_raw, f32 dt) {
    EnbGhostFilterAltScene *scene = (EnbGhostFilterAltScene *)scene_raw;
    EnbGhostFilterPadState *pad_state;
    u32 pressed;
    u32 idx;

    EnbWorld_StepScene(gEnbWorld_ActiveInstance, scene->core.owner_scene->dispatch_target, dt);

    if (scene->sfx_pending != 0U) {
        f32 rem = scene->sfx_timer - dt;
        if (rem <= 0.0f) {
            scene->sfx_timer = rem;
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, scene->sfx_id, 1.0f);
            scene->sfx_id = 0;
            scene->sfx_timer = 0.0f;
            scene->sfx_pending = 0U;
        }
    }

    if (scene->locked_flag != 0U) {
        if ((s8)gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(&scene->vp, gEnbGp_State_111, dt);
        return;
    }

    {
        s32 list_mode = scene->vp.list_mode;
        if (list_mode != 0 && list_mode != 1) {
            if (list_mode == 2) {
                EnbGhostCamSub_SendCmd(scene, 0);
            }
            goto update_name_slots;
        }
    }

    pad_state = &scene->vp.pad_state;
    EnbDebugInput_PollPad(pad_state, pad_input_raw, dt);
    pressed = pad_state->pressed_buttons & pad_state->active_mask;
    if ((pressed & 0x2000U) != 0U) {
        EnbGhostCamSub_SendCmd(scene, 0);
        return;
    }

    if ((pressed & 0x4000U) != 0U) {
        s32 selected = scene->list_slot.grid.selected_cell;
        EnbGhostFilterFocusTarget *fade_ctx = scene->vp.fade_ctrl.focus_owner->target;

        fade_ctx->selected_cmd = selected + 0xA;
        EnbMenuFade_Start(&scene->vp.fade_ctrl, &scene->vp, (1U << 31));
        EnbTitlePanel_SetSlotsActive(&scene->vp, 1U);

        if (selected < 5) {
            s32 col = scene->cursor_slot.cur_idx;
            if (col == -1) {
                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x195, 1.0f);
            } else {
                s32 next_col;
                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x198, 1.0f);
                scene->input_name[col] = (char)(selected + 0x41);
                next_col = col + 1;
                if (next_col < 0) {
                    next_col = 0;
                } else if (next_col >= 9) {
                    next_col = 8;
                }
                if (next_col == 8) {
                    scene->list_slot.grid.col = 0;
                    scene->list_slot.grid.row = 1;
                    EnbTitleCursor_SelectCell(&scene->list_slot.grid, scene->list_slot.grid.col,
                                              scene->list_slot.grid.row);
                    if (scene->list_slot.cur_idx != scene->list_slot.grid.selected_cell) {
                        scene->list_slot.cur_idx = scene->list_slot.grid.selected_cell;
                        scene->list_slot.dirty = 1U;
                    }
                    InvokeCursorVirtualRefresh(&scene->cursor_slot, -1);
                } else {
                    InvokeCursorVirtualRefresh(&scene->cursor_slot, (s32)(uptr)scene->cursor_slot.vtable);
                }
            }
        } else if (selected == 5) {
            const char *expected = LoadRodataCStrPtr(kEnbRoData_Table_1207);
            s32 matched = 0;
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x194, 1.0f);
            if (expected != NULL) {
                matched = (strcmp(scene->input_name, expected) == 0) ? 1 : 0;
            }
            if (matched != 0) {
                scene->sfx_id = 0x196;
                scene->sfx_timer = 0.4f;
                scene->sfx_pending = 1U;
                EnbGhostScene_DispatchEvent(scene->core.owner_scene->dispatch_target, 0x15B5, 0);
                CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 0x29), gEnbGp_State_41);
                CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 0x28), kEnbRoData_Table_1204);
                scene->locked_flag = 1U;
                scene->active_state = 0;
                return;
            }
            EnbGhostScene_DispatchEvent(scene->core.owner_scene->dispatch_target, 0x15BA, 0);
            scene->locked_flag = 1U;
        } else {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x197, 1.0f);
        }

        if (selected == 5 || selected == 6) {
            CRT__strncpy(scene->input_name, kEnbStr_Text_39, 0xF);
            *EnbStr_AdvanceBytes(scene->input_name, 0xF) = '\0';
            InvokeCursorVirtualRefresh(&scene->cursor_slot, 0);
        }
    }

    EnbTitleViewport_StepUpdate(&scene->vp, pad_state, dt);

update_name_slots:
    for (idx = 0x19U; idx < 0x21U; idx++) {
        EnbGhostFilterWidget *widget = GetSlotWidgetOrFallback(&scene->vp, (s32)idx);
        if (scene->input_name[idx - 0x19U] == ' ') {
            widget->text_res = kEnbRoData_Table_2693;
        } else {
            EnbMenuWidget_SetTextId(widget, 0x9CE);
        }
    }
    scene->vp.list_mode = 0;
}

/* 0x0024E180 */
void EnbGhostFilterAlt_Close(void *scene_raw) {
    EnbGhostFilterAltScene *scene = (EnbGhostFilterAltScene *)scene_raw;
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 1);
    CleanupSubSceneResources(&scene->core, &scene->vp);
    scene->core.owner_scene = NULL;
    scene->active_state = 1;
}

/* 0x0024E1F0 */
void EnbGhostFilterAlt_Open(void *scene_raw) {
    EnbGhostFilterAltScene *scene = (EnbGhostFilterAltScene *)scene_raw;
    EnbGhostFilterWidget *widget;
    char path_buf[272];
    u8 scope_guard[16];

    EnbMemTracker_TagPtr(scope_guard, (const char *)(const void *)kEnbRoData_Table_2694);
    EnbPathStatic_Format(path_buf, 2, LoadRodataCStrPtr(kEnbRoData_Table_1206));
    EnbFileBindHandle_LoadFromFs(&scene->core.bind_slot.bind_handle, path_buf);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->core.task_desc);
    scene->core.bind_slot.active_flag = 1U;

    LoadSubSceneResAndIni(&scene->core, &scene->vp, LoadRodataCStrPtr(kEnbStr_c), LoadRodataCStrPtr(kEnbStr_c_2));
    EnbMenuFade_Start(&scene->vp.fade_ctrl, &scene->vp, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->vp, 1U);

    EnbTitlePanel_SetupCursor(&scene->list_slot, 0xA, 7, kEnbRoData_Table_1208, 5, 2, 0);
    SetupSlotTitleWidget(&scene->cursor_slot, scene->cursor_storage, 0x19, 8, gEnbGp_State_41);

    EnbTitlePanel_BindChild(&scene->vp, 0, &scene->list_slot);
    scene->cursor_slot.owner = 0;
    EnbTitlePanel_BindChild(&scene->vp, 1, &scene->cursor_slot);
    InvokeCursorVirtualRefresh((EnbGhostFilterCursorSlot *)&scene->list_slot, 0);
    InvokeCursorVirtualRefresh(&scene->cursor_slot, 0);
    EnbTitlePanel_SetMode(&scene->vp, 0);

    widget = GetSlotWidgetOrFallback(&scene->vp, 6);
    CopyWidgetVec3(widget, gEnbGp_State_41);
    scene->slot_accessor_a.widget = widget;

    widget = GetSlotWidgetOrFallback(&scene->vp, 0x21);
    CopyWidgetVec3(widget, gEnbGp_State_41);
    scene->slot_accessor_b.widget = widget;

    EnbTitlePanel_RegisterWidget(&scene->vp, 0, &scene->slot_accessor_a);
    EnbTitlePanel_RegisterWidget(&scene->vp, 1, &scene->slot_accessor_b);
    scene->cursor_slot.target_slot = 1;

    CopyWidgetVec3(GetSlotWidgetOrFallback(&scene->vp, 0x28), gEnbGp_State_41);
    CRT__strncpy(scene->input_name, kEnbStr_Text_39, 0xF);
    *EnbStr_AdvanceBytes(scene->input_name, 0xF) = '\0';

    EnbGhostScene_DispatchEvent(scene->core.owner_scene->dispatch_target, 0x15B9, 0);
    scene->locked_flag = 1U;
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 0);
    EnbMemTracker_DetachScope(scope_guard, -1);
}

/* 0x0024E540 */
void EnbGhostFilterAlt_CleanupScene(void *scene_raw) {
    EnbGhostFilterAlt_Close(scene_raw);
}

/* 0x0024E5A0 */
s32 EnbGhostFilterAlt_StartTransition(void *scene_raw, void *owner_raw) {
    EnbGhostFilterAltScene *scene = (EnbGhostFilterAltScene *)scene_raw;
    EnbGhostFilterAlt_Close(scene_raw);
    scene->core.owner_scene = (EnbGhostFilterOwnerScene *)owner_raw;
    return 1;
}

/* 0x0024E610 */
void *EnbGhostFilterAlt_Construct(void *scene_raw) {
    EnbGhostFilterAltScene *scene = (EnbGhostFilterAltScene *)scene_raw;

    InitSceneBindingAndCore(&scene->core, gEnbData_Table_559, gEnbData_Table_560);
    EnbTitleListSlot_Construct(&scene->list_slot);
    InitTitleCursorSlot(&scene->cursor_slot);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_accessor_a, -1);
    scene->slot_accessor_a.vtable = gEnbData_Table_477;
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_accessor_b, -1);
    scene->slot_accessor_b.vtable = gEnbData_Table_477;
    InitRegionViewportBlock(&scene->vp);

    CRT__strncpy(scene->input_name, kEnbStr_ReverbDefaultEmpty, 0xF);
    *EnbStr_AdvanceBytes(scene->input_name, 0xF) = '\0';

    scene->sfx_id = 0;
    scene->sfx_timer = 0.0f;
    scene->sfx_pending = 0U;
    scene->core.owner_scene = NULL;
    scene->active_state = 1;
    return scene_raw;
}

/* 0x0024E7C0 */
const void *EnbGhostFilterAlt_GetName(void) {
    return kEnbRoData_Table_2690;
}

/* 0x0024E7D0 */
void EnbGhostFilterAlt_DrawThunk(void *scene_sub_raw, void *render_ctx_raw) {
    EnbGhostFilterAlt_Draw((u8 *)scene_sub_raw - 4, render_ctx_raw);
}

/* 0x0024E7E0 */
void *EnbGhostFilterAlt_DestroyThunk(void *scene_sub_raw, s16 delete_flag) {
    return EnbStayFilterAltScene_Destroy((u8 *)scene_sub_raw - 4, delete_flag);
}
