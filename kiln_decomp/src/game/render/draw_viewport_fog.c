#include "render/draw_viewport_fog.h"

#include "field/event_scene_mgr.h"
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

static const char *ReadRodataCStrPtr(const void *slot_raw) {
    u32 raw_addr = 0U;

    CRT__memcpy(&raw_addr, slot_raw, sizeof(raw_addr));
    return (const char *)(uptr)raw_addr;
}

static void *GhostScene_GetWorldDocCore(void) {
    EnbViewportFogWorldView *world = gEnbWorld_ActiveInstance;

    return &world->doc_22f0->doc_core_04;
}

static void GhostScene_CleanupSubResources(EnbViewportFogSceneBase *base) {
    EnbSceneResList_Cleanup(&base->res_list);
    if (base->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        base->vm_pushed = 0U;
    }
    EnbFileBindHandle_Reset(&base->file_bind);
}

static void GhostScene_BuildRotMatrix(EnbMat44 *out_mat, f32 rot_x_deg, f32 rot_y_deg) {
    f32 rad_x = rot_x_deg * kEnbMath_DegToRadF32;
    f32 rad_y = rot_y_deg * kEnbMath_DegToRadF32;

    sceVu0RotMatrixZ(out_mat, 0.0f);
    sceVu0RotMatrixX(out_mat, out_mat, rad_x);
    sceVu0RotMatrixY(out_mat, out_mat, rad_y);
}

static void GhostScene_InitBaseSubobjects(EnbViewportFogSceneBase *base) {
    EnbRenderChainBinding_Init((EnbRenderChainBinding *)base, 0U);
    EnbFileMgrHandle_Init(&base->file_bind);
    base->file_bind.vtable_addr = (u32)(uptr)&kEnbSceneLinkCursor_Vtable;
    base->file_bind.data_addr = 0U;
    base->file_bind.size_bytes = 0U;
    base->file_bind.owned_flag = 0U;
    EnbTaggedTaskDescriptor_Init((EnbTaggedTaskDescriptor *)&base->task_desc, (u32)(uptr)&base->file_bind, 1U);
    base->vm_pushed = 0U;

    EnbGhostWorldRegionNode_Construct(&base->res_list);
    base->res_list.vtable_addr = (u32)(uptr)gEnbData_Table_147;
    EnbChannelDescriptor_Init(&base->res_list.channel_desc);
    EnbInlineByteStream_Init((EnbInlineByteStream *)base->res_list.byte_stream);
    EnbGhostRegionTable7c_Construct(base->res_list.table_7c);
    EnbGhostCamAuxRect_Init(&base->res_list.pad_state);
    EnbDrawViewport_Construct(&base->res_list);
}

static void GhostScene_LoadFileAndRes(EnbViewportFogSceneBase *base, const char *bind_fmt, const char *res_fmt) {
    char bind_path[272];
    char res_path[268];
    const char *formatted;

    formatted = EnbPathStatic_Format(bind_path, 2, bind_fmt);
    EnbFileBindHandle_LoadFromFs(&base->file_bind, formatted);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&base->task_desc);
    base->vm_pushed = 1U;

    formatted = EnbPathStatic_Format(res_path, 2, res_fmt);
    EnbSceneResList_LoadFromPath(&base->res_list, formatted, 0);
    if (base->vm_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        base->vm_pushed = 0U;
    }
}

static EnbViewportFogWidgetView *GhostScene_ResolveWidgetPtr(void *ptr_array_raw, s32 index) {
    void **slot = EnbPtrArray_IndexU32(ptr_array_raw, index);

    if (*slot != NULL) {
        slot = EnbPtrArray_IndexU32(ptr_array_raw, index);
        return *slot;
    }
    return (EnbViewportFogWidgetView *)(void *)gEnbBss_Buffer_451;
}

static void GhostScene_ShowCursorWidget(void *cursor_raw, u32 vtable_addr) {
    const EnbViewportFogWidgetVtable32 *vtbl = (const EnbViewportFogWidgetVtable32 *)(uptr)vtable_addr;
    EnbViewportFogWidgetShowFn show_fn = (EnbViewportFogWidgetShowFn)(uptr)vtbl->slots[7];

    show_fn(cursor_raw, 0);
}

static void GhostScene_BindWidgetPosition(
    EnbViewportFogResList *res_list,
    EnbViewportFogSlotAccessor *slot_accessor) {
    EnbViewportFogWidgetView *widget = GhostScene_ResolveWidgetPtr(res_list->ptr_array, 0);
    const EnbVec3f *vec_src = (const EnbVec3f *)(const void *)gEnbGp_State_41;

    widget->pos = *vec_src;
    slot_accessor->widget_addr = (u32)(uptr)widget;
    EnbTitlePanel_RegisterWidget(res_list, 0, slot_accessor);
}

static void GhostContainer_UpdateNeighborSlot(s32 *slot_ptr, s32 empty_event_id) {
    s32 cur = *slot_ptr;

    if (cur == 0) {
        *slot_ptr = empty_event_id;
    } else if (cur == -3) {
        *slot_ptr = -4;
    }
}

static void GhostContainer_PlaySfx2D(s32 sound_id) {
    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, sound_id, 1.0f);
}

static void GhostContainer_DispatchSceneEvent(const EnbViewportFogSceneBase *base, s32 event_id) {
    const EnbViewportFogOwner *owner = (const EnbViewportFogOwner *)(uptr)base->owner_addr;

    EnbGhostScene_DispatchEvent(owner->dispatch_scene, event_id, 0);
}

static void GhostGif_PushRegAd(EnbGifStreamCursor *cursor, const u64 *val_ptr, u64 reg_addr) {
    u64 *wp = cursor->write_ptr;

    wp[0] = *val_ptr;
    wp[1] = reg_addr;
    cursor->write_ptr = wp + 2;
}

/* 0x002523F0 */
void EnbDrawViewport_SetFogDensity(void *draw_hook, const void *fog_ctrl) {
    EnbDrawFogHookView *hook = draw_hook;
    const EnbSceneFogController *fog = fog_ctrl;

    hook->fog_density = fog->params.cur_level;
}

/* 0x002526C0 */
void EnbGhostClipScene_DrawOverlay(void *scene_raw, void *viewport_raw) {
    EnbDrawViewport *viewport = viewport_raw;
    EnbScreenTexDesc tex_desc;
    const EnbScreenTexDesc *cur_state;
    u64 tex_clut_arg;
    u32 rgba_flag;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 dx;
    s32 dy;
    s32 cx;
    s32 cy;
    u32 ofx;
    u32 ofy;
    u64 scissor2;
    u64 xyoffset2;
    u64 frame2;
    u64 zbuf2;
    u64 tmp_reg;
    u32 dma_ret_tag[2];
    u64 dma_cnt_tag;
    void *reg_cursor;
    EnbGifStreamCursor *gif_target;
    (void)scene_raw;

    CRT__memset(gEnbScene_MapEnvSystemPtr->hud_env_base + 4, 0, 2U);

    cur_state = viewport->tex_stack_top;
    tex_clut_arg = ((u64)1 << 32)
                   | (((cur_state->clut_or_misc >> 24) & 0x0FULL) << 24)
                   | (cur_state->clut_or_misc & 0x01FFULL);
    tex_desc.origin_pos.w = 1.0f;
    EnbScreenTexDesc_Init(
        &tex_desc,
        kEnbRoData_Table_1215[0],
        gEnbBss_Buffer_740,
        (s32)kEnbRoData_Table_1213[0],
        (s32)kEnbRoData_Table_1214[0],
        tex_clut_arg);

    rgba_flag = (*(const s32 *)(const void *)gEnbBss_Buffer_744 != 0) ? 0U : 0x80U;
    tex_desc.clear_rgba = (1U << 31) | ((rgba_flag & 0xFFU) << 8);
    tex_desc.reserved_2c = 0U;

    viewport->tex_stack_top -= 1;
    *viewport->tex_stack_top = tex_desc;

    EnbDrawViewport_PushRenderTarget(&tex_desc, viewport, 1);

    gif_target = viewport->gif_cursor;
    x0 = tex_desc.viewport_rect.x0;
    y0 = tex_desc.viewport_rect.y0;
    x1 = tex_desc.viewport_rect.x1;
    y1 = tex_desc.viewport_rect.y1;

    scissor2 = ((u64)(u32)(y1 - 1) << 48)
               | ((u64)(u32)y0 << 32)
               | ((u64)(u32)(x1 - 1) << 16)
               | (u64)(u32)x0;

    dx = x1 - x0;
    if (dx < 0) {
        dx += 1;
    }
    cx = dx >> 1;

    dy = y1 - y0;
    if (dy < 0) {
        dy += 1;
    }
    cy = dy >> 1;

    ofx = (u32)(0x800 - cx - x0) << 4;
    ofy = (u32)(0x800 - cy - y0) << 4;
    xyoffset2 = ((u64)ofy << 32) | (u64)ofx;

    frame2 = (((tex_desc.tex0 >> 24) & 0x3FULL) << 24)
             | (((tex_desc.tex0 >> 16) & 0x3FULL) << 16)
             | (tex_desc.tex0 & 0x01FFULL);
    zbuf2 = ((u64)1 << 32)
            | (((tex_desc.clut_or_misc >> 24) & 0x0FULL) << 24)
            | (tex_desc.clut_or_misc & 0x01FFULL);

    DmaPacket_WriteRetTag(dma_ret_tag, 5U);
    DmaPacket_WriteCntTag(&dma_cnt_tag, 5U);
    GifPacket_PushQuad((EnbPacketCursor *)gif_target, dma_ret_tag, &dma_cnt_tag);
    EnbGifStream_PushAdTag(gif_target, 1U, 4);

    reg_cursor = EnbGsFrame2_Init(&tmp_reg, &frame2);
    EnbGifStream_PushFrame2(gif_target, (const u64 *)reg_cursor);

    reg_cursor = EnbGsZbuf2_Init(&tmp_reg, &zbuf2);
    EnbGifStream_PushZbuf2(gif_target, (const u64 *)reg_cursor);

    reg_cursor = EnbGsXyOffset2_Init(&tmp_reg, &xyoffset2);
    EnbGifStream_PushXyOffset2(gif_target, (const u64 *)reg_cursor);

    reg_cursor = EnbGsScissor2_Init(&tmp_reg, &scissor2);
    EnbGifStream_PushScissor2(gif_target, (const u64 *)reg_cursor);

    gEnbBss_Buffer_747 = 0;
    gEnbBss_Buffer_748 = 0;
}

/* 0x00252A00 */
void EnbGifStream_PushScissor2(void *cursor_raw, const u64 *val_ptr) {
    GhostGif_PushRegAd(cursor_raw, val_ptr, ENB_GS_REG_SCISSOR_2);
}

/* 0x00252A30 */
void *EnbGsScissor2_Init(void *dst_raw, const void *src_raw) {
    *(u64 *)dst_raw = *(const u64 *)src_raw;
    return dst_raw;
}

/* 0x00252A40 */
void EnbGifStream_PushXyOffset2(void *cursor_raw, const u64 *val_ptr) {
    GhostGif_PushRegAd(cursor_raw, val_ptr, ENB_GS_REG_XYOFFSET_2);
}

/* 0x00252A70 */
void *EnbGsXyOffset2_Init(void *dst_raw, const void *src_raw) {
    *(u64 *)dst_raw = *(const u64 *)src_raw;
    return dst_raw;
}

/* 0x00252A80 */
void EnbGifStream_PushZbuf2(void *cursor_raw, const u64 *val_ptr) {
    GhostGif_PushRegAd(cursor_raw, val_ptr, ENB_GS_REG_ZBUF_2);
}

/* 0x00252AB0 */
void *EnbGsZbuf2_Init(void *dst_raw, const void *src_raw) {
    *(u64 *)dst_raw = *(const u64 *)src_raw;
    return dst_raw;
}

/* 0x00252AC0 */
void EnbGifStream_PushFrame2(void *cursor_raw, const u64 *val_ptr) {
    GhostGif_PushRegAd(cursor_raw, val_ptr, ENB_GS_REG_FRAME_2);
}

/* 0x00252AF0 */
void *EnbGsFrame2_Init(void *dst_raw, const void *src_raw) {
    *(u64 *)dst_raw = *(const u64 *)src_raw;
    return dst_raw;
}

/* 0x00252B00 */
void EnbGhostRegionScene_CleanupFull(void *scene_raw) {
    EnbGhostRegionSceneState *scene = scene_raw;

    EnbDebugViewport_ResetDefaultScissor();
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 1);
    GhostScene_CleanupSubResources(&scene->base);
}

/* 0x00252B60 */
void EnbGhostRegionScene_OnCancel(void *scene_raw) {
    EnbGhostRegionSceneState *scene = scene_raw;

    scene->modal_locked = 0U;
}

/* 0x00252B70 */
void EnbGhostRegionScene_DrawOverlay(void *scene_raw, void *viewport_raw) {
    EnbGhostRegionSceneState *scene = scene_raw;
    EnbMat44 rot_mat;
    EnbVec4f offset;

    GhostScene_BuildRotMatrix(&rot_mat, -11.3f, 0.7f);
    offset.x = 1.3f;
    offset.y = -1.61f;
    offset.z = 1.36f;
    offset.w = 1.0f;
    EnbGhostWorldScene_RenderPass(&scene->cam_aux_vtable, viewport_raw, &rot_mat);
    EnbDebugQuad_DrawBox(&scene->base.res_list, viewport_raw, 1);
    (void)offset;
}

/* 0x00252C70 */
void EnbGhostRegionScene_Update(void *scene_raw, void *pad_input, f32 dt) {
    EnbGhostRegionSceneState *scene = scene_raw;
    EnbViewportFogPadState *pad_state = &scene->base.res_list.pad_state;
    u32 btn_pressed;
    s32 step_result;

    EnbGhostWorldScene_StepVoiceIfActive(&scene->cam_aux_vtable);
    if (scene->modal_locked != 0U) {
        return;
    }

    EnbDebugInput_PollPad(pad_state, pad_input, dt);
    btn_pressed = pad_state->pressed_buttons & pad_state->active_mask;
    if ((btn_pressed & 0x2000U) != 0U) {
        GhostContainer_DispatchSceneEvent(&scene->base, 0x15A8);
        EnbGhostCamSub_SendCmd(scene, 0);
        return;
    }

    if (scene->confirm_active != 0U) {
        f32 rem = scene->confirm_timer - dt;
        if (rem <= 0.0f) {
            step_result = 1;
        } else {
            scene->confirm_timer = rem;
            step_result = -1;
        }
    } else {
        step_result = 0;
    }

    if (step_result < 0) {
        if (gEnbGp_State_31 == 0) {
            EnbPadSpriteCfg_Construct((EnbSpriteDrawConfig *)(void *)gEnbGp_State_30);
            if (gEnbPad_DefaultSpriteCfgInit == 0U) {
                EnbSpriteDrawConfig_Init(&gEnbPad_DefaultSpriteCfg);
                gEnbPad_DefaultSpriteCfg.vtable_address = kEnbPadDefaultSprite_Vtable;
                Crt_InternalHelper_103(&gEnbPad_DefaultSpriteCfg, (void *)(uptr)EnbPadDefaultSprite_Destroy, gEnbBss_Buffer_755);
                gEnbPad_DefaultSpriteCfgInit = 1U;
            }
            EnbPadSpriteCtrl_AttachSprite((EnbSpriteDrawConfig *)(void *)gEnbGp_State_30, &gEnbPad_DefaultSpriteCfg, 0, 0);
            Crt_InternalHelper_103(gEnbGp_State_30, (void *)(uptr)EnbPadSpriteCfg_BaseDestroy, gEnbBss_Buffer_754);
            gEnbGp_State_31 = 1;
        }
        EnbTitleViewport_PollAndStep(&scene->base.res_list, dt);
        return;
    }

    if ((btn_pressed & 0x4000U) != 0U) {
        s32 sel_idx;
        s32 key_flag;
        u32 event_table[3];

        GhostContainer_PlaySfx2D(0xDF);
        event_table[0] = kEnbRoData_Table_1223[0];
        event_table[1] = kEnbRoData_Table_1223[1];
        event_table[2] = kEnbRoData_Table_1223[2];

        sel_idx = scene->cursor.sel_idx;
        key_flag = EnbDocCore_GetKeyValueFlagAlt(GhostScene_GetWorldDocCore(), 0x2DB50000U, 0);
        scene->confirm_timer = 0.5f;
        scene->confirm_active = 1U;
        if (key_flag >= sel_idx) {
            GhostContainer_DispatchSceneEvent(&scene->base, (s32)event_table[sel_idx]);
            EnbGhostCamSub_SendCmd(scene, 0);
        } else {
            GhostContainer_DispatchSceneEvent(&scene->base, 0x15A9);
            scene->modal_locked = 1U;
        }
        return;
    }

    EnbTitleViewport_StepUpdate(&scene->base.res_list, pad_state, dt);
}

/* 0x00252F20 */
void EnbGhostRegionScene_Load(void *scene_raw) {
    EnbGhostRegionSceneState *scene = scene_raw;
    s32 scope_tag;
    const EnbVec3f *pos_src = (const EnbVec3f *)(const void *)kEnbRoData_Table_1222;
    EnbVec3f widget_pos = *pos_src;

    EnbMemTracker_TagPtr(&scope_tag, (const char *)kEnbRoData_Table_2711);
    GhostScene_LoadFileAndRes(&scene->base, ReadRodataCStrPtr(kEnbStr_pe), ReadRodataCStrPtr(kEnbStr_Pe));

    EnbTitleWidget_BindStorage(&scene->cursor, scene->cursor_storage);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&scene->cursor, 1U, 3);
    EnbTitleWidget_SetPos(&scene->cursor, &widget_pos);
    scene->cursor.owner_slot = 0U;
    EnbTitlePanel_BindChild(&scene->base.res_list, 0, &scene->cursor);
    GhostScene_ShowCursorWidget(&scene->cursor, scene->cursor.vtable_addr);
    EnbTitlePanel_SetMode(&scene->base.res_list, 0);

    GhostScene_BindWidgetPosition(&scene->base.res_list, &scene->slot_accessor);

    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 0);
    EnbDebugViewport_UpdateFieldScissor();
    EnbMemTracker_DetachScope(&scope_tag, -1);
}

/* 0x002530E0 */
void EnbGhostRegionScene_Cleanup(void *scene_raw) {
    EnbGhostRegionSceneState *scene = scene_raw;

    GhostScene_CleanupSubResources(&scene->base);
}

/* 0x00253130 */
s32 EnbGhostRegionScene_Open(void *scene_raw, void *owner_raw, void *param_raw) {
    EnbGhostRegionSceneState *scene = scene_raw;
    (void)param_raw;

    scene->base.owner_addr = 0U;
    scene->modal_locked = 0U;
    scene->base.owner_addr = (u32)(uptr)owner_raw;
    return 1;
}

/* 0x00253150 */
void *EnbGhostRegionScene_Construct(void *scene_raw) {
    EnbGhostRegionSceneState *scene = scene_raw;

    GhostScene_InitBaseSubobjects(&scene->base);
    scene->base.vtable_addr = (u32)(uptr)gEnbData_Table_567;
    scene->base.sub_vtable_addr = (u32)(uptr)gEnbData_Table_568;

    scene->cursor.vtable_addr = (u32)(uptr)&kEnbMiBase_Vtable;
    scene->cursor.vtable_addr = (u32)(uptr)kEnbStaySceneSlot_Vtable;
    scene->cursor.range_addr = 0U;
    scene->cursor.vtable_addr = (u32)(uptr)gEnbData_Table_429;
    scene->cursor.sel_idx = 0;
    scene->cursor.max_idx = 0;
    scene->cursor.prev_idx = 0;
    scene->cursor.dirty_flag = 0U;
    scene->cursor.clamp_fn_addr = (u32)(uptr)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&scene->cursor);

    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_accessor, 3);
    scene->cam_aux_vtable = (u32)(uptr)kEnbGhostCamAux_Vtable;
    scene->cam_aux_vtable = (u32)(uptr)gEnbData_Table_569;
    scene->confirm_timer = 0.0f;
    scene->confirm_active = 0U;
    scene->base.owner_addr = 0U;
    scene->modal_locked = 0U;
    return scene_raw;
}

/* 0x002532A0 */
const void *EnbGhostRegionScene_GetSceneName(const void *scene_raw) {
    (void)scene_raw;
    return kEnbRoData_Table_2708;
}

/* 0x002532B0 */
void EnbGhostFilterStub_NoopA(void *self_raw) {
    (void)self_raw;
}

/* 0x002532C0 */
s32 EnbGhostFilterStub_ReturnOne(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x002532D0 */
s32 EnbGhostFilterStub_ReturnZeroA(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x002532E0 */
s32 EnbGhostFilterStub_ReturnZeroB(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x002532F0 */
void EnbGhostFilterStub_NoopB(void *self_raw) {
    (void)self_raw;
}

/* 0x00253300 */
void EnbGhostRegionScene_DrawOverlayThunk(void *subobj_raw, void *viewport_raw) {
    EnbGhostRegionScene_DrawOverlay((u8 *)subobj_raw - offsetof(EnbViewportFogSceneBase, sub_vtable_addr), viewport_raw);
}

/* 0x00253310 */
void *EnbGhostRegionScene_DestroyThunk(void *subobj_raw, s16 delete_flag) {
    return EnbGhostRegionScene_Destroy((u8 *)subobj_raw - offsetof(EnbViewportFogSceneBase, sub_vtable_addr), delete_flag);
}

/* 0x00253320 */
void EnbGhostWorldScene_RenderPass(void *draw_ctx_raw, void *viewport_raw, const void *rot_matrix_raw) {
    EnbDrawCamera cam;
    const EnbViewportFogEnvView *env_view = (const void *)gEnbScene_DefaultEnvRootPtr->env_view;
    EnbViewportFogWorldView *world = gEnbWorld_ActiveInstance;
    EnbViewportFogWorldPostFn post_fn;

    EnbDrawCamera_Construct(&cam);
    cam.fov_rad = env_view->cam_cfg->fov_rad;
    sceVu0CopyMatrix(&cam.view_mat, rot_matrix_raw);
    EnbDrawCamera_BuildMatrix(&cam);
    EnbDrawViewport_ApplyCamera((EnbDrawViewport *)viewport_raw, &cam);

    if (world->active_ghost_scene != NULL) {
        EnbGhostScene_Render(world->active_ghost_scene, viewport_raw, draw_ctx_raw);
    }

    EnbRenderUnit_PostDraw(world->render_unit, viewport_raw);

    post_fn = (EnbViewportFogWorldPostFn)(uptr)world->visor_node.vtable_slots[7];
    post_fn(&world->visor_node, viewport_raw, rot_matrix_raw);
}

/* 0x002533F0 */
void EnbGhostWorldScene_StepVoiceIfActive(void *unused_raw) {
    (void)unused_raw;
    if (gEnbWorld_ActiveInstance != NULL) {
        EnbWorld_StepActiveVoiceScene(gEnbWorld_ActiveInstance, 0.0f);
    }
}

/* 0x00253420 */
void EnbGhostFilterContainer_ResetFlagsAndSlots(void *scene_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;

    scene->is_solved = 0U;
    EnbGhostFilterContainer_SyncSlotStates(scene);
}

/* 0x00253430 */
void EnbGhostFilterContainer_SyncSlotStates(void *scene_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;
    void *doc_core = GhostScene_GetWorldDocCore();
    s32 flag_da;
    s32 flag_e8;
    s32 flag_d6;
    s32 i;

    CRT__memcpy(scene->active_grid, scene->initial_grid, sizeof(scene->active_grid));
    flag_da = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x30DA0000U, 0);
    flag_e8 = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x30E80000U, 0);
    flag_d6 = EnbDocCore_GetKeyValueFlagAlt(doc_core, 0x30D60000U, 0);

    scene->active_grid[1][2] = (flag_da != 0) ? 0 : -3;
    if (flag_e8 == 1) {
        scene->is_solved = 1U;
        return;
    }

    if (flag_d6 == 0 || flag_e8 != 0) {
        for (i = 0; i < 3; i++) {
            scene->active_grid[i + 1][1] = -1;
            scene->active_grid[i + 1][2] = -1;
            scene->active_grid[i + 1][3] = -1;
        }
        return;
    }

    {
        s32 zero_idx = flag_d6 - 1;
        s32 base_row = zero_idx / 3;
        s32 base_col = zero_idx % 3;

        GhostContainer_UpdateNeighborSlot(&scene->active_grid[base_row + 1][base_col], 0x15F3);
        GhostContainer_UpdateNeighborSlot(&scene->active_grid[base_row + 1][base_col + 2], 0x15F2);
        GhostContainer_UpdateNeighborSlot(&scene->active_grid[base_row][base_col + 1], 0x15F5);
        GhostContainer_UpdateNeighborSlot(&scene->active_grid[base_row + 2][base_col + 1], 0x15F4);
    }
}

/* 0x00253680 */
void EnbGhostFilterContainer_CleanupFull(void *scene_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;

    EnbDebugViewport_ResetDefaultScissor();
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 1);
    GhostScene_CleanupSubResources(&scene->base);
}

/* 0x002536E0 */
void EnbGhostFilterContainer_DrawOverlay(void *scene_raw, void *viewport_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;
    EnbMat44 rot_mat;
    EnbVec4f offset;
    const char *status_arg;

    GhostScene_BuildRotMatrix(&rot_mat, -49.4f, 90.7f);
    offset.x = 3.16f;
    offset.y = -1.6f;
    offset.z = -6.0f;
    offset.w = 1.0f;
    EnbGhostWorldScene_RenderPass(&scene->cam_aux_vtable, viewport_raw, &rot_mat);
    EnbDebugQuad_DrawBox(&scene->base.res_list, viewport_raw, 1);

    status_arg = (const char *)((scene->is_solved != 0U) ? kEnbRoData_Table_2716 : kEnbRoData_Table_2717);
    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        (const char *)kEnbRoData_Table_2715,
        220.0,
        200.0,
        status_arg);
    (void)offset;
}

/* 0x00253820 */
void EnbGhostFilterContainer_StepStatusTimer(void *scene_raw, f32 dt) {
    EnbGhostFilterContainerState *scene = scene_raw;
    f32 rem = scene->status_timer - dt;

    if (rem < 0.0f) {
        const EnbVec3f *reset_vec = (const EnbVec3f *)(const void *)kEnbRoData_Table_1230;

        GhostContainer_DispatchSceneEvent(&scene->base, 0x15F7);
        scene->step_ptmf = *reset_vec;
    } else {
        scene->status_timer = rem;
    }
}

/* 0x00253890 */
void EnbGhostFilterContainer_HandleConfirmInput(void *scene_raw, void *pad_input) {
    EnbGhostFilterContainerState *scene = scene_raw;
    const EnbViewportFogPadState *pad = pad_input;
    u32 confirm_pressed = pad->pressed_buttons & pad->active_mask & 0x4000U;
    s32 cursor_idx;
    s32 cell_val;

    if (confirm_pressed == 0U) {
        return;
    }

    cursor_idx = scene->list_slot.cursor_idx;
    cell_val = scene->active_grid[(cursor_idx / 3) + 1][(cursor_idx % 3) + 1];
    if (scene->is_solved != 0U) {
        return;
    }

    if (cursor_idx == 9) {
        s32 key_d6;

        scene->is_solved = 1U;
        key_d6 = EnbDocCore_GetKeyValueFlagAlt(GhostScene_GetWorldDocCore(), 0x30D60000U, 0);
        if (key_d6 == 9) {
            GhostContainer_PlaySfx2D(0x137);
            GhostContainer_DispatchSceneEvent(&scene->base, 0x15F7);
        } else {
            GhostContainer_PlaySfx2D(0x136);
            GhostContainer_DispatchSceneEvent(&scene->base, 0x15F1);
            EnbGhostFilterContainer_SyncSlotStates(scene);
        }
        return;
    }

    if (cell_val > 0) {
        GhostContainer_PlaySfx2D(0x135);
        GhostContainer_DispatchSceneEvent(&scene->base, cell_val);
        return;
    }

    if (cell_val == -4) {
        const EnbVec3f *vec_src = (const EnbVec3f *)(const void *)kEnbRoData_Table_1229;

        GhostContainer_PlaySfx2D(0x135);
        scene->pending_sfx_id = 0x197;
        scene->sfx_timer = 0.5f;
        scene->sfx_timer_active = 1U;
        scene->step_ptmf = *vec_src;
        scene->status_timer = 2.0f;
        return;
    }

    GhostContainer_PlaySfx2D(0x137);
    GhostContainer_DispatchSceneEvent(&scene->base, 0x15F7);
}

/* 0x00253AE0 */
void EnbGhostFilterContainer_Update(void *scene_raw, void *pad_input, f32 dt) {
    EnbGhostFilterContainerState *scene = scene_raw;
    EnbViewportFogPadState *pad_state = &scene->base.res_list.pad_state;
    u32 btn_pressed;
    s32 pending_sfx;

    EnbGhostWorldScene_StepVoiceIfActive(&scene->cam_aux_vtable);
    EnbDebugInput_PollPad(pad_state, pad_input, dt);

    btn_pressed = pad_state->pressed_buttons & pad_state->active_mask;
    if ((btn_pressed & 0x2000U) != 0U) {
        GhostContainer_DispatchSceneEvent(&scene->base, 0x15A8);
        EnbGhostCamSub_SendCmd(scene, 0);
        return;
    }

    if (scene->sfx_timer_active != 0U) {
        f32 rem = scene->sfx_timer - dt;
        if (rem <= 0.0f) {
            GhostContainer_PlaySfx2D(scene->pending_sfx_id);
            scene->pending_sfx_id = 0;
            scene->sfx_timer = 0.0f;
            scene->sfx_timer_active = 0U;
            pending_sfx = scene->pending_sfx_id;
        } else {
            scene->sfx_timer = rem;
            pending_sfx = -1;
        }
    } else {
        pending_sfx = 0;
    }

    if (pending_sfx == 0x137) {
        scene->pending_sfx_id = 0x18F;
        scene->sfx_timer = 1.0f;
        scene->sfx_timer_active = 1U;
        return;
    }

    if (pending_sfx >= 0) {
        CRT____ptmf_scall(scene, pad_state, dt, &scene->step_ptmf);
        EnbTitleViewport_StepUpdate(&scene->base.res_list, pad_state, dt);
    }
}

/* 0x00253C40 */
void EnbGhostFilterContainer_Load(void *scene_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;
    s32 scope_tag;

    EnbMemTracker_TagPtr(&scope_tag, (const char *)kEnbRoData_Table_2718);
    GhostScene_LoadFileAndRes(
        &scene->base,
        ReadRodataCStrPtr(kEnbRoData_Table_1227),
        ReadRodataCStrPtr(kEnbRoData_Table_1226));

    EnbTitlePanel_SetupCursor(&scene->list_slot, 1, 10, kEnbRoData_Table_1228, 3, 4, 0);
    EnbTitlePanel_BindChild(&scene->base.res_list, 0, &scene->list_slot);
    GhostScene_ShowCursorWidget(&scene->list_slot, scene->list_slot.vtable_addr);
    EnbTitlePanel_SetMode(&scene->base.res_list, 0);

    (void)GhostScene_ResolveWidgetPtr(scene->base.res_list.ptr_array, 1);
    GhostScene_BindWidgetPosition(&scene->base.res_list, &scene->slot_accessor);

    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x50A, 0);
    EnbGhostFilterContainer_SyncSlotStates(scene);
    EnbDebugViewport_UpdateFieldScissor();
    EnbMemTracker_DetachScope(&scope_tag, -1);
}

/* 0x00253E20 */
void EnbGhostFilterContainer_Cleanup(void *scene_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;

    GhostScene_CleanupSubResources(&scene->base);
}

/* 0x00253E70 */
s32 EnbGhostFilterContainer_Open(void *scene_raw, void *owner_raw, void *param_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;
    (void)param_raw;

    scene->base.owner_addr = (u32)(uptr)owner_raw;
    return 1;
}

/* 0x00253E80 */
void *EnbGhostFilterContainer_Construct(void *scene_raw) {
    EnbGhostFilterContainerState *scene = scene_raw;
    const EnbVec3f *reset_vec = (const EnbVec3f *)(const void *)kEnbRoData_Table_1231;

    GhostScene_InitBaseSubobjects(&scene->base);
    scene->base.vtable_addr = (u32)(uptr)gEnbData_Table_570;
    scene->base.sub_vtable_addr = (u32)(uptr)gEnbData_Table_571;

    EnbTitleListSlot_Construct(&scene->list_slot);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)&scene->slot_accessor, -1);
    scene->slot_accessor.vtable_addr = (u32)(uptr)gEnbData_Table_475;
    scene->cam_aux_vtable = (u32)(uptr)kEnbGhostCamAux_Vtable;
    scene->cam_aux_vtable = (u32)(uptr)gEnbData_Table_569;

    CRT__memcpy(scene->initial_grid, kEnbRoData_Table_1224, sizeof(scene->initial_grid));

    scene->pending_sfx_id = 0;
    scene->sfx_timer = 0.0f;
    scene->sfx_timer_active = 0U;
    scene->base.owner_addr = 0U;
    scene->is_solved = 0U;
    scene->step_ptmf = *reset_vec;
    scene->status_timer = 0.0f;
    return scene_raw;
}
