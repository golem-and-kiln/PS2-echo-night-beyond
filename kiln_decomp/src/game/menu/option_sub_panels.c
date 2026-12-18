#include "menu/option_sub_panels.h"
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

extern void *EnbGhostRegionEntryA_Destroy(void *self_raw, s16 delete_flag);
extern s32 EnbStreamAudioPlayer_BindAssetBundle(EnbStreamAudioPlayer *player, EnbStreamAssetBundle *bundle);
extern void EnbStreamAudioPlayer_BeginFadeOut(EnbStreamAudioPlayer *player, f32 duration);
extern s32 EnbStreamAudioPlayer_PlayTrack(EnbStreamAudioPlayer *player, s32 track_idx);

typedef void (*EnbOptionCtorCb)(void *elem);
typedef void (*EnbOptionDtorCb)(void *elem, s16 delete_flag);

#if defined(__mips__)
STATIC_ASSERT(sizeof(EnbOptionSlotPair) == 0x100, "EnbOptionSlotPair size mismatch");
STATIC_ASSERT(sizeof(EnbOptionSlotEntry) == 0x10C, "EnbOptionSlotEntry size mismatch");
STATIC_ASSERT(sizeof(EnbOptionRowWidget) == 0x70, "EnbOptionRowWidget size mismatch");
STATIC_ASSERT(sizeof(EnbOptionResBlock) == 0x510, "EnbOptionResBlock size mismatch");
STATIC_ASSERT(sizeof(EnbOptionPanelPadInput) == 0x40, "EnbOptionPanelPadInput size mismatch");
STATIC_ASSERT(sizeof(EnbOptionConfirmBox) == 0x7D0, "EnbOptionConfirmBox size mismatch");
STATIC_ASSERT(offsetof(EnbOptionSubB, confirm_mode) == 0x122C, "EnbOptionSubB layout mismatch");
STATIC_ASSERT(offsetof(EnbOptionSubA, voice_buf) == 0x10EC, "EnbOptionSubA layout mismatch");
STATIC_ASSERT(offsetof(EnbOptionSubC, confirm_mode) == 0x11A4, "EnbOptionSubC layout mismatch");
#endif

static const char *enb_opt_read_ro_ptr(const void *word_bytes) {
    const u32 *word_ptr = (const u32 *)word_bytes;

    return (const char *)(uptr)(*word_ptr);
}

static void enb_opt_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_opt_get_widget(EnbOptionResBlock *res, s32 idx) {
    void **slot = (void **)EnbPtrArray_IndexU32(res->ptr_array, idx);

    if (*slot != NULL) {
        return *slot;
    }
    return gEnbBss_Buffer_451;
}

static void enb_opt_play_se(s32 sound_id) {
    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, sound_id, 1.0f);
}

static EnbStreamAudioPlayer *enb_opt_get_voice_player(void) {
    EnbEcho3AppVoiceView *app = (EnbEcho3AppVoiceView *)gEnbEcho3_AppInstancePtr;

    if (app == NULL) {
        return NULL;
    }
    return &app->voice_player;
}

static void enb_opt_stop_voice(s32 *voice_state) {
    if (*voice_state != 0) {
        EnbStreamAudioPlayer *player = enb_opt_get_voice_player();

        if (player != NULL) {
            EnbStreamAudioPlayer_BeginFadeOut(player, 0.0f);
        }
        *voice_state = 0;
    }
}

static void enb_opt_start_voice(EnbOptionSubA *self) {
    EnbStreamAudioPlayer *player = enb_opt_get_voice_player();

    if (player != NULL) {
        if (EnbStreamAudioPlayer_BindAssetBundle(player, (EnbStreamAssetBundle *)self->voice_buf.data) != 0) {
            player->source_pos = NULL;
            self->voice_state = 1;
        }
    }
    if (self->voice_state == 1) {
        self->voice_state = 2;
    }
}

static s32 enb_opt_step_fade(EnbOptionResBlock *res, f32 dt) {
    if (EnbMenuFade_StepTimer(res->fade_3c4, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(res, gEnbGp_State_111, dt);
        return 1;
    }
    return 0;
}

static void enb_opt_init_slot_pair(EnbOptionSlotPair *pair) {
    pair->vtable = gEnbData_Table_481;
    CRT____construct_array(
        pair->entries,
        (void (*)(void))EnbTitleRegionSlot_ResetVtables,
        (void (*)(void))EnbGhostRegionEntryA_Destroy,
        sizeof(EnbOptionRegionEntry),
        2);
}

static void enb_opt_destroy_slot_pair(EnbOptionSlotPair *pair) {
    pair->vtable = gEnbData_Table_481;
    CRT____destroy_arr(
        pair->entries,
        (void (*)(void))EnbGhostRegionEntryA_Destroy,
        sizeof(EnbOptionRegionEntry),
        2);
}

static void enb_opt_construct_res(EnbOptionResBlock *res) {
    EnbGhostWorldRegionNode_Construct(res);
    res->vtable = gEnbData_Table_147;
    EnbChannelDescriptor_Init(&res->channel_desc);
    EnbInlineByteStream_Init(&res->byte_stream);
    EnbGhostRegionTable7c_Construct(res->fade_3c4);
    EnbGhostCamAuxRect_Init(&res->selected_row + 1);
    EnbDrawViewport_Construct(res);
}

static void enb_opt_destroy_res(EnbOptionResBlock *res) {
    res->vtable = gEnbData_Table_147;
    EnbGhostRegionTable7c_Destroy(res->fade_3c4, -1);
    EnbGhostRegionStream_Destroy(&res->byte_stream, -1);
    EnbGhostRegionEntryAList_Destroy(&res->channel_desc, -1);
    EnbGhostZoneNode_Destroy(res, 0);
}

static void enb_opt_destroy_confirm(EnbOptionConfirmBox *box) {
    box->vtable = kEnbTitleSceneMgr_Vtable;
    box->sub_vtable = kEnbTitleSceneMgr_SubVtable;
    EnbSceneVmdGroup_Destroy(box->vmd_group, -1);
    EnbGhostWorldRegionNode_Destroy(box->world_regions, -1);
    EnbStaySceneSlotList_Destroy(box->stay_slots, -1);
    EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)box, 0);
}

static void enb_opt_begin_load_vm(EnbOptionLoadFlagObj *flag_ptr, EnbOptionResBlock *res, const void *res_path_ro,
                                  const void *ini_path_ro) {
    char res_buf[0x14C];
    char ini_buf[0x110];

    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&flag_ptr->task_desc);
    flag_ptr->active_00 = 1U;
    EnbSceneResList_LoadFromPath(res, EnbPathStatic_Format(res_buf, 1, enb_opt_read_ro_ptr(res_path_ro)), 0);
    EnbPathStatic_Format(ini_buf, 1, enb_opt_read_ro_ptr(ini_path_ro));
    EnbDrawViewport_ProjInit(res->fade_3c4);
    EnbMenuLayout_LoadIni(res->fade_3c4, ini_buf);
    if (flag_ptr->active_00 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        flag_ptr->active_00 = 0U;
    }
}

static void enb_opt_setup_row(EnbOptionRowWidget *row, s32 label_id, s32 item_count, const void *pos_vec_raw) {
    EnbVec3f pos = *(const EnbVec3f *)pos_vec_raw;

    EnbTitleWidget_BindStorage(row, row->storage_50);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)row, (u32)label_id, item_count);
    EnbTitleWidget_SetPos(row, &pos);
    row->state_38 = 0U;
}

static s32 enb_opt_clamp_row_step(s32 cur_idx) {
    if (cur_idx == 2) {
        return 2;
    }
    if (cur_idx == 1) {
        return 0;
    }
    if (cur_idx == 0) {
        return 1;
    }
    return 0;
}

static u8 enb_opt_cycle_byte(const void *table_ro, s32 idx) {
    const u8 *src = (const u8 *)table_ro;
    u8 table[4];

    table[0] = src[0];
    table[1] = src[1];
    table[2] = src[2];
    return table[idx];
}

static void enb_opt_apply_scroll(EnbOptionResBlock *res, s32 widget_idx, s32 text_id) {
    EnbMenuWidget_SetTextId(enb_opt_get_widget(res, widget_idx), text_id);
}

/* 0x00245A60 */
void EnbOptionSubB_SubmitDraw(void *self_raw) {
    EnbOptionSubB *self = (EnbOptionSubB *)self_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &self->sub_vtable);
}

/* 0x00245A80 */
void *EnbOptionSubB_Destroy(void *self_raw, s16 delete_flag) {
    EnbOptionSubB *self = (EnbOptionSubB *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_536;
        self->sub_vtable = gEnbData_Table_537;
        EnbSceneResList_Cleanup(&self->res);
        enb_opt_destroy_confirm(&self->confirm);
        CRT____destroy_arr(
            self->rows,
            (void (*)(void))EnbSceneVmdGroup_Destroy,
            sizeof(EnbOptionRowWidget),
            4);
        enb_opt_destroy_res(&self->res);
        CRT____destroy_arr(
            self->slots,
            (void (*)(void))EnbOptionSlotEntry_Destroy,
            sizeof(EnbOptionSlotEntry),
            2);
        enb_opt_destroy_slot_pair(&self->header_pair);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)self, 0);
    }
    if (delete_flag > 0) {
        enb_opt_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self_raw);
    }
    return self_raw;
}

/* 0x00245C40 */
void *EnbOptionSlotEntry_Destroy(void *entry_raw, s16 delete_flag) {
    EnbOptionSlotEntry *entry = (EnbOptionSlotEntry *)entry_raw;

    if (entry != NULL) {
        entry->vtable = gEnbData_Table_539;
        entry->sub_vtable = (const EnbOptionCursorSubVtable *)gEnbData_Table_481;
        CRT____destroy_arr(
            entry->entries,
            (void (*)(void))EnbGhostRegionEntryA_Destroy,
            sizeof(EnbOptionRegionEntry),
            2);
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(entry_raw);
    }
    return entry_raw;
}

/* 0x00245CE0 */
void EnbOptionSubB_DrawBox(void *self_raw, void *viewport_raw) {
    EnbOptionSubB *self = (EnbOptionSubB *)self_raw;

    EnbDebugQuad_DrawBox(&self->res, viewport_raw, 0);
}

/* 0x00245CF0 */
void EnbOptionSubB_Update(void *self_raw, void *pad_ctrl, f32 dt) {
    EnbOptionSubB *self = (EnbOptionSubB *)self_raw;
    EnbDocument *doc = self->doc_ptr;
    EnbDocSpawnState spawn = doc->spawn;
    u8 working_display = spawn.map_id;
    s8 working_screen_mode = (s8)spawn.room_id;
    f32 working_brightness = spawn.yaw;
    s32 row_mode;

    if (enb_opt_step_fade(&self->res, dt) != 0) {
        return;
    }

    row_mode = self->res.selected_row;
    if (row_mode != 0) {
        if (row_mode == 2) {
            EnbGhostCamSub_SendCmd(self_raw, 0);
        }
        self->res.selected_row = 0;
        return;
    }

    EnbDebugInput_PollPad(&self->pad_input, pad_ctrl, dt);
    if (((self->pad_input.pressed_buttons & self->pad_input.enable_mask) & 0x2000U) != 0U) {
        enb_opt_play_se(0x12);
        spawn.map_id = self->saved_display;
        spawn.room_id = (u8)self->saved_screen_mode;
        spawn.yaw = self->saved_brightness;
        EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
        EnbMenuFade_Start(self->res.fade_3c4, &self->res, 2U);
        EnbTitlePanel_SetSlotsActive(&self->res, 0U);
        return;
    }

    if (self->confirm_mode == 1) {
        s32 next_mode;

        working_display = 1U;
        working_screen_mode = 0;
        working_brightness = 0.5f;
        spawn.map_id = working_display;
        spawn.room_id = (u8)working_screen_mode;
        spawn.yaw = working_brightness;
        EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
        next_mode = enb_opt_clamp_row_step((u8)working_screen_mode);
        self->rows[0].vtable->set_state(&self->rows[0], (working_display == 0U) ? 1 : 0);
        self->rows[1].vtable->set_state(&self->rows[1], next_mode);
        EnbMenuWidget_ApplyScrollOffset(enb_opt_get_widget(&self->res, 0x0C), 0x141, 0x100, 1, 1, working_brightness);
        EnbTitleSceneMgr_ResetFadeState(&self->confirm);
        self->confirm_mode = -1;
        return;
    }

    if (((self->pad_input.pressed_buttons & self->pad_input.enable_mask) & 0x0008U) != 0U) {
        enb_opt_play_se(0x0F);
        self->rows[3].vtable->set_state(&self->rows[3], -1);
        EnbTitlePanel_SetMode(&self->res, 3);
        self->rows[3].vtable->set_state(&self->rows[3], 0);
        return;
    }

    {
        s32 cur_row = self->res.selected_row;
        s32 action = self->rows[cur_row].action_id;

        if (cur_row == 0) {
            if (((self->pad_input.repeat_buttons & self->pad_input.enable_mask) & 0x0040U) != 0U) {
                self->rows[3].vtable->set_state(&self->rows[3], -1);
                EnbTitlePanel_SetMode(&self->res, 1);
                enb_opt_play_se(0x11);
            } else {
                spawn.map_id = (u8)(action == 0);
                EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
                EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
            }
            enb_opt_apply_scroll(&self->res, 0x20, 0x226 + action);
        } else if (cur_row == 1) {
            u32 rep = self->pad_input.repeat_buttons & self->pad_input.enable_mask;

            if ((rep & 0x0010U) != 0U) {
                self->rows[3].vtable->set_state(&self->rows[3], -1);
                EnbTitlePanel_SetMode(&self->res, 0);
                enb_opt_play_se(0x11);
            } else if ((rep & 0x0040U) != 0U) {
                self->rows[3].vtable->set_state(&self->rows[3], -1);
                EnbTitlePanel_SetMode(&self->res, 2);
                self->rows[2].vtable->set_state(&self->rows[2], 0);
                enb_opt_play_se(0x11);
            } else {
                spawn.room_id = enb_opt_cycle_byte(kEnbRoData_Table_1135, action);
                EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
                EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
            }
            enb_opt_apply_scroll(&self->res, 0x20, 0x228 + action);
        } else if (cur_row == 2) {
            u32 rep = self->pad_input.repeat_buttons & self->pad_input.enable_mask;

            if ((rep & 0x0010U) != 0U) {
                self->rows[3].vtable->set_state(&self->rows[3], -1);
                EnbTitlePanel_SetMode(&self->res, 1);
                enb_opt_play_se(0x11);
            } else if ((rep & 0x0040U) != 0U) {
                self->rows[3].vtable->set_state(&self->rows[3], -1);
                EnbTitlePanel_SetMode(&self->res, 3);
                self->rows[3].vtable->set_state(&self->rows[3], 0);
                enb_opt_play_se(0x11);
            } else if ((rep & 0x00A0U) != 0U) {
                f32 delta = ((rep & 0x0080U) != 0U) ? -0.015625f : 0.015625f;
                f32 cand = working_brightness + delta;
                s32 next_mode;

                working_brightness = *EnbMath_ClampF32Ptr(
                    (const f32 *)(const void *)kEnbRoData_Table_1136,
                    &cand,
                    (const f32 *)(const void *)kEnbRoData_Table_1137);
                spawn.map_id = working_display;
                spawn.room_id = (u8)working_screen_mode;
                spawn.yaw = working_brightness;
                EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
                next_mode = enb_opt_clamp_row_step((u8)working_screen_mode);
                self->rows[0].vtable->set_state(&self->rows[0], (working_display == 0U) ? 1 : 0);
                self->rows[1].vtable->set_state(&self->rows[1], next_mode);
                EnbMenuWidget_ApplyScrollOffset(
                    enb_opt_get_widget(&self->res, 0x0C),
                    0x141,
                    0x100,
                    1,
                    1,
                    working_brightness);
            } else {
                EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
            }
            enb_opt_apply_scroll(&self->res, 0x20, 0x22B);
        } else if (cur_row == 3) {
            u32 pressed = self->pad_input.pressed_buttons & self->pad_input.enable_mask;

            if ((pressed & 0x4000U) != 0U) {
                enb_opt_play_se(0x0F);
                if (action == 0) {
                    EnbMenuFade_Start(self->res.fade_3c4, &self->res, 2U);
                    EnbTitlePanel_SetSlotsActive(&self->res, 0U);
                    return;
                }
                EnbTitleSceneMgr_OpenConfirmPrompt(&self->confirm, 0);
                EnbTitleSceneMgr_StartSceneTransition(&self->confirm);
            } else if ((self->pad_input.repeat_buttons & self->pad_input.enable_mask & 0x0010U) != 0U) {
                self->rows[3].vtable->set_state(&self->rows[3], -1);
                EnbTitlePanel_SetMode(&self->res, 2);
                enb_opt_play_se(0x11);
            } else {
                EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
            }
            enb_opt_apply_scroll(&self->res, 0x20, 0);
        }
    }
    self->res.selected_row = 0;
}

/* 0x002466D0 */
void EnbOptionSubB_CleanupRes(void *self_raw) {
    EnbOptionSubB *self = (EnbOptionSubB *)self_raw;

    EnbSceneResList_Cleanup(&self->res);
}

/* 0x002466E0 */
void EnbOptionSubB_Load(void *self_raw) {
    EnbOptionSubB *self = (EnbOptionSubB *)self_raw;
    EnbMemTrackerEntry scope;
    EnbOptionWidgetNode *scroll_node;
    s32 row_mode;

    EnbMemTracker_TagPtr(&scope, (const char *)(const void *)kEnbRoData_Table_2631);
    enb_opt_begin_load_vm(self->flag_ptr, &self->res, kEnbRoData_Table_1130, kEnbRoData_Table_1131);

    enb_opt_setup_row(&self->rows[0], 0x15, 2, kEnbRoData_Table_1132);
    enb_opt_setup_row(&self->rows[1], 0x17, 3, kEnbRoData_Table_1133);
    enb_opt_setup_row(&self->rows[2], 0x0C, 1, gEnbGp_State_41);
    enb_opt_setup_row(&self->rows[3], 0x1E, 2, kEnbRoData_Table_1134);

    EnbTitlePanel_RegisterWidget(&self->res, 0, &self->header_pair);
    EnbTitlePanel_RegisterWidget(&self->res, 1, &self->slots[0]);
    EnbTitlePanel_RegisterWidget(&self->res, 2, &self->slots[1]);
    EnbTitlePanel_RegisterWidget(&self->res, 3, &self->slot_acc);

    EnbTitlePanel_BindChild(&self->res, 0, &self->rows[0]);
    EnbTitlePanel_BindChild(&self->res, 1, &self->rows[1]);
    EnbTitlePanel_BindChild(&self->res, 2, &self->rows[2]);
    EnbTitlePanel_BindChild(&self->res, 3, &self->rows[3]);

    self->rows[0].item_count = 1;
    self->rows[1].item_count = 2;
    self->rows[2].item_count = 3;

    EnbMenuFade_Start(self->res.fade_3c4, &self->res, 1U);
    EnbTitlePanel_SetSlotsActive(&self->res, 1U);

    row_mode = enb_opt_clamp_row_step(self->doc_ptr->spawn.room_id);
    self->rows[0].vtable->set_state(&self->rows[0], (self->doc_ptr->spawn.map_id == 0U) ? 1 : 0);
    self->rows[1].vtable->set_state(&self->rows[1], row_mode);
    EnbMenuWidget_ApplyScrollOffset(
        enb_opt_get_widget(&self->res, 0x0C),
        0x141,
        0x100,
        1,
        1,
        self->doc_ptr->spawn.yaw);
    self->rows[2].vtable->set_state(&self->rows[2], -1);
    self->rows[3].vtable->set_state(&self->rows[3], -1);
    EnbTitlePanel_SetMode(&self->res, 0);

    EnbTitleSaveSlot_InitList(&self->header_pair);
    self->slots[0].target_widget = enb_opt_get_widget(&self->res, 0x23);
    EnbTitleSaveSlot_InitList(&self->slots[0].sub_vtable);
    self->slots[1].target_widget = enb_opt_get_widget(&self->res, 0x25);
    EnbTitleSaveSlot_InitList(&self->slots[1].sub_vtable);
    EnbTitleSaveSlot_AssignTargetNode(&self->slot_acc, enb_opt_get_widget(&self->res, 0x24));

    EnbTitlePanel_RegisterWidget(&self->res, 0, &self->header_pair);
    EnbTitlePanel_RegisterWidget(&self->res, 1, &self->slots[0]);
    EnbTitlePanel_RegisterWidget(&self->res, 2, &self->slots[1]);
    EnbTitlePanel_RegisterWidget(&self->res, 3, &self->slot_acc);

    self->rows[0].item_count = 1;
    self->rows[1].item_count = 2;
    self->rows[2].item_count = 3;

    EnbMenuFade_Start(self->res.fade_3c4, &self->res, 1U);
    EnbTitlePanel_SetSlotsActive(&self->res, 1U);

    scroll_node = (EnbOptionWidgetNode *)enb_opt_get_widget(&self->res, 0x24);
    scroll_node->scroll_pos = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    self->saved_display = self->doc_ptr->spawn.map_id;
    self->saved_screen_mode = (s8)self->doc_ptr->spawn.room_id;
    self->saved_brightness = self->doc_ptr->spawn.yaw;

    EnbMemTracker_DetachScope(&scope, -1);
}

/* 0x00246BC0 */
void *EnbOptionSubB_Construct(void *self_raw, void *doc_ptr, void *flag_ptr) {
    EnbOptionSubB *self = (EnbOptionSubB *)self_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)self, 0x6006U);
    self->vtable = gEnbData_Table_536;
    self->sub_vtable = gEnbData_Table_537;
    self->flag_ptr = (EnbOptionLoadFlagObj *)flag_ptr;
    self->doc_ptr = (EnbDocument *)doc_ptr;
    self->saved_display = 1U;
    self->saved_screen_mode = 0;
    self->saved_brightness = 0.5f;
    enb_opt_init_slot_pair(&self->header_pair);
    CRT____construct_array(
        self->slots,
        (void (*)(void))EnbOptionSlotEntry_Construct,
        (void (*)(void))EnbOptionSlotEntry_Destroy,
        sizeof(EnbOptionSlotEntry),
        2);
    EnbSceneSlotAccessor_Init(&self->slot_acc, -1);
    self->slot_acc.vtable_address = gEnbData_Table_476;
    enb_opt_construct_res(&self->res);
    CRT____construct_array(
        self->rows,
        (void (*)(void))EnbArchiveListBase_Construct,
        (void (*)(void))EnbSceneVmdGroup_Destroy,
        sizeof(EnbOptionRowWidget),
        4);
    EnbTitleSceneMgr_ConstructDefault(&self->confirm);
    return self_raw;
}

/* 0x00246D20 */
void *EnbOptionSlotEntry_Construct(void *entry_raw) {
    EnbOptionSlotEntry *entry = (EnbOptionSlotEntry *)entry_raw;

    entry->vtable = gEnbData_Table_539;
    entry->sub_vtable = (const EnbOptionCursorSubVtable *)gEnbData_Table_481;
    CRT____construct_array(
        entry->entries,
        (void (*)(void))EnbTitleRegionSlot_ResetVtables,
        (void (*)(void))EnbGhostRegionEntryA_Destroy,
        sizeof(EnbOptionRegionEntry),
        2);
    entry->sub_vtable = (const EnbOptionCursorSubVtable *)gEnbData_Table_538;
    return entry_raw;
}

/* 0x00246DB0 */
s32 EnbOptionSaveSlot_Step(void *slot_raw, void *render_ctx, void *widget_raw, s32 draw_second) {
    if (draw_second != 0) {
        EnbTitleSaveSlot_LoadText(slot_raw, render_ctx, widget_raw, draw_second);
    }
    return 1;
}

/* 0x00246DE0 */
s32 EnbOptionCursor_UpdatePos(void *cursor_raw, void *widget_raw, s32 active_flag, f32 dt) {
    EnbOptionSlotEntry *entry = (EnbOptionSlotEntry *)cursor_raw;
    f32 pos[2];

    (void)active_flag;
    (void)dt;
    entry->sub_vtable->update(&entry->sub_vtable);
    EnbMenuWidget_GetCenterPos(widget_raw, pos);
    EnbMenuWidget_SetPosCentered(entry->target_widget, pos);
    return 1;
}

/* 0x00246E40 */
s32 EnbOptionCursor_StepAction(void *cursor_raw, void *render_ctx, void *widget_raw, s32 draw_second) {
    EnbOptionSlotEntry *entry = (EnbOptionSlotEntry *)cursor_raw;

    entry->sub_vtable->draw(&entry->sub_vtable, render_ctx, widget_raw, draw_second);
    return 1;
}

/* 0x00246E70 */
void EnbOptionSubB_DrawBoxSubThunk(void *sub_raw, void *viewport_raw) {
    EnbOptionSubB_DrawBox((u8 *)sub_raw - 4, viewport_raw);
}

/* 0x00246E80 */
void *EnbOptionSubB_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    return EnbOptionSubB_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x00246E90 */
void EnbOptionSubA_SubmitDraw(void *self_raw) {
    EnbOptionSubA *self = (EnbOptionSubA *)self_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &self->sub_vtable);
}

/* 0x00246EB0 */
void *EnbOptionSubA_Destroy(void *self_raw, s16 delete_flag) {
    EnbOptionSubA *self = (EnbOptionSubA *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_540;
        self->sub_vtable = gEnbData_Table_541;
        enb_opt_stop_voice(&self->voice_state);
        EnbOwnedMemBuf_Clear(&self->voice_buf);
        EnbSceneResList_Cleanup(&self->res);

        enb_opt_stop_voice(&self->voice_state);
        EnbOwnedMemBuf_Clear(&self->voice_buf);
        self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbVoiceMemory_Vtable;
        if (self->voice_ref_count != 0 && gEnbVoiceMemory_WarnRefCountOnDestroy != 0U) {
            gEnbVoiceMemory_WarnRefCountOnDestroy = (u8)(EnbDebug_AssertPrompt(
                kEnbStr_EN3_Voice_h,
                0x14,
                kEnbStr_VoiceMemory_RefCount_d) == 0);
        }
        self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbPrintOwnedBufSub_Vtable;
        self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbPrintOwnedBufBase_Vtable;
        EnbOwnedMemBuf_Clear(&self->voice_buf);
        self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear(&self->voice_buf);

        enb_opt_destroy_confirm(&self->confirm);
        CRT____destroy_arr(
            self->rows,
            (void (*)(void))EnbSceneVmdGroup_Destroy,
            sizeof(EnbOptionRowWidget),
            3);
        enb_opt_destroy_res(&self->res);
        self->slot.vtable = gEnbData_Table_539;
        self->slot.sub_vtable = (const EnbOptionCursorSubVtable *)gEnbData_Table_481;
        CRT____destroy_arr(
            self->slot.entries,
            (void (*)(void))EnbGhostRegionEntryA_Destroy,
            sizeof(EnbOptionRegionEntry),
            2);
        enb_opt_destroy_slot_pair(&self->header_pair);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)self, 0);
    }
    if (delete_flag > 0) {
        enb_opt_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self_raw);
    }
    return self_raw;
}

/* 0x002471D0 */
void EnbOptionSubA_DrawBox(void *self_raw, void *viewport_raw) {
    EnbOptionSubA *self = (EnbOptionSubA *)self_raw;

    EnbDebugQuad_DrawBox(&self->res, viewport_raw, 0);
}

static void enb_opt_sub_a_apply_vols(EnbOptionSubA *self, const EnbVec3f *vols) {
    s32 row_mode = enb_opt_clamp_row_step(self->cursor_row);

    self->rows[0].vtable->set_state(&self->rows[0], row_mode);
    EnbMenuWidget_ApplyScrollOffset(enb_opt_get_widget(&self->res, 0x0E), 0x141, 0x100, 1, 1, vols->x);
    EnbMenuWidget_ApplyScrollOffset(enb_opt_get_widget(&self->res, 0x0F), 0x141, 0x100, 1, 1, vols->y);
    EnbMenuWidget_ApplyScrollOffset(enb_opt_get_widget(&self->res, 0x10), 0x141, 0x100, 1, 1, vols->z);
}

/* 0x002471E0 */
void EnbOptionSubA_Update(void *self_raw, void *pad_ctrl, f32 dt) {
    EnbOptionSubA *self = (EnbOptionSubA *)self_raw;
    EnbDocSpawnState spawn = self->doc_ptr->spawn;
    s8 working_mode = (s8)spawn.area_flag;
    EnbVec3f working_vols = spawn.pos;

    if (enb_opt_step_fade(&self->res, dt) != 0) {
        return;
    }

    if (self->res.selected_row == 0) {
        EnbDebugInput_PollPad(&self->pad_input, pad_ctrl, dt);
        if (((self->pad_input.pressed_buttons & self->pad_input.enable_mask) & 0x2000U) != 0U) {
            enb_opt_play_se(0x12);
            EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
            enb_opt_stop_voice(&self->voice_state);
            spawn.area_flag = (u8)self->saved_sound_mode;
            spawn.pos = self->saved_volumes;
            EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
            EnbMenuFade_Start(self->res.fade_3c4, &self->res, 2U);
            EnbTitlePanel_SetSlotsActive(&self->res, 0U);
            return;
        }

        if (self->confirm_mode == 1) {
            working_mode = 1;
            working_vols.x = 1.0f;
            working_vols.y = 1.0f;
            working_vols.z = 1.0f;
            spawn.area_flag = (u8)working_mode;
            spawn.pos = working_vols;
            EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
            self->cursor_row = (u8)working_mode;
            enb_opt_sub_a_apply_vols(self, &working_vols);
            EnbTitleSceneMgr_ResetFadeState(&self->confirm);
            self->confirm_mode = -1;
            return;
        }

        if (((self->pad_input.pressed_buttons & self->pad_input.enable_mask) & 0x0008U) != 0U) {
            enb_opt_play_se(0x0F);
            self->rows[1].vtable->set_state(&self->rows[1], -1);
            self->rows[2].vtable->set_state(&self->rows[2], -1);
            EnbTitlePanel_SetMode(&self->res, 2);
            self->rows[2].vtable->set_state(&self->rows[2], 0);
            EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
            enb_opt_stop_voice(&self->voice_state);
            return;
        }

        {
            s32 cur_row = self->res.selected_row;
            s32 action = self->rows[cur_row].action_id;

            if (cur_row == 0) {
                if (((self->pad_input.repeat_buttons & self->pad_input.enable_mask) & 0x0040U) != 0U) {
                    self->rows[1].vtable->set_state(&self->rows[1], -1);
                    self->rows[2].vtable->set_state(&self->rows[2], -1);
                    EnbTitlePanel_SetMode(&self->res, 1);
                    self->rows[1].vtable->set_state(&self->rows[1], 0);
                    enb_opt_play_se(0x11);
                    EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, 3, 1);
                } else {
                    self->cursor_row = enb_opt_cycle_byte(kEnbRoData_Table_1141, action);
                    EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
                }
                enb_opt_apply_scroll(&self->res, 0x1E, 0x1C2 + action);
            } else if (cur_row == 1) {
                u32 rep = self->pad_input.repeat_buttons & self->pad_input.enable_mask;
                u32 up_rep = rep & 0x0010U;
                u32 down_rep = rep & 0x0040U;

                if (up_rep != 0U && self->rows[1].action_id == 0) {
                    self->rows[1].vtable->set_state(&self->rows[1], -1);
                    self->rows[2].vtable->set_state(&self->rows[2], -1);
                    EnbTitlePanel_SetMode(&self->res, 0);
                    self->rows[1].vtable->set_state(&self->rows[1], -1);
                    enb_opt_play_se(0x11);
                    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
                } else if (down_rep != 0U && self->rows[1].action_id == 2) {
                    self->rows[1].vtable->set_state(&self->rows[1], -1);
                    self->rows[2].vtable->set_state(&self->rows[2], -1);
                    EnbTitlePanel_SetMode(&self->res, 2);
                    self->rows[2].vtable->set_state(&self->rows[2], 0);
                    enb_opt_play_se(0x11);
                    enb_opt_stop_voice(&self->voice_state);
                } else if ((rep & 0x00A0U) != 0U) {
                    f32 *vol_ptrs[3] = {&working_vols.x, &working_vols.y, &working_vols.z};
                    f32 delta = ((rep & 0x0080U) != 0U) ? -0.015625f : 0.015625f;
                    f32 cand = *vol_ptrs[action] + delta;

                    *vol_ptrs[action] = *EnbMath_ClampF32Ptr(
                        (const f32 *)(const void *)kEnbRoData_Table_1142,
                        &cand,
                        (const f32 *)(const void *)kEnbRoData_Table_1143);
                    spawn.area_flag = (u8)working_mode;
                    spawn.pos = working_vols;
                    EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
                    enb_opt_sub_a_apply_vols(self, &working_vols);
                    if (action == 1) {
                        EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x11, working_vols.y);
                    }
                } else {
                    if (action == 0) {
                        if (down_rep != 0U) {
                            EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.0f);
                        }
                    } else if (action == 1) {
                        if (up_rep != 0U) {
                            EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, 3, 1);
                        } else if (down_rep != 0U) {
                            enb_opt_stop_voice(&self->voice_state);
                            enb_opt_start_voice(self);
                        }
                    } else if (action == 2 && up_rep != 0U) {
                        enb_opt_stop_voice(&self->voice_state);
                    }
                    EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
                }
                enb_opt_apply_scroll(&self->res, 0x1E, 0x1C3 + action);
            } else if (cur_row == 2) {
                u32 pressed = self->pad_input.pressed_buttons & self->pad_input.enable_mask;

                if ((pressed & 0x4000U) != 0U) {
                    enb_opt_play_se(0x0F);
                    if (action == 0) {
                        self->cursor_row = (s32)self->doc_ptr->spawn.area_flag;
                        spawn.area_flag = (u8)self->cursor_row;
                        EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
                        EnbMenuFade_Start(self->res.fade_3c4, &self->res, 2U);
                        EnbTitlePanel_SetSlotsActive(&self->res, 0U);
                        return;
                    }
                    EnbTitleSceneMgr_OpenConfirmPrompt(&self->confirm, 0);
                    EnbTitleSceneMgr_StartSceneTransition(&self->confirm);
                } else if ((self->pad_input.repeat_buttons & self->pad_input.enable_mask & 0x0010U) != 0U) {
                    enb_opt_stop_voice(&self->voice_state);
                    enb_opt_start_voice(self);
                    self->rows[1].vtable->set_state(&self->rows[1], -1);
                    self->rows[2].vtable->set_state(&self->rows[2], -1);
                    EnbTitlePanel_SetMode(&self->res, 1);
                    self->rows[1].vtable->set_state(&self->rows[1], 2);
                    enb_opt_play_se(0x11);
                } else {
                    EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
                }
                enb_opt_apply_scroll(&self->res, 0x1E, 0);
            }
        }
    } else if (self->res.selected_row == 2) {
        EnbGhostCamSub_SendCmd(self_raw, 0);
    }

    if (self->voice_state != 0) {
        EnbStreamAudioPlayer *player = enb_opt_get_voice_player();

        if (player != NULL && player->is_playing == 0U) {
            if (self->voice_state == 2) {
                if (EnbStreamAudioPlayer_PlayTrack(player, 0) != 0) {
                    self->voice_state = 3;
                }
            } else if (self->voice_state != 1) {
                if (self->voice_state == 0) {
                    enb_opt_start_voice(self);
                } else {
                    enb_opt_stop_voice(&self->voice_state);
                    enb_opt_start_voice(self);
                }
            }
        }
    }
    self->res.selected_row = 0;
}

/* 0x00248000 */
void EnbOptionSubA_CleanupRes(void *self_raw) {
    EnbOptionSubA *self = (EnbOptionSubA *)self_raw;

    enb_opt_stop_voice(&self->voice_state);
    EnbOwnedMemBuf_Clear(&self->voice_buf);
    EnbSceneResList_Cleanup(&self->res);
}

/* 0x00248070 */
void EnbOptionSubA_Load(void *self_raw) {
    EnbOptionSubA *self = (EnbOptionSubA *)self_raw;
    EnbMemTrackerEntry scope;
    char vpk_path[0x110];
    EnbOptionWidgetNode *scroll_node;
    EnbFileSystemObj *fs;

    EnbMemTracker_TagPtr(&scope, (const char *)(const void *)kEnbRoData_Table_2632);
    enb_opt_begin_load_vm(self->flag_ptr, &self->res, kEnbStr_S_0_3, kEnbStr_P_3);

    enb_opt_setup_row(&self->rows[0], 0x05, 3, kEnbRoData_Table_1138);
    enb_opt_setup_row(&self->rows[1], 0x0E, 3, kEnbRoData_Table_1139);
    enb_opt_setup_row(&self->rows[2], 0x11, 2, kEnbRoData_Table_1140);

    EnbTitlePanel_RegisterWidget(&self->res, 0, &self->header_pair);
    EnbTitlePanel_RegisterWidget(&self->res, 1, &self->slot);
    EnbTitlePanel_RegisterWidget(&self->res, 2, &self->slot_acc);

    EnbTitlePanel_BindChild(&self->res, 0, &self->rows[0]);
    EnbTitlePanel_BindChild(&self->res, 1, &self->rows[1]);
    EnbTitlePanel_BindChild(&self->res, 2, &self->rows[2]);

    self->cursor_row = (s32)self->doc_ptr->spawn.area_flag;
    enb_opt_sub_a_apply_vols(self, &self->doc_ptr->spawn.pos);

    self->rows[1].vtable->set_state(&self->rows[1], -1);
    self->rows[2].vtable->set_state(&self->rows[2], -1);
    EnbTitlePanel_SetMode(&self->res, 0);

    EnbTitleSaveSlot_InitList(&self->header_pair);
    self->slot.target_widget = enb_opt_get_widget(&self->res, 0x14);
    EnbTitleSaveSlot_InitList(&self->slot.sub_vtable);
    EnbTitleSaveSlot_AssignTargetNode(&self->slot_acc, enb_opt_get_widget(&self->res, 0x23));

    EnbTitlePanel_RegisterWidget(&self->res, 0, &self->header_pair);
    EnbTitlePanel_RegisterWidget(&self->res, 1, &self->slot);
    EnbTitlePanel_RegisterWidget(&self->res, 2, &self->slot_acc);

    self->rows[0].item_count = 1;
    self->rows[1].item_count = 2;

    EnbMenuFade_Start(self->res.fade_3c4, &self->res, 1U);
    EnbTitlePanel_SetSlotsActive(&self->res, 1U);

    scroll_node = (EnbOptionWidgetNode *)enb_opt_get_widget(&self->res, 0x23);
    scroll_node->scroll_pos = *(const EnbVec3f *)(const void *)gEnbGp_State_41;
    self->saved_sound_mode = (s8)self->doc_ptr->spawn.area_flag;
    self->saved_volumes = self->doc_ptr->spawn.pos;

    EnbPathStatic_Format(vpk_path, 1, kEnbStr_sound_vag_voice_vol_vpk);
    enb_opt_stop_voice(&self->voice_state);
    fs = *gEnbFileSystem_ActivePtr;
    fs->vtable->load_file(fs, &self->voice_buf, vpk_path, 1);

    EnbMemTracker_DetachScope(&scope, -1);
}

/* 0x00248580 */
void *EnbOptionSubA_Construct(void *self_raw, void *doc_ptr, void *flag_ptr) {
    EnbOptionSubA *self = (EnbOptionSubA *)self_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)self, 0x6008U);
    self->vtable = gEnbData_Table_540;
    self->sub_vtable = gEnbData_Table_541;
    self->flag_ptr = (EnbOptionLoadFlagObj *)flag_ptr;
    self->doc_ptr = (EnbDocument *)doc_ptr;
    self->saved_sound_mode = 1;
    self->saved_volumes.x = 1.0f;
    self->saved_volumes.y = 1.0f;
    self->saved_volumes.z = 1.0f;
    enb_opt_init_slot_pair(&self->header_pair);
    EnbOptionSlotEntry_Construct(&self->slot);
    EnbSceneSlotAccessor_Init(&self->slot_acc, -1);
    self->slot_acc.vtable_address = gEnbData_Table_476;
    enb_opt_construct_res(&self->res);
    CRT____construct_array(
        self->rows,
        (void (*)(void))EnbArchiveListBase_Construct,
        (void (*)(void))EnbSceneVmdGroup_Destroy,
        sizeof(EnbOptionRowWidget),
        3);
    EnbTitleSceneMgr_ConstructDefault(&self->confirm);
    self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbSceneLinkCursor_Vtable;
    self->voice_buf.data = NULL;
    self->voice_buf.size = 0U;
    self->voice_buf.owned = 0U;
    self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbPrintOwnedBufBase_Vtable;
    self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbPrintOwnedBufSub_Vtable;
    self->voice_buf.vtable = (const EnbOwnedMemBufVtable *)kEnbVoiceMemory_Vtable;
    self->voice_ref_count = 0;
    self->voice_state = 0;
    return self_raw;
}

/* 0x00248760 */
void EnbOptionSubA_DrawBoxSubThunk(void *sub_raw, void *viewport_raw) {
    EnbOptionSubA_DrawBox((u8 *)sub_raw - 4, viewport_raw);
}

/* 0x00248770 */
void *EnbOptionSubA_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    return EnbOptionSubA_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x00248780 */
void EnbOptionSubC_SubmitDraw(void *self_raw) {
    EnbOptionSubC *self = (EnbOptionSubC *)self_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &self->sub_vtable);
}

/* 0x002487A0 */
void *EnbOptionSubC_Destroy(void *self_raw, s16 delete_flag) {
    EnbOptionSubC *self = (EnbOptionSubC *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_542;
        self->sub_vtable = gEnbData_Table_543;
        EnbSceneResList_Cleanup(&self->res);
        enb_opt_destroy_confirm(&self->confirm);
        CRT____destroy_arr(
            self->rows,
            (void (*)(void))EnbSceneVmdGroup_Destroy,
            sizeof(EnbOptionRowWidget),
            3);
        enb_opt_destroy_res(&self->res);
        CRT____destroy_arr(
            self->slots,
            (void (*)(void))EnbOptionSlotEntry_Destroy,
            sizeof(EnbOptionSlotEntry),
            2);
        enb_opt_destroy_slot_pair(&self->header_pair);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)self, 0);
    }
    if (delete_flag > 0) {
        enb_opt_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self_raw);
    }
    return self_raw;
}

/* 0x00248970 */
void EnbOptionSubC_DrawBox(void *self_raw, void *viewport_raw) {
    EnbOptionSubC *self = (EnbOptionSubC *)self_raw;

    EnbDebugQuad_DrawBox(&self->res, viewport_raw, 0);
}

static void enb_opt_sub_c_update_pad_hint(EnbOptionResBlock *res, s32 pad_type) {
    s32 doubled = pad_type << 1;

    enb_opt_apply_scroll(res, 0x19, 0x262 + doubled);
    enb_opt_apply_scroll(res, 0x1A, 0x263 + doubled);
}

/* 0x00248980 */
void EnbOptionSubC_Update(void *self_raw, void *pad_ctrl, f32 dt) {
    EnbOptionSubC *self = (EnbOptionSubC *)self_raw;
    EnbDocSpawnState spawn = self->doc_ptr->spawn;
    u8 working_vib = spawn.door_id_a;
    s8 working_pad = (s8)spawn.door_id_b;
    s32 row_mode;

    if (enb_opt_step_fade(&self->res, dt) != 0) {
        return;
    }

    EnbDebugInput_PollPad(&self->pad_input, pad_ctrl, dt);
    row_mode = self->res.selected_row;
    if (row_mode != 0) {
        if (row_mode == 2) {
            EnbGhostCamSub_SendCmd(self_raw, 0);
        }
        enb_opt_sub_c_update_pad_hint(&self->res, (u8)working_pad);
        self->res.selected_row = 0;
        return;
    }

    if (((self->pad_input.pressed_buttons & self->pad_input.enable_mask) & 0x2000U) != 0U) {
        enb_opt_play_se(0x12);
        spawn.door_id_a = self->saved_vib;
        spawn.door_id_b = (u8)self->saved_pad_type;
        EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
        EnbMenuFade_Start(self->res.fade_3c4, &self->res, 2U);
        EnbTitlePanel_SetSlotsActive(&self->res, 0U);
        return;
    }

    if (self->confirm_mode == 1) {
        working_vib = 1U;
        working_pad = 1;
        spawn.door_id_a = working_vib;
        spawn.door_id_b = (u8)working_pad;
        EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
        self->rows[0].vtable->set_state(&self->rows[0], (working_vib == 0U) ? 1 : 0);
        self->rows[1].vtable->set_state(&self->rows[1], (u8)working_pad);
        EnbTitleSceneMgr_ResetFadeState(&self->confirm);
        self->confirm_mode = -1;
        return;
    }

    if (((self->pad_input.pressed_buttons & self->pad_input.enable_mask) & 0x0008U) != 0U) {
        enb_opt_play_se(0x0F);
        self->rows[2].vtable->set_state(&self->rows[2], -1);
        EnbTitlePanel_SetMode(&self->res, 2);
        self->rows[2].vtable->set_state(&self->rows[2], 0);
        return;
    }

    {
        s32 cur_row = self->res.selected_row;
        s32 action = self->rows[cur_row].action_id;

        if (cur_row == 0) {
            if (((self->pad_input.repeat_buttons & self->pad_input.enable_mask) & 0x0040U) != 0U) {
                self->rows[2].vtable->set_state(&self->rows[2], -1);
                EnbTitlePanel_SetMode(&self->res, 1);
                enb_opt_play_se(0x11);
            } else {
                spawn.door_id_a = (u8)(action == 0);
                EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
                EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
            }
            enb_opt_apply_scroll(&self->res, 0x23, 0x26C + action);
        } else if (cur_row == 1) {
            u32 rep = self->pad_input.repeat_buttons & self->pad_input.enable_mask;

            if ((rep & 0x0010U) != 0U) {
                self->rows[2].vtable->set_state(&self->rows[2], -1);
                EnbTitlePanel_SetMode(&self->res, 0);
                enb_opt_play_se(0x11);
            } else if ((rep & 0x0040U) != 0U) {
                self->rows[2].vtable->set_state(&self->rows[2], -1);
                EnbTitlePanel_SetMode(&self->res, 2);
                self->rows[2].vtable->set_state(&self->rows[2], 0);
                enb_opt_play_se(0x11);
            } else {
                spawn.door_id_b = enb_opt_cycle_byte(kEnbRoData_Table_1149, action);
                EnbDocument_ApplySpawnState(self->doc_ptr, &spawn);
                EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
            }
            enb_opt_apply_scroll(&self->res, 0x23, 0x26E);
        } else if (cur_row == 2) {
            u32 pressed = self->pad_input.pressed_buttons & self->pad_input.enable_mask;

            if ((pressed & 0x4000U) != 0U) {
                enb_opt_play_se(0x0F);
                if (action == 0) {
                    EnbMenuFade_Start(self->res.fade_3c4, &self->res, 2U);
                    EnbTitlePanel_SetSlotsActive(&self->res, 0U);
                    return;
                }
                EnbTitleSceneMgr_OpenConfirmPrompt(&self->confirm, 0);
                EnbTitleSceneMgr_StartSceneTransition(&self->confirm);
            } else if ((self->pad_input.repeat_buttons & self->pad_input.enable_mask & 0x0010U) != 0U) {
                self->rows[2].vtable->set_state(&self->rows[2], -1);
                EnbTitlePanel_SetMode(&self->res, 1);
                enb_opt_play_se(0x11);
            } else {
                EnbTitleViewport_StepUpdate(&self->res, &self->pad_input, dt);
            }
            enb_opt_apply_scroll(&self->res, 0x23, 0);
        }
    }

    enb_opt_sub_c_update_pad_hint(&self->res, (u8)working_pad);
    self->res.selected_row = 0;
}

/* 0x002490A0 */
void EnbOptionSubC_CleanupRes(void *self_raw) {
    EnbOptionSubC *self = (EnbOptionSubC *)self_raw;

    EnbSceneResList_Cleanup(&self->res);
}

/* 0x002490B0 */
void EnbOptionSubC_Load(void *self_raw) {
    EnbOptionSubC *self = (EnbOptionSubC *)self_raw;
    EnbMemTrackerEntry scope;

    EnbMemTracker_TagPtr(&scope, (const char *)(const void *)kEnbRoData_Table_2633);
    enb_opt_begin_load_vm(self->flag_ptr, &self->res, kEnbRoData_Table_1144, kEnbRoData_Table_1145);

    enb_opt_setup_row(&self->rows[0], 0x0B, 2, kEnbRoData_Table_1146);
    enb_opt_setup_row(&self->rows[1], 0x0D, 3, kEnbRoData_Table_1147);
    enb_opt_setup_row(&self->rows[2], 0x1E, 2, kEnbRoData_Table_1148);

    EnbTitlePanel_RegisterWidget(&self->res, 0, &self->header_pair);
    EnbTitlePanel_RegisterWidget(&self->res, 1, &self->slots[0]);
    EnbTitlePanel_RegisterWidget(&self->res, 2, &self->slots[1]);

    EnbTitlePanel_BindChild(&self->res, 0, &self->rows[0]);
    EnbTitlePanel_BindChild(&self->res, 1, &self->rows[1]);
    EnbTitlePanel_BindChild(&self->res, 2, &self->rows[2]);

    self->rows[0].vtable->set_state(&self->rows[0], (self->doc_ptr->spawn.door_id_a == 0U) ? 1 : 0);
    self->rows[1].vtable->set_state(&self->rows[1], self->doc_ptr->spawn.door_id_b);
    self->rows[2].vtable->set_state(&self->rows[2], -1);
    EnbTitlePanel_SetMode(&self->res, 0);

    EnbTitleSaveSlot_InitList(&self->header_pair);
    self->slots[0].target_widget = enb_opt_get_widget(&self->res, 0x04);
    EnbTitleSaveSlot_InitList(&self->slots[0].sub_vtable);
    self->slots[1].target_widget = enb_opt_get_widget(&self->res, 0x07);
    EnbTitleSaveSlot_InitList(&self->slots[1].sub_vtable);

    EnbTitlePanel_RegisterWidget(&self->res, 0, &self->header_pair);
    EnbTitlePanel_RegisterWidget(&self->res, 1, &self->slots[0]);
    EnbTitlePanel_RegisterWidget(&self->res, 2, &self->slots[1]);

    self->rows[0].item_count = 1;
    self->rows[1].item_count = 2;

    EnbMenuFade_Start(self->res.fade_3c4, &self->res, 1U);
    EnbTitlePanel_SetSlotsActive(&self->res, 1U);

    self->saved_vib = self->doc_ptr->spawn.door_id_a;
    self->saved_pad_type = (s8)self->doc_ptr->spawn.door_id_b;
    EnbMemTracker_DetachScope(&scope, -1);
}

/* 0x002493D0 */
void *EnbOptionSubC_Construct(void *self_raw, void *doc_ptr, void *flag_ptr) {
    EnbOptionSubC *self = (EnbOptionSubC *)self_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)self, 0x6007U);
    self->vtable = gEnbData_Table_542;
    self->sub_vtable = gEnbData_Table_543;
    self->flag_ptr = (EnbOptionLoadFlagObj *)flag_ptr;
    self->doc_ptr = (EnbDocument *)doc_ptr;
    self->saved_vib = 1U;
    self->saved_pad_type = 1;
    enb_opt_init_slot_pair(&self->header_pair);
    CRT____construct_array(
        self->slots,
        (void (*)(void))EnbOptionSlotEntry_Construct,
        (void (*)(void))EnbOptionSlotEntry_Destroy,
        sizeof(EnbOptionSlotEntry),
        2);
    enb_opt_construct_res(&self->res);
    CRT____construct_array(
        self->rows,
        (void (*)(void))EnbArchiveListBase_Construct,
        (void (*)(void))EnbSceneVmdGroup_Destroy,
        sizeof(EnbOptionRowWidget),
        3);
    EnbTitleSceneMgr_ConstructDefault(&self->confirm);
    return self_raw;
}

/* 0x00249520 */
void EnbOptionSubC_DrawBoxSubThunk(void *sub_raw, void *viewport_raw) {
    EnbOptionSubC_DrawBox((u8 *)sub_raw - 4, viewport_raw);
}

/* 0x00249530 */
void *EnbOptionSubC_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    return EnbOptionSubC_Destroy((u8 *)sub_raw - 4, delete_flag);
}
