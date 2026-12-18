#include "menu/item_inspect_scenes.h"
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
extern void EnbListBox_OnSelect(void *box_raw);
extern void EnbListBox_OnMove(void *box_raw);
extern void EnbScrollGrid_InitLayout(void *grid_raw, s32 cols, s32 rows, s32 visible_rows, s32 total_items);
extern void EnbDebugTexBank_LoadPagedImages(void *slot_raw, void *out_indices_raw);
extern void EnbDebugOverlay_BuildFrameList(void *viewport_raw);
extern void EnbTitleViewport_AttachEntry(void *vp_raw, s32 slot_idx, void *entry_raw);
extern void EnbMenuWidget_DrawText(void *widget_raw, void *render_ctx_raw);
extern void EnbMenuWidget_DrawTexturedQuad(void *widget_raw, void *render_ctx_raw);
extern void EnbMenuWidget_SetPtmf48Mode(void *widget_raw, s32 mode);
extern void EnbMenuTexEntry_BindSlot(void *widget_raw, void *tex_raw, void *meta_raw);
extern void EnbMenuWidget_SetUvRect(void *widget_raw, const EnbRect4i *uv_rect);
extern f32 EnbMenu_WrapFloatRange(const void *min_ptr, const void *val_ptr, const void *max_ptr);

static EnbItemSlotNode *EnbInspect_GetSlotOrFallback(void *slot_array_raw, s32 index) {
    void **slot_ptr = (void **)EnbPtrArray_IndexU32(slot_array_raw, index);
    if (*slot_ptr != NULL) {
        return (EnbItemSlotNode *)(*(void **)EnbPtrArray_IndexU32(slot_array_raw, index));
    }
    return (EnbItemSlotNode *)gEnbBss_Buffer_451;
}

static void EnbInspect_SetSlotTintDefault(EnbItemSlotNode *node, s32 use_default) {
    const f32 *src = (use_default != 0)
        ? (const f32 *)kEnbRoData_Table_666
        : (const f32 *)gEnbGp_State_41;
    node->tint_vec_48.x = src[0];
    node->tint_vec_48.y = src[1];
    node->tint_vec_48.z = src[2];
}

static void EnbInspect_EnsureArena(void) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_440);
        gEnbMemoryArena_Initialized = 1;
    }
}

/* 0x001F2730 */
void EnbItemModelScene_DrawOverlay(void *scene_raw, void *render_ctx_raw) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;
    void *slot_array = self->slot_array_140C;

    EnbMenuWidget_SetPtmf48Mode(EnbInspect_GetSlotOrFallback(slot_array, 2), 2);
    EnbMenuWidget_SetPtmf48Mode(EnbInspect_GetSlotOrFallback(slot_array, 3), 2);
    EnbMenuWidget_SetPtmf48Mode(EnbInspect_GetSlotOrFallback(slot_array, 1), 2);
    EnbDebugQuad_DrawBox(self->panel_1390, render_ctx_raw, 0);
    EnbDebugOverlay_BuildFrameList(render_ctx_raw);

    if (self->closing_steps_18E4 == 0) {
        EnbItemModelScene_SetupCameraAndDraw(&self->model_unit_1B0, render_ctx_raw);
    }

    if (self->hint_hidden_18F4 == 0U) {
        EnbMenuWidget_DrawTexturedQuad(EnbInspect_GetSlotOrFallback(slot_array, 1), render_ctx_raw);
        EnbMenuWidget_DrawText(EnbInspect_GetSlotOrFallback(slot_array, 2), render_ctx_raw);
        EnbMenuWidget_DrawText(EnbInspect_GetSlotOrFallback(slot_array, 3), render_ctx_raw);
    }
}

/* 0x001F2950 */
void EnbItemModelScene_EnqueueRender(void *scene_raw) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &self->sub_vtable);
    EnbSceneMgr_DrawStack(self);
}

/* 0x001F2990 */
void EnbItemModelScene_SyncCameraAndPose(void *scene_raw) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;
    f32 zoom_scale = (1.0f + gEnbBss_Buffer_436[0]) * (*(const f32 *)kEnbRoData_Table_678);
    EnbMat44 scale_mat;
    s32 row;

    sceVu0UnitMatrix(&scale_mat);
    for (row = 0; row < 3; row++) {
        scale_mat.m[row][0] *= zoom_scale;
        scale_mat.m[row][1] *= zoom_scale;
        scale_mat.m[row][2] *= zoom_scale;
    }

    EnbItemModelScene_UpdatePose(&self->model_unit_1B0);
    (void)scale_mat;
}

/* 0x001F2A40 */
void EnbItemModelScene_Update(void *scene_raw, void *pad_ctrl_raw, f32 dt) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;
    EnbItemViewPadState *pad;

    EnbGhostScene_StepCam(self, pad_ctrl_raw, dt);
    if (self->block_input_18 > 0) {
        return;
    }

    if (EnbMenuFade_StepTimer(self->fade_ctrl_1754, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(self->panel_1390, gEnbGp_State_111, dt);
        EnbItemModelScene_SyncCameraAndPose(self);
        return;
    }

    if (self->view_mode_189C == 2) {
        self->closing_steps_18E4 = 2;
        self->view_mode_189C = 0;
    }

    pad = (EnbItemViewPadState *)self->pad_input_18A0;
    EnbDebugInput_PollPad(pad, pad_ctrl_raw, dt);

    if (self->closing_steps_18E4 != 0) {
        if (self->closing_steps_18E4 == 1) {
            self->model_unit_1B0.vmd_slot_vtable_970->release(&self->model_unit_1B0.vmd_slot_vtable_970);
            EnbAnimCtrl_Release(&self->model_unit_1B0.anim_ctrl_988);
            (*self->model_unit_1B0.model_holder_04)->unload(&self->model_unit_1B0.model_holder_04);
            EnbGhostCamSub_SendCmd(self, self->result_code_18EC);
        }
        self->closing_steps_18E4 -= 1;
        return;
    }

    {
        const u32 *pad_words = (const u32 *)pad;
        u32 btn_pressed = pad_words[2] & pad_words[0x38 / 4];
        u32 btn_held = pad_words[3] & pad_words[0x38 / 4];

        if ((btn_pressed & 0x2000U) != 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
            self->result_code_18EC = 0;
            EnbMenuFade_Start(self->fade_ctrl_1754, self->panel_1390, 2U);
            EnbTitlePanel_SetSlotsActive(self->panel_1390, 0U);
            return;
        }

        if (Sce_InternalHelper_108(&EnbInspect_GetSlotOrFallback(self->slot_array_140C, 5)->tint_vec_48) != 0
            && (btn_pressed & 0x1000U) != 0U) {
            u8 tmp_item_id = self->item_id_18E0;
            u32 queried_id;
            self->anim_state_18F0 = 1;
            EnbAnimCtrl_PlayClip(&self->model_unit_1B0.anim_ctrl_988, 0x16, 0.0f);
            queried_id = EnbItemModel_GetFlagByte(&tmp_item_id);
            EnbItemMsgDisplay_SetItemId(&self->msg_view_18E8->msg_display_564, (u8)queried_id);
            return;
        }

        if (self->anim_state_18F0 == 2) {
            EnbMi3Player_UpdateAll(&self->model_unit_1B0.anim_ctrl_988.mi3_player, 60.0f * dt);
            if (EnbAnimCtrl_IsAllFinished(&self->model_unit_1B0.anim_ctrl_988) == 0) {
                self->anim_state_18F0 = 0;
                EnbItemModelPanel_SetHintVisible(self, 1);
            }
        } else if (self->anim_state_18F0 == 1) {
            EnbItemModelPanel_SetHintVisible(self, 0);
            {
                u32 abs_angle = kEnbRoData_Table_679[0] & 0x7FFFFFFFU;
                f32 abs_f;
                CRT__memcpy(&abs_f, &abs_angle, sizeof(abs_f));
                if (abs_f == 180.0f) {
                    EnbMi3Player_UpdateAll(&self->model_unit_1B0.anim_ctrl_988.mi3_player, 60.0f * dt);
                    if (EnbAnimCtrl_IsAllFinished(&self->model_unit_1B0.anim_ctrl_988) == 0) {
                        self->anim_state_18F0 = 0;
                        EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)self, (EnbSceneController *)self->msg_view_18E8, 0);
                    }
                    return;
                } else {
                    f32 cur_angle = *(const f32 *)kEnbRoData_Table_679;
                    f32 rot_speed = *(const f32 *)kEnbRoData_Table_676;
                    if (cur_angle <= 0.0f) {
                        f32 next = cur_angle - (3.0f * (rot_speed * dt));
                        const f32 *clamped = EnbMath_ClampF32Ptr(
                            (const f32 *)kEnbRoData_Table_685,
                            &next,
                            (const f32 *)kEnbRoData_Table_686);
                        *(f32 *)kEnbRoData_Table_679 = *clamped;
                    } else {
                        f32 next = cur_angle + (3.0f * (rot_speed * dt));
                        const f32 *clamped = EnbMath_ClampF32Ptr(
                            (const f32 *)kEnbRoData_Table_683,
                            &next,
                            (const f32 *)kEnbRoData_Table_684);
                        *(f32 *)kEnbRoData_Table_679 = *clamped;
                    }
                }
            }
        } else {
            if ((btn_held & 0x80U) != 0U) {
                f32 raw = *(const f32 *)kEnbRoData_Table_679 - (*(const f32 *)kEnbRoData_Table_676 * dt);
                *(f32 *)kEnbRoData_Table_679 = EnbMenu_WrapFloatRange(
                    kEnbRoData_Table_687,
                    &raw,
                    kEnbRoData_Table_688);
            } else if ((btn_held & 0x20U) != 0U) {
                f32 raw = *(const f32 *)kEnbRoData_Table_679 + (*(const f32 *)kEnbRoData_Table_676 * dt);
                *(f32 *)kEnbRoData_Table_679 = EnbMenu_WrapFloatRange(
                    kEnbRoData_Table_689,
                    &raw,
                    kEnbRoData_Table_690);
            }

            if ((btn_held & 0x10U) != 0U || (btn_held & 0x40U) != 0U) {
                f32 dir = ((btn_held & 0x40U) != 0U)
                    ? -(*(const f32 *)kEnbRoData_Table_682)
                    : *(const f32 *)kEnbRoData_Table_682;
                f32 next_zoom = *(const f32 *)gEnbBss_Buffer_436 + (dir * dt);
                const f32 *clamped = EnbMath_ClampF32Ptr(
                    (const f32 *)kEnbRoData_Table_681,
                    &next_zoom,
                    (const f32 *)kEnbRoData_Table_680);
                *(f32 *)gEnbBss_Buffer_436 = *clamped;
            }
        }

        if ((btn_pressed & 0x4000U) != 0U) {
            EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0xF, 1.0f);
            self->result_code_18EC = 1;
            EnbMenuFade_Start(self->fade_ctrl_1754, self->panel_1390, 2U);
            EnbTitlePanel_SetSlotsActive(self->panel_1390, 0U);
            return;
        }

        {
            const EnbItemMenuGlobalDesc *global_desc = (const EnbItemMenuGlobalDesc *)gEnbGp_State_57;
            const void *label_entry = NULL;
            EnbItemSlotNode *slot2;
            if (global_desc->icon_dir_size_3C > 0) {
                EnbResourceDirectory_Lookup(
                    &label_entry,
                    global_desc->icon_dir_38,
                    (s32)self->item_id_18E0);
            }
            slot2 = EnbInspect_GetSlotOrFallback(self->slot_array_140C, 2);
            slot2->label_ptr_70 = (void *)label_entry;
        }
        EnbTitleViewport_StepUpdate(self->panel_1390, pad, dt);
        EnbItemModelScene_SyncCameraAndPose(self);
    }
}

/* 0x001F3040 */
u32 EnbItemModel_GetFlagByte(void *state_raw) {
    return (u32)(*(const u8 *)state_raw);
}

/* 0x001F3050 */
void EnbItemModelScene_Cleanup(void *scene_raw) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;

    EnbSceneResList_Cleanup(self->panel_1390);
    self->model_unit_1B0.vmd_slot_vtable_970->release(&self->model_unit_1B0.vmd_slot_vtable_970);
    EnbAnimCtrl_Release(&self->model_unit_1B0.anim_ctrl_988);
    (*self->model_unit_1B0.model_holder_04)->unload(&self->model_unit_1B0.model_holder_04);
    if (self->msg_view_18E8 != NULL) {
        const EnbItemModelUnitVtable *const *vt = (const EnbItemModelUnitVtable *const *)self->msg_view_18E8;
        (*vt)->destroy(self->msg_view_18E8, 1);
        self->msg_view_18E8 = NULL;
    }
}

/* 0x001F30D0 */
void *EnbItemModelScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)self_raw;

    if (self != NULL) {
        EnbItemMsgView *msg;
        u8 *panel = self->panel_1390;

        self->vtable = gEnbData_Table_401;
        self->sub_vtable = gEnbData_Table_402;
        EnbSceneResList_Cleanup(panel);
        msg = (EnbItemMsgView *)((u8 *)self + 0x564);
        EnbFmgTextBank_Construct(msg->msg_display_564.owned_buf_04);
        EnbItemMsgDisplay_Reset(&msg->msg_display_564);
        msg->loaded_flag_11EC = 0U;
        msg->status_11F0 = 0U;

        msg->vtable = gEnbData_Table_399;
        EnbFmgTextBank_Construct(msg->msg_display_564.owned_buf_04);
        EnbItemMsgDisplay_Reset(&msg->msg_display_564);
        *(const void **)msg->msg_display_564.owned_buf_04 = kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)msg->msg_display_564.owned_buf_04);

        *(const void **)panel = gEnbData_Table_147;
        EnbGhostRegionTable7c_Destroy(panel + 0x3C4, -1);
        EnbGhostRegionStream_Destroy(panel + 0x2AC, -1);
        EnbGhostRegionEntryAList_Destroy(panel + 0x70, -1);
        EnbGhostZoneNode_Destroy(panel, 0);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)self, 0);
    }

    if (delete_flag > 0) {
        EnbInspect_EnsureArena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self);
    }
    return self;
}

/* 0x001F32B0 */
void EnbItemModelScene_ResetAndCleanup(void *scene_raw) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;

    EnbGhostScene_ClearAndReset(self);
    EnbSceneResList_Cleanup(self->panel_1390);
    self->model_unit_1B0.vmd_slot_vtable_970->release(&self->model_unit_1B0.vmd_slot_vtable_970);
    EnbAnimCtrl_Release(&self->model_unit_1B0.anim_ctrl_988);
    (*self->model_unit_1B0.model_holder_04)->unload(&self->model_unit_1B0.model_holder_04);
    if (self->msg_view_18E8 != NULL) {
        const EnbItemModelUnitVtable *const *vt = (const EnbItemModelUnitVtable *const *)self->msg_view_18E8;
        (*vt)->destroy(self->msg_view_18E8, 1);
        self->msg_view_18E8 = NULL;
    }
}

/* 0x001F3330 */
void EnbItemModelScene_Open(void *scene_raw) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;
    u8 scope;
    char path_buf[0x100];
    const char *path;
    u8 item_id;
    EnbItemMsgView *msg_view;
    const void *text_entry = NULL;

    EnbMemTracker_TagPtr(&scope, (const char *)kEnbRoData_Table_2300);
    self->closing_steps_18E4 = 0;
    self->result_code_18EC = 0;
    self->msg_view_18E8 = NULL;
    self->anim_state_18F0 = 0;
    self->hint_hidden_18F4 = 0U;
    EnbSceneMgrA_InitSubChannels(self);

    path = EnbPathStatic_Format(path_buf, 1, *(const char *const *)kEnbStr_Text_2);
    EnbSceneResList_LoadFromPath(self->panel_1390, path, 0);
    path = EnbPathStatic_Format(path_buf, 1, *(const char *const *)kEnbStr_Text_3);
    EnbDrawViewport_ProjInit(self->fade_ctrl_1754);
    EnbMenuLayout_LoadIni(self->fade_ctrl_1754, path);
    EnbMenuFade_Start(self->fade_ctrl_1754, self->panel_1390, 1U);
    EnbTitlePanel_SetSlotsActive(self->panel_1390, 1U);

    self->model_unit_1B0.vmd_slot_vtable_970->release(&self->model_unit_1B0.vmd_slot_vtable_970);
    EnbAnimCtrl_Release(&self->model_unit_1B0.anim_ctrl_988);
    (*self->model_unit_1B0.model_holder_04)->unload(&self->model_unit_1B0.model_holder_04);

    item_id = self->item_id_18E0;
    path = EnbPathStatic_Format(path_buf, 1, kEnbStr_item_o_item_03d_o_item_0, (s32)item_id, (s32)item_id);
    (*self->model_unit_1B0.model_holder_04)->load_mlt(&self->model_unit_1B0.model_holder_04, path);
    if (self->model_unit_1B0.vmd_slot_vtable_970->bind_unit(
            &self->model_unit_1B0.vmd_slot_vtable_970,
            &self->model_unit_1B0.model_holder_04) != 0
        && self->model_unit_1B0.direct_pose_flag_4C != 0U) {
        EnbAnimCtrl_InitWithMatrices(
            &self->model_unit_1B0.anim_ctrl_988,
            (EnbMi2AniFile *)self->model_unit_1B0.pose_src_48,
            self->model_unit_1B0.vmd_matrices_97C,
            self->model_unit_1B0.vmd_count_978);
    }

    EnbAnimCtrl_PlayClip(&self->model_unit_1B0.anim_ctrl_988, 0x14, 0.0f);
    EnbMi3Player_UpdateAll(&self->model_unit_1B0.anim_ctrl_988.mi3_player, 1.0e6f);

    {
        u8 key_byte = self->item_id_18E0;
        const EnbPaletteSlotEntry *pal = EnbPaletteLookupBank_GetByByteKey(
            (const EnbPaletteLookupBank *)gEnbScene_ActiveDataLoader,
            &key_byte);
        *(f32 *)kEnbRoData_Table_678 = *(const f32 *)&pal->slot_bytes[8];
    }

    EnbInspect_EnsureArena();
    msg_view = (EnbItemMsgView *)EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena,
        0U,
        0x11F4,
        (const char *)kEnbRoData_Table_2301);
    if (msg_view != NULL) {
        u8 ctor_item = self->item_id_18E0;
        EnbItemMsgView_Construct(msg_view, &ctor_item);
    }
    self->msg_view_18E8 = msg_view;

    {
        const EnbOwnedMemBuf *text_buf = (const EnbOwnedMemBuf *)msg_view->msg_display_564.owned_buf_04;
        if ((s32)text_buf->size > 0) {
            EnbResourceDirectory_Lookup(
                &text_entry,
                (const EnbResourceDirectory *)text_buf->data,
                (s32)self->item_id_18E0);
        }
    }
    if (text_entry == NULL || *(const s8 *)text_entry == 0) {
        EnbInspect_SetSlotTintDefault(EnbInspect_GetSlotOrFallback(self->slot_array_140C, 5), 0);
    }

    *(s32 *)gEnbBss_Buffer_436 = 0;
    gEnbBss_Buffer_434 = 0;
    kEnbRoData_Table_679[0] = 0x43340000U;
    EnbMemTracker_DetachScope(&scope, -1);
}

/* 0x001F3620 */
void *EnbItemModelScene_Construct(void *scene_raw) {
    EnbItemInspectSceneObj *self = (EnbItemInspectSceneObj *)scene_raw;
    u32 *p;
    u8 *panel;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)self, 0x601CU);
    self->vtable = kEnbSceneMgrA_Vtable;
    self->sub_vtable = kEnbSceneMgrA_ExtVtable;
    self->vtable = kEnbSceneMgrA_BaseVtable;
    self->sub_vtable = kEnbSceneMgrA_SubVtable;

    p = (u32 *)((u8 *)self + 0x10);
    p[0] = (u32)(uptr)kEnbStayEntrySub_Vtable;
    p[1] = (u32)(uptr)(p + 4);
    p[2] = 0U;
    p[3] = 8U;
    for (p = p + 4; p < (u32 *)((u8 *)self + 0x60); p += 2) {
        p[0] = 0U;
        p[1] = 0U;
    }

    p = (u32 *)((u8 *)self + 0x60);
    p[0] = (u32)(uptr)kEnbStayNodeSub_Vtable;
    p[1] = (u32)(uptr)(p + 4);
    p[2] = 0U;
    p[3] = 0x10U;
    EnbSceneMgrA_InitSubChannels(self);

    self->vtable = gEnbData_Table_403;
    self->sub_vtable = gEnbData_Table_404;
    self->model_unit_1B0.vtable = (const EnbItemModelUnitVtable *)gEnbData_Table_398;
    EnbSceneArchive_Construct(&self->model_unit_1B0.vtable + 1);
    EnbDebugShaderEntry_Construct(self->model_unit_1B0.target_pool_9C0);
    EnbItemModelUnit_Construct(&self->model_unit_1B0.anim_ctrl_988);
    EnbDrawTargetPool_Construct(self->model_unit_1B0.target_pool_9C0);
    EnbGhostMi3Array_ResetZero(&self->model_unit_1B0.node_slot_11D0);

    panel = self->panel_1390;
    EnbGhostWorldRegionNode_Construct(panel);
    *(const void **)panel = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)(panel + 0x70));
    EnbInlineByteStream_Init((EnbInlineByteStream *)(panel + 0x2AC));
    EnbGhostRegionTable7c_Construct(panel + 0x3C4);
    EnbGhostCamAuxRect_Init(panel + 0x510);
    EnbDrawViewport_Construct(panel);

    self->item_id_18E0 = 0U;
    self->closing_steps_18E4 = 0;
    self->result_code_18EC = 0;
    self->msg_view_18E8 = NULL;
    self->anim_state_18F0 = 0;
    self->hint_hidden_18F4 = 0U;
    return self;
}

/* 0x001F37C0 */
void *EnbItemModelUnit_Destroy(void *self_raw, s16 delete_flag) {
    EnbItemModelUnit *self = (EnbItemModelUnit *)self_raw;

    if (self != NULL) {
        u8 *loader = (u8 *)&self->vtable + 4;
        self->vtable = (const EnbItemModelUnitVtable *)gEnbData_Table_398;
        self->vmd_slot_vtable_970->release(&self->vmd_slot_vtable_970);
        EnbAnimCtrl_Release(&self->anim_ctrl_988);
        (*self->model_holder_04)->unload(&self->model_holder_04);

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

        EnbDrawTargetPool_Cleanup(self->target_pool_9C0, -1);

        {
            const EnbItemModelUnitVtable *const *vt = (const EnbItemModelUnitVtable *const *)&self->anim_ctrl_988;
            (void)vt;
            *(const void **)&self->anim_ctrl_988 = kEnbGhostSoundSlot_Vtable;
            EnbGhostSoundSlot_Destroy(self->pose_owner_998, -1);
            EnbGhostSoundSub_Destroy((u8 *)&self->anim_ctrl_988 + 4, -1);
            EnbMi3Obj_BaseDestroy(&self->anim_ctrl_988, 0);
        }

        self->vmd_slot_vtable_970 = (const EnbItemModelVmdVtable *)kEnbSceneLoaderSubObj_Vtable;
        self->vmd_slot_vtable_970->release(&self->vmd_slot_vtable_970);
        self->vmd_slot_vtable_970 = (const EnbItemModelVmdVtable *)&kEnbMiBase_Vtable;

        *(const void **)loader = &kEnbSceneDataLoader_BaseVtable;
        (*((const EnbItemModelUnitVtable *const *)loader))->unload(loader);
        EnbSceneStreamSlot_Destroy(loader + 0x85C, -1);
        EnbSceneStreamSlotAlt1_Destroy(loader + 0x74C, -1);
        EnbSceneStreamSlotAlt2_Destroy(loader + 0x63C, -1);
        EnbSceneStreamSlotAlt3_Destroy(loader + 0x52C, -1);
        EnbSceneStreamSlotAlt4_Destroy(loader + 0x41C, -1);
        EnbVmdObject_Destroy(loader + 0x30C, -1);
        EnbSceneStreamSlotAlt6_Destroy(loader + 0x1FC, -1);
        EnbVmdObject_Destroy(loader + 0xEC, -1);
        EnbSceneTable7c_Destroy(loader + 0x78, -1);
        EnbSceneArchive4c_Destroy(loader + 0x48, -1);
        EnbOwnedMemBuf_Destroy(loader + 0x34, -1);
        EnbOwnedMemBuf_Destroy(loader + 0x24, -1);
        EnbOwnedMemBuf_Destroy(loader + 0x14, -1);
        EnbOwnedMemBuf_Destroy(loader + 0x04, -1);
        EnbMi3Obj_BaseDestroy(loader, 0);
    }

    if (delete_flag > 0) {
        EnbInspect_EnsureArena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self);
    }
    return self;
}

/* 0x001F3A30 */
void *EnbItemModelUnit_Construct(void *unit_raw) {
    EnbItemModelUnitInitView *unit = unit_raw;

    unit->vtable = kEnbGhostSoundSlot_Vtable;
    unit->val_04 = 0U;
    unit->val_08 = 0U;
    unit->owned = 0U;
    EnbMi3Player_Construct((void *)&unit->player_vtable_10);
    unit->player_vtable_10 = &kEnbGhostSoundSlotBase_Vtable;
    unit->val_28 = 0U;
    return unit_raw;
}

/* 0x001F3AA0 */
void EnbItemInspectScreen_RefreshPrompt(void *screen_raw) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;
    EnbItemSlotNode *slot;

    EnbGhostCamView_PushAltPreset(self);
    slot = EnbInspect_GetSlotOrFallback(self->slot_array_254, 0x29);
    EnbInspect_SetSlotTintDefault(slot, 1);
}

/* 0x001F3B20 */
void EnbItemInspectScreen_Close(void *screen_raw) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;

    EnbGhostCamView_PushAltPreset(self);
    EnbMenuFade_Start(self->fade_ctrl_59C, self->panel_1D8, 2U);
    EnbTitlePanel_SetSlotsActive(self->panel_1D8, 0U);
}

/* 0x001F3B60 */
void EnbItemInspectScreen_PopulateGridPage(void *screen_raw, void *grid_raw, u8 prev_page_flag) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;
    EnbItemInspectGrid *grid = (EnbItemInspectGrid *)grid_raw;
    const EnbItemInspectGridLayout *layout;
    s32 bag_idx;
    s32 col_idx;
    s32 slot_idx;
    s32 pos_x;
    s32 pos_y;

    layout = (const EnbItemInspectGridLayout *)grid->vtable->get_layout_desc(grid);
    if (prev_page_flag != 0U) {
        bag_idx = (layout->cur_row_14 - 1) * 6;
    } else {
        bag_idx = (layout->cur_row_14 + layout->page_offset_10 + 1) * 6;
    }

    col_idx = grid->row_stride_90;
    pos_x = grid->base_x_94;
    pos_y = grid->base_y_98;

    for (slot_idx = 0; slot_idx < 6; slot_idx++) {
        u8 item_id = 0U;
        EnbItemSlotNode *slot;
        EnbDocItemBag_GetAt(&item_id, self->item_bag_25DC, (u32)bag_idx);
        slot = EnbInspect_GetSlotOrFallback(self->slot_array_254, col_idx);
        slot->anchor_x_0C = pos_x;
        slot->anchor_y_10 = pos_y;
        slot->label_ptr_70 = self->item_icon_table_3EE4[item_id];
        slot_idx += 0;
        col_idx += 1;
        bag_idx += 1;
        pos_x += 0x4F;
    }

    if (prev_page_flag != 0U) {
        EnbListBox_OnMove(grid);
    } else {
        EnbListBox_OnSelect(grid);
    }
}

/* 0x001F3D20 */
s32 EnbItemGrid_CalcFlatIndex(void *grid_raw) {
    const EnbItemInspectGrid *grid = (const EnbItemInspectGrid *)grid_raw;
    return grid->scroll_offset_138 + grid->cur_col_128 * grid->cols_per_row_14C;
}

/* 0x001F3D40 */
void EnbItemInspectScreen_Draw(void *screen_raw, void *render_ctx_raw) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;
    s32 sel_idx;
    const void *title_entry = NULL;
    const EnbItemMenuGlobalDesc *global_desc;
    EnbItemSlotNode *slot;

    sel_idx = self->grid_738.vtable->get_selected_index(&self->grid_738);
    if (sel_idx >= 0) {
        u8 item_id = 0U;
        EnbDocItemBag_GetAt(&item_id, self->item_bag_25DC, (u32)sel_idx);
        self->selected_item_3EE0 = item_id;
    }

    global_desc = (const EnbItemMenuGlobalDesc *)gEnbGp_State_57;
    if (global_desc->icon_dir_size_3C > 0) {
        EnbResourceDirectory_Lookup(
            &title_entry,
            global_desc->icon_dir_38,
            (s32)self->selected_item_3EE0);
    }

    slot = EnbInspect_GetSlotOrFallback(self->slot_array_254, 0x2B);
    slot->label_ptr_70 = (void *)title_entry;
    EnbDebugQuad_DrawBox(self->panel_1D8, render_ctx_raw, 0);
}

/* 0x001F3E30 */
void EnbItemInspectScreen_EnqueueRender(void *screen_raw) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &self->sub_vtable);
    EnbSceneMgr_DrawStack(self);
}

/* 0x001F3E70 */
void EnbItemInspectScreen_Update(void *screen_raw, void *pad_ctrl_raw, f32 dt) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;
    const u32 *pad_words;
    u32 btn_pressed;

    EnbGhostScene_StepCam(self, pad_ctrl_raw, dt);
    if (self->block_input_18 > 0) {
        return;
    }

    if (EnbMenuFade_StepTimer(self->fade_ctrl_59C, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(self->panel_1D8, gEnbGp_State_111, dt);
        return;
    }

    if (self->view_mode_6E4 == 2) {
        EnbGhostCamSub_SendCmd(self, gEnbBss_Buffer_433);
    }

    EnbDebugInput_PollPad(self->pad_input_6E8, pad_ctrl_raw, dt);
    pad_words = (const u32 *)self->pad_input_6E8;
    btn_pressed = pad_words[2] & pad_words[0x38 / 4];

    if ((btn_pressed & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbMenuFade_Start(self->fade_ctrl_59C, self->panel_1D8, 2U);
        EnbTitlePanel_SetSlotsActive(self->panel_1D8, 0U);
        gEnbBss_Buffer_433 = 0;
        return;
    }

    if ((btn_pressed & 0x4000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0xF, 1.0f);
        EnbInspect_SetSlotTintDefault(
            EnbInspect_GetSlotOrFallback(self->slot_array_254, 0x29),
            0);
        self->inspect_scene_25E0.item_id_18E0 = self->selected_item_3EE0;
        EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)self, (EnbSceneController *)&self->inspect_scene_25E0, 0);
        gEnbBss_Buffer_433 = 1;
        return;
    }

    EnbTitleViewport_StepUpdate(self->panel_1D8, self->pad_input_6E8, dt);
}

/* 0x001F40A0 */
void EnbItemInspectScreen_Cleanup(void *screen_raw) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;

    EnbGhostScene_ClearAndReset(self);
    if (self->file_active_1B0 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        self->file_active_1B0 = 0U;
    }
    EnbSceneResList_Cleanup(self->panel_1D8);
    if (self->file_active_1B0 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        self->file_active_1B0 = 0U;
    }
    EnbFileBindHandle_Reset(self->file_handle_1B8);
}

/* 0x001F4110 */
void EnbItemInspectScreen_Open(void *screen_raw) {
    EnbItemScreenRoot *self = (EnbItemScreenRoot *)screen_raw;
    u8 scope;
    char path_buf[0x100];
    const char *path;
    EnbItemSlotNode *base_slot;
    s32 base_x;
    s32 base_y;
    s32 total_items;
    s32 visible_count;
    s32 idx;
    EnbItemSlotBounds *b0;
    EnbItemSlotBounds *b1;

    EnbMemTracker_TagPtr(&scope, (const char *)kEnbRoData_Table_2302);
    EnbSceneMgrA_InitSubChannels(self);
    self->selected_item_3EE0 = 0U;

    path = EnbPathStatic_Format(path_buf, 2, *(const char *const *)kEnbRoData_Table_674);
    EnbFileBindHandle_LoadFromFs(self->file_handle_1B8, path);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)self->file_tag_1CC);
    self->file_active_1B0 = 1U;

    path = EnbPathStatic_Format(path_buf, 1, *(const char *const *)kEnbRoData_Table_672);
    EnbSceneResList_LoadFromPath(self->panel_1D8, path, 100);
    path = EnbPathStatic_Format(path_buf, 1, *(const char *const *)kEnbRoData_Table_673);
    EnbDrawViewport_ProjInit(self->fade_ctrl_59C);
    EnbMenuLayout_LoadIni(self->fade_ctrl_59C, path);
    EnbMenuFade_Start(self->fade_ctrl_59C, self->panel_1D8, 1U);
    EnbTitlePanel_SetSlotsActive(self->panel_1D8, 1U);
    EnbDebugTexBank_LoadPagedImages(self->panel_1D8, self->item_icon_table_3EE4);

    {
        EnbVec3f pt_member;
        CRT__memcpy(&pt_member, kEnbRoData_Table_677, sizeof(pt_member));
        EnbTitleWidget_BindStorage(&self->grid_738, self->grid_slots_8BC[0].sub_a_78);
        EnbStreamTransferWindow_BindTarget((void *)&self->grid_738, 0U, 0x18);
        EnbTitleWidget_SetPos(&self->grid_738, &pt_member);
    }

    base_slot = EnbInspect_GetSlotOrFallback(self->slot_array_254, 0);
    base_x = base_slot->anchor_x_0C;
    base_y = base_slot->anchor_y_10;
    total_items = EnbDocItemBag_GetCount(self->item_bag_25DC);
    visible_count = (total_items < 0x1F) ? total_items : 0x1E;

    b0 = (EnbItemSlotBounds *)base_slot->part_a_04;
    b1 = (EnbItemSlotBounds *)base_slot->part_b_08;
    b0->tag_1C = 0x898;
    b1->blend_mode = 0;
    b1->x0_20 = 0;
    b1->y0_24 = 0;
    b1->x1_28 = 0x40;
    b1->y1_2C = 0x38;

    for (idx = 0; idx < visible_count; idx++) {
        EnbItemSlotNode *cur = &self->grid_slots_8BC[idx];
        u8 item_id = 0U;
        s32 col = idx % 6;
        s32 row = idx / 6;
        u32 *part_b_words;
        u32 *part_a_words;

        CRT__memcpy(cur->part_b_08, base_slot->part_b_08, 0x30);
        CRT__memcpy(cur->part_a_04, base_slot->part_a_04, 0x40);
        EnbMenuTexEntry_BindSlot(cur, cur->sub_b_B8, cur->sub_a_78);

        part_a_words = cur->part_a_04;
        part_a_words[0x10 / 4] = (u32)idx;
        cur->anchor_x_0C = base_x + col * 0x4F;
        cur->anchor_y_10 = base_y + row * 66;

        EnbDocItemBag_GetAt(&item_id, self->item_bag_25DC, (u32)idx);
        cur->label_ptr_70 = self->item_icon_table_3EE4[item_id];

        if (idx != 0) {
            EnbTitleViewport_AttachEntry(self->panel_1D8, idx, cur);
        } else {
            EnbRect4i box_rect;
            box_rect.x0 = 0;
            box_rect.y0 = 0;
            box_rect.x1 = 0x40;
            box_rect.y1 = 0x38;
            EnbMenuWidget_SetUvRect(base_slot, &box_rect);
            base_slot->part_a_04[0x1C / 4] = 0x898U;
            base_slot->part_b_08[0x14 / 4] = 0U;
            base_slot->parent_panel_68 = self->panel_1D8;
            EnbDocItemBag_GetAt(&item_id, self->item_bag_25DC, (u32)idx);
            base_slot->part_b_08[0x10 / 4] = (u32)(uptr)self->item_icon_table_3EE4[item_id];
            part_b_words = cur->part_b_08;
            (void)part_b_words;
        }
    }

    for (idx = visible_count; idx < 0x1E; idx++) {
        EnbTitleViewport_AttachEntry(self->panel_1D8, idx, &self->grid_slots_8BC[idx]);
    }

    self->grid_anchor_7A8[0] = base_x;
    self->grid_anchor_7A8[1] = base_y;
    self->grid_cell_w_7B0 = 0x40;
    self->grid_cell_h_7B4 = 0x38;
    self->grid_step_x_7B8 = 0xF;
    self->grid_step_y_7BC = 0xA;
    self->grid_pad_x_7C0 = 0x4F;
    self->grid_pad_y_7C4 = 0x42;

    EnbScrollGrid_InitLayout(&self->grid_738, 6, 4, 1, total_items);
    EnbTitlePanel_BindChild(self->panel_1D8, 0, &self->grid_738);
    EnbTitlePanel_SetMode(self->panel_1D8, 0);

    {
        EnbItemSlotNode *slot_2a = EnbInspect_GetSlotOrFallback(self->slot_array_254, 0x2A);
        EnbInspect_SetSlotTintDefault(slot_2a, 0);
        EnbTitlePanel_RegisterWidget(self->panel_1D8, 0, self->title_slot_728);
        self->title_node_730 = slot_2a;
    }

    {
        EnbItemScreenGridBounds bounds;
        EnbItemSlotNode *extra_a = (EnbItemSlotNode *)self->extra_slot_a_23EC;
        EnbItemSlotNode *extra_b = (EnbItemSlotNode *)self->extra_slot_b_24E4;
        self->grid_738.vtable->get_view_rect(&self->grid_738, &bounds);
        self->extra_slot_bounds_24D4[0] = bounds.x0;
        self->extra_slot_bounds_24D4[1] = bounds.y0;
        self->extra_slot_bounds_24D4[2] = bounds.x1;
        self->extra_slot_bounds_24D4[3] = bounds.y1;
        extra_a->part_a_04[0x1C / 4] = 0x834U;
        extra_b->part_a_04[0x1C / 4] = 0x8FCU;
        EnbTitleViewport_AttachEntry(self->panel_1D8, 0x3C, self->extra_slot_a_23EC);
        EnbTitleViewport_AttachEntry(self->panel_1D8, 0x3D, self->extra_slot_b_24E4);
    }

    if (visible_count > 0) {
        self->grid_738.vtable->init_view(&self->grid_738, 0);
    }

    {
        u32 blink_bits = 0x3CF5C28FU;
        CRT__memcpy(&self->cursor_blink_85C, &blink_bits, sizeof(self->cursor_blink_85C));
    }

    {
        s32 cur_sel = self->grid_738.vtable->get_selected_index(&self->grid_738);
        if (cur_sel >= 0) {
            u8 item_id = 0U;
            EnbDocItemBag_GetAt(&item_id, self->item_bag_25DC, (u32)cur_sel);
            self->selected_item_3EE0 = item_id;
        }
    }

    EnbMemTracker_DetachScope(&scope, -1);
}
