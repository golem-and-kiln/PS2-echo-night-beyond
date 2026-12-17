#include "menu/option_scene_ctrl.h"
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

/* External callees not yet in game_protos.h */
extern void *EnbOptionSubB_Construct(void *self_raw, void *doc_ptr, void *flag_ptr);
extern void *EnbOptionSubA_Construct(void *self_raw, void *doc_ptr, void *flag_ptr);
extern void *EnbOptionSubC_Construct(void *self_raw, void *doc_ptr, void *flag_ptr);

static void EnbOptionScene_EnsureArena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        /* Original atexit cleanup registration is omitted in native arena lifecycle. */
        gEnbMemoryArena_Initialized = 1U;
    }
}

/* 0x0020A4B0 */
void EnbOptionScene_OnSlotEvent(void *scene_raw, void *event_raw) {
    EnbOptionSceneObj *scene = (EnbOptionSceneObj *)scene_raw;
    const EnbOptionSlotEvent *event = (const EnbOptionSlotEvent *)event_raw;
    u8 *viewport = (u8 *)&scene->vp_vt_2e0;
    u8 *fade = (u8 *)&scene->item_list_35c + (0x6A4 - 0x35C);

    if (event->has_focus != 0U) {
        EnbOptionPanelLayout *panel = scene->panel_6c0;
        u32 base = event->desc->base_ptr_10;

        panel->box_58->data_ptr_68 = base + event->offset_a;
        panel->box_d0->data_ptr_68 = base + event->offset_b;
        EnbMenuFade_Start(fade, viewport, (1U << 31));
        EnbTitlePanel_SetSlotsActive(viewport, 1U);
    }
    EnbScrollList_ResetSelection(&scene->host_vt_1b0, event_raw);
}

/* 0x0020A550 */
void EnbOptionScene_DrawPanel(void *scene_raw, void *viewport_raw) {
    EnbOptionSceneObj *scene = (EnbOptionSceneObj *)scene_raw;

    EnbDebugQuad_DrawBox(&scene->vp_vt_2e0, viewport_raw, 0);
}

/* 0x0020A560 */
void EnbOptionScene_EnqueueDraw(void *scene_raw) {
    EnbOptionSceneObj *scene = (EnbOptionSceneObj *)scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &scene->ext_vtable);
    EnbSceneMgr_DrawStack(scene_raw);
}

/* 0x0020A5A0 */
void EnbOptionScene_Step(void *scene_raw, void *pad_ctrl, f32 dt) {
    EnbOptionSceneObj *scene = (EnbOptionSceneObj *)scene_raw;
    u8 *viewport = (u8 *)&scene->vp_vt_2e0;
    u8 *fade = (u8 *)&scene->item_list_35c + (0x6A4 - 0x35C);
    u32 pressed;

    EnbGhostScene_StepCam(scene_raw, pad_ctrl, dt);
    if (scene->stay_10.count_08 > 0) {
        return;
    }

    if (EnbMenuFade_StepTimer(fade, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(viewport, gEnbGp_State_111, dt);
        return;
    }

    if (scene->cam_mode_7ec == 2) {
        EnbGhostCamSub_SendCmd(scene_raw, 0);
    }

    EnbDebugInput_PollPad(&scene->pad_7f0, pad_ctrl, dt);
    pressed = scene->pad_7f0.buttons_now & scene->pad_7f0.repeat_mask;
    if ((pressed & 0x2000U) != 0U) {
        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x12, 1.0f);
        EnbMenuFade_Start(fade, viewport, 2U);
        EnbTitlePanel_SetSlotsActive(viewport, 0U);
        return;
    }

    if ((pressed & 0x4000U) != 0U) {
        s32 slot_idx = scene->cursor_830.selected_idx;
        void **slot_ptr;

        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x0F, 1.0f);
        slot_ptr = (void **)EnbPtrSlot_Index(scene->child_slots_8a0, slot_idx);
        EnbSceneMgrA_InitSubsystems((EnbSceneMgrA *)scene_raw, (EnbSceneController *)*slot_ptr, 0);
        return;
    }

    {
        void **entry_slot = (void **)EnbPtrArray_IndexU32(scene->item_list_35c, 8);
        void *widget = (*entry_slot != NULL) ? *entry_slot : gEnbBss_Buffer_451;

        EnbMenuWidget_SetTextId(widget, (s32)(uptr)((const u8 *)pad_ctrl + 0x140));
        EnbTitleViewport_StepUpdate(viewport, &scene->pad_7f0, dt);
    }
}

/* 0x0020A7A0 */
void EnbTitleSceneList_ReleaseSlots(void *mgr_raw) {
    EnbOptionSceneObj *mgr = (EnbOptionSceneObj *)mgr_raw;
    s32 i;

    for (i = 0; i < 3; i++) {
        void **slot_ptr = (void **)EnbPtrSlot_Index(mgr->child_slots_8a0, i);

        if (*slot_ptr != NULL) {
            EnbOptionDtorHost *child = (EnbOptionDtorHost *)*slot_ptr;
            if (child != NULL) {
                child->vtable->destroy(child, 1);
            }
            *slot_ptr = NULL;
        }
    }

    EnbSceneResList_Cleanup(&mgr->vp_vt_2e0);
    if (mgr->mode_1d8 == 0) {
        if (mgr->bind_flag_1b4 != 0U) {
            EnbStackVm_PopWord(&gEnbScene_TaskVm);
            mgr->bind_flag_1b4 = 0U;
        }
        EnbFileBindHandle_Reset(&mgr->bind_handle_1b8);
    }
}

/* 0x0020A870 */
void EnbOptionScene_ExitAndRelease(void *scene_raw) {
    EnbGhostScene_ClearAndReset(scene_raw);
    EnbTitleSceneList_ReleaseSlots(scene_raw);
}

/* 0x0020A940 */
void EnbOptionScene_LoadResources(void *scene_raw) {
    EnbOptionSceneObj *scene = (EnbOptionSceneObj *)scene_raw;
    u8 scope_token[4];
    char path_buf_a[0x110];
    char path_buf_b[0x110];
    char path_buf_c[0x100];
    u8 *viewport = (u8 *)&scene->vp_vt_2e0;
    u8 *fade = (u8 *)&scene->item_list_35c + (0x6A4 - 0x35C);
    void *flag_ptr;
    void **slot_ptr;
    void *mem;

    EnbMemTracker_TagPtr(scope_token, (const char *)kEnbRoData_Table_2371);
    EnbSceneMgrA_InitSubChannels(scene_raw);

    if (scene->mode_1d8 != 0) {
        u8 *mode_flag = (u8 *)(uptr)scene->mode_1d8;
        const char *res_path;

        EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)(mode_flag + 0x18));
        *mode_flag = 1U;
        res_path = EnbPathStatic_Format(path_buf_a, 1, (const char *)(uptr)kEnbRoData_Table_801[0]);
        EnbSceneResList_LoadFromPath(viewport, res_path, 0);
        EnbPathStatic_Format(path_buf_b, 1, (const char *)(uptr)kEnbRoData_Table_802[0]);
        EnbSceneResHeader_ResetBuf(fade);
        EnbMenuLayout_LoadIni(fade, path_buf_b);
        if (*mode_flag != 0U) {
            EnbStackVm_PopWord(&gEnbScene_TaskVm);
            *mode_flag = 0U;
        }
        flag_ptr = mode_flag;
    } else {
        const char *bind_path = EnbPathStatic_Format(path_buf_c, 2, (const char *)(uptr)kEnbRoData_Table_803[0]);
        const char *res_path;

        EnbFileBindHandle_LoadFromFs(&scene->bind_handle_1b8, bind_path);
        EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->bind_flag_1c8);
        scene->bind_flag_1b4 = 1U;
        res_path = EnbPathStatic_Format(path_buf_a, 1, (const char *)(uptr)kEnbRoData_Table_801[0]);
        EnbSceneResList_LoadFromPath(viewport, res_path, 0);
        EnbPathStatic_Format(path_buf_b, 1, (const char *)(uptr)kEnbRoData_Table_802[0]);
        EnbSceneResHeader_ResetBuf(fade);
        EnbMenuLayout_LoadIni(fade, path_buf_b);
        if (scene->bind_flag_1b4 != 0U) {
            EnbStackVm_PopWord(&gEnbScene_TaskVm);
            scene->bind_flag_1b4 = 0U;
        }
        flag_ptr = &scene->bind_flag_1b4;
    }

    slot_ptr = (void **)EnbPtrSlot_Index(scene->child_slots_8a0, 0);
    EnbOptionScene_EnsureArena();
    mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x1100, (const char *)kEnbRoData_Table_2372);
    if (mem != NULL) {
        mem = EnbOptionSubA_Construct(mem, scene->doc_ptr_1dc, flag_ptr);
    }
    *slot_ptr = mem;

    slot_ptr = (void **)EnbPtrSlot_Index(scene->child_slots_8a0, 1);
    EnbOptionScene_EnsureArena();
    mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x1258, (const char *)kEnbRoData_Table_2373);
    if (mem != NULL) {
        mem = EnbOptionSubB_Construct(mem, scene->doc_ptr_1dc, flag_ptr);
    }
    *slot_ptr = mem;

    slot_ptr = (void **)EnbPtrSlot_Index(scene->child_slots_8a0, 2);
    EnbOptionScene_EnsureArena();
    mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, 0x11D0, (const char *)kEnbRoData_Table_2374);
    if (mem != NULL) {
        mem = EnbOptionSubC_Construct(mem, scene->doc_ptr_1dc, flag_ptr);
    }
    *slot_ptr = mem;

    {
        EnbVec3f widget_pos;
        const EnbOptionWidgetVtable *widget_vt;
        void **entry_slot;
        EnbOptionFadeCursorEntry *cursor_entry;

        CRT__memcpy(&widget_pos, kEnbRoData_Table_807, sizeof(widget_pos));
        EnbTitleWidget_BindStorage(&scene->cursor_830, scene->cursor_830.inline_50);
        EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&scene->cursor_830, 3U, 3);
        EnbTitleWidget_SetPos(&scene->cursor_830, &widget_pos);
        EnbTitlePanel_BindChild(viewport, 0, &scene->cursor_830);

        scene->cursor_830.owner_ptr = (scene->mode_1d8 != 0) ? (void *)&scene->host_vt_1b0 : scene_raw;
        widget_vt = (const EnbOptionWidgetVtable *)scene->cursor_830.vtable;
        widget_vt->on_ready(&scene->cursor_830, 0);

        EnbTitlePanel_SetMode(viewport, 0);
        EnbTitleSaveSlot_InitList(&scene->regions_vt_1e0);
        EnbTitlePanel_RegisterWidget(viewport, 0, &scene->regions_vt_1e0);

        entry_slot = (void **)EnbPtrArray_IndexU32(scene->item_list_35c, 3);
        cursor_entry = (EnbOptionFadeCursorEntry *)((*entry_slot != NULL) ? *entry_slot : gEnbBss_Buffer_451);
        cursor_entry->cursor_off += 0x10U;
        EnbMenuFade_Start(fade, viewport, 1U);
        EnbTitlePanel_SetSlotsActive(viewport, 1U);
    }

    EnbMemTracker_DetachScope(scope_token, -1);
}

/* 0x0020AD80 */
void *EnbOptionScene_Construct(void *scene_raw, void *doc_ptr, s32 mode) {
    EnbOptionSceneObj *scene = (EnbOptionSceneObj *)scene_raw;
    s32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene_raw, 0x6005U);
    scene->vtable = kEnbSceneMgrA_Vtable;
    scene->ext_vtable = kEnbSceneMgrA_ExtVtable;
    scene->vtable = kEnbSceneMgrA_BaseVtable;
    scene->ext_vtable = kEnbSceneMgrA_SubVtable;

    scene->stay_10.vtable = kEnbStayEntryBase_Vtable;
    scene->stay_10.data_ptr = (u32)(uptr)scene->stay_10.entries;
    scene->stay_10.count_08 = 0U;
    scene->stay_10.cap_0c = 8U;
    scene->stay_10.vtable = kEnbStayEntrySub_Vtable;
    for (i = 0; i < 16; i++) {
        scene->stay_10.entries[i] = 0U;
    }

    scene->node_vt_60 = kEnbStayNodeBase_Vtable;
    scene->node_data_64 = (u32)(uptr)&scene->node_vt_60 + 0x10U;
    scene->node_count_68 = 0U;
    scene->node_cap_6c = 0x10U;
    scene->node_vt_60 = kEnbStayNodeSub_Vtable;
    EnbSceneMgrA_InitSubChannels(scene_raw);

    scene->host_vt_1b0 = gEnbData_Table_426;
    scene->vtable = gEnbData_Table_432;
    scene->ext_vtable = gEnbData_Table_433;
    scene->host_vt_1b0 = gEnbData_Table_434;
    EnbFileMgrHandle_Init(&scene->bind_handle_1b8);
    scene->cursor_vt_1bc = kEnbSceneLinkCursor_Vtable;
    scene->bind_word_1c0 = 0U;
    scene->bind_word_1c4 = 0U;
    scene->bind_flag_1c8 = 0U;
    EnbTaggedTaskDescriptor_Init((EnbTaggedTaskDescriptor *)scene->task_1cc, (u32)(uptr)&scene->bind_handle_1b8, 1U);

    scene->bind_flag_1b4 = 0U;
    scene->mode_1d8 = mode;
    scene->doc_ptr_1dc = doc_ptr;
    scene->regions_vt_1e0 = gEnbData_Table_381;
    scene->regions_vt_1e0 = gEnbData_Table_481;
    CRT____construct_array(scene->regions_1e8, EnbTitleRegionSlot_ResetVtables, EnbGhostRegionEntryA_Destroy, 0x78, 2);

    {
        u8 *vp = (u8 *)&scene->vp_vt_2e0;
        EnbGhostWorldRegionNode_Construct(vp);
        scene->vp_vt_2e0 = gEnbData_Table_147;
        EnbChannelDescriptor_Init((EnbChannelDescriptor *)(vp + 0x70));
        EnbInlineByteStream_Init((EnbInlineByteStream *)(vp + 0x2AC));
        EnbGhostRegionTable7c_Construct(vp + 0x3C4);
        EnbGhostCamAuxRect_Init(vp + 0x510);
        EnbDrawViewport_Construct(vp);
    }

    scene->cursor_830.vtable = &kEnbMiBase_Vtable;
    scene->cursor_830.vtable = kEnbStaySceneSlot_Vtable;
    scene->cursor_830.cur_val = 0U;
    scene->cursor_830.vtable = gEnbData_Table_429;
    scene->cursor_830.selected_idx = 0;
    scene->cursor_830.max_val = 0U;
    scene->cursor_830.min_val = 0U;
    scene->cursor_830.wrap_flag = 0U;
    scene->cursor_830.clamp_fn = (void *)(uptr)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&scene->cursor_830);
    CRT__memset(scene->child_slots_8a0, 0, sizeof(scene->child_slots_8a0));
    return scene_raw;
}

/* 0x0020AFE0 */
const char *EnbOptionScene_GetTypeName(void) {
    return (const char *)kEnbRoData_Table_2366;
}

/* 0x0020AFF0 */
void EnbOptionScene_DrawPanelThunk(void *sub_raw, void *viewport_raw) {
    EnbOptionScene_DrawPanel((u8 *)sub_raw - 0x04, viewport_raw);
}

/* 0x0020B000 */
void *EnbOptionSceneCtrl_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbTitleSceneHost_Destroy((u8 *)sub_raw - 0x04, delete_flag);
}

/* 0x0020B010 */
void EnbOptionScene_OnSlotEventThunk(void *sub_raw, void *event_raw) {
    EnbOptionScene_OnSlotEvent((u8 *)sub_raw - 0x1B0, event_raw);
}

/* 0x0020B020 */
void *EnbGhostWorldSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostWorldSubObj *self = (EnbGhostWorldSubObj *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_435;
        if (self->sub_ec != NULL) {
            self->sub_ec->vtable->destroy_slot10(self->sub_ec, 1);
        }
        self->sub_ec = NULL;
        self->vtable = kEnbGhostSceneObjBase_Vtable;
        EnbOwnedMemBuf_Destroy(self->mem_buf_d8, -1);
        EnbGhostFilterObj_Destroy(self->filter_08, -1);
        EnbDocument_DestroyBase(self_raw, 0);
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

/* 0x0020B0D0 */
void *EnbAudioChannelSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostWorldSubObj *self = (EnbGhostWorldSubObj *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_598;
        self->vtable = kEnbAudioChannelAdapter_Vtable;
        self->vtable = gEnbData_Table_293;
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

/* 0x0020B140 */
void EnbGhostTreeNode_NoOpSlot(void *node_raw) {
    (void)node_raw;
}

/* 0x0020B150 */
void *EnbGhostTreeNode_GetAnimTail(void *node_raw) {
    EnbGhostTreeNodeObj *node = (EnbGhostTreeNodeObj *)node_raw;

    return node->owner->anim_tail_1540;
}

/* 0x0020B160 */
void *EnbGhostTreeNode_GetAnimEntry(void *node_raw, u32 idx) {
    EnbGhostTreeNodeObj *node = (EnbGhostTreeNodeObj *)node_raw;
    EnbGhostTreeOwnerSub *owner = node->owner;

    if (idx < owner->anim_count_a1c) {
        return (u8 *)owner->anim_data_a18 + (idx << 6);
    }
    return NULL;
}

/* 0x0020B190 */
void EnbGhostTreeNode_CopyAnimMatrices(void *node_raw, const EnbMat44 *src_matrices, s32 max_count) {
    EnbGhostTreeNodeObj *node = (EnbGhostTreeNodeObj *)node_raw;

    EnbAnimCtrl_CopyMatrices((EnbAnimCtrl *)node->owner->anim_ctrl_a14, src_matrices, max_count);
}

/* 0x0020B1A0 */
void *EnbGhostTreeNode_GetVoiceSlot28(void *node_raw) {
    EnbGhostTreeNodeObj *node = (EnbGhostTreeNodeObj *)node_raw;

    return node->owner->voice_slot_20e0 + 0x28;
}

/* 0x0020B1B0 */
void EnbGhostTreeNode_UpdateFilterSub(void *node_raw, f32 dt) {
    EnbSceneObj_UpdateFilterSub(node_raw, dt);
}

/* 0x0020B1C0 */
void EnbGhostTreeNode_AttachParent(void *node_raw, EnbGhostMatrixNode *parent) {
    EnbGhostTreeNodeObj *node = (EnbGhostTreeNodeObj *)node_raw;

    EnbGhostMatrixNode_AttachParent((EnbGhostMatrixNode *)node->owner->matrix_node_1500, parent);
}
