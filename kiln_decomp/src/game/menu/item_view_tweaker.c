#include "menu/item_view_tweaker.h"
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

extern void EnbFmgTextBank_Construct(void *bank_raw);
extern void EnbCamera_StepFadeAndUpdate(void *cam_raw, void *cb_ctx, f32 dt);

static void EnbItemViewerTweaker_EnsureArena(void) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_440);
        gEnbMemoryArena_Initialized = 1;
    }
}

static void EnbItemViewerTweaker_AddFloat(
    EnbItemTweakerFolder *folder,
    const char *label,
    f32 *target,
    f32 min_val,
    f32 max_val,
    f32 step) {
    void *item;

    EnbItemViewerTweaker_EnsureArena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, label, target, 0, min_val, max_val, step);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void EnbItemViewerTweaker_AddCombo(
    EnbItemTweakerFolder *folder,
    const char *label,
    const s32 *target) {
    EnbItemTweakerCombo *combo;

    EnbItemViewerTweaker_EnsureArena();
    combo = (EnbItemTweakerCombo *)EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena,
        3U,
        0x74,
        kEnbStr_ComboBox_3);
    if (combo != NULL) {
        s32 found_idx = -1;
        s32 idx;
        s32 target_val;

        EnbTweakerIntItem_Init(
            combo,
            label,
            &combo->selected_idx_6C,
            0,
            1,
            1,
            1);
        combo->vtable = kEnbTweakerComboS32_Vtable;
        combo->target_ptr_68 = target;
        combo->options_70 = kEnbVmdOpt_OffOn;

        target_val = *target;
        for (idx = 0; idx <= combo->max_index_60; idx++) {
            if (target_val == combo->options_70[idx].value) {
                found_idx = idx;
                break;
            }
        }
        combo->selected_idx_6C = found_idx;
    }
    folder->vtable->add_item(folder, combo, 1);
}

static EnbItemPanelSlotNode *EnbItemPanel_GetSlotOrFallback(void *slot_array_raw, s32 index) {
    void **slot_ptr = (void **)EnbPtrArray_IndexU32(slot_array_raw, index);
    if (*slot_ptr != NULL) {
        return (EnbItemPanelSlotNode *)(*(void **)EnbPtrArray_IndexU32(slot_array_raw, index));
    }
    return (EnbItemPanelSlotNode *)gEnbBss_Buffer_451;
}

static void EnbItemPanel_SetSlotTint(void *slot_array_raw, s32 index, s32 use_default) {
    EnbItemPanelSlotNode *node = EnbItemPanel_GetSlotOrFallback(slot_array_raw, index);
    const f32 *src = (use_default != 0)
        ? (const f32 *)kEnbRoData_Table_666
        : (const f32 *)gEnbGp_State_41;
    node->tint_vec_48.x = src[0];
    node->tint_vec_48.y = src[1];
    node->tint_vec_48.z = src[2];
}

/* 0x001F09E0 */
void EnbItemViewBase_NoOpSlot00(void *self_raw) {
    (void)self_raw;
}

/* 0x001F09F0 */
void EnbItemViewBase_NoOpSlot01(void *self_raw) {
    (void)self_raw;
}

/* 0x001F0A00 */
void EnbItemViewBase_NoOpSlot02(void *self_raw) {
    (void)self_raw;
}

/* 0x001F0A10 */
s32 EnbItemViewBase_ReturnZeroSlot03(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x001F0A20 */
void EnbItemViewBase_NoOpSlot05(void *self_raw) {
    (void)self_raw;
}

/* 0x001F0A30 */
void EnbItemViewBase_NoOpSlot06(void *self_raw) {
    (void)self_raw;
}

/* 0x001F0A40 */
void EnbItemViewBase_NoOpSlot07(void *self_raw) {
    (void)self_raw;
}

/* 0x001F0A50 */
s32 EnbItemViewBase_HandlePadClose(void *self_raw) {
    EnbItemViewPadBox *box = (EnbItemViewPadBox *)self_raw;

    if ((box->pad_state->pressed_buttons & 0xF000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0xF, 1.0f);
        gEnbBss_Buffer_438 -= 1;
        return 1;
    }

    gEnbBss_Buffer_439 = 1U;
    return 0;
}

/* 0x001F0AD0 */
void EnbItemMsgDisplay_Reset(void *display_raw) {
    EnbItemMsgDisplay *self = (EnbItemMsgDisplay *)display_raw;

    self->state_34 = 1;
    self->active_flag_38 = 0U;
    self->scan_done_C88 = 0U;
    self->cur_text_C8C = NULL;
    gEnbBss_Buffer_438 = 0;
    self->anchor_x_3A = 0;
    self->anchor_y_3C = 0;
    self->active_flag_38 = 0U;
    EnbCamera_ActivateFade(self->camera_40);
    self->max_chars_85C = 0x18;
    self->font_size_850 = 40.0f;
}

/* 0x001F0B30 */
s32 EnbItemMsgDisplay_SetItemId(void *display_raw, u8 item_id) {
    EnbItemMsgDisplay *self = (EnbItemMsgDisplay *)display_raw;
    const u8 *msg_text = NULL;
    s32 page_count;

    self->state_34 = 1;
    self->active_flag_38 = 0U;
    self->scan_done_C88 = 0U;
    self->cur_text_C8C = NULL;
    gEnbBss_Buffer_438 = 0;
    self->anchor_x_3A = 0;
    self->anchor_y_3C = 0;
    self->active_flag_38 = 0U;
    EnbCamera_ActivateFade(self->camera_40);
    self->max_chars_85C = 0x18;
    self->font_size_850 = 40.0f;

    {
        const EnbOwnedMemBuf *buf = (const EnbOwnedMemBuf *)self->owned_buf_04;
        if ((s32)buf->size > 0) {
            EnbResourceDirectory_Lookup(
                (const void **)&msg_text,
                (const EnbResourceDirectory *)buf->data,
                (s32)item_id);
        }
    }

    if (msg_text == NULL) {
        return 0;
    }

    self->cur_text_C8C = msg_text;
    EnbCamera_SetActiveLabel(self->camera_40, (const char *)msg_text);
    msg_text = self->cur_text_C8C;
    if (*msg_text == 0U) {
        page_count = 0;
    } else {
        page_count = 1;
        while (*msg_text != 0U) {
            u8 ch = *msg_text;
            s32 is_single_byte = (ch < 0x80U || (ch >= 0xA0U && ch < 0xE0U)) ? 1 : 0;
            if (is_single_byte == 0) {
                msg_text += 2;
            } else {
                if (ch == '#' && msg_text[1] != '#') {
                    page_count += 1;
                }
                msg_text += 1;
            }
        }
    }

    gEnbBss_Buffer_438 = page_count;
    return 1;
}

/* 0x001F0CC0 */
void EnbItemViewerTweaker_InitWidgets(void *folder_raw) {
    EnbItemTweakerFolder *folder = (EnbItemTweakerFolder *)folder_raw;
    static const f32 sStepTiny = 0.01f;
    static const f32 sStepMed = 0.1f;

    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2285,
        (f32 *)kEnbRoData_Table_678,
        0.0f,
        10.0f,
        sStepTiny);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2286,
        (f32 *)kEnbRoData_Table_680,
        -10.0f,
        10.0f,
        sStepTiny);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2287,
        (f32 *)kEnbRoData_Table_681,
        -10.0f,
        10.0f,
        sStepTiny);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2288,
        (f32 *)gEnbBss_Buffer_436,
        -10.0f,
        10.0f,
        sStepTiny);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2289,
        (f32 *)kEnbRoData_Table_682,
        -10.0f,
        10.0f,
        sStepTiny);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2290,
        (f32 *)kEnbRoData_Table_691,
        0.0f,
        100.0f,
        sStepMed);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2291,
        (f32 *)kEnbRoData_Table_692,
        0.0f,
        100.0f,
        sStepMed);
    EnbItemViewerTweaker_AddCombo(
        folder,
        (const char *)kEnbRoData_Table_2292,
        (const s32 *)kEnbRoData_Table_693);
    EnbItemViewerTweaker_AddCombo(
        folder,
        (const char *)kEnbRoData_Table_2293,
        (const s32 *)kEnbRoData_Table_694);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2294,
        (f32 *)kEnbRoData_Table_695,
        0.0f,
        100.0f,
        sStepMed);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2295,
        (f32 *)kEnbRoData_Table_696,
        -100.0f,
        100.0f,
        sStepTiny);
    EnbItemViewerTweaker_AddFloat(
        folder,
        (const char *)kEnbRoData_Table_2296,
        (f32 *)kEnbRoData_Table_676,
        -10000.0f,
        10000.0f,
        1.0f);
}

/* 0x001F1620 */
void EnbItemModelScene_UpdatePose(void *scene_raw) {
    EnbItemModelScene *self = (EnbItemModelScene *)scene_raw;

    if (self->direct_pose_flag_50 == 0U) {
        self->model_vtable_970->update(&self->model_vtable_970);
    } else {
        EnbGhostPoseOwner_UpdateWorldPose(self->pose_owner_998, NULL);
    }
}

/* 0x001F1670 */
void EnbItemModelScene_SetupCameraAndDraw(void *scene_raw, void *viewport_raw) {
    EnbItemModelScene *self = (EnbItemModelScene *)scene_raw;
    EnbDrawViewport *vp = (EnbDrawViewport *)viewport_raw;
    EnbMat44 unit_mat;
    EnbMat44 inv_mat;
    EnbMat44 norm_mat;
    EnbMat44 tmp_mat;
    EnbDrawCamera cam;
    EnbMat44 cam_rot;
    f32 cam_dist_x;
    f32 cam_dist_y;
    f32 cam_dist_z;
    f32 ambient_val;

    sceVu0UnitMatrix(&unit_mat);
    EnbVu0_CopyMat44(&vp->work_mat_120, &unit_mat);
    EnbVu0_MulMatrices(&inv_mat, &vp->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(vp));
    EnbVu0_CopyMat44(&vp->work_mat_160, &inv_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&vp->work_mat_160));
    EnbVu0_ApplyTransformToMat(&norm_mat, &unit_mat);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&norm_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);
    EnbVu0_CopyMat3x3Rows(&tmp_mat, &vp->camera.cam_mat);
    EnbVu0_MulMatrices(&inv_mat, &norm_mat, &tmp_mat);
    EnbVu0_CopyMat44(&vp->work_mat_1a0, &inv_mat);

    EnbDrawCamera_Construct(&cam);
    sceVu0UnitMatrix(&cam_rot);
    sceVu0RotMatrixY(
        &cam_rot,
        &cam_rot,
        *(const f32 *)kEnbRoData_Table_679 * kEnbMath_DegToRadF32);
    sceVu0RotMatrixX(
        &cam_rot,
        &cam_rot,
        *(const f32 *)&gEnbBss_Buffer_434 * kEnbMath_DegToRadF32);

    cam_dist_x = gEnbBss_Buffer_435;
    cam_rot.m[3][0] += cam_rot.m[0][0] * cam_dist_x;
    cam_rot.m[3][1] += cam_rot.m[0][1] * cam_dist_x;
    cam_rot.m[3][2] += cam_rot.m[0][2] * cam_dist_x;

    cam_dist_y = *(const f32 *)gEnbBss_Buffer_941;
    cam_rot.m[3][0] += cam_rot.m[1][0] * cam_dist_y;
    cam_rot.m[3][1] += cam_rot.m[1][1] * cam_dist_y;
    cam_rot.m[3][2] += cam_rot.m[1][2] * cam_dist_y;

    cam_dist_z = *(const f32 *)kEnbRoData_Table_2852;
    cam_rot.m[3][0] += cam_rot.m[2][0] * cam_dist_z;
    cam_rot.m[3][1] += cam_rot.m[2][1] * cam_dist_z;
    cam_rot.m[3][2] += cam_rot.m[2][2] * cam_dist_z;

    sceVu0CopyMatrix(&cam.view_mat, &cam_rot);
    EnbDrawCamera_BuildMatrix(&cam);
    EnbDrawViewport_ApplyCamera(vp, &cam);

    ambient_val = *(const f32 *)kEnbRoData_Table_692;
    vp->ambient_color.x = ambient_val;
    vp->ambient_color.y = ambient_val;
    vp->ambient_color.z = ambient_val;
    vp->ambient_color.w = 1.0f;

    if (self->vmd_count_978 > 0) {
        EnbMat44 *model_mtx = self->vmd_matrices_97C;
        EnbMat44 light_mat;
        EnbGhostTargetLightDesc light_desc;
        EnbRenderTarget *saved_target;
        f32 light_val;
        s16 *reserved_s16 = (s16 *)light_desc.reserved_30;

        EnbVu0_CopyMat44(&vp->work_mat_120, model_mtx);
        EnbVu0_MulMatrices(&inv_mat, &vp->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(vp));
        EnbVu0_CopyMat44(&vp->work_mat_160, &inv_mat);
        EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&vp->work_mat_160));
        EnbVu0_ApplyTransformToMat(&norm_mat, model_mtx);
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 0));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 1));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, 2));
        EnbVec4_Set(EnbVu0_GetMatRow(&norm_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);
        EnbVu0_CopyMat3x3Rows(&tmp_mat, &vp->camera.cam_mat);
        EnbVu0_MulMatrices(&inv_mat, &norm_mat, &tmp_mat);
        EnbVu0_CopyMat44(&vp->work_mat_1a0, &inv_mat);

        light_val = *(const f32 *)kEnbRoData_Table_691;
        light_desc.color_r = light_val;
        light_desc.color_g = light_val;
        light_desc.color_b = light_val;
        light_desc.diffuse_flag = (u8)kEnbRoData_Table_693[0];
        light_desc.specular_flag = (u8)kEnbRoData_Table_694[0];
        light_desc.pos.x = 0.0f;
        light_desc.pos.y = -(*(const f32 *)kEnbRoData_Table_696);
        light_desc.pos.z = 0.0f;
        light_desc.pos.w = 1.0f;
        light_desc.near_start = 0.0f;
        light_desc.near_end = 0.0f;
        light_desc.far_start = 0.0f;
        light_desc.far_end = *(const f32 *)kEnbRoData_Table_695;
        reserved_s16[0] = 0;
        reserved_s16[1] = -1;
        reserved_s16[2] = -1;
        reserved_s16[3] = -1;
        light_desc.cfg = (EnbGhostTargetNodeConfig *)kEnbRoData_Table_2297;

        sceVu0CopyMatrix(&light_mat, &cam_rot);
        if (self->node_slot_11D0.owned != 0U) {
            CRT____destroy_new_array3(
                self->node_slot_11D0.nodes,
                EnbMi3Obj_ConstructThunk,
                EnbMi3Obj_DeleteThunk,
                0);
            self->node_slot_11D0.owned = 0U;
        }
        self->node_slot_11D0.nodes = NULL;
        self->node_slot_11D0.count = 0;
        EnbGhostTargetPool_Reset(self->target_pool_9C0);
        self->loaded_flag_1170 = 0U;
        EnbDrawTargetPool_SpawnTransformedNodes(
            (EnbDrawTargetPool *)self->target_pool_9C0,
            &self->node_slot_11D0,
            &light_desc,
            1,
            &light_mat);

        saved_target = vp->render_target;
        vp->render_target = (EnbRenderTarget *)self->target_pool_9C0;
        EnbModelMatrixSlot_SubmitVmdSlot(
            (EnbModelMatrixRenderSlot *)&self->model_vtable_970,
            0,
            vp);
        vp->render_target = saved_target;
    }
}

/* 0x001F1B30 */
void EnbItemModelScene_UnloadModel(void *scene_raw) {
    EnbItemModelScene *self = (EnbItemModelScene *)scene_raw;

    self->model_vtable_970->unload(&self->model_vtable_970);
    EnbAnimCtrl_Release(&self->anim_ctrl_988);
    (*self->model_holder_04)->unload(&self->model_holder_04);
}

/* 0x001F1B80 */
s32 EnbItemModelScene_LoadItemModel(void *scene_raw, s32 item_id) {
    EnbItemModelScene *self = (EnbItemModelScene *)scene_raw;
    char path_buf[0x100];
    const char *path;

    self->model_vtable_970->unload(&self->model_vtable_970);
    EnbAnimCtrl_Release(&self->anim_ctrl_988);
    (*self->model_holder_04)->unload(&self->model_holder_04);

    path = EnbPathStatic_Format(
        path_buf,
        1,
        kEnbStr_item_o_item_03d_o_item_0,
        item_id,
        item_id);
    if ((*self->model_holder_04)->load_mlt(&self->model_holder_04, path) == 0) {
        return 0;
    }
    if (self->model_vtable_970->bind_holder(&self->model_vtable_970, &self->model_holder_04) == 0) {
        return 0;
    }

    if (self->direct_pose_flag_50 == 0U) {
        return 1;
    }
    return EnbAnimCtrl_InitWithMatrices(
        &self->anim_ctrl_988,
        (EnbMi2AniFile *)self->pose_src_4C,
        self->vmd_matrices_97C,
        self->vmd_count_978);
}

/* 0x001F1C60 */
void EnbItemMsgView_Draw(void *view_raw, void *render_ctx_raw) {
    EnbItemMsgView *self = (EnbItemMsgView *)view_raw;
    f32 pos[2];

    EnbDebugQuad_DrawBox(self->panel_10, render_ctx_raw, 0);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
    EnbPrintSystem_SetFontSpacing(gEnbDebug_OverlayDrawSysPtr, 0.0f, 4.0f);
    pos[0] = (f32)self->msg_display_564.anchor_x_3A;
    pos[1] = (f32)self->msg_display_564.anchor_y_3C;
    EnbCamera_DrawLabelText(self->msg_display_564.camera_40, render_ctx_raw, pos, 0);
    EnbPrintSystem_SetFontSpacing(gEnbDebug_OverlayDrawSysPtr, 0.0f, 0.0f);
    EnbPrintSystem_SelectSlot(gEnbDebug_OverlayDrawSysPtr, 0);
}

/* 0x001F1D20 */
void EnbItemMsgView_Update(void *view_raw, void *pad_ctrl_raw, f32 dt) {
    EnbItemMsgView *self = (EnbItemMsgView *)view_raw;
    s32 fading;
    const EnbItemViewPadState *pad;
    s32 back_pressed;

    EnbItemPanel_SetSlotTint(self->slot_array_8C, 3, (s32)gEnbBss_Buffer_439);
    fading = EnbMenuFade_StepTimer(self->fade_ctrl_3D4, dt);
    if (fading != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(self->panel_10, gEnbGp_State_111, dt);
        return;
    }

    if (self->view_mode_51C == 2) {
        EnbGhostCamSub_SendCmd(self, 0);
    }

    EnbDebugInput_PollPad(self->pad_input_520, pad_ctrl_raw, dt);
    pad = (const EnbItemViewPadState *)self->pad_input_520;
    back_pressed = ((pad->pressed_buttons & 0x2000U) != 0U) ? 1 : 0;
    if (back_pressed != 0) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
    }
    if (back_pressed != 0 || ((pad->pressed_buttons & 0x4000U) != 0U && self->msg_display_564.scan_done_C88 != 0U)) {
        EnbMenuFade_Start(self->fade_ctrl_3D4, self->panel_10, 2U);
        EnbTitlePanel_SetSlotsActive(self->panel_10, 0U);
        return;
    }

    {
        EnbItemMsgCallbackCtx cb_ctx;
        cb_ctx.table_ptr = gEnbData_Table_397;
        cb_ctx.pad_ctrl = pad_ctrl_raw;
        gEnbBss_Buffer_439 = 0U;
        EnbCamera_StepFadeAndUpdate(self->msg_display_564.camera_40, &cb_ctx, dt);
        EnbTitleViewport_StepUpdate(self->panel_10, self->pad_input_520, dt);
    }
}

/* 0x001F1F90 */
void EnbItemMsgView_Cleanup(void *view_raw) {
    EnbItemMsgView *self = (EnbItemMsgView *)view_raw;

    EnbSceneResList_Cleanup(self->panel_10);
    EnbFmgTextBank_Construct(self->msg_display_564.owned_buf_04);
    EnbItemMsgDisplay_Reset(&self->msg_display_564);
    self->loaded_flag_11EC = 0U;
    self->status_11F0 = 0U;
}

/* 0x001F2010 */
void EnbItemMsgView_LoadAndOpen(void *view_raw, u8 item_id) {
    EnbItemMsgView *self = (EnbItemMsgView *)view_raw;
    char mnu_path_buf[0x100];
    char anm_path_buf[0x100];
    char fmg_path_buf[0x100];
    u8 scope_outer;
    u8 scope_inner;
    const char *mnu_path;
    const char *anm_path;
    EnbItemPanelSlotNode *slot_node;

    EnbMemTracker_TagPtr(&scope_outer, (const char *)kEnbRoData_Table_2298);
    mnu_path = EnbPathStatic_Format(mnu_path_buf, 1, "menu/item/item03.mnu");
    EnbSceneResList_LoadFromPath(self->panel_10, mnu_path, 0);
    anm_path = EnbPathStatic_Format(anm_path_buf, 1, "menu/item/item03.anm");
    EnbDrawViewport_ProjInit(self->fade_ctrl_3D4);
    EnbMenuLayout_LoadIni(self->fade_ctrl_3D4, anm_path);
    EnbMenuFade_Start(self->fade_ctrl_3D4, self->panel_10, 1U);
    EnbTitlePanel_SetSlotsActive(self->panel_10, 1U);

    EnbMemTracker_TagPtr(&scope_inner, (const char *)kEnbRoData_Table_2284);
    if (self->loaded_flag_11EC == 0U) {
        const char *fmg_path;
        EnbItemMsgDisplay_Reset(&self->msg_display_564);
        self->loaded_flag_11EC = 0U;
        self->status_11F0 = 0U;
        fmg_path = EnbPathStatic_Format(fmg_path_buf, 1, kEnbStr_menu_item_ItemContent_fm);
        EnbFmgTextBank_Load(self->msg_display_564.owned_buf_04, fmg_path, (void *)1);
        self->loaded_flag_11EC = 1U;
    }
    EnbMemTracker_DetachScope(&scope_inner, -1);

    EnbItemMsgDisplay_SetItemId(&self->msg_display_564, self->item_id_560);
    slot_node = EnbItemPanel_GetSlotOrFallback(self->slot_array_8C, 1);
    self->msg_display_564.anchor_x_3A = (s16)slot_node->anchor_x_0C;
    self->msg_display_564.anchor_y_3C = (s16)slot_node->anchor_y_10;
    self->msg_display_564.max_chars_85C = slot_node->layout_metrics_04[0x30 / 4];
    (void)item_id;
    EnbMemTracker_DetachScope(&scope_outer, -1);
}

/* 0x001F21D0 */
void *EnbItemMsgView_Construct(void *view_raw, void *item_id_ptr) {
    EnbItemMsgView *self = (EnbItemMsgView *)view_raw;
    u8 scope;
    char fmg_path_buf[0x100];
    EnbItemMsgDisplay *msg;
    u8 *panel;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)self, 0x601DU);
    self->vtable = gEnbData_Table_401;
    self->sub_vtable = gEnbData_Table_402;
    panel = self->panel_10;
    EnbGhostWorldRegionNode_Construct(panel);
    *(const void **)panel = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)(panel + 0x70));
    EnbInlineByteStream_Init((EnbInlineByteStream *)(panel + 0x2AC));
    EnbGhostRegionTable7c_Construct(panel + 0x3C4);
    EnbGhostCamAuxRect_Init(panel + 0x510);
    EnbDrawViewport_Construct(panel);

    msg = &self->msg_display_564;
    self->item_id_560 = 0U;
    EnbItemMsgTextSlot_Construct(msg);
    msg->vtable = gEnbData_Table_399;
    EnbSceneNameBuf_Construct(msg->owned_buf_04);
    EnbItemMsgTextSlot_GetSelf(&msg->anchor_x_3A);
    EnbCamera_Construct(msg->camera_40);
    EnbItemMsgDisplay_Reset(msg);

    self->item_id_560 = *(const u8 *)item_id_ptr;
    EnbMemTracker_TagPtr(&scope, (const char *)kEnbRoData_Table_2284);
    if (self->loaded_flag_11EC == 0U) {
        const char *fmg_path;
        EnbItemMsgDisplay_Reset(msg);
        self->loaded_flag_11EC = 0U;
        self->status_11F0 = 0U;
        fmg_path = EnbPathStatic_Format(fmg_path_buf, 1, kEnbStr_menu_item_ItemContent_fm);
        EnbFmgTextBank_Load(msg->owned_buf_04, fmg_path, (void *)1);
        self->loaded_flag_11EC = 1U;
    }
    EnbMemTracker_DetachScope(&scope, -1);

    return self;
}

/* 0x001F2360 */
void *EnbItemMsgDisplay_Destroy(void *self_raw, s16 delete_flag) {
    EnbItemMsgDisplay *self = (EnbItemMsgDisplay *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_399;
        EnbFmgTextBank_Construct(self->owned_buf_04);
        EnbItemMsgDisplay_Reset(self);
        *(const void **)self->owned_buf_04 = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)self->owned_buf_04);
    }

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self);
    }

    return self;
}

/* 0x001F2420 */
void *EnbItemMsgTextSlot_GetSelf(void *slot_raw) {
    return slot_raw;
}

/* 0x001F2430 */
void *EnbItemMsgTextSlot_Construct(void *slot_raw) {
    *(const void **)slot_raw = gEnbData_Table_400;
    return slot_raw;
}

/* 0x001F2450 */
void EnbItemModelPanel_OpenInspect(void *panel_raw) {
    EnbItemModelPanel *self = (EnbItemModelPanel *)panel_raw;

    EnbGhostCamView_PushAltPreset(self);
    self->state_18F0 = 2;
    EnbAnimCtrl_PlayClip(&self->anim_ctrl_B38, 0x17, 0.0f);
}

/* 0x001F2490 */
void EnbItemModelPanel_SetHintVisible(void *panel_raw, s32 visible_flag) {
    EnbItemModelPanel *self = (EnbItemModelPanel *)panel_raw;
    s32 use_default = (visible_flag != 0) ? 1 : 0;

    EnbItemPanel_SetSlotTint(self->slot_array_140C, 1, use_default);
    EnbItemPanel_SetSlotTint(self->slot_array_140C, 2, use_default);
    EnbItemPanel_SetSlotTint(self->slot_array_140C, 5, use_default);
    EnbItemPanel_SetSlotTint(self->slot_array_140C, 3, use_default);
    EnbItemPanel_SetSlotTint(self->slot_array_140C, 6, use_default);
    self->hint_hidden_18F4 = (u8)(visible_flag == 0 ? 1 : 0);
}
